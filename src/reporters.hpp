// SPDX-FileCopyrightText: 2026 Sekacorn
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include "comparator.hpp"

#include <ostream>

namespace logwinnow {

std::string_view category_name(Category category);
void report_text(std::ostream& out, Counts totals, const std::vector<Result>& results);
void report_json(std::ostream& out, Counts totals, const std::vector<Result>& results);

} // namespace logwinnow
