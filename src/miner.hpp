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
    static constexpr std::size_t baseline_storage_limit = max_stable_values + 1;
    static constexpr std::size_t max_new_values = 5;

    std::size_t position;
    Tokens baseline = {};
    std::vector<NewValue> added = {};
    Count total = 0;
    bool more = false;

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
    std::string text() const;
};

class Miner {
public:
    explicit Miner(double minimum = 0.7) : limit(minimum) {}
    double similarity(std::size_t id, const Tokens& line) const;
    void learn(const Tokens& line, const std::optional<JsonFields>& json = {});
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
    std::vector<Encoded> patterns;
    Encoded encode(const Tokens& line) const;
    static double score(const Encoded& pattern, const Encoded& line);

    using Key = std::tuple<std::string, std::string, bool, Tokens>;
    std::map<std::size_t, std::map<Key, Leaf>> tree;
    std::vector<Template> records;
    double limit;

    std::optional<std::size_t> best(const Leaf& leaf, const Encoded& line) const;
};

Counts mine(Miner& miner, const std::filesystem::path& baseline,
            const std::filesystem::path& candidate);

} // namespace logwinnow
