// SPDX-FileCopyrightText: 2026 Sekacorn
// SPDX-License-Identifier: Apache-2.0

#include "files.hpp"
#include "miner.hpp"
#include "test.hpp"

using namespace logwinnow;

int main() {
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
    evolving.count(original, "recount", false);
    check(evolving.templates().size() == 2 && evolving.templates()[1].counts.baseline == 1,
          "discard exact entry on first wildcard");
    evolving.learn(original);
    check(evolving.templates()[1].text() == "a b c <*> e", "learn after wildcard");

    Miner ties(0.5);
    ties.learn({"same", "red", "a", "b"});
    ties.learn({"same", "blue", "c", "d"});
    ties.count({"same", "red", "c", "other"}, "tie", false);
    check(ties.templates()[0].counts.baseline == 1, "oldest template wins a tie");
    miner.learn({});
    check(miner.similarity(1, {}) == 1, "empty");
    miner.learn({"literal", "<*>"});
    check(miner.templates()[2].tokens.back().has_value(), "literal wildcard");
    try {
        miner.count({"changed"}, "changed.log", false);
        check(false, "unmatched line accepted");
    } catch (const std::runtime_error& error) {
        check(std::string(error.what()).find("changed.log") != std::string::npos, "unmatched line");
    }
}
