// SPDX-FileCopyrightText: 2026 Sekacorn
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <string>
#include <string_view>
#include <vector>

namespace logwinnow {

using Tokens = std::vector<std::string>;

Tokens tokenize(std::string_view line, std::vector<bool>* masked = nullptr);
std::string severity(const Tokens& tokens);
bool is_mask(std::string_view token);

} // namespace logwinnow
