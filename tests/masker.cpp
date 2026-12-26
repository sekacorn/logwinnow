// SPDX-FileCopyrightText: 2026 Sekacorn
// SPDX-License-Identifier: Apache-2.0

#include "masker.hpp"
#include "test.hpp"

using namespace logwinnow;

static void tests() {
    auto expect = [](const std::string& line, const Tokens& expected) {
        check(tokenize(line) == expected, line);
    };
    expect(" \t ", {});
    expect("2026-03-10T14:25:36.123Z 2026-03-10 14:25:36,123+02:00 Mar 10 14:25:36 Mar  7 14:25:36",
           {"<TIME>", "<TIME>", "<TIME>", "<TIME>"});
    expect("550e8400-e29b-41d4-a716-446655440000 0x1a2b 0X42 -42.5 +3",
           {"<UUID>", "<HEX>", "<HEX>", "<NUM>", "<NUM>"});
    expect("93ed417 f770731f85deb7ce54a0c9aab8484644e695c488 0123456789ABCDEF0123456789abcdef",
           {"<HEX>", "<HEX>", "<HEX>"});
    expect("SHA:93ed417) (ABCDEF1) 1abcdef abc123", {"SHA:<HEX>)", "(<HEX>)", "<HEX>", "abc123"});
    expect("deadbeef 1234567 12ab abc_93ed417 93ed417x 0x1a2b",
           {"deadbeef", "<NUM>", "<NUM>ab", "abc_93ed417", "<NUM>ed417x", "<HEX>"});
    expect("gabcdef1 abcdef1_ abcdef1g _abcdef1", {"gabcdef1", "abcdef1_", "abcdef1g", "_abcdef1"});
    expect("-93ed417 +93ed417 --93ed417 SHA=+93ed417 req-93ed417",
           {"-<HEX>", "+<HEX>", "--<HEX>", "SHA=+<HEX>", "req-<HEX>"});
    expect("-550e8400-e29b-41d4-a716-446655440000 +192.0.2.1 -2001:db8::1",
           {"-<UUID>", "+<IP>", "-<IP>"});
    expect("+2026-03-10T14:25:36Z -2026-03-10 14:25:36,123", {"+<TIME>", "-<TIME>"});
    expect("-42 +42 -42.5 +3.14", {"<NUM>", "<NUM>", "<NUM>", "<NUM>"});
    expect("2026-03-10", {"<NUM>-<NUM>-<NUM>"});
    expect("30ms utf8 x86 task_12 id=42", {"<NUM>ms", "utf8", "x86", "task_12", "id=<NUM>"});
    expect("junit16037552288676339478\\cobol tmp_1766700000123", {"junit<NUM>\\cobol", "tmp_<NUM>"});
    expect("tmp123456789 tmp1234567890 tmp_123456789 tmp_1234567890",
           {"tmp123456789", "tmp<NUM>", "tmp_123456789", "tmp_<NUM>"});
    expect("X1234567890: tmp1234567890x tmp12345678901_",
           {"X<NUM>:", "tmp1234567890x", "tmp12345678901_"});
    expect("utf8 x86 sha256 v2 30ms req-93ed417 0x1a2b abc1234567890def",
           {"utf8", "x86", "sha256", "v2", "<NUM>ms", "req-<HEX>", "<HEX>", "<HEX>"});
    expect("Foo::bar std::dead abc::def", {"Foo::bar", "std::dead", "abc::def"});
    expect("2001:db8::1 ::1 192.0.2.1:8080", {"<IP>", "<IP>", "<IP>:<NUM>"});
    expect("[::ffff:192.0.2.1]:80 1:2:3:4:5:6:7:8 192.0.2.1", {"[<IP>]:<NUM>", "<IP>", "<IP>"});
    for (auto value : {"x192.0.2.1", "192.0.2.1_", "192.0.2.1:abc", "x::1", "2001:db8::1z",
                       "999.0.0.1", ":::1", "192.0.2.1:80:90"}) {
        check(tokenize(value).at(0).find("<IP>") == std::string::npos, value);
    }
    for (auto level : {"TRACE", "DEBUG", "INFO", "NOTICE", "WARN", "WARNING", "ERROR", "FATAL", "CRITICAL",
        "SEVERE", "ERR", "CRIT", "ALERT", "EMERG", "PANIC"}) {
        check(severity({level}) == level, level);
    }
    check(severity(tokenize("x [eRrOr] WARN")) == "ERROR", "first level");
    check(severity(tokenize("LEVEL=\"Info\",")) == "INFO", "level prefix");
    check(severity(tokenize("a b c d e f g Warn")) == "WARN", "eighth");
    check(severity(tokenize("a b c d e f g h Warn")) == "none", "ninth");
    check(severity({"ERRORS"}) == "none", "whole word");
}

int main() {
    return run_tests(tests);
}
