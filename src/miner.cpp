// SPDX-FileCopyrightText: 2026 Sekacorn
// SPDX-License-Identifier: Apache-2.0

#include "miner.hpp"

#include <algorithm>
#include <stdexcept>

namespace logwinnow {

std::string Template::text() const {
    std::string result;
    for (const auto& token : tokens) {
        if (!result.empty()) {
            result += ' ';
        }
        result += token ? *token : "<*>";
    }
    return result;
}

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

double Miner::score(const Encoded& pattern, const Encoded& line) {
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

static auto leaf_key(const Tokens& line) {
    return std::make_pair(line.empty() ? std::string{} : line.front(), severity(line));
}

void Miner::learn(const Tokens& line) {
    const auto key = leaf_key(line);
    auto& leaf = tree[line.size()][key];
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
    pattern.severity = key.second;
    pattern.tokens.assign(line.begin(), line.end());
    leaf.order.push_back(records.size());
    leaf.exact.emplace(encoded, records.size());
    patterns.push_back(std::move(encoded));
    records.push_back(std::move(pattern));
}

void PositionValues::observe(const std::string& token, bool candidate, bool masked) {
    if (baseline.size() == baseline_storage_limit ||
        std::find(baseline.begin(), baseline.end(), token) != baseline.end()) {
        return;
    }
    if (!candidate) {
        baseline.push_back(token);
        return;
    }
    if (baseline.empty() || masked || token.find_first_of("0123456789") != std::string::npos) {
        return;
    }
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
                  const std::vector<bool>& masked) {
    if (candidate && masked.size() != line.size()) {
        throw std::invalid_argument("Expected one mask flag per candidate token");
    }
    const auto branch = tree.find(line.size());
    if (branch != tree.end()) {
        const auto leaf = branch->second.find(leaf_key(line));
        if (leaf != branch->second.end()) {
            if (auto id = best(leaf->second, encode(line))) {
                auto& record = records[*id];
                ++(candidate ? record.counts.candidate : record.counts.baseline);
                for (auto& values : record.wildcards) {
                    const auto i = values.position - 1;
                    values.observe(line[i], candidate, candidate && masked[i]);
                }
                return;
            }
        }
    }
    throw std::runtime_error("No template matches a line in " + path.string());
}

Counts mine(Miner& miner, const std::filesystem::path& baseline,
            const std::filesystem::path& candidate) {
    const auto learn = [&](std::string_view line) { miner.learn(tokenize(line)); };
    const Counts totals{read_lines(baseline, learn), read_lines(candidate, learn)};
    std::vector<bool> masked;
    const auto recount = [&](const auto& path, bool second, Count expected) {
        read_lines(path, [&](std::string_view line) {
            const auto tokens = tokenize(line, second ? &masked : nullptr);
            miner.count(tokens, path, second, masked);
        }, expected);
    };
    recount(baseline, false, totals.baseline);
    recount(candidate, true, totals.candidate);
    return totals;
}

} // namespace logwinnow
