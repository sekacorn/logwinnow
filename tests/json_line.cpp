// SPDX-FileCopyrightText: 2026 Sekacorn
// SPDX-License-Identifier: Apache-2.0

#include "files.hpp"
#include "reporters.hpp"
#include "test.hpp"

#include <random>
#include <sstream>

using namespace logwinnow;
using namespace std::string_literals;

static std::string describe(const std::string& line) {
    const auto parsed = parse_line(line);
    check(parsed.json.has_value(), "expected JSON");
    Miner miner;
    miner.learn(parsed.message, parsed.json);
    return parsed.json->level + ":" + miner.templates().front().text();
}

static void name_limits() {
    const auto fallback = [](const std::string& line) {
        std::vector<bool> masks;
        const auto expected = tokenize(line, &masks);
        const auto first = parse_line(line);
        const auto second = parse_line(line, true);
        check(!first.json && !second.json && first.message == expected &&
              second.message == expected && second.masked == masks,
              "use the complete text line on both passes above the name limit");
    };

    const auto stays_json = [](const std::string& line) {
        check(parse_line(line).json && parse_line(line, true).json, "expected JSON in both passes");
    };

    // With a parent of length n, the line has n + 30 bytes and the names use 5n + 8.
    const auto four_children = [](std::size_t n) {
        return "{\"" + std::string(n, 'p') + R"(":{"a":1,"b":1,"c":1,"d":1}})";
    };
    stays_json(four_children(112)); // 568 = 4 * 142
    fallback(four_children(113));   // 573 = 4 * 143 + 1
    stays_json(" " + four_children(113));

    stays_json(R"({"metadata":{"labels":{"app":"web","env":"prod","tier":"api","team":"ops","zone":"a"}}})");
    stays_json(R"({"http":{"request":{"method":"GET","headers":{"host":"example.org","accept":"text/plain"}}}})");
    stays_json(R"({"a":{"b":{"c":{"d":{"e":{"f":{"g":{"h":{"i":1}}}}}}}}})");

    // The parent uses 32,767 bytes. The complete child name uses 32,769.
    const auto parent = "{\"" + std::string(32767, 'p') + "\":{\"";
    check(parse_line(parent + "x\":42}}").json.has_value(), "65536 name bytes");
    fallback(parent + "xx\":42}}");
    fallback(parent + "\\u00e9\":42}}");

    std::string wide = "{\"message\":\"keep 42\",\"" + std::string(8192, 'p') + "\":{";
    for (int i = 0; i < 2000; ++i) {
        wide += "\"k" + std::to_string(i) + "\":0,";
    }
    wide += "\"last\":1}}";
    fallback(wide);

    // Eight intermediate paths use 50,428 bytes. The leaf prefix adds 11,208.
    std::string nested;
    for (int i = 0; i < 8; ++i) {
        nested += "{\"" + std::string(1400, 'a') + "\":";
    }
    nested += "{\"" + std::string(3900, 'b');
    const auto end = "\":1" + std::string(9, '}');
    fallback(nested + end);
    // Add whitespace to reach 16,384 bytes and test the absolute limit independently.
    nested.insert(0, 16384 - nested.size() - end.size(), ' ');
    check(parse_line(nested + end).json.has_value(), "eight levels at the name limit");
    fallback(nested + "x" + end);
}

