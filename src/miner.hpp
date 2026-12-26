// SPDX-FileCopyrightText: 2026 Sekacorn
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include "json_line.hpp"
#include "reader.hpp"

#include <map>
#include <optional>
#include <unordered_map>
#include <tuple>
#include <utility>

namespace logwinnow {

struct Counts {
    Count baseline = 0;
    Count candidate = 0;
};

struct NewValue {
    std::string value;
    Count count;
};

struct PositionValues {
    static constexpr std::size_t max_stable_values = 3;
    // One extra distinct value proves the position is unstable for the rest of the pass.
    static constexpr std::size_t baseline_storage_limit = max_stable_values + 1;
    static constexpr std::size_t max_new_values = 5;

    std::size_t position;
    Tokens baseline = {};
    std::vector<NewValue> added = {};
    Count total = 0;
    bool more = false;

    // Collect distinct baseline tokens or count new candidate values at this position.
    // For a JSON field, value_start skips the name and '=' in the digit check.
    void observe(const std::string& token, bool candidate, bool masked,
                 std::size_t value_start = 0, bool allow_digits = false);
};

struct Template {
    // An empty optional is a wildcard. A literal "<*>" remains a string.
    std::vector<std::optional<std::string>> tokens;
    Counts counts;
    std::string severity = "none";
    std::vector<PositionValues> wildcards = {};
    Tokens field_names = {};
    // Join tokens for display. Keep the field name when a JSON value becomes a wildcard.
    std::string text() const;
};

// Learn from both files before counting either file. During counting, finish
// the baseline first so each position's stability is known before candidate checks.
class Miner {
public:
    explicit Miner(double minimum = 0.7) : limit(minimum) {}
    // Score message tokens against one pattern. Different token counts give zero.
    double similarity(std::size_t id, const Tokens& line) const;
    // First pass. Generalize the best match or create a template if none qualifies.
    void learn(const Tokens& line, const std::optional<JsonFields>& json = {});
    // Second pass. Update the selected record's counts and values. Candidate
    // lines require one mask flag per message token. A missing match raises an error.
    void count(const Tokens& line, const std::filesystem::path& path, bool candidate,
               const std::vector<bool>& masked, const std::optional<JsonFields>& json = {});
    const std::vector<Template>& templates() const { return records; }

private:
    struct TokenId {
        std::size_t value;
        bool mask;
        bool operator<(TokenId other) const { return value < other.value; }
    };
    using Encoded = std::vector<TokenId>;
    struct Leaf {
        std::vector<std::size_t> order;
        std::map<Encoded, std::size_t> exact;
    };

    // Neither sentinel can equal a stored token or the other sentinel.
    static constexpr TokenId wildcard{0, false};
    static constexpr TokenId unknown{1, false};
    std::unordered_map<std::string, TokenId> dictionary;
    // A template ID indexes both patterns and records. During counting, patterns
    // stay fixed for selection while records can gain wildcards for the report.
    std::vector<Encoded> patterns;
    Encoded encode(const Tokens& line) const;
    static double score(const Encoded& pattern, const Encoded& line);

    using Key = std::tuple<std::string, std::string, bool, Tokens>;
    std::map<std::size_t, std::map<Key, Leaf>> tree;
    std::vector<Template> records;
    double limit;

    std::optional<std::size_t> best(const Leaf& leaf, const Encoded& line) const;
};

// Read each file twice. Return the line totals and leave the completed
// report records in miner.templates() for compare().
Counts mine(Miner& miner, const std::filesystem::path& baseline,
            const std::filesystem::path& candidate);

} // namespace logwinnow
