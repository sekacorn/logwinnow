// SPDX-FileCopyrightText: 2026 Sekacorn
// SPDX-License-Identifier: Apache-2.0

#include "files.hpp"
#include "reader.hpp"
#include "test.hpp"

#include <vector>

using namespace logwinnow;
using namespace std::string_literals;

static void tests() {
    TestFiles files("reader");
    const auto path = files.write("input file.log", "");
    {
        TestFiles other("reader");
        check(other.directory != files.directory, "test directories must be unique");
    }
    check(std::filesystem::exists(path), "another test removed an existing file");
    const auto skip = [](std::string_view) {};
    check(read_lines(path, skip) == 0, "empty");
    const std::string big(1024 * 1024, 'a');
    files.write("input file.log", "one\r\n\n"s + big + "\n\xff\0x\r"s);
    std::vector<std::string> lines;
    const auto total = read_lines(path, [&](auto line) { lines.emplace_back(line); });
    check(total == 4 && lines == std::vector<std::string>{"one", "", big, "\xff\0x\r"s},
          "line endings, long line and binary contents");

    auto reject = [&](const std::filesystem::path& input) {
        try {
            read_lines(input, skip, total);
        } catch (const std::runtime_error& error) {
            check(std::string(error.what()).find(input.string()) != std::string::npos, "path");
            return;
        }
        check(false, "expected a read failure");
    };
    files.write("input file.log", "one\n");
    reject(path);
    files.write("input file.log", "one\n\n\n\n\n");
    reject(path);
    reject(files.directory);
    reject(files.directory / "missing");
    check(read_lines(path, skip) == 5, "no extra line after LF");
}

int main() {
    return run_tests(tests);
}
