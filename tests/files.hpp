// SPDX-FileCopyrightText: 2026 Sekacorn
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>

class TestFiles {
public:
    explicit TestFiles(const std::string& name) : directory("logwinnow test " + name) {
        if (!std::filesystem::create_directory(directory)) {
            throw std::runtime_error("Test directory already exists: " + directory.string());
        }
    }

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
};
