// SPDX-FileCopyrightText: 2026 Sekacorn
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <cstdint>
#include <filesystem>
#include <functional>
#include <optional>
#include <string_view>

namespace logwinnow {

using Count = std::uint64_t;
using LineConsumer = std::function<void(std::string_view)>;

// Pass each line to consume without its LF or CRLF and return the line count.
// If expected is set, a different count raises an error after the last callback.
// The line view is valid only for the duration of the callback.
Count read_lines(const std::filesystem::path& path, const LineConsumer& consume,
                 std::optional<Count> expected = std::nullopt);

} // namespace logwinnow
