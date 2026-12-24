#include "util/json.h"

#include <cerrno>
#include <charconv>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <string>
#include <utility>
#include <vector>

namespace intent {

json_value_o::json_value_o(const json_value_o& o_other)
    : kind(o_other.kind), boolean_data(o_other.boolean_data), number_data(o_other.number_data),
      string_data(o_other.string_data) {
    if (o_other.array_data) {
        array_data = std::make_shared<json_array_o>();
        array_data->items = o_other.array_data->items;
    }
    if (o_other.object_data) {
        object_data = std::make_shared<json_object_o>();
        object_data->fields = o_other.object_data->fields;
    }
}

json_value_o& json_value_o::operator=(const json_value_o& o_other) {
    if (this != &o_other) {
        json_value_o o_temporary(o_other);
        *this = std::move(o_temporary);
    }
    return *this;
}

json_value_o json_make_null() { return json_value_o(); }

json_value_o json_make_bool(bool is_value) {
    json_value_o o_value;
    o_value.kind = json_value_o::kind_e::boolean_value;
    o_value.boolean_data = is_value;
    return o_value;
}

json_value_o json_make_number(double d_value) {
    json_value_o o_value;
    o_value.kind = json_value_o::kind_e::number_value;
    o_value.number_data = d_value;
    return o_value;
}

json_value_o json_make_string(const std::string& s_value) {
    json_value_o o_value;
    o_value.kind = json_value_o::kind_e::string_value;
    o_value.string_data = s_value;
    return o_value;
}

json_value_o json_make_array() {
    json_value_o o_value;
    o_value.kind = json_value_o::kind_e::array_value;
    o_value.array_data = std::make_shared<json_array_o>();
    return o_value;
}

json_value_o json_make_object() {
    json_value_o o_value;
    o_value.kind = json_value_o::kind_e::object_value;
    o_value.object_data = std::make_shared<json_object_o>();
    return o_value;
}

void json_array_push(json_value_o& o_array, json_value_o o_value) {
    if (json_value_o::kind_e::array_value != o_array.kind || !o_array.array_data) {
        return;
    }
    o_array.array_data->items.push_back(std::move(o_value));
}

void json_object_set(json_value_o& o_object, const std::string& s_key, json_value_o o_value) {
    if (json_value_o::kind_e::object_value != o_object.kind || !o_object.object_data) {
        return;
    }
    o_object.object_data->fields[s_key] = std::move(o_value);
}

const json_value_o* json_object_get(const json_value_o& o_object, const std::string& s_key) {
    if (json_value_o::kind_e::object_value != o_object.kind || !o_object.object_data) {
        return nullptr;
    }
    const auto it_field = o_object.object_data->fields.find(s_key);
    if (o_object.object_data->fields.end() == it_field) {
        return nullptr;
    }
    return &it_field->second;
}

const json_value_o* json_array_get(const json_value_o& o_array, size_t i_index) {
    if (json_value_o::kind_e::array_value != o_array.kind || !o_array.array_data) {
        return nullptr;
    }
    if (o_array.array_data->items.size() <= i_index) {
        return nullptr;
    }
    return &o_array.array_data->items[i_index];
}

namespace {

void append_utf8(std::string& s_output, uint32_t u_codepoint) {
    if (0x80u > u_codepoint) {
        s_output.push_back(static_cast<char>(u_codepoint));
    } else if (0x800u > u_codepoint) {
        s_output.push_back(static_cast<char>(0xc0u | (u_codepoint >> 6)));
        s_output.push_back(static_cast<char>(0x80u | (u_codepoint & 0x3fu)));
    } else if (0x10000u > u_codepoint) {
        s_output.push_back(static_cast<char>(0xe0u | (u_codepoint >> 12)));
        s_output.push_back(static_cast<char>(0x80u | ((u_codepoint >> 6) & 0x3fu)));
        s_output.push_back(static_cast<char>(0x80u | (u_codepoint & 0x3fu)));
    } else {
        s_output.push_back(static_cast<char>(0xf0u | (u_codepoint >> 18)));
        s_output.push_back(static_cast<char>(0x80u | ((u_codepoint >> 12) & 0x3fu)));
        s_output.push_back(static_cast<char>(0x80u | ((u_codepoint >> 6) & 0x3fu)));
        s_output.push_back(static_cast<char>(0x80u | (u_codepoint & 0x3fu)));
    }
}

class json_parser_o {
  public:
    json_parser_o(const std::string& s_input, size_t i_max_depth)
        : s_input_(s_input), i_max_depth_(i_max_depth) {}

