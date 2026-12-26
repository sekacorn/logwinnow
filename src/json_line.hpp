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
    // The leaf key uses the sorted names. Each fields[i] holds the value
    // and mask information for names[i] in that same order.
    Tokens names;
    std::vector<JsonField> fields;
};

struct LogLine {
    Tokens message;
    std::vector<bool> masked;
    std::optional<JsonFields> json;
};

// Parse a nonempty JSON object or process the entire line as text if parsing
// or flattening fails. Set track_masks when counting candidate message tokens.
LogLine parse_line(std::string_view line, bool track_masks = false);

} // namespace logwinnow
