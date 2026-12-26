// SPDX-FileCopyrightText: 2026 Sekacorn
// SPDX-License-Identifier: Apache-2.0

#include "reporters.hpp"

#include <iomanip>
#include <limits>
#include <stdexcept>

namespace logwinnow {
namespace {

// Return the byte length of the first UTF-8 character in a nonempty view.
// Zero tells the caller to escape one invalid byte and resume at the next byte.
// Reject overlong sequences, UTF-16 surrogates and values above U+10FFFF.
std::size_t utf8_length(std::string_view s) {
    const auto first = static_cast<unsigned char>(s.front());
    if (first < 0x80) {
        return 1;
    }
    if (first < 0xc2 || first > 0xf4) {
        return 0;
    }
    const std::size_t n = first < 0xe0 ? 2 : (first < 0xf0 ? 3 : 4);
    if (s.size() < n) {
        return 0;
    }
    for (std::size_t i = 1; i < n; ++i) {
        if ((s[i] & 0xc0) != 0x80) {
            return 0;
        }
    }
    const auto second = static_cast<unsigned char>(s[1]);
    if ((first == 0xe0 && second < 0xa0) || (first == 0xed && second >= 0xa0) ||
        (first == 0xf0 && second < 0x90) || (first == 0xf4 && second >= 0x90)) {
        return 0;
    }
    return n;
}

// Identify controls that can change line breaks or the display order of log text.
bool unsafe_unicode(unsigned code) {
    return (code >= 0x80 && code <= 0x9f) || code == 0x061c ||
           code == 0x200e || code == 0x200f ||
           (code >= 0x2028 && code <= 0x202e) || (code >= 0x2066 && code <= 0x2069);
}

// Escape log content for the selected format. The caller supplies any JSON
// quotation marks so the same routine can write unquoted text reports.
void write_string(std::ostream& out, std::string_view s, bool json) {
    constexpr std::string_view hex = "0123456789ABCDEF";
    while (!s.empty()) {
        std::size_t run = 0;
        while (run < s.size()) {
            const auto byte = static_cast<unsigned char>(s[run]);
            if (byte < 32 || byte > 126 || (json && (byte == '"' || byte == '\\'))) {
                break;
            }
            ++run;
        }
        if (run) {
            out.write(s.data(), static_cast<std::streamsize>(run));
            s.remove_prefix(run);
            continue;
        }
        const auto c = static_cast<unsigned char>(s.front());
        const auto n = utf8_length(s);
        if (!n || c < 32 || c == 127) {
            if (json) {
                // JSON has no byte escape. Escape the backslash so a JSON parser
                // returns literal text such as "\xFF" for an invalid input byte.
                out << (!n ? "\\\\x" : "\\u00");
            } else {
                out << "\\x";
            }
            out << hex[c / 16] << hex[c % 16];
        } else if (n == 1) {
            // Only a JSON quote or backslash can reach this branch.
            out << '\\' << s.front();
        } else {
            unsigned code = c & (0x7fu >> n);
            for (std::size_t i = 1; i < n; ++i) {
                code = (code << 6) | (s[i] & 0x3f);
            }
            if (unsafe_unicode(code)) {
                out << "\\u" << hex[code >> 12] << hex[(code >> 8) & 15]
                    << hex[(code >> 4) & 15] << hex[code & 15];
            } else {
                out << s.substr(0, n);
            }
        }
        s.remove_prefix(n ? n : 1);
    }
}

// Write one wildcard position, its baseline values, and the counts for the
// retained new values. The more_values flag indicates an incomplete list.
void write_values(std::ostream& out, const PositionValues& values, bool json) {
    out << (json ? ",\"position\":" : "  position=") << values.position
        << (json ? ",\"baseline_values\":[" : "  baseline_values=[");
    const char* separator = json ? "," : ", ";
    for (std::size_t i = 0; i < values.baseline.size(); ++i) {
        if (i) {
            out << separator;
        }
        if (json) {
            out << '"';
        }
        write_string(out, values.baseline[i], json);
        if (json) {
            out << '"';
        }
    }
    out << (json ? "],\"new_values\":[" : "]  new_values=[");
    for (std::size_t i = 0; i < values.added.size(); ++i) {
        if (i) {
            out << separator;
        }
        const auto& item = values.added[i];
        if (json) {
            out << "{\"value\":\"";
        }
        write_string(out, item.value, json);
        out << (json ? "\",\"count\":" : ": ") << item.count;
        if (json) {
            out << '}';
        }
    }
    out << (json ? "],\"more_values\":" : "]  more_values=") << (values.more ? "true" : "false");
}

} // namespace

std::string_view category_name(Category category) {
    switch (category) {
    case Category::added: return "new";
    case Category::missing: return "missing";
    case Category::changed: return "changed";
    case Category::value: return "value";
    }
    throw std::logic_error("Unknown category");
}

void report_text(std::ostream& out, Counts totals, const std::vector<Result>& results) {
    const auto precision = out.precision(10);
    out << "Lines: baseline=" << totals.baseline << " candidate=" << totals.candidate << '\n';
    for (const auto& r : results) {
        out << category_name(r.category) << "  ";
        write_string(out, *r.text, false);
        out << "\n  severity=" << r.severity
            << "  counts=" << r.counts.baseline << " -> " << r.counts.candidate
            << "  shares=" << r.baseline_share << " -> " << r.candidate_share
            << "  direction=" << r.direction.value_or("-") << "  ratio=";
        if (r.ratio) {
            out << *r.ratio;
        } else {
            out << '-';
        }
        out << '\n';
        if (r.values) {
            write_values(out, *r.values, false);
            out << '\n';
        }
    }
    out.precision(precision);
}

void report_json(std::ostream& out, Counts totals, const std::vector<Result>& results) {
    const auto precision = out.precision();
    out << std::setprecision(std::numeric_limits<double>::max_digits10)
        << "{\"baseline_lines\":" << totals.baseline << ",\"candidate_lines\":"
        << totals.candidate << ",\"results\":[";
    bool first = true;
    for (const auto& r : results) {
        if (!first) {
            out << ',';
        }
        first = false;
        out << "{\"category\":\"" << category_name(r.category) << "\",\"template\":\"";
        write_string(out, *r.text, true);
        out << "\",\"severity\":\"" << r.severity
            << "\",\"baseline_count\":" << r.counts.baseline
            << ",\"candidate_count\":" << r.counts.candidate
            << ",\"baseline_share\":" << r.baseline_share
            << ",\"candidate_share\":" << r.candidate_share
            << ",\"direction\":";
        if (r.direction) {
            out << '"' << *r.direction << '"';
        } else {
            out << "null";
        }
        out << ",\"ratio\":";
        if (r.ratio) {
            out << *r.ratio;
        } else {
            out << "null";
        }
        if (r.values) {
            write_values(out, *r.values, true);
        } else {
            out << R"(,"position":null,"baseline_values":null,"new_values":null,"more_values":null)";
        }
        out << '}';
    }
    out << "]}\n";
    out.precision(precision);
}

} // namespace logwinnow