static void parsing() {
    for (const std::string key : {"MeSSage", "MsG", "eVeNt"}) {
        check(describe("{\"" + key + "\":\"hello 42\"}") == "none:hello <NUM>", key);
    }
    for (const std::string key : {"LEVEL", "SeVerity", "LvL", "LevelName", "logLEVEL", "Log.LeVeL"}) {
        check(describe("{\"" + key + "\":\"wArN\"}") == "WARN:", key);
    }
    int number = 10;
    for (const std::string level : {"TRACE", "DEBUG", "INFO", "WARN", "ERROR", "FATAL"}) {
        check(describe("{\"log\":{\"Level\":" + std::to_string(number) + "}}") == level + ":", level);
        number += 10;
    }
    check(describe(R"({"level":30,"msg":"ERROR here"})") == "INFO:ERROR here", "integer level");
    check(describe(R"({"message":"junit16037552288676339478","path":"tmp_1766700000123","status":"tmp_1766700000123"})")
          == "none:junit<NUM> path=tmp_<NUM> status=tmp_1766700000123", "long numbers in JSON");
    for (const std::string number_text : {"30.0", "3e1", "30.000000000000000001"}) {
        check(describe("{\"level\":" + number_text + "}") == "none:level=<NUM>", number_text);
    }
    check(describe(R"({"level":30.0,"severity":50})") == "ERROR:level=<NUM>",
          "skip decimal severity and try the next field");
    check(describe(R"({"event":"e","msg":"m","message":"first","level":"INFO","lvl":"WARN"})")
          == "INFO:first event=e lvl=WARN msg=m", "priority");
    check(describe(R"({"level":"unknown","severity":"eRrOr","message":false,"msg":"backup"})")
          == "ERROR:backup level=unknown message=false", "skip invalid choices");
    check(describe(R"({"level":"unknown","event":"ERROR"})") == "none:ERROR level=unknown",
          "keep unknown severity");
    check(describe(R"({"TIME":0,"x":{"Ts":1,"tImEsTaMp":2,"@TimESTAMP":3},"MSG":"ok"})")
          == "none:ok", "time aliases");
    for (const std::string key : {"StaTus", "Status_Code", "HTTP-Status", "http_Status-Code",
                                  "ResponseCode", "EXIT_CODE", "error-code"}) {
        check(describe("{\"nested\":{\"" + key + "\":500}}") == "none:nested." + key + "=500", key);
        check(describe("{\"" + key + "\":\"E-42\"}") == "none:" + key + "=E-42", key);
    }
    check(describe(" \t" R"({"msg":"first","msg":"last","a":[],"b":{},"c":null,"d":true,"e":false})")
          == "none:last a=<LIST> b=<OBJECT> c=null d=true e=false", "types and duplicate key");
    check(describe(R"({"a":"  hello   42 ","b":"","c":"::1","d":-3.14,"e":"a\"1"})")
          == "none:a=\"hello <NUM>\" b=\"\" c=<IP> d=<NUM> e=a\"<NUM>", "string masks");
    const std::string large(500, '9');
    check(describe("{\"a\":1e9999,\"status\":" + large + ",\"b\":" + large + "}") ==
          "none:a=<NUM> b=<NUM> status=" + large, "large numbers");
    std::string deep;
    for (int i = 0; i < 100000; ++i) {
        deep += "{\"a\":";
    }
    deep += "1" + std::string(100000, '}');
    check(describe(deep) == "none:a.a.a.a.a.a.a.a.a=<OBJECT>", "bounded depth");
    deep.pop_back();
    check(!parse_line(deep).json, "validate deep contents");
    for (const auto& text : Tokens{"", "{}", " \t{ }", "[]", "[{\"msg\":\"x\"}]", "{bad}",
                                    "{\"a\":1} extra", "{\"a\":\"\xff\"}", "{\"x\":1}\0tail"s,
                                    "{\"x\":01}", "{\"x\":-}", "{\"x\":1.}", "{\"x\":1e+}",
                                    "{\"msg\":\"oops}", "{\"msg\":1,}"}) {
        const auto parsed = parse_line(text);
        check(!parsed.json && parsed.message == tokenize(text), "text fallback: " + text);
    }
}

