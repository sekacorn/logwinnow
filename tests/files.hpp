// SPDX-FileCopyrightText: 2026 Sekacorn
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <filesystem>
#include <fstream>
#include <system_error>
#include <string>

class TestFiles {
public:
    explicit TestFiles(const std::string& name) : directory(create_directory(name)) {}
    TestFiles(const TestFiles&) = delete;
    TestFiles& operator=(const TestFiles&) = delete;

    ~TestFiles() {
        std::error_code error;
        std::filesystem::remove_all(directory, error);
    }

    std::filesystem::path write(const std::string& name, const std::string& contents) const {
        const auto path = directory / name;
        std::ofstream file;
        file.exceptions(std::ios::badbit | std::ios::failbit);
        file.open(path, std::ios::binary);
        file << contents;
        file.close();
        return path;
    }

    const std::filesystem::path directory;

private:
    static std::filesystem::path create_directory(const std::string& name) {
        for (std::size_t i = 0; ; ++i) {
            const std::filesystem::path path = "logwinnow test " + name + " " + std::to_string(i);
            std::error_code error;
            if (std::filesystem::create_directory(path, error)) {
                return path;
            }
            if (error && error != std::errc::file_exists) {
                throw std::filesystem::filesystem_error("Cannot create test directory", path, error);
            }
        }
    }
};
