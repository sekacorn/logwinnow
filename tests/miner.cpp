// SPDX-FileCopyrightText: 2026 Sekacorn
// SPDX-License-Identifier: Apache-2.0

#include "files.hpp"
#include "comparator.hpp"
#include "test.hpp"

using namespace logwinnow;

static void tests() {
    TestFiles files("miner");
    auto pair = [&](const std::string& a, const std::string& b, std::size_t expected,
                    double limit = 0.7) {
        const auto before = files.write("before test", "Mar 10 14:25:36 " + a);
        const auto after = files.write("after test", "2026-03-10T13:45:51Z " + b);
        Miner miner(limit);
        const auto totals = mine(miner, before, after);
        check(totals.baseline == 1 && totals.candidate == 1, "totals");
        check(miner.templates().size() == expected, a + " vs " + b);
        const auto& first = miner.templates().front();
        check(first.counts.baseline == 1 && first.counts.candidate == (expected == 1 ? 1u : 0u),
              "shared counts");
        return first.text();
    };
    pair("INFO db connected", "ERROR db timeout", 2);
    pair("INFO service started", "INFO service stopped", 2);
    pair("INFO connection to db lost", "ERROR connection to db lost", 2);
    check(pair("INFO User alice logged in", "INFO User bob logged in", 1) ==
          "<TIME> INFO User <*> logged in", "wildcard");
    pair("WARN", "WARNING", 2, 0);
    pair("INFO", "nothing", 2, 0);
    pair("INFO a", "INFO b", 1, 0.5);
    pair("42", "25", 1, 1);
    const std::string ok = "INFO payment service returned status ok today";
    const std::string failed = "INFO payment service returned status failed today";
    pair(ok, failed, 1, 0.7);
    pair(ok, failed, 2, 0.9);
    for (auto level : {"SEVERE", "ERR", "CRIT", "ALERT", "EMERG", "PANIC"}) {
        pair(level, "ERROR", 2, 0);
    }

    auto values = [&](const Tokens& baseline, const Tokens& candidate, Count minimum = 5) {
        auto log = [](const Tokens& names) {
            std::string lines;
            for (const auto& name : names) {
                lines += "INFO User " + name + " logged in\n";
            }
            return lines;
        };
        Miner users;
        const auto totals = mine(users, files.write("users before", log(baseline)),
                                 files.write("users after", log(candidate)));
        check(users.templates().size() == 1, "expected one user template");
        return compare(users.templates(), totals, 2, minimum);
    };
    const Tokens names{"amy", "bob", "cal", "dan", "eve", "flo", "gus", "hal", "ian", "jo",
                       "kay", "lee", "mia", "ned", "oli", "pat", "rae", "sam", "tim", "uma"};
    check(values(Tokens(names.begin(), names.begin() + 15), names).empty(), "many user names");
    const Tokens fixed(5, "amy");
    check(values(fixed, fixed).empty(), "fixed position");
    check(values(names, names).empty(), "identical files");
    check(values(Tokens(5, "web-7f9cb"), {"web-x2kqd"}).empty(), "pod name");
    check(values(fixed, {"id=42", "30ms", "x86", "192.0.2.1", "0xdead"}).empty(), "masks and digits");
    check(values(fixed, {"id=<NUM>"}).size() == 1, "literal label");
    check(values(Tokens(5, "200"), {"500"}).empty(), "HTTP numbers");
    check(values(Tokens(4, "amy"), Tokens(5, "bob")).empty(), "below baseline minimum");
    const Tokens three{"amy", "cal", "bob", "amy", "bob"};
    check(values(three, three).empty(), "identical stable wildcard");
    Tokens added{"cal", "z", "y", "x", "w", "v"};
    check(values({"amy", "cal", "bob", "dan", "bob"}, added).empty(), "four baseline values");
    Tokens fifteen = three;
    fifteen.resize(15, "amy");
    check(values(fifteen, fifteen).empty(), "identical files with three stable values in 15 lines");
    Tokens twenty;
    for (const auto name : {"amy", "bob", "cal", "dan"}) {
        twenty.insert(twenty.end(), 5, name);
    }
    check(values(twenty, {"newcomer"}).empty(), "four values in 20 lines must be unstable");

    const auto five = values(fifteen, added);
    check(five.size() == 1 && five[0].values && five[0].values->baseline == Tokens{"amy", "cal", "bob"}
          && five[0].values->added.size() == 5 && !five[0].values->more, "three baseline, five new");
    added.insert(added.end(), {"u", "z", "u"});
    const auto six = values(fifteen, added);
    const auto& details = six.at(0).values.value();
    check(six.size() == 1 && six[0].counts.candidate == 8 && details.more && details.added.size() == 5
          && details.added.front().value == "z" && details.added.front().count == 2
          && details.added.back().value == "v", "six new values and repeats after overflow");

    for (std::size_t distinct = 1; distinct <= 3; ++distinct) {
        Tokens baseline(5 * distinct - 1, "amy");
        if (distinct >= 2) {
            baseline[0] = "bob";
        }
        if (distinct == 3) {
            baseline[1] = "cal";
        }
        const auto label = std::to_string(distinct) + " different baseline tokens";
        check(values(baseline, {"newcomer"}).empty(), "below minimum for " + label);
        baseline.push_back("amy");
        const auto at_limit = values(baseline, {"newcomer"});
        check(at_limit.size() == 1 && at_limit[0].category == Category::value,
              "at minimum for " + label);
    }
    check(values(three, {"newcomer"}).empty(), "five lines cannot establish three tokens");

    for (const Tokens& below : {Tokens{"amy", "bob", "amy"},
                                Tokens{"amy", "bob", "cal", "amy", "bob"}}) {
        check(values(below, {"newcomer"}, 2).empty(), "below the limit with --min-count 2");
        auto enough = below;
        enough.push_back("amy");
        const auto result = values(enough, {"newcomer"}, 2);
        check(result.size() == 1 && result[0].category == Category::value,
              "at the limit with --min-count 2");
    }

    std::string baseline;
    for (int i = 0; i < 10; ++i) {
        baseline += "INFO payment ";
        baseline += i % 2 ? "gateway" : "service";
        baseline += " returned status ";
        baseline += i % 3 == 0 ? "pending" : (i % 3 == 1 ? "ok" : "retry");
        baseline += " today\n";
    }
    Miner mixed;
    const auto mixed_totals = mine(mixed, files.write("mixed before", baseline),
                                   files.write("mixed after", "INFO payment worker returned status failed today\n"));
    const auto mixed_results = compare(mixed.templates(), mixed_totals);
    check(mixed.templates().size() == 1 && mixed.templates()[0].wildcards.size() == 2 &&
          mixed_results.size() == 1 && mixed_results[0].category == Category::value &&
          mixed_results[0].position() == 3 && mixed_results[0].values->added.at(0).value == "worker",
          "only the two-token position is stable in ten lines");

    Miner multiple;
    const auto totals = mine(multiple, files.write("multiple before", ok + "\n" + ok),
                             files.write("multiple after", failed + "\nINFO payment gateway returned status ok today\n"
                                         "other\nother\n"));
    const auto both = compare(multiple.templates(), totals, 2, 2);
    check(both.size() == 4 && both[0].category == Category::added && both[1].category == Category::changed
          && both[2].position() == 3 && both[3].position() == 6 && both[2].candidate_share == 0.25,
          "frequency change followed by two positions in token order");

    check(both[1].text && both[1].text == both[2].text && both[2].text == both[3].text,
          "frequency and value results share the template text");

    Miner miner;
    miner.learn({"<TIME>", "INFO", "<IP>"});
    check(miner.similarity(0, {"<TIME>", "INFO", "<NUM>"}) == 0.5,
          "different masks");
    // Once the first template has wildcards, a newer template can be a better match
    // for its original line. A stale exact lookup would select the first template.
    Miner evolving(0.6);
    const Tokens original{"a", "b", "c", "d", "e"};
    evolving.learn(original);
    evolving.learn(original);
    evolving.learn({"a", "x", "y", "d", "e"});
    evolving.learn({"a", "b", "c", "z", "e"});
    try {
        evolving.count(original, "recount", true, {});
        check(false, "missing candidate mask flags accepted");
    } catch (const std::invalid_argument&) {
        check(evolving.templates()[1].counts.candidate == 0, "invalid candidate counted");
    }
    evolving.count(original, "recount", false, {});
    check(evolving.templates().size() == 2 && evolving.templates()[1].counts.baseline == 1,
          "discard exact entry on first wildcard");
    const auto& moved = evolving.templates()[1];
    check(moved.wildcards.size() == 1 && moved.wildcards.front().baseline == Tokens{"d"},
          "first baseline match must not inherit the learned token");
    check(evolving.similarity(1, {"a", "b", "c", "z", "e"}) == 1.0,
          "report wildcard must not change the matching pattern");
    evolving.learn(original);
    check(evolving.templates()[1].text() == "a b c <*> e", "learn after wildcard");

    Miner ties(0.5);
    ties.learn({"same", "red", "a", "b"});
    ties.learn({"same", "blue", "c", "d"});
    ties.count({"same", "red", "c", "other"}, "tie", false, {});
    check(ties.templates()[0].counts.baseline == 1, "oldest template wins a tie");
    miner.learn({});
    check(miner.similarity(1, {}) == 1, "empty");
    miner.learn({"literal", "<*>"});
    check(miner.templates()[2].tokens.back().has_value(), "literal wildcard");
    try {
        miner.count({"changed"}, "changed.log", false, {});
        check(false, "unmatched line accepted");
    } catch (const std::runtime_error& error) {
        check(std::string(error.what()).find("changed.log") != std::string::npos, "unmatched line");
    }
}

int main() {
    return run_tests(tests);
}