static void tests() {
    name_limits();
    parsing();
    TestFiles files("json");
    auto run = [&](const std::string& a, const std::string& b, std::size_t count, double limit = 0.7) {
        Miner miner(limit);
        const auto totals = mine(miner, files.write("before log", a), files.write("after log", b));
        check(miner.templates().size() == count, "unexpected template count");
        return compare(miner.templates(), totals);
    };
    std::mt19937 rng(53);
    std::string a;
    std::string b;
    for (int i = 0; i < 50; ++i) {
        a += "{\"message\":\"sent\",\"trace\":\"id" + std::to_string(rng()) + "\",\"level\":30}\n";
        b += "{\"level\":\"info\",\"trace\":\"id" + std::to_string(rng()) + "\",\"message\":\"sent\"}\n";
    }
    check(run(a, b, 1, 1).empty(), "shuffled fields and trace IDs");
    check(run("same\n{\"msg\":\"same\"}", "{\"message\":\"same\"}\nsame", 2, 0).empty(),
          "mixed formats");
    check(run(R"({"a":1})", R"({"b":1})", 2, 0).size() == 2, "field set");
    check(run(R"({"msg":"a x","b":true})", R"({"msg":"a y","b":true})", 2).size() == 2,
          "fields do not raise message similarity");
    check(run(R"({"msg":"a b c x","v":true})", R"({"msg":"a b c y","v":false})", 1).empty(),
          "fields do not lower message similarity");
    auto repeat = [](const std::string& line) {
        std::string log;
        for (int i = 0; i < 8; ++i) {
            log += line + "\n";
        }
        return log;
    };
    for (const std::string name : {"time", "Ts", "TIMESTAMP", "@timestamp"}) {
        for (const bool nested : {true, false}) {
            const auto line = [&](int status) {
                return "{\"" + name + (nested ? "\":{\"status\":" : ".status\":") +
                       std::to_string(status) + (nested ? "}}" : "}");
            };
            const auto changes = run(repeat(line(200)), line(500), 1);
            const auto prefix = name + ".status=";
            check(changes.size() == 1 && changes[0].category == Category::value &&
                  *changes[0].text == prefix + "<*>" &&
                  changes[0].values.value().baseline == Tokens{prefix + "200"} &&
                  changes[0].values->added.at(0).value == prefix + "500", line(500));
        }
    }
    const auto fields = run(repeat(R"({"v2":"old","node":"blue","x":true,"status":"ok"})"),
                            R"({"node":"pod7","v2":"new","x":"id=42","status":"E-33"})", 1, 1);
    check(fields.size() == 2 && fields[0].values.value().added.at(0).value == "status=E-33" &&
          fields[1].values.value().added.at(0).value == "v2=new", "digits and field masks");
    const auto controls = run(repeat(R"({"a\u0001\u202e":"old\u2066"})"),
                              R"({"a\u0001\u202e":"new\u0002\u200f"})", 1);
    std::ostringstream text;
    std::ostringstream json;
    report_text(text, {8, 1}, controls);
    report_json(json, {8, 1}, controls);
    check(text.str().find(R"(a\x01\u202E=new\x02\u200F)") != std::string::npos &&
          json.str().find(R"(a\u0001\u202E=old\u2066)") != std::string::npos &&
          json.str().find(R"(a\u0001\u202E=new\u0002\u200F)") != std::string::npos, "field escapes");

    const auto row = R"({"level":"INFO","message":"payment received","result":"ok","http":{"status":200}})"s;
    const auto declined = R"({"msg":"payment received","level":30,"http.status":200,"result":"declined"})"s;
    const auto failed = R"({"msg":"payment received","level":30,"http.status":500,"result":"ok"})"s;
    const auto error = R"({"msg":"database timeout","severity":50})"s;
    const auto base = repeat(row);
    check(run(base, base + error, 2).size() == 1, "new error");
    check(run(base, declined, 1).size() == 1, "declined");
    check(run(base, failed, 1).size() == 1, "HTTP status");
    const auto candidate = base.substr(0, 5 * (row.size() + 1)) + declined + "\n" + failed + "\n" + error;
    const auto results = run(base, candidate, 2);
    std::ostringstream full_text;
    std::ostringstream full_json;
    report_text(full_text, {8, 8}, results);
    report_json(full_json, {8, 8}, results);
    check(full_text.str() == R"(Lines: baseline=8 candidate=8
new  database timeout
  severity=ERROR  counts=0 -> 1  shares=0 -> 0.125  direction=-  ratio=-
value  payment received http.status=<*> result=<*>
  severity=INFO  counts=0 -> 1  shares=0 -> 0.125  direction=-  ratio=-
  position=3  baseline_values=[http.status=200]  new_values=[http.status=500: 1]  more_values=false
value  payment received http.status=<*> result=<*>
  severity=INFO  counts=0 -> 1  shares=0 -> 0.125  direction=-  ratio=-
  position=4  baseline_values=[result=ok]  new_values=[result=declined: 1]  more_values=false
)", full_text.str());
    check(full_json.str() ==
        R"({"baseline_lines":8,"candidate_lines":8,"results":[)"
        R"({"category":"new","template":"database timeout","severity":"ERROR","baseline_count":0,)"
        R"("candidate_count":1,"baseline_share":0,"candidate_share":0.125,"direction":null,"ratio":null,)"
        R"("position":null,"baseline_values":null,"new_values":null,"more_values":null},)"
        R"({"category":"value","template":"payment received http.status=<*> result=<*>","severity":"INFO",)"
        R"("baseline_count":0,"candidate_count":1,"baseline_share":0,"candidate_share":0.125,)"
        R"("direction":null,"ratio":null,"position":3,"baseline_values":["http.status=200"],)"
        R"("new_values":[{"value":"http.status=500","count":1}],"more_values":false},)"
        R"({"category":"value","template":"payment received http.status=<*> result=<*>","severity":"INFO",)"
        R"("baseline_count":0,"candidate_count":1,"baseline_share":0,"candidate_share":0.125,)"
        R"("direction":null,"ratio":null,"position":4,"baseline_values":["result=ok"],)"
        R"("new_values":[{"value":"result=declined","count":1}],"more_values":false}]})" "\n",
        full_json.str());
}

int main() {
    return run_tests(tests);
}
