// SPDX-FileCopyrightText: 2026 Sekacorn
// SPDX-License-Identifier: Apache-2.0

#include "comparator.hpp"
#include "test.hpp"

using namespace logwinnow;

static void tests() {
    const Counts equal{100, 100};
    check(compare({}, {}).empty(), "empty");
    check(compare({{{"a"}, {10, 10000}}}, {100, 100000}).empty(), "equal shares");
    check(compare({{{"a"}, {1, 4}}, {{"b"}, {4, 1}}}, equal).empty(), "below minimum");
    const auto rare = compare({{{"a"}, {1, 5}}, {{"b"}, {5, 1}}}, equal);
    check(rare.size() == 2 && rare[0].direction == "increase" && rare[1].direction == "decrease",
          "inclusive count limit");
    const auto changes = compare({{{"z"}, {10, 10}}, {{"y"}, {10, 40}},
                                  {{"x"}, {10, 41}}, {{"w"}, {10, 39}}}, {100, 200});
    check(changes.size() == 3 && changes[1].ratio == 2 && changes[2].ratio == 0.5,
          "inclusive ratio limit");
    const auto sorted = compare({{{"x"}, {1, 0}}, {{"z"}, {0, 1}}, {{"a"}, {0, 1}},
                                 {{"a"}, {0, 1}}, {{"unused"}, {0, 0}}}, equal, 2, 100);
    check(sorted.size() == 4 && sorted[0].id == 2 && sorted[1].id == 3 &&
          sorted[2].id == 1 && sorted[3].category == Category::missing, "order and minimum");
    const auto added = compare({{{"new"}, {0, 1}}}, {0, 1}).at(0);
    check(added.category == Category::added && added.baseline_share == 0 &&
          added.candidate_share == 1 && !added.ratio && !added.direction, "empty baseline");
    const auto levels = compare({{{"same"}, {0, 1}, "INFO"}, {{"same"}, {0, 1}, "ERROR"},
                                 {{"same"}, {0, 1}, "ERROR"}}, equal);
    check(levels.size() == 3 && levels[0].id == 1 && levels[1].id == 2 && levels[2].id == 0,
          "severity before template ID for equal text");
}

int main() {
    return run_tests(tests);
}
