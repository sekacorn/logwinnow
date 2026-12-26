// SPDX-FileCopyrightText: 2026 Sekacorn
// SPDX-License-Identifier: Apache-2.0

#include "masker.hpp"

#include <algorithm>
#include <array>

namespace logwinnow {
namespace {

using View = std::string_view;
constexpr View whitespace = " \t\r\n\v\f";

bool digit(char c) { return c >= '0' && c <= '9'; }
bool hex(char c) {
    return digit(c) || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
}
bool word(char c) {
    return digit(c) || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
}

std::size_t digits(View s) {
    std::size_t n = 0;
    while (n < s.size() && digit(s[n])) {
        ++n;
    }
    return n;
}

// A '#' stands for exactly one decimal digit.
bool shape(View s, View pattern) {
    return s.size() >= pattern.size() &&
           std::equal(pattern.begin(), pattern.end(), s.begin(),
                      [](char p, char c) { return p == '#' ? digit(c) : p == c; });
}

// Return the length of a leading calendar or syslog timestamp, or zero.
// The check recognizes the format without validating the calendar date.
std::size_t timestamp(View s) {
    std::size_t pos = 0;
    if (shape(s, "####-##-## ") || shape(s, "####-##-##T")) {
        pos = 11;
    } else {
        constexpr std::array<View, 12> months{
            "Jan", "Feb", "Mar", "Apr", "May", "Jun",
            "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
        if (s.size() < 14 || s[3] != ' ' ||
            std::find(months.begin(), months.end(), s.substr(0, 3)) == months.end()) {
            return 0;
        }
        pos = s[4] == ' ' ? 5 : 4;
        const auto day = digits(s.substr(pos, 2));
        if (!day || s[pos + day] != ' ') {
            return 0;
        }
        pos += day + 1;
    }
    if (!shape(s.substr(pos), "##:##:##")) {
        return 0;
    }
    pos += 8;
    if (pos + 1 < s.size() && (s[pos] == '.' || s[pos] == ',') && digit(s[pos + 1])) {
        pos += 1 + digits(s.substr(pos + 1));
    }
    if (shape(s.substr(pos), "Z")) {
        ++pos;
    } else if (shape(s.substr(pos), "+##:##") || shape(s.substr(pos), "-##:##")) {
        pos += 6;
    }
    return pos;
}

bool uuid(View s) {
    if (s.size() < 36) {
        return false;
    }
    for (std::size_t i = 0; i < 36; ++i) {
        const bool separator = i == 8 || i == 13 || i == 18 || i == 23;
        if (separator ? s[i] != '-' : !hex(s[i])) {
            return false;
        }
    }
    return true;
}

std::size_t ipv4(View s) {
    std::size_t pos = 0;
    for (int part = 0; part < 4; ++part) {
        const auto n = digits(s.substr(pos, 4));
        if (!n || n > 3 || (n == 3 && s.substr(pos, n) > "255")) {
            return 0;
        }
        pos += n;
        if (part < 3 && (pos == s.size() || s[pos++] != '.')) {
            return 0;
        }
    }
    return pos;
}

// Count 16-bit fields on one side of the optional compression marker.
int fields(View s, bool allow_ipv4) {
    if (s.empty()) {
        return 0;
    }
    int count = 0;
    while (true) {
        const auto end = s.find(':');
        const auto field = s.substr(0, end);
        if (field.empty()) {
            return -1;
        }
        if (allow_ipv4 && end == View::npos && ipv4(field) == field.size()) {
            return count + 2;
        }
        if (field.size() > 4 || !std::all_of(field.begin(), field.end(), hex)) {
            return -1;
        }
        ++count;
        if (end == View::npos) {
            return count;
        }
        s.remove_prefix(end + 1);
    }
}

// Check the complete IPv6 candidate, including an optional compressed run
// of zero fields and an optional IPv4 suffix.
bool ipv6(View s) {
    if (s.find(':') == View::npos || std::none_of(s.begin(), s.end(), digit)) {
        return false;
    }
    const auto gap = s.find("::");
    if (gap == View::npos) {
        return fields(s, true) == 8;
    }
    const int left = fields(s.substr(0, gap), false);
    const int right = fields(s.substr(gap + 2), true);
    return left >= 0 && right >= 0 && left + right < 8;
}

bool boundary(View tail) {
    return tail.empty() || (!word(tail.front()) && tail.front() != ':');
}

// Return the length of the address prefix, or zero. Leave an IPv4 port
// for the number scanner so the report shows <IP>:<NUM>.
std::size_t address(View s) {
    if (const auto n = ipv4(s)) {
        const auto tail = s.substr(n);
        if (boundary(tail)) {
            return n;
        }
        if (tail.front() == ':' && tail.size() > 1 && digit(tail[1]) &&
            boundary(tail.substr(1 + digits(tail.substr(1))))) {
            return n;
        }
    }
    // The longest IPv6 form has six hex fields and an IPv4 suffix.
    std::size_t n = 0;
    while (n < s.size() && n < 45 && (hex(s[n]) || s[n] == ':' || s[n] == '.')) {
        ++n;
    }
    for (; n >= 3; --n) {
        if (boundary(s.substr(n)) && ipv6(s.substr(0, n))) {
            return n;
        }
    }
    return 0;
}

// Measure a hexadecimal ID without a prefix. The caller checks the left
// boundary. This scan checks the right boundary and requires both digits and letters.
std::size_t hex_id(View s) {
    constexpr std::size_t minimum_length = 7;
    if (s.size() < minimum_length) {
        return 0;
    }
    std::size_t n = 0;
    bool has_digit = false;
    bool has_letter = false;
    while (n < s.size() && hex(s[n])) {
        if (digit(s[n])) {
            has_digit = true;
        } else {
            has_letter = true;
        }
        ++n;
    }
    if (n < minimum_length || !has_digit || !has_letter || (n < s.size() && word(s[n]))) {
        return 0;
    }
    return n;
}

constexpr View time_label = "<TIME>";
constexpr View uuid_label = "<UUID>";
constexpr View ip_label = "<IP>";
constexpr View hex_label = "<HEX>";
constexpr View number_label = "<NUM>";

struct Match {
    std::size_t length;
    View label;
};

// Try timestamps, UUIDs, addresses, and unprefixed hexadecimal IDs in that order.
// The sign check also uses this search to look one character ahead.
Match match_id(View s, char previous) {
    if (const auto n = timestamp(s)) {
        return {n, time_label};
    }
    if (uuid(s)) {
        return {36, uuid_label};
    }
    if (!word(previous) && previous != ':') {
        if (const auto n = address(s)) {
            return {n, ip_label};
        }
    }
    if (word(previous)) {
        return {0, {}};
    }
    if (const auto n = hex_id(s)) {
        return {n, hex_label};
    }
    return {0, {}};
}

// Select the first applicable mask at the current byte. A zero length tells
// the tokenizer to copy that byte unchanged and try again at the next byte.
Match match(View s, char previous) {
    const auto id = match_id(s, previous);
    // Try a decimal mask only at the first digit of a run. Retrying at each digit
    // would scan the same suffix repeatedly when a trailing letter blocks the mask.
    if (id.length || digit(previous)) {
        return id;
    }
    if (word(previous)) {
        // The digit check above leaves only an ASCII letter or underscore here.
        constexpr std::size_t minimum_suffix_digits = 10;
        const auto n = digits(s);
        if (n >= minimum_suffix_digits && (n == s.size() || !word(s[n]))) {
            return {n, number_label};
        }
        return {0, {}};
    }
    if (s.size() >= 3 && s[0] == '0' && (s[1] == 'x' || s[1] == 'X') && hex(s[2])) {
        std::size_t n = 3;
        while (n < s.size() && hex(s[n])) {
            ++n;
        }
        return {n, hex_label};
    }
    const std::size_t sign = s.front() == '-' || s.front() == '+' ? 1 : 0;
    // Leave the sign for display before the decimal scanner can consume an ID prefix.
    if (sign && s.size() > 1 && digit(s[1]) && match_id(s.substr(1), s.front()).length) {
        return {0, {}};
    }
    auto n = digits(s.substr(sign));
    if (!n) {
        return {0, {}};
    }
    n += sign;
    if (n + 1 < s.size() && s[n] == '.' && digit(s[n + 1])) {
        n += 1 + digits(s.substr(n + 1));
    }
    return {n, number_label};
}

bool equal_upper(View input, View uppercase) {
    return std::equal(input.begin(), input.end(), uppercase.begin(), uppercase.end(),
                      [](char c, char expected) {
                          if (c >= 'a' && c <= 'z') {
                              c = static_cast<char>(c - 'a' + 'A');
                          }
                          return c == expected;
                      });
}

} // namespace

Tokens tokenize(View line, std::vector<bool>* masked) {
    if (masked) {
        masked->clear();
    }
    Tokens result;
    std::size_t pos = 0;
    while ((pos = line.find_first_not_of(whitespace, pos)) != View::npos) {
        auto& token = result.emplace_back();
        bool replaced = false;
        while (pos < line.size() && whitespace.find(line[pos]) == View::npos) {
            const auto m = match(line.substr(pos), pos ? line[pos - 1] : ' ');
            if (m.length) {
                replaced = true;
                token.append(m.label);
                pos += m.length;
            } else {
                token.push_back(line[pos++]);
            }
        }
        if (masked) {
            masked->push_back(replaced);
        }
    }
    return result;
}

bool is_mask(View token) {
    constexpr std::array<View, 5> labels{time_label, uuid_label, ip_label, hex_label, number_label};
    return std::find(labels.begin(), labels.end(), token) != labels.end();
}

std::string severity(const Tokens& tokens) {
    constexpr std::array<View, 15> levels{
        "TRACE", "DEBUG", "INFO", "NOTICE", "WARN", "WARNING", "ERROR", "FATAL", "CRITICAL",
        "SEVERE", "ERR", "CRIT", "ALERT", "EMERG", "PANIC"};
    constexpr View punctuation = "!\"#$%&'()*+,-./:;<=>?@[\\]^_~`{|}";
    for (std::size_t i = 0; i < tokens.size() && i < 8; ++i) {
        View value = tokens[i];
        const auto first = value.find_first_not_of(punctuation);
        if (first == View::npos) {
            continue;
        }
        value = value.substr(first, value.find_last_not_of(punctuation) - first + 1);
        constexpr View prefix = "LEVEL=";
        if (equal_upper(value.substr(0, prefix.size()), prefix)) {
            value.remove_prefix(prefix.size());
            while (!value.empty() && punctuation.find(value.front()) != View::npos) {
                value.remove_prefix(1);
            }
        }
        for (auto level : levels) {
            if (equal_upper(value, level)) {
                return std::string(level);
            }
        }
    }
    return "none";
}

} // namespace logwinnow
