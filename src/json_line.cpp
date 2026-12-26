// SPDX-FileCopyrightText: 2026 Sekacorn
// SPDX-License-Identifier: Apache-2.0

#include "json_line.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <array>
#include <map>

namespace logwinnow {
namespace {

using Json = nlohmann::json;
using View = std::string_view;
using Fields = std::map<std::string, const Json*>;
constexpr std::size_t max_flattened_name_bytes = 65536;
constexpr std::size_t name_expansion_factor = 4;

std::string lower(View name) {
    std::string result(name);
    for (char& c : result) {
        if (c >= 'A' && c <= 'Z') {
            c = static_cast<char>(c - 'A' + 'a');
        }
    }
    return result;
}

std::string last_part(View name) {
    const auto dot = name.rfind('.');
    return lower(dot == View::npos ? name : name.substr(dot + 1));
}

bool status_name(std::string name) {
    name.erase(std::remove_if(name.begin(), name.end(), [](char c) {
        return c == '_' || c == '-';
    }), name.end());
    return name == "status" || name == "statuscode" || name == "httpstatus" ||
           name == "httpstatuscode" || name == "responsecode" || name == "exitcode" ||
           name == "errorcode";
}

// Keep integer spellings even beyond 64 bits. Replace numeric literals with indexes
// into the original line so that the JSON parser never converts an overflowing number.
// Reject malformed numbers before substitution. Leave strings and structure untouched.
struct Numbers {
    std::vector<View> literals;

    Json parse(View input) {
        std::string indexed;
        std::size_t copied = 0;
        for (std::size_t i = 0; i < input.size();) {
            if (input[i] == '"') {
                ++i;
                while (i < input.size()) {
                    const char c = input[i++];
                    if (c == '"') {
                        break;
                    }
                    if (c == '\\' && i < input.size()) {
                        ++i;
                    }
                }
                continue;
            }
            if (input[i] != '-' && (input[i] < '0' || input[i] > '9')) {
                ++i;
                continue;
            }
            const auto start = i;
            const auto take = [&](char c) {
                if (i == input.size() || input[i] != c) {
                    return false;
                }
                ++i;
                return true;
            };
            const auto digits = [&]() {
                const auto first = i;
                while (i < input.size() && input[i] >= '0' && input[i] <= '9') {
                    ++i;
                }
                return i != first;
            };
            take('-');
            if (!take('0') && !digits()) {
                return nullptr;
            }
            if (take('.') && !digits()) {
                return nullptr;
            }
            if (take('e') || take('E')) {
                if (!take('+')) {
                    take('-');
                }
                if (!digits()) {
                    return nullptr;
                }
            }
            if (i < input.size() && View(" \t\r\n,]}").find(input[i]) == View::npos) {
                return nullptr;
            }
            indexed.append(input.substr(copied, start - copied));
            indexed += std::to_string(literals.size());
            literals.push_back(input.substr(start, i - start));
            copied = i;
        }
        if (copied) {
            indexed.append(input.substr(copied));
            input = indexed;
        }
        return Json::parse(input, nullptr, false);
    }

