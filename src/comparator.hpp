// SPDX-FileCopyrightText: 2026 Sekacorn
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include "miner.hpp"

#include <memory>

namespace logwinnow {

enum class Category { added, missing, changed, value };

struct Result {
    std::size_t id;
    Category category;
    std::shared_ptr<const std::string> text;
    std::string severity;
    Counts counts;
    double baseline_share;
    double candidate_share;
    std::optional<std::string> direction;
    std::optional<double> ratio;
    std::optional<PositionValues> values = {};
    std::size_t position() const { return values ? values->position : 0; }
};

// Classify the counted templates and return results in report order.
// The threshold applies to changes in each template's share of all lines.
std::vector<Result> compare(const std::vector<Template>& patterns, Counts totals,
                            double threshold = 2, Count minimum = 5);

} // namespace logwinnow
