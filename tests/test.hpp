// SPDX-FileCopyrightText: 2026 Sekacorn
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <stdexcept>
#include <string>

inline void check(bool condition, const std::string& message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}
