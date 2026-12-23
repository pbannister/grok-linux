#include "util/text.h"

#include <cctype>

namespace intent {

std::string text_trim(const std::string& s_input) {
    size_t i_begin = 0;
    while (i_begin < s_input.size() &&
           '\0' != std::isspace(static_cast<unsigned char>(s_input[i_begin]))) {
        ++i_begin;
    }
    size_t i_end = s_input.size();
    while (i_end > i_begin &&
           '\0' != std::isspace(static_cast<unsigned char>(s_input[i_end - 1]))) {
        --i_end;
    }
    return s_input.substr(i_begin, i_end - i_begin);
}

std::vector<std::string> text_split(const std::string& s_input, char c_delimiter) {
    std::vector<std::string> list_parts;
    size_t i_start = 0;
    for (size_t i_index = 0; i_index < s_input.size(); ++i_index) {
        if (c_delimiter == s_input[i_index]) {
            list_parts.push_back(s_input.substr(i_start, i_index - i_start));
            i_start = i_index + 1;
        }
    }
    list_parts.push_back(s_input.substr(i_start));
    return list_parts;
}

std::string text_join(const std::vector<std::string>& list_values, const std::string& s_separator) {
    std::string s_result;
    for (size_t i_index = 0; i_index < list_values.size(); ++i_index) {
        if (0 < i_index) {
            s_result += s_separator;
        }
        s_result += list_values[i_index];
    }
    return s_result;
}

bool text_starts_with(const std::string& s_input, const std::string& s_prefix) {
    if (s_prefix.size() > s_input.size()) {
        return false;
    }
    return 0 == s_input.compare(0, s_prefix.size(), s_prefix);
}

bool text_ends_with(const std::string& s_input, const std::string& s_suffix) {
    if (s_suffix.size() > s_input.size()) {
        return false;
    }
    return 0 == s_input.compare(s_input.size() - s_suffix.size(), s_suffix.size(), s_suffix);
}

std::string text_replace_all(const std::string& s_input, const std::string& s_from,
                             const std::string& s_to) {
    if (s_from.empty()) {
        return s_input;
    }
    std::string s_result;
    size_t i_position = 0;
    while (i_position < s_input.size()) {
        size_t i_found = s_input.find(s_from, i_position);
        if (std::string::npos == i_found) {
            s_result.append(s_input, i_position, std::string::npos);
            break;
        }
        s_result.append(s_input, i_position, i_found - i_position);
        s_result += s_to;
        i_position = i_found + s_from.size();
    }
    return s_result;
}

} // namespace intent
