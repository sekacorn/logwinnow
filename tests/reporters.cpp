// SPDX-FileCopyrightText: 2026 Sekacorn
// SPDX-License-Identifier: Apache-2.0

#include "reporters.hpp"
#include "test.hpp"

#include <sstream>

using namespace logwinnow;
using namespace std::string_literals;

static void tests() {
    std::ostringstream empty;
    report_json(empty, {}, {});
    check(empty.str() == "{\"baseline_lines\":0,\"candidate_lines\":0,\"results\":[]}\n", "empty");
    const Counts totals{10, 10};
    const auto data = compare({{{"é🙂\"\\\0\xff\xc0\x80\xed\xa0\x80\xe2"s}, {0, 1}},
                               {{"changed"}, {5, 10}}}, totals);
    std::ostringstream json;
    report_json(json, totals, data);
    const auto output = json.str();
    check(output.find(R"(é🙂\"\\\u0000\\xFF\\xC0\\x80\\xED\\xA0\\x80\\xE2)") != std::string::npos,
          output);
    check(output.find(R"("direction":null,"ratio":null)") != std::string::npos, output);
    check(output.find(R"("direction":"increase","ratio":2)") != std::string::npos, output);
    std::ostringstream text;
    report_text(text, totals, data);
    check(text.str().find(R"(\x00\xFF)") != std::string::npos, "binary");
    check(text.str().find("direction=-  ratio=-") != std::string::npos, "absent ratio");

    PositionValues binary{2};
    binary.observe("a\0\xff"s, false, false);
    binary.observe("b\"\\\x01"s, true, false);
    const auto escaped = compare({{{"test", std::nullopt}, {5, 5}, "none", {binary}}}, {5, 5});
    std::ostringstream value_json;
    report_json(value_json, {5, 5}, escaped);
    check(value_json.str().find(R"("baseline_values":["a\u0000\\xFF"],"new_values":[{"value":"b\"\\\u0001")")
          != std::string::npos, value_json.str());
    std::ostringstream value_text;
    report_text(value_text, {5, 5}, escaped);
    check(value_text.str().find(R"(baseline_values=[a\x00\xFF]  new_values=[b"\\x01: 1])")
          != std::string::npos, value_text.str());

    // Include both ends and both neighbors of each range. DEL keeps its ASCII escape.
    const std::string original =
        "\x7f\xc2\x80\xc2\x9f\u00a0\u061b\u061c\u061d\u200d\u200e\u200f\u2010"
        "\u2027\u2028\u202e\u202f\u2065\u2066\u2069\u206a\u00e9\u65e5\u672c\U0001f642";
    const std::string expected =
        "\\u0080\\u009F\u00a0\u061b\\u061C\u061d\u200d\\u200E\\u200F\u2010"
        "\u2027\\u2028\\u202E\u202f\u2065\\u2066\\u2069\u206a\u00e9\u65e5\u672c\U0001f642";
    PositionValues unicode{2};
    unicode.observe("old" + original, false, false);
    unicode.observe("new" + original, true, false);
    const auto unicode_results = compare({{{"fixed" + original, std::nullopt}, {5, 5}, "none", {unicode}}},
                                         {5, 5});
    std::ostringstream unicode_json;
    std::ostringstream unicode_text;
    report_json(unicode_json, {5, 5}, unicode_results);
    report_text(unicode_text, {5, 5}, unicode_results);
    for (const std::string prefix : {"fixed", "old", "new"}) {
        check(unicode_json.str().find(prefix + "\\u007F" + expected) != std::string::npos,
              "JSON Unicode escapes for " + prefix);
        check(unicode_text.str().find(prefix + "\\x7F" + expected) != std::string::npos,
              "text Unicode escapes for " + prefix);
    }

    const Counts large{500000, 500000};
    const auto small_change = compare({{{"event"}, {250000, 250001}}}, large, 1.000001);
    std::ostringstream precise;
    report_text(precise, large, small_change);
    check(precise.str().find("shares=0.5 -> 0.500002  direction=increase  ratio=1.000004\n") !=
              std::string::npos, precise.str());

    const Counts lines{8, 8};
    const auto results = compare({{{"ready"}, {2, 6}}, {{"INFO", "old"}, {6, 0}, "INFO"},
                                  {{"ERROR", "new"}, {0, 2}, "ERROR"}}, lines);
    std::ostringstream full_text;
    report_text(full_text, lines, results);
    const std::string expected_text =
        "Lines: baseline=8 candidate=8\n"
        "new  ERROR new\n"
        "  severity=ERROR  counts=0 -> 2  shares=0 -> 0.25  direction=-  ratio=-\n"
        "missing  INFO old\n"
        "  severity=INFO  counts=6 -> 0  shares=0.75 -> 0  direction=-  ratio=-\n"
        "changed  ready\n"
        "  severity=none  counts=2 -> 6  shares=0.25 -> 0.75  direction=increase  ratio=3\n";
    check(full_text.str() == expected_text, full_text.str());

    std::ostringstream full_json;
    report_json(full_json, lines, results);
    const std::string expected_json =
        R"({"baseline_lines":8,"candidate_lines":8,"results":[)"
        R"({"category":"new","template":"ERROR new","severity":"ERROR","baseline_count":0,)"
        R"("candidate_count":2,"baseline_share":0,"candidate_share":0.25,"direction":null,"ratio":null,)"
        R"("position":null,"baseline_values":null,"new_values":null,"more_values":null},)"
        R"({"category":"missing","template":"INFO old","severity":"INFO","baseline_count":6,)"
        R"("candidate_count":0,"baseline_share":0.75,"candidate_share":0,"direction":null,"ratio":null,)"
        R"("position":null,"baseline_values":null,"new_values":null,"more_values":null},)"
        R"({"category":"changed","template":"ready","severity":"none","baseline_count":2,)"
        R"("candidate_count":6,"baseline_share":0.25,"candidate_share":0.75,"direction":"increase","ratio":3,)"
        R"("position":null,"baseline_values":null,"new_values":null,"more_values":null}]})"
        "\n";
    check(full_json.str() == expected_json, full_json.str());
}

int main() {
    return run_tests(tests);
}