    json_parse_result_o parse() {
        json_parse_result_o result;
        if (s_input_.size() > i_max_input_bytes_) {
            result.s_error = "JSON input exceeds size limit";
            result.i_error_offset = 0;
            return result;
        }
        skip_whitespace();
        json_value_o o_value;
        if (!parse_value(o_value, 0)) {
            result.s_error = s_error_;
            result.i_error_offset = i_position_;
            return result;
        }
        skip_whitespace();
        if (i_position_ != s_input_.size()) {
            result.s_error = "trailing characters after JSON value";
            result.i_error_offset = i_position_;
            return result;
        }
        result.is_ok = true;
        result.value = std::move(o_value);
        return result;
    }

    void set_max_input_bytes(size_t i_max_input_bytes) { i_max_input_bytes_ = i_max_input_bytes; }

  private:
    void skip_whitespace() {
        while (i_position_ < s_input_.size()) {
            const char c_value = s_input_[i_position_];
            if (' ' == c_value || '\n' == c_value || '\r' == c_value || '\t' == c_value) {
                ++i_position_;
                continue;
            }
            break;
        }
    }

    bool fail(const std::string& s_message) {
        if (s_error_.empty()) {
            s_error_ = s_message;
            i_error_position_ = i_position_;
        }
        return false;
    }

    bool parse_value(json_value_o& o_value, size_t i_depth) {
        if (i_max_depth_ < i_depth) {
            return fail("JSON nesting exceeds depth limit");
        }
        skip_whitespace();
        if (i_position_ >= s_input_.size()) {
            return fail("expected JSON value");
        }
        const char c_value = s_input_[i_position_];
        if ('{' == c_value) {
            return parse_object(o_value, i_depth);
        }
        if ('[' == c_value) {
            return parse_array(o_value, i_depth);
        }
        if ('"' == c_value) {
            std::string s_value;
            if (!parse_string(s_value)) {
                return false;
            }
            o_value = json_make_string(s_value);
            return true;
        }
        if ('t' == c_value) {
            if (0 != s_input_.compare(i_position_, 4, "true")) {
                return fail("invalid literal");
            }
            i_position_ += 4;
            o_value = json_make_bool(true);
            return true;
        }
        if ('f' == c_value) {
            if (0 != s_input_.compare(i_position_, 5, "false")) {
                return fail("invalid literal");
            }
            i_position_ += 5;
            o_value = json_make_bool(false);
            return true;
        }
        if ('n' == c_value) {
            if (0 != s_input_.compare(i_position_, 4, "null")) {
                return fail("invalid literal");
            }
            i_position_ += 4;
            o_value = json_make_null();
            return true;
        }
        if ('-' == c_value || ('0' <= c_value && '9' >= c_value)) {
            return parse_number(o_value);
        }
        return fail("invalid JSON value");
    }

    bool parse_object(json_value_o& o_value, size_t i_depth) {
        ++i_position_;
        o_value = json_make_object();
        skip_whitespace();
        if (i_position_ < s_input_.size() && '}' == s_input_[i_position_]) {
            ++i_position_;
            return true;
        }
        for (;;) {
            skip_whitespace();
            if (i_position_ >= s_input_.size() || '"' != s_input_[i_position_]) {
                return fail("expected object key string");
            }
            const size_t i_key_offset = i_position_;
            std::string s_key;
            if (!parse_string(s_key)) {
                return false;
            }
            if (o_value.object_data->fields.count(s_key)) {
                return fail("duplicate object key: " + s_key);
            }
            skip_whitespace();
            if (i_position_ >= s_input_.size() || ':' != s_input_[i_position_]) {
                return fail("expected ':' after object key");
            }
            ++i_position_;
            json_value_o o_child;
            if (!parse_value(o_child, i_depth + 1)) {
                return false;
            }
            o_value.object_data->fields.emplace(s_key, std::move(o_child));
            skip_whitespace();
            if (i_position_ >= s_input_.size()) {
                return fail("unterminated object");
            }
            if (',' == s_input_[i_position_]) {
                ++i_position_;
                continue;
            }
            if ('}' == s_input_[i_position_]) {
                ++i_position_;
                return true;
            }
            (void)i_key_offset;
            return fail("expected ',' or '}' in object");
        }
    }

    bool parse_array(json_value_o& o_value, size_t i_depth) {
        ++i_position_;
        o_value = json_make_array();
        skip_whitespace();
        if (i_position_ < s_input_.size() && ']' == s_input_[i_position_]) {
            ++i_position_;
            return true;
        }
        for (;;) {
            json_value_o o_child;
            if (!parse_value(o_child, i_depth + 1)) {
                return false;
            }
            o_value.array_data->items.push_back(std::move(o_child));
            skip_whitespace();
            if (i_position_ >= s_input_.size()) {
                return fail("unterminated array");
            }
            if (',' == s_input_[i_position_]) {
                ++i_position_;
                continue;
            }
            if (']' == s_input_[i_position_]) {
                ++i_position_;
                return true;
            }
            return fail("expected ',' or ']' in array");
        }
    }

