#ifndef INTENT_UTIL_JSON_H
#define INTENT_UTIL_JSON_H

#include <map>
#include <memory>
#include <string>
#include <vector>

namespace intent {

struct json_array_o;
struct json_object_o;

struct json_value_o {
    enum class kind_e {
        null_value,
        boolean_value,
        number_value,
        string_value,
        array_value,
        object_value,
    };

    kind_e kind = kind_e::null_value;
    bool boolean_data = false;
    double number_data = 0.0;
    std::string string_data;
    std::shared_ptr<json_array_o> array_data;
    std::shared_ptr<json_object_o> object_data;

    json_value_o() = default;
    json_value_o(const json_value_o& o_other);
    json_value_o& operator=(const json_value_o& o_other);
    json_value_o(json_value_o&&) noexcept = default;
    json_value_o& operator=(json_value_o&&) noexcept = default;
    ~json_value_o() = default;
};

struct json_array_o {
    std::vector<json_value_o> items;
};

struct json_object_o {
    std::map<std::string, json_value_o> fields;
};

json_value_o json_make_null();
json_value_o json_make_bool(bool is_value);
json_value_o json_make_number(double d_value);
json_value_o json_make_string(const std::string& s_value);
json_value_o json_make_array();
json_value_o json_make_object();
void json_array_push(json_value_o& o_array, json_value_o o_value);
void json_object_set(json_value_o& o_object, const std::string& s_key, json_value_o o_value);
const json_value_o* json_object_get(const json_value_o& o_object, const std::string& s_key);
const json_value_o* json_array_get(const json_value_o& o_array, size_t i_index);

struct json_parse_result_o {
    bool is_ok = false;
    json_value_o value;
    std::string s_error;
    size_t i_error_offset = 0;
};

json_parse_result_o json_parse(const std::string& s_input, size_t i_max_depth = 64,
                               size_t i_max_input_bytes = 1048576);
std::string json_write_compact(const json_value_o& o_value);
std::string json_write_canonical(const json_value_o& o_value);

} // namespace intent

#endif // INTENT_UTIL_JSON_H
