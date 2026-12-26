// SPDX-FileCopyrightText: 2026 Sekacorn
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include "comparator.hpp"

#include <ostream>

namespace logwinnow {

// Return the category spelling shared by both report formats and --fail-on.
std::string_view category_name(Category category);
// Write the line totals and results in the supplied order. Value results
// include an extra line for the position and its observed values.
void report_text(std::ostream& out, Counts totals, const std::vector<Result>& results);
// Write one JSON object with both totals and a results array. Use null for
// fields that do not apply to the result category.
void report_json(std::ostream& out, Counts totals, const std::vector<Result>& results);

} // namespace logwinnow
