// SPDX-FileCopyrightText: 2026 Sekacorn
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include "miner.hpp"

namespace logwinnow {

enum class Category { added, missing, changed };

struct Result {
    std::size_t id;
    Category category;
    std::string text;
    std::string severity;
    Counts counts;
    double baseline_share;
    double candidate_share;
    std::optional<std::string> direction;
    std::optional<double> ratio;
};

std::vector<Result> compare(const std::vector<Template>& patterns, Counts totals,
                            double threshold = 2, Count minimum = 5);

} // namespace logwinnow
