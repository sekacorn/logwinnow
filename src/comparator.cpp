// SPDX-FileCopyrightText: 2026 Sekacorn
// SPDX-License-Identifier: Apache-2.0

#include "comparator.hpp"

#include <algorithm>
#include <tuple>

namespace logwinnow {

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
        if (!a) {
            result.category = Category::added;
        } else if (!b) {
            result.category = Category::missing;
        } else {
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
        result.text = patterns[id].text();
        results.push_back(std::move(result));
    }
    std::sort(results.begin(), results.end(), [](const Result& a, const Result& b) {
        return std::tie(a.category, a.text, a.severity, a.id) <
               std::tie(b.category, b.text, b.severity, b.id);
    });
    return results;
}

} // namespace logwinnow
