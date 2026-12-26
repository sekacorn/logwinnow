// SPDX-FileCopyrightText: 2026 Sekacorn
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <string>
#include <string_view>
#include <vector>

namespace logwinnow {

using Tokens = std::vector<std::string>;

// Mask variable values while scanning the line. A timestamp that contains
// a space stays in one token. Other ASCII white space separates tokens.
// If supplied, masked receives one flag per token. A flag records a replacement
// anywhere in the token. Literal input such as "<NUM>" alone leaves the flag clear.
Tokens tokenize(std::string_view line, std::vector<bool>* masked = nullptr);
// Return the first recognized severity in the first eight tokens, or "none".
std::string severity(const Tokens& tokens);
// Similarity uses the entire token's spelling, even for a literal mask label.
bool is_mask(std::string_view token);

} // namespace logwinnow
