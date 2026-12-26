// SPDX-FileCopyrightText: 2026 Sekacorn
// SPDX-License-Identifier: Apache-2.0

#include "miner.hpp"

#include <algorithm>
#include <stdexcept>

namespace logwinnow {

std::string Template::text() const {
    std::string result;
    const auto message_size = tokens.size() - field_names.size();
    for (std::size_t i = 0; i < tokens.size(); ++i) {
        const auto& token = tokens[i];
        if (!result.empty()) {
            result += ' ';
        }
        if (!token && i >= message_size) {
            result += field_names[i - message_size] + "=";
        }
        result += token ? *token : "<*>";
    }
    return result;
}

// Look up message token IDs without growing the dictionary. Unseen tokens
// share an ID that cannot match any fixed token in a stored pattern.
Miner::Encoded Miner::encode(const Tokens& line) const {
    Encoded result;
    result.reserve(line.size());
    for (const auto& token : line) {
        const auto found = dictionary.find(token);
        result.push_back(found == dictionary.end() ? unknown : found->second);
    }
    return result;
}

double Miner::similarity(std::size_t id, const Tokens& line) const {
    const auto& pattern = patterns.at(id);
    return pattern.size() == line.size() ? score(pattern, encode(line)) : 0.0;
}

// Return the fraction of matching positions in two equal-length sequences.
// If no positions remain after mask exclusion, the score is 1.
double Miner::score(const Encoded& pattern, const Encoded& line) {
    // Equal mask labels give no evidence of similarity. Exclude them from the
    // denominator. Wildcards stay in the denominator and never add a match.
    std::size_t matches = 0;
    std::size_t positions = line.size();
    for (std::size_t i = 0; i < line.size(); ++i) {
        if (pattern[i].value == line[i].value) {
            if (line[i].mask) {
                --positions;
            } else {
                ++matches;
            }
        }
    }
    return positions ? static_cast<double>(matches) / static_cast<double>(positions) : 1.0;
}

// Return the highest-scoring template ID in this leaf, or no ID if every
// score falls below the similarity limit.
std::optional<std::size_t> Miner::best(const Leaf& leaf, const Encoded& line) const {
    // Only a fixed, identical template can score 1.
    const auto exact = leaf.exact.find(line);
    if (exact != leaf.exact.end()) {
        return exact->second;
    }
    std::optional<std::size_t> selected;
    double highest = limit;
    for (auto id : leaf.order) {
        const double current = score(patterns[id], line);
        // Keep the oldest record on ties, including ties at the limit.
        if (current >= limit && (!selected || current > highest)) {
            selected = id;
            highest = current;
        }
    }
    return selected;
}

// Within a token-count branch, group lines by first message token, severity,
// input format, and JSON field names. Field values do not restrict the search.
static auto leaf_key(const Tokens& line, const std::optional<JsonFields>& json) {
    return std::make_tuple(line.empty() ? std::string{} : line.front(),
                           json ? json->level : severity(line), json.has_value(),
                           json ? json->names : Tokens{});
}

void Miner::learn(const Tokens& line, const std::optional<JsonFields>& json) {
    const auto key = leaf_key(line, json);
    const auto total = line.size() + (json ? json->fields.size() : 0);
    auto& leaf = tree[total][key];
    auto encoded = encode(line);
    if (auto id = best(leaf, encoded)) {
        auto& pattern = patterns[*id];
        bool changed = false;
        for (std::size_t i = 0; i < line.size(); ++i) {
            if (pattern[i].value != wildcard.value && pattern[i].value != encoded[i].value) {
                if (!changed) {
                    // Remove the old key before replacing its first differing token.
                    leaf.exact.erase(pattern);
                    changed = true;
                }
                records[*id].tokens[i].reset();
                records[*id].wildcards.push_back({i + 1});
                pattern[i] = wildcard;
            }
        }
        // Fields never affect the exact message index.
        auto& record = records[*id];
        for (std::size_t i = line.size(); i < total; ++i) {
            if (record.tokens[i] && *record.tokens[i] != json->fields[i - line.size()].token) {
                record.tokens[i].reset();
                record.wildcards.push_back({i + 1});
            }
        }
        return;
    }

    // Keep only tokens used to create templates. A new wildcard value need not persist.
    for (std::size_t i = 0; i < line.size(); ++i) {
        if (encoded[i].value == unknown.value) {
            const TokenId token{dictionary.size() + 2, is_mask(line[i])};
            encoded[i] = dictionary.emplace(line[i], token).first->second;
        }
    }
    Template pattern;
    pattern.severity = std::get<1>(key);
    pattern.tokens.assign(line.begin(), line.end());
    if (json) {
        pattern.field_names = json->names;
        for (const auto& field : json->fields) {
            pattern.tokens.emplace_back(field.token);
        }
    }
    leaf.order.push_back(records.size());
    leaf.exact.emplace(encoded, records.size());
    patterns.push_back(std::move(encoded));
    records.push_back(std::move(pattern));
}

void PositionValues::observe(const std::string& token, bool candidate, bool masked,
                             std::size_t value_start, bool allow_digits) {
    if (baseline.size() == baseline_storage_limit ||
        std::find(baseline.begin(), baseline.end(), token) != baseline.end()) {
        return;
    }
    if (!candidate) {
        baseline.push_back(token);
        return;
    }
    if (baseline.empty() || masked ||
        (!allow_digits && token.find_first_of("0123456789", value_start) != std::string::npos)) {
        return;
    }
    // The report limits the list of distinct values, but its count includes
    // every line with a new value, even after the list fills up.
    ++total;
    for (auto& item : added) {
        if (item.value == token) {
            ++item.count;
            return;
        }
    }
    if (added.size() < max_new_values) {
        added.push_back({token, 1});
    } else {
        more = true;
    }
}

void Miner::count(const Tokens& line, const std::filesystem::path& path, bool candidate,
                  const std::vector<bool>& masked, const std::optional<JsonFields>& json) {
    if (candidate && masked.size() != line.size()) {
        throw std::invalid_argument("Expected one mask flag per candidate token");
    }
    const auto branch = tree.find(line.size() + (json ? json->fields.size() : 0));
    if (branch != tree.end()) {
        const auto leaf = branch->second.find(leaf_key(line, json));
        if (leaf != branch->second.end()) {
            const auto encoded = encode(line);
            if (auto id = best(leaf->second, encoded)) {
                auto& record = records[*id];
                // A line can change templates on this pass. Only update the report record.
                for (std::size_t i = 0; i < record.tokens.size(); ++i) {
                    auto& fixed = record.tokens[i];
                    if (!fixed) {
                        continue;
                    }
                    const bool same = i < line.size()
                        ? patterns[*id][i].value == encoded[i].value
                        : *fixed == json->fields[i - line.size()].token;
                    if (!same) {
                        record.wildcards.push_back({i + 1});
                        // Earlier baseline matches all had this fixed value. If none
                        // matched, the first pass may have learned it from the candidate.
                        if (record.counts.baseline) {
                            record.wildcards.back().baseline.push_back(std::move(*fixed));
                        }
                        fixed.reset();
                    }
                }
                ++(candidate ? record.counts.candidate : record.counts.baseline);
                for (auto& values : record.wildcards) {
                    const auto i = values.position - 1;
                    if (i < line.size()) {
                        values.observe(line[i], candidate, candidate && masked[i]);
                    } else {
                        const auto index = i - line.size();
                        const auto& field = json->fields[index];
                        values.observe(field.token, candidate, field.masked,
                                       json->names[index].size() + 1, field.status);
                    }
                }
                return;
            }
        }
    }
    throw std::runtime_error("No template matches a line in " + path.string());
}

Counts mine(Miner& miner, const std::filesystem::path& baseline,
            const std::filesystem::path& candidate) {
    const auto learn = [&](std::string_view line) {
        const auto parsed = parse_line(line);
        miner.learn(parsed.message, parsed.json);
    };
    const Counts totals{read_lines(baseline, learn), read_lines(candidate, learn)};
    const auto recount = [&](const auto& path, bool second, Count expected) {
        read_lines(path, [&](std::string_view line) {
            const auto parsed = parse_line(line, second);
            miner.count(parsed.message, path, second, parsed.masked, parsed.json);
        }, expected);
    };
    recount(baseline, false, totals.baseline);
    recount(candidate, true, totals.candidate);
    return totals;
}

} // namespace logwinnow
