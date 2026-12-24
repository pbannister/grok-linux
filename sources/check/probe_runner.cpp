#include "check/probe_runner.h"

#include "check/probe_type.h"
#include "util/clock.h"

#include <cstdlib>
#include <string>
#include <sys/stat.h>
#include <unistd.h>
#include <vector>

namespace intent {

namespace {

std::string timestamp_for(const std::string& s_today) {
    if (!s_today.empty()) {
        return s_today + "T00:00:00Z";
    }
    return clock_utc_timestamp();
}

json_value_o command_array(const std::vector<std::string>& list_arguments) {
    json_value_o o_command = json_make_array();
    for (const std::string& s_argument : list_arguments) {
        json_array_push(o_command, json_make_string(s_argument));
    }
    return o_command;
}

std::string find_on_path(const std::string& s_name) {
    const char* p_path = std::getenv("PATH");
    const std::string s_path = nullptr != p_path ? p_path : "/usr/bin:/bin";
    size_t i_start = 0;
    while (i_start <= s_path.size()) {
        const size_t i_colon = s_path.find(':', i_start);
        const std::string s_directory = std::string::npos == i_colon
                                            ? s_path.substr(i_start)
                                            : s_path.substr(i_start, i_colon - i_start);
        if (!s_directory.empty()) {
            const std::string s_candidate = s_directory + "/" + s_name;
            struct stat o_stat{};
            if (0 == ::stat(s_candidate.c_str(), &o_stat) &&
                0 == ::access(s_candidate.c_str(), X_OK)) {
                return s_candidate;
            }
        }
        if (std::string::npos == i_colon) {
            break;
        }
        i_start = i_colon + 1;
    }
    return std::string();
}

} // namespace

probe_result_o probe_runner_run(const json_value_o& o_check, const std::string& s_today) {
    probe_result_o o_result;
    o_result.s_timestamp = timestamp_for(s_today);
    o_result.command = json_make_array();
    const json_value_o* p_type = json_object_get(o_check, "type");
    if (nullptr == p_type || json_value_o::kind_e::string_value != p_type->kind) {
        o_result.s_status = "UNKNOWN";
        o_result.s_evidence = "missing check type";
        return o_result;
    }
    const probe_type_e e_type = probe_type_from_string(p_type->string_data);
    if (probe_type_e::binary_present == e_type) {
        const json_value_o* p_name = json_object_get(o_check, "name");
        if (nullptr == p_name || json_value_o::kind_e::string_value != p_name->kind) {
            o_result.s_status = "UNKNOWN";
            o_result.s_evidence = "binary-present requires string name";
            return o_result;
        }
        const std::string s_path = find_on_path(p_name->string_data);
        o_result.command = command_array({"test", "-x", p_name->string_data});
        if (!s_path.empty()) {
            o_result.s_status = "PASS";
            o_result.s_evidence = s_path;
        } else {
            o_result.s_status = "FAIL";
            o_result.s_evidence = "binary not found on PATH: " + p_name->string_data;
        }
        return o_result;
    }
    if (probe_type_e::path_exists == e_type) {
        const json_value_o* p_path = json_object_get(o_check, "path");
        if (nullptr == p_path || json_value_o::kind_e::string_value != p_path->kind) {
            o_result.s_status = "UNKNOWN";
            o_result.s_evidence = "path-exists requires string path";
            return o_result;
        }
        struct stat o_stat{};
        o_result.command = command_array({"test", "-e", p_path->string_data});
        if (0 == ::stat(p_path->string_data.c_str(), &o_stat)) {
            o_result.s_status = "PASS";
            o_result.s_evidence = p_path->string_data;
        } else {
            o_result.s_status = "FAIL";
            o_result.s_evidence = "path does not exist: " + p_path->string_data;
        }
        return o_result;
    }
    o_result.s_status = "UNKNOWN";
    o_result.s_evidence = "probe type not implemented in vertical slice: " + p_type->string_data;
    return o_result;
}

} // namespace intent