    // Recover the original spelling of a number from the index stored by parse.
    // The returned view is valid only while the input buffer remains unchanged.
    View get(const Json& value) const {
        return literals.at(value.get<std::size_t>());
    }
};

// Map dotted names to values in the source object. Keep deeper objects as
// single fields at the depth limit. Return false if the name budget runs out.
bool flatten(const Json& object, const std::string& parent, unsigned depth,
             Fields& fields, std::size_t& remaining) {
    for (auto it = object.begin(); it != object.end(); ++it) {
        // Charge the full path, including intermediate names, before allocating it.
        const auto prefix_size = parent.size() + (depth ? 1u : 0u);
        if (prefix_size > remaining || it.key().size() > remaining - prefix_size) {
            return false;
        }
        remaining -= prefix_size + it.key().size();
        const auto name = depth ? parent + "." + it.key() : it.key();
        if (it->is_object() && !it->empty() && depth < 8) {
            if (!flatten(*it, name, depth + 1, fields, remaining)) {
                return false;
            }
            continue;
        }
        const auto part = last_part(name);
        if (part != "time" && part != "ts" && part != "timestamp" && part != "@timestamp") {
            fields[name] = &it.value();
        }
    }
    return true;
}

// Resolve a severity word or integer code. Return "none" so the caller can
// try the next field when the value is unknown.
std::string level_of(const Json& value, const Numbers& numbers) {
    if (value.is_string()) {
        return severity({value.get_ref<const std::string&>()});
    }
    if (value.is_number()) {
        constexpr std::array<View, 6> levels{"TRACE", "DEBUG", "INFO", "WARN", "ERROR", "FATAL"};
        const auto number = numbers.get(value);
        if (number.size() == 2 && number[0] >= '1' && number[0] <= '6' && number[1] == '0') {
            return std::string(levels[number[0] - '1']);
        }
    }
    return "none";
}

// Build one name=value token and its mask flags. Preserve strings and integers
// in status and code fields so changes such as HTTP 200 to 500 remain visible.
JsonField field_token(const std::string& name, const Json& value, const Numbers& numbers) {
    const bool status = status_name(last_part(name));
    JsonField field{name + "=", false, status};
    if (value.is_string()) {
        const auto& raw = value.get_ref<const std::string&>();
        if (status) {
            const bool quote = raw.empty() || raw.find_first_of(" \t\r\n\v\f") != std::string::npos;
            if (quote) {
                field.token += '"';
            }
            field.token += raw;
            if (quote) {
                field.token += '"';
            }
        } else {
            std::vector<bool> flags;
            const auto parts = tokenize(raw, &flags);
            field.masked = std::find(flags.begin(), flags.end(), true) != flags.end();
            if (parts.size() != 1) {
                field.token += '"';
            }
            for (std::size_t i = 0; i < parts.size(); ++i) {
                if (i) {
                    field.token += ' ';
                }
                field.token += parts[i];
            }
            if (parts.size() != 1) {
                field.token += '"';
            }
        }
    } else if (value.is_number() && status && numbers.get(value).find_first_of(".eE") == View::npos) {
        field.token += numbers.get(value);
    } else if (value.is_boolean() || value.is_null()) {
        field.token += value.dump();
    } else {
        field.masked = true;
        field.token += value.is_array() ? "<LIST>" : (value.is_object() ? "<OBJECT>" : "<NUM>");
    }
    return field;
}

// Select the message and severity by field priority. Convert the remaining
// fields to tokens in sorted name order so input key order cannot affect matching.
LogLine object_line(const Fields& fields, const Numbers& numbers, bool track_masks) {
    LogLine line;
    auto& json = line.json.emplace();
    constexpr std::array<View, 3> messages{"message", "msg", "event"};
    constexpr std::array<View, 6> levels{"level", "severity", "lvl", "levelname", "loglevel", "log.level"};
    auto message = fields.end();
    auto level = fields.end();
    auto message_rank = messages.end();
    auto level_rank = levels.end();
    // Each search stops before the current choice. Only a higher priority name
    // can replace it, so the first field in sorted order wins a tie.
    for (auto it = fields.begin(); it != fields.end(); ++it) {
        const auto name = lower(it->first);
        const auto m = std::find(messages.begin(), message_rank, name);
        if (m != message_rank && it->second->is_string()) {
            message = it;
            message_rank = m;
        }
        const auto l = std::find(levels.begin(), level_rank, name);
        if (l != level_rank) {
            auto result = level_of(*it->second, numbers);
            if (result != "none") {
                level = it;
                level_rank = l;
                json.level = std::move(result);
            }
        }
    }
    if (message != fields.end()) {
        line.message = tokenize(message->second->get_ref<const std::string&>(),
                                track_masks ? &line.masked : nullptr);
    }
    for (auto it = fields.begin(); it != fields.end(); ++it) {
        if (it != message && it != level) {
            json.names.push_back(it->first);
            json.fields.push_back(field_token(it->first, *it->second, numbers));
        }
    }
    return line;
}

} // namespace

LogLine parse_line(View line, bool track_masks) {
    const auto start = line.find_first_not_of(" \t");
    if (start != View::npos && line[start] == '{' && line.find('\0') == View::npos) {
        Numbers numbers;
        const auto object = numbers.parse(line.substr(start));
        if (object.is_object() && !object.empty()) {
            Fields fields;
            // The reader removed the line ending. Cap the size before multiplying.
            auto remaining = line.size() > max_flattened_name_bytes / name_expansion_factor
                                 ? max_flattened_name_bytes
                                 : line.size() * name_expansion_factor;
            if (flatten(object, "", 0, fields, remaining)) {
                return object_line(fields, numbers, track_masks);
            }
        }
    }
    // If flattening exceeded its budget, discard all partial fields. Both passes
    // must tokenize the same original line to find the same leaf.
    LogLine result;
    result.message = tokenize(line, track_masks ? &result.masked : nullptr);
    return result;
}

} // namespace logwinnow
