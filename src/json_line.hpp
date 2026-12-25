// SPDX-FileCopyrightText: 2026 Sekacorn
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include "masker.hpp"

#include <optional>

namespace logwinnow {

struct JsonField {
    std::string token;
    bool masked;
    bool status;
};

struct JsonFields {
    std::string level = "none";
    Tokens names;
    std::vector<JsonField> fields;
};

struct LogLine {
    Tokens message;
    std::vector<bool> masked;
    std::optional<JsonFields> json;
};

LogLine parse_line(std::string_view line, bool track_masks = false);

} // namespace logwinnow
