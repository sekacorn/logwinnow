// SPDX-FileCopyrightText: 2026 Sekacorn
// SPDX-License-Identifier: Apache-2.0

#include "reporters.hpp"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <iostream>
#include <set>
#include <sstream>
#include <stdexcept>

namespace {
using namespace logwinnow;
using View = std::string_view;

constexpr View help = R"(Usage: logwinnow diff <baseline> <candidate> [options]
       logwinnow --version     Show the version and exit

  --format text|json       Output format (default text)
  --threshold <ratio>      Minimum change factor above 1 (default 2)
  --min-count <n>          Minimum count for changed in either file (default 5)
                           For value, the minimum baseline template count is
                           n times the number of distinct baseline tokens (1 to 3)
                           at the position.
  --similarity <0..1>      Minimum template score (default 0.7)
  --fail-on <list>         Comma-separated categories: new,missing,changed,value
  --verbose                Write totals to standard error
  --help                   Show this help

Exit codes: 0 no match, 1 selected change, 2 usage or I/O error.
)";

struct Options {
    std::filesystem::path baseline;
    std::filesystem::path candidate;
    bool json = false;
    bool verbose = false;
    bool show_help = false;
    bool show_version = false;
    double threshold = 2;
    Count minimum = 5;
    double similarity = 0.7;
    std::set<View> failures;
};

// Parse one finite number. Reject extra characters, including surrounding spaces.
double number(View value) {
    std::istringstream input{std::string(value)};
    double result = 0;
    if (!(input >> std::noskipws >> result) || !input.eof() || !std::isfinite(result)) {
        throw std::invalid_argument("Expected a finite number");
    }
    return result;
}

// Add each --fail-on category to the selection. Reject empty or unknown names.
void categories(Options& options, View list) {
    while (true) {
        const auto comma = list.find(',');
        const auto item = list.substr(0, comma);
        if (item != "new" && item != "missing" && item != "changed" && item != "value") {
            throw std::invalid_argument("Expected new, missing, changed, or value in --fail-on");
        }
        options.failures.insert(item);
        if (comma == View::npos) {
            return;
        }
        list.remove_prefix(comma + 1);
    }
}

// Validate the command and select help, version, or comparison before opening files.
Options parse(const std::vector<View>& args) {
    Options options;
    // Check the entire command first. An early return for --help could hide a misplaced --version.
    if (std::find(args.begin(), args.end(), "--version") != args.end()) {
        if (args.size() != 1) {
            throw std::invalid_argument("Use --version alone");
        }
        options.show_version = true;
        return options;
    }
    if (args == std::vector<View>{"--help"} || args == std::vector<View>{"diff", "--help"}) {
        options.show_help = true;
        return options;
    }
    if (args.size() < 3 || args.front() != "diff" || args[1] == "--help" || args[2] == "--help") {
        throw std::invalid_argument("Expected diff <baseline> <candidate>");
    }
    options.baseline = args[1];
    options.candidate = args[2];
    for (std::size_t i = 3; i < args.size(); ++i) {
        const auto option = args[i];
        if (option == "--help") {
            options.show_help = true;
            return options;
        }
        if (option == "--verbose") {
            options.verbose = true;
            continue;
        }
        if (++i == args.size() || args[i] == "--help") {
            throw std::invalid_argument("Unknown option or missing value: " + std::string(option));
        }
        const auto value = args[i];
        if (option == "--format") {
            if (value != "text" && value != "json") {
                throw std::invalid_argument("Expected text or json");
            }
            options.json = value == "json";
        } else if (option == "--threshold") {
            options.threshold = number(value);
            if (options.threshold <= 1) {
                throw std::invalid_argument("Threshold must be greater than 1");
            }
        } else if (option == "--min-count") {
            const auto end = value.data() + value.size();
            const auto parsed = std::from_chars(value.data(), end, options.minimum);
            if (parsed.ec != std::errc{} || parsed.ptr != end || options.minimum == 0) {
                throw std::invalid_argument("Expected a positive integer for --min-count");
            }
        } else if (option == "--similarity") {
            options.similarity = number(value);
            if (options.similarity < 0 || options.similarity > 1) {
                throw std::invalid_argument("Similarity must be between 0 and 1");
            }
        } else if (option == "--fail-on") {
            categories(options, value);
        } else {
            throw std::invalid_argument("Unknown option: " + std::string(option));
        }
    }
    return options;
}

// Compare both logs and write the full report. Return 1 if any result matches
// --fail-on. The selection affects the exit code only.
int run(const Options& options) {
    Miner miner(options.similarity);
    const auto totals = mine(miner, options.baseline, options.candidate);
    if ((totals.baseline == 0) != (totals.candidate == 0)) {
        std::cerr << "Warning: empty "
                  << (totals.baseline ? "candidate: " + options.candidate.string()
                                      : "baseline: " + options.baseline.string()) << '\n';
    }
    if (miner.templates().size() > 10000) {
        std::cerr << "Warning: the log may be structured or have too many unique values.\n";
    }
    if (options.verbose) {
        std::cerr << "Files: 2, baseline lines: " << totals.baseline
                  << ", candidate lines: " << totals.candidate
                  << ", templates: " << miner.templates().size() << '\n';
    }
    const auto results = compare(miner.templates(), totals, options.threshold, options.minimum);
    if (options.json) {
        report_json(std::cout, totals, results);
    } else {
        report_text(std::cout, totals, results);
    }
    return std::any_of(results.begin(), results.end(), [&](const Result& r) {
        return options.failures.count(category_name(r.category)) != 0;
    }) ? 1 : 0;
}

} // namespace

// Dispatch the command and check both output streams. Report errors on stderr
// and return 2 so scripts can distinguish a failed command from a detected change.
int main(int argc, char** argv) {
    try {
        const std::vector<View> args(argv + 1, argv + argc);
        int status = 0;
        const auto options = parse(args);
        if (options.show_version) {
            std::cout << "logwinnow " << LOGWINNOW_VERSION << '\n';
        } else if (options.show_help) {
            std::cout << help;
        } else {
            status = run(options);
        }
        if (!std::cout.flush() || !std::cerr.flush()) {
            throw std::runtime_error("Cannot write output");
        }
        return status;
    } catch (const std::exception& error) {
        std::cerr << "logwinnow: " << error.what() << '\n';
        return 2;
    }
}
