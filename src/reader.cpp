// SPDX-FileCopyrightText: 2026 Sekacorn
// SPDX-License-Identifier: Apache-2.0

#include "reader.hpp"

#include <fstream>
#include <stdexcept>
#include <string>

namespace logwinnow {

Count read_lines(const std::filesystem::path& path, const LineConsumer& consume,
                 std::optional<Count> expected) {
    if (!std::filesystem::is_regular_file(path)) {
        throw std::runtime_error("Expected a regular file: " + path.string());
    }
    std::ifstream input(path, std::ios::binary);
    if (!input) {
        throw std::runtime_error("Cannot open " + path.string());
    }

    // Inspect the prefix before reading a line. A BOM by itself is an empty file.
    std::string prefix(3, '\0');
    input.read(prefix.data(), 3);
    prefix.resize(static_cast<std::size_t>(input.gcount()));
    if (input.bad()) {
        throw std::runtime_error("Cannot read " + path.string());
    }
    if (prefix.compare(0, 2, "\xff\xfe") == 0 || prefix.compare(0, 2, "\xfe\xff") == 0) {
        throw std::runtime_error("UTF-16 input. Convert the file to UTF-8: " + path.string());
    }
    if (prefix != "\xef\xbb\xbf") {
        input.clear();
        input.seekg(0);
        if (!input) {
            throw std::runtime_error("Cannot rewind " + path.string());
        }
    }

    Count count = 0;
    std::string line;
    while (std::getline(input, line)) {
        // EOF on a successful read means there was no terminating LF.
        if (!input.eof() && !line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        ++count;
        consume(line);
    }
    if (input.bad() || !input.eof()) {
        throw std::runtime_error("Cannot read " + path.string());
    }
    if (expected && count != *expected) {
        throw std::runtime_error("Line count changed between passes: " + path.string());
    }
    return count;
}

} // namespace logwinnow