    bool parse_hex4(uint32_t& u_value) {
        if (i_position_ + 4 > s_input_.size()) {
            return fail("incomplete unicode escape");
        }
        u_value = 0;
        for (int i_index = 0; i_index < 4; ++i_index) {
            const char c_digit = s_input_[i_position_ + static_cast<size_t>(i_index)];
            uint32_t u_digit = 0;
            if ('0' <= c_digit && '9' >= c_digit) {
                u_digit = static_cast<uint32_t>(c_digit - '0');
            } else if ('a' <= c_digit && 'f' >= c_digit) {
                u_digit = static_cast<uint32_t>(c_digit - 'a' + 10);
            } else if ('A' <= c_digit && 'F' >= c_digit) {
                u_digit = static_cast<uint32_t>(c_digit - 'A' + 10);
            } else {
                return fail("invalid unicode escape digit");
            }
            u_value = (u_value << 4) | u_digit;
        }
        i_position_ += 4;
        return true;
    }

    bool parse_string(std::string& s_value) {
        if (i_position_ >= s_input_.size() || '"' != s_input_[i_position_]) {
            return fail("expected string");
        }
        ++i_position_;
        s_value.clear();
        while (i_position_ < s_input_.size()) {
            const unsigned char u_char = static_cast<unsigned char>(s_input_[i_position_]);
            if ('"' == u_char) {
                ++i_position_;
                return true;
            }
            if (0x20u > u_char) {
                return fail("unescaped control character in string");
            }
            if ('\\' != u_char) {
                s_value.push_back(static_cast<char>(u_char));
                ++i_position_;
                continue;
            }
            ++i_position_;
            if (i_position_ >= s_input_.size()) {
                return fail("unterminated string escape");
            }
            const char c_escape = s_input_[i_position_];
            ++i_position_;
            switch (c_escape) {
            case '"':
                s_value.push_back('"');
                break;
            case '\\':
                s_value.push_back('\\');
                break;
            case '/':
                s_value.push_back('/');
                break;
            case 'b':
                s_value.push_back('\b');
                break;
            case 'f':
                s_value.push_back('\f');
                break;
            case 'n':
                s_value.push_back('\n');
                break;
            case 'r':
                s_value.push_back('\r');
                break;
            case 't':
                s_value.push_back('\t');
                break;
            case 'u': {
                uint32_t u_codepoint = 0;
                if (!parse_hex4(u_codepoint)) {
                    return false;
                }
                if (0xd800u <= u_codepoint && 0xdbffu >= u_codepoint) {
                    if (i_position_ + 2 > s_input_.size() || '\\' != s_input_[i_position_] ||
                        'u' != s_input_[i_position_ + 1]) {
                        return fail("unpaired high surrogate");
                    }
                    i_position_ += 2;
                    uint32_t u_low = 0;
                    if (!parse_hex4(u_low)) {
                        return false;
                    }
                    if (0xdc00u > u_low || 0xdfffu < u_low) {
                        return fail("invalid low surrogate");
                    }
                    u_codepoint = 0x10000u + ((u_codepoint - 0xd800u) << 10) + (u_low - 0xdc00u);
                } else if (0xdc00u <= u_codepoint && 0xdfffu >= u_codepoint) {
                    return fail("unpaired low surrogate");
                }
                append_utf8(s_value, u_codepoint);
                break;
            }
            default:
                return fail("invalid string escape");
            }
        }
        return fail("unterminated string");
    }

    bool parse_number(json_value_o& o_value) {
        const size_t i_start = i_position_;
        if ('-' == s_input_[i_position_]) {
            ++i_position_;
        }
        if (i_position_ >= s_input_.size()) {
            return fail("incomplete number");
        }
        if ('0' == s_input_[i_position_]) {
            ++i_position_;
            if (i_position_ < s_input_.size() && '0' <= s_input_[i_position_] &&
                '9' >= s_input_[i_position_]) {
                return fail("leading zero in number");
            }
        } else if ('1' <= s_input_[i_position_] && '9' >= s_input_[i_position_]) {
            while (i_position_ < s_input_.size() && '0' <= s_input_[i_position_] &&
                   '9' >= s_input_[i_position_]) {
                ++i_position_;
            }
        } else {
            return fail("invalid number");
        }
        if (i_position_ < s_input_.size() && '.' == s_input_[i_position_]) {
            ++i_position_;
            if (i_position_ >= s_input_.size() || '0' > s_input_[i_position_] ||
                '9' < s_input_[i_position_]) {
                return fail("expected digit after decimal point");
            }
            while (i_position_ < s_input_.size() && '0' <= s_input_[i_position_] &&
                   '9' >= s_input_[i_position_]) {
                ++i_position_;
            }
        }
        if (i_position_ < s_input_.size() &&
            ('e' == s_input_[i_position_] || 'E' == s_input_[i_position_])) {
            ++i_position_;
            if (i_position_ < s_input_.size() &&
                ('+' == s_input_[i_position_] || '-' == s_input_[i_position_])) {
                ++i_position_;
            }
            if (i_position_ >= s_input_.size() || '0' > s_input_[i_position_] ||
                '9' < s_input_[i_position_]) {
                return fail("expected exponent digit");
            }
            while (i_position_ < s_input_.size() && '0' <= s_input_[i_position_] &&
                   '9' >= s_input_[i_position_]) {
                ++i_position_;
            }
        }
        const char* p_begin = s_input_.data() + i_start;
        const char* p_end = s_input_.data() + i_position_;
        double d_value = 0.0;
        const auto o_result = std::from_chars(p_begin, p_end, d_value);
        if (std::errc() != o_result.ec || p_end != o_result.ptr || !std::isfinite(d_value)) {
            return fail("number is out of range");
        }
        o_value = json_make_number(d_value);
        return true;
    }

