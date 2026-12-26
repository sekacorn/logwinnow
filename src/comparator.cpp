// SPDX-FileCopyrightText: 2026 Sekacorn
// SPDX-License-Identifier: Apache-2.0

#include "comparator.hpp"

#include <algorithm>
#include <tuple>

namespace logwinnow {

// Use the entire file as the denominator. An empty file has a share of zero.
static double share(Count n, Count total) {
    return total ? static_cast<double>(n) / static_cast<double>(total) : 0.0;
}

std::vector<Result> compare(const std::vector<Template>& patterns, Counts totals,
                            double threshold, Count minimum) {
    std::vector<Result> results;
    for (std::size_t id = 0; id < patterns.size(); ++id) {
        const auto counts = patterns[id].counts;
        const auto a = counts.baseline;
        const auto b = counts.candidate;
        if (!a && !b) {
            continue;
        }
        Result result{id, Category::changed, {}, patterns[id].severity, counts, share(a, totals.baseline),
                      share(b, totals.candidate), {}, {}};
        // Render only templates that produce a result.
        const auto ensure_text = [&]() {
            if (!result.text) {
                result.text = std::make_shared<const std::string>(patterns[id].text());
            }
        };
        if (!a) {
            result.category = Category::added;
        } else if (!b) {
            result.category = Category::missing;
        } else {
            // A shared template can produce one result per changed position
            // and a separate frequency result. Evaluate the two rules independently.
            for (const auto& values : patterns[id].wildcards) {
                const auto distinct = values.baseline.size();
                // Divide to avoid overflow in minimum * distinct.
                if (values.total && distinct >= 1 && distinct <= PositionValues::max_stable_values &&
                    a / distinct >= minimum) {
                    ensure_text();
                    results.push_back({id, Category::value, result.text, patterns[id].severity,
                                       {0, values.total}, 0, share(values.total, totals.candidate),
                                       {}, {}, values});
                }
            }
            if (std::max(a, b) < minimum) {
                continue;
            }
            // Form the ratio before rounding either share. Cast before multiplying.
            const auto before = static_cast<long double>(a) * totals.candidate;
            const auto after = static_cast<long double>(b) * totals.baseline;
            if (static_cast<double>(std::max(before, after) / std::min(before, after)) < threshold) {
                continue;
            }
            result.ratio = static_cast<double>(after / before);
            result.direction = after > before ? "increase" : "decrease";
        }
        ensure_text();
        results.push_back(std::move(result));
    }
    std::sort(results.begin(), results.end(), [](const Result& a, const Result& b) {
        const auto left = std::tie(a.category, *a.text, a.severity);
        const auto right = std::tie(b.category, *b.text, b.severity);
        if (left != right) {
            return left < right;
        }
        return std::make_pair(a.position(), a.id) < std::make_pair(b.position(), b.id);
    });
    return results;
}

} // namespace logwinnow