    const std::string& s_input_;
    size_t i_position_ = 0;
    size_t i_max_depth_ = 64;
    size_t i_max_input_bytes_ = 1048576;
    std::string s_error_;
    size_t i_error_position_ = 0;
};

void write_string(std::string& s_output, const std::string& s_value) {
    static const char a_hex_digits[] = "0123456789abcdef";
    s_output.push_back('"');
    for (unsigned char u_char : s_value) {
        switch (u_char) {
        case '"':
            s_output += "\\\"";
            break;
        case '\\':
            s_output += "\\\\";
            break;
        case '\b':
            s_output += "\\b";
            break;
        case '\f':
            s_output += "\\f";
            break;
        case '\n':
            s_output += "\\n";
            break;
        case '\r':
            s_output += "\\r";
            break;
        case '\t':
            s_output += "\\t";
            break;
        default:
            if (0x20u > u_char) {
                s_output += "\\u00";
                s_output.push_back(a_hex_digits[u_char >> 4]);
                s_output.push_back(a_hex_digits[u_char & 0x0fu]);
            } else {
                s_output.push_back(static_cast<char>(u_char));
            }
            break;
        }
    }
    s_output.push_back('"');
}

bool write_value(std::string& s_output, const json_value_o& o_value) {
    switch (o_value.kind) {
    case json_value_o::kind_e::null_value:
        s_output += "null";
        return true;
    case json_value_o::kind_e::boolean_value:
        s_output += o_value.boolean_data ? "true" : "false";
        return true;
    case json_value_o::kind_e::number_value: {
        if (!std::isfinite(o_value.number_data)) {
            return false;
        }
        char a_buffer[64];
        const auto o_result =
            std::to_chars(a_buffer, a_buffer + sizeof(a_buffer), o_value.number_data);
        if (std::errc() != o_result.ec) {
            return false;
        }
        s_output.append(a_buffer, o_result.ptr);
        return true;
    }
    case json_value_o::kind_e::string_value:
        write_string(s_output, o_value.string_data);
        return true;
    case json_value_o::kind_e::array_value: {
        if (!o_value.array_data) {
            return false;
        }
        s_output.push_back('[');
        bool is_first = true;
        for (const json_value_o& o_item : o_value.array_data->items) {
            if (!is_first) {
                s_output.push_back(',');
            }
            is_first = false;
            if (!write_value(s_output, o_item)) {
                return false;
            }
        }
        s_output.push_back(']');
        return true;
    }
    case json_value_o::kind_e::object_value: {
        if (!o_value.object_data) {
            return false;
        }
        s_output.push_back('{');
        bool is_first = true;
        for (const auto& o_field : o_value.object_data->fields) {
            if (!is_first) {
                s_output.push_back(',');
            }
            is_first = false;
            write_string(s_output, o_field.first);
            s_output.push_back(':');
            if (!write_value(s_output, o_field.second)) {
                return false;
            }
        }
        s_output.push_back('}');
        return true;
    }
    }
    return false;
}

} // namespace

json_parse_result_o json_parse(const std::string& s_input, size_t i_max_depth,
                               size_t i_max_input_bytes) {
    json_parser_o o_parser(s_input, i_max_depth);
    o_parser.set_max_input_bytes(i_max_input_bytes);
    return o_parser.parse();
}

std::string json_write_compact(const json_value_o& o_value) {
    std::string s_output;
    if (!write_value(s_output, o_value)) {
        s_output.clear();
    }
    return s_output;
}

std::string json_write_canonical(const json_value_o& o_value) {
    std::string s_output = json_write_compact(o_value);
    if (!s_output.empty()) {
        s_output.push_back('\n');
    }
    return s_output;
}

} // namespace intent
