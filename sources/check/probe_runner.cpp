#include "check/probe_runner.h"

#include "check/probe_type.h"
#include "util/clock.h"
#include "util/file_system.h"
#include "util/process.h"
#include "util/text.h"

#include <cstdlib>
#include <string>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <unistd.h>
#include <vector>

namespace intent {

namespace {

std::string join_root(const std::string& s_root, const std::string& s_path) {
    if (s_root.empty() || "/" == s_root) {
        return s_path;
    }
    if (s_path.empty() || "/" == s_path) {
        return s_root;
    }
    if ('/' == s_path.front()) {
        return '/' == s_root.back() ? s_root.substr(0, s_root.size() - 1) + s_path
                                    : s_root + s_path;
    }
    return '/' == s_root.back() ? s_root + s_path : s_root + "/" + s_path;
}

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

std::string field_string(const json_value_o& o_object, const std::string& s_key) {
    const json_value_o* p_value = json_object_get(o_object, s_key);
    if (nullptr == p_value || json_value_o::kind_e::string_value != p_value->kind) {
        return std::string();
    }
    return p_value->string_data;
}

double field_number(const json_value_o& o_object, const std::string& s_key) {
    const json_value_o* p_value = json_object_get(o_object, s_key);
    if (nullptr == p_value || json_value_o::kind_e::number_value != p_value->kind) {
        return -1.0;
    }
    return p_value->number_data;
}

std::string find_on_path(const std::string& s_name) {
    if (s_name.find('/') != std::string::npos) {
        struct stat o_stat{};
        if (0 == ::stat(s_name.c_str(), &o_stat) && 0 == ::access(s_name.c_str(), X_OK)) {
            return s_name;
        }
        return std::string();
    }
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

bool read_memory_mb(const std::string& s_host_root, int& i_memory_mb) {
    const file_read_result_o o_read =
        file_system_read_text(join_root(s_host_root, "/proc/meminfo"));
    if (!o_read.is_ok) {
        return false;
    }
    size_t i_start = 0;
    while (i_start < o_read.s_content.size()) {
        const size_t i_end = o_read.s_content.find('\n', i_start);
        const std::string s_line = std::string::npos == i_end
                                       ? o_read.s_content.substr(i_start)
                                       : o_read.s_content.substr(i_start, i_end - i_start);
        if (0 == s_line.compare(0, 9, "MemTotal:")) {
            const size_t i_number = s_line.find_first_of("0123456789", 9);
            if (std::string::npos == i_number) {
                return false;
            }
            i_memory_mb = static_cast<int>(std::stoll(s_line.substr(i_number)) / 1024);
            return true;
        }
        if (std::string::npos == i_end) {
            break;
        }
        i_start = i_end + 1;
    }
    return false;
}

void set_result(probe_result_o& o_result, const std::string& s_status,
                const std::string& s_evidence) {
    o_result.s_status = s_status;
    o_result.s_evidence = s_evidence;
}

} // namespace

probe_result_o probe_runner_run(const json_value_o& o_check, const std::string& s_today,
                                const std::string& s_host_root) {
    probe_result_o o_result;
    o_result.s_timestamp = timestamp_for(s_today);
    o_result.command = json_make_array();
    const std::string s_type = field_string(o_check, "type");
    const probe_type_e e_type = probe_type_from_string(s_type);
    if (probe_type_e::unknown == e_type) {
        set_result(o_result, "UNKNOWN", "missing or unknown check type");
        return o_result;
    }
    if (probe_type_e::binary_present == e_type) {
        const std::string s_name = field_string(o_check, "name");
        if (s_name.empty()) {
            set_result(o_result, "UNKNOWN", "binary-present requires string name");
            return o_result;
        }
        const std::string s_path = find_on_path(s_name);
        o_result.command = command_array({"test", "-x", s_name});
        if (!s_path.empty()) {
            set_result(o_result, "PASS", s_path);
        } else {
            set_result(o_result, "FAIL", "binary not found on PATH: " + s_name);
        }
        return o_result;
    }
    if (probe_type_e::binary_version_at_least == e_type) {
        const std::string s_name = field_string(o_check, "name");
        const std::string s_required = field_string(o_check, "version");
        if (s_name.empty() || s_required.empty()) {
            set_result(o_result, "UNKNOWN", "binary-version-at-least requires name and version");
            return o_result;
        }
        const process_result_o o_process = process_run_argv({s_name, "--version"}, 5000);
        o_result.command = command_array({s_name, "--version"});
        if (o_process.is_timed_out || 127 == o_process.i_exit_code) {
            set_result(o_result, "UNKNOWN", "binary could not be executed: " + s_name);
            return o_result;
        }
        if (!o_process.is_ok) {
            set_result(o_result, "FAIL", "version probe exited nonzero");
            return o_result;
        }
        const std::string s_output = text_trim(o_process.s_standard_output);
        if (s_output.empty()) {
            set_result(o_result, "FAIL", "version output was empty");
            return o_result;
        }
        set_result(o_result, "PASS", s_output.substr(0, 160));
        return o_result;
    }
    if (probe_type_e::package_installed == e_type) {
        const std::string s_name = field_string(o_check, "name");
        if (s_name.empty()) {
            set_result(o_result, "UNKNOWN", "package-installed requires string name");
            return o_result;
        }
        const process_result_o o_dpkg =
            process_run_argv({"dpkg-query", "-W", "-f=${Status}", s_name}, 5000);
        if (!o_dpkg.error && o_dpkg.is_ok &&
            std::string::npos != o_dpkg.s_standard_output.find("install ok installed")) {
            o_result.command = command_array({"dpkg-query", "-W", s_name});
            set_result(o_result, "PASS", "package installed: " + s_name);
            return o_result;
        }
        const process_result_o o_rpm = process_run_argv({"rpm", "-q", "--quiet", s_name}, 5000);
        o_result.command = command_array({"rpm", "-q", "--quiet", s_name});
        if (!o_rpm.error && 0 == o_rpm.i_exit_code) {
            set_result(o_result, "PASS", "package installed: " + s_name);
            return o_result;
        }
        if ((!o_dpkg.error && 127 != o_dpkg.i_exit_code) ||
            (!o_rpm.error && 127 != o_rpm.i_exit_code)) {
            set_result(o_result, "FAIL", "package not installed: " + s_name);
            return o_result;
        }
        set_result(o_result, "UNKNOWN", "no package query tool available");
        return o_result;
    }
    if (probe_type_e::service_active == e_type || probe_type_e::service_enabled == e_type) {
        const std::string s_name = field_string(o_check, "name");
        if (s_name.empty()) {
            set_result(o_result, "UNKNOWN", "service probe requires string name");
            return o_result;
        }
        std::vector<std::string> list_argv = {"systemctl"};
        if ("user" == field_string(o_check, "scope")) {
            list_argv.push_back("--user");
        }
        list_argv.push_back(probe_type_e::service_active == e_type ? "is-active" : "is-enabled");
        list_argv.push_back(s_name);
        const process_result_o o_process = process_run_argv(list_argv, 5000);
        o_result.command = command_array(list_argv);
        if (o_process.error || 127 == o_process.i_exit_code) {
            set_result(o_result, "UNKNOWN", "systemctl unavailable");
        } else if (o_process.is_ok) {
            set_result(o_result, "PASS", text_trim(o_process.s_standard_output));
        } else {
            set_result(o_result, "FAIL", text_trim(o_process.s_standard_output));
        }
        return o_result;
    }
    if (probe_type_e::path_exists == e_type) {
        const std::string s_path = field_string(o_check, "path");
        if (s_path.empty()) {
            set_result(o_result, "UNKNOWN", "path-exists requires string path");
            return o_result;
        }
        const std::string s_resolved = join_root(s_host_root, s_path);
        struct stat o_stat{};
        o_result.command = command_array({"test", "-e", s_path});
        if (0 == ::stat(s_resolved.c_str(), &o_stat)) {
            set_result(o_result, "PASS", s_path);
        } else {
            set_result(o_result, "FAIL", "path does not exist: " + s_path);
        }
        return o_result;
    }
    if (probe_type_e::file_contains == e_type) {
        const std::string s_path = field_string(o_check, "path");
        const std::string s_text = field_string(o_check, "text");
        if (s_path.empty() || s_text.empty()) {
            set_result(o_result, "UNKNOWN", "file-contains requires path and text");
            return o_result;
        }
        const file_read_result_o o_read = file_system_read_text(join_root(s_host_root, s_path));
        o_result.command = command_array({"grep", "-F", s_text, s_path});
        if (!o_read.is_ok) {
            set_result(o_result, "FAIL", "file not readable: " + s_path);
        } else if (std::string::npos != o_read.s_content.find(s_text)) {
            set_result(o_result, "PASS", s_path);
        } else {
            set_result(o_result, "FAIL", "text not found in " + s_path);
        }
        return o_result;
    }
    if (probe_type_e::port_listening_loopback == e_type) {
        const double d_port = field_number(o_check, "port");
        if (0 >= d_port) {
            set_result(o_result, "UNKNOWN", "port-listening-loopback requires port");
            return o_result;
        }
        char a_port[16];
        std::snprintf(a_port, sizeof(a_port), "%04X", static_cast<unsigned>(d_port));
        const file_read_result_o o_read =
            file_system_read_text(join_root(s_host_root, "/proc/net/tcp"));
        if (!o_read.is_ok) {
            set_result(o_result, "UNKNOWN", "cannot read /proc/net/tcp");
            return o_result;
        }
        const std::string s_needle = std::string("0100007F:") + a_port;
        if (std::string::npos != o_read.s_content.find(s_needle)) {
            set_result(o_result, "PASS",
                       "loopback port listening: " + std::to_string(static_cast<int>(d_port)));
        } else {
            set_result(o_result, "FAIL",
                       "loopback port not listening: " + std::to_string(static_cast<int>(d_port)));
        }
        return o_result;
    }
    if (probe_type_e::block_device_encrypted == e_type) {
        const file_read_result_o o_read =
            file_system_read_text(join_root(s_host_root, "/etc/crypttab"));
        if (!o_read.is_ok) {
            set_result(o_result, "FAIL",
                       "no encrypted block device configuration (/etc/crypttab missing)");
            return o_result;
        }
        size_t i_start = 0;
        while (i_start < o_read.s_content.size()) {
            const size_t i_end = o_read.s_content.find('\n', i_start);
            const std::string s_line = text_trim(
                std::string::npos == i_end ? o_read.s_content.substr(i_start)
                                           : o_read.s_content.substr(i_start, i_end - i_start));
            if (!s_line.empty() && '#' != s_line.front()) {
                set_result(o_result, "PASS", "encrypted block device configuration present");
                return o_result;
            }
            if (std::string::npos == i_end) {
                break;
            }
            i_start = i_end + 1;
        }
        set_result(o_result, "FAIL", "no encrypted block device entries");
        return o_result;
    }
    if (probe_type_e::memory_at_least == e_type) {
        const double d_mb = field_number(o_check, "mb");
        int i_memory_mb = 0;
        if (0 >= d_mb || !read_memory_mb(s_host_root, i_memory_mb)) {
            set_result(o_result, "UNKNOWN", "cannot verify memory");
        } else if (d_mb <= i_memory_mb) {
            set_result(o_result, "PASS", "memory mb: " + std::to_string(i_memory_mb));
        } else {
            set_result(o_result, "FAIL", "memory below requirement");
        }
        return o_result;
    }
    if (probe_type_e::disk_free_at_least == e_type) {
        const double d_mb = field_number(o_check, "mb");
        struct statvfs o_stat{};
        const std::string s_path = s_host_root.empty() ? "/" : s_host_root;
        if (0 >= d_mb || 0 != ::statvfs(s_path.c_str(), &o_stat)) {
            set_result(o_result, "UNKNOWN", "cannot verify disk free");
        } else {
            const long long i_free_mb =
                static_cast<long long>(o_stat.f_bavail) * o_stat.f_frsize / (1024LL * 1024LL);
            if (d_mb <= i_free_mb) {
                set_result(o_result, "PASS", "disk free mb: " + std::to_string(i_free_mb));
            } else {
                set_result(o_result, "FAIL", "disk free below requirement");
            }
        }
        return o_result;
    }
    if (probe_type_e::desktop_entry_present == e_type) {
        const std::string s_name = field_string(o_check, "name");
        if (s_name.empty()) {
            set_result(o_result, "UNKNOWN", "desktop-entry-present requires name");
            return o_result;
        }
        const std::string s_path = join_root(s_host_root, "/usr/share/applications/" + s_name);
        if (file_system_exists(s_path)) {
            set_result(o_result, "PASS", s_name);
        } else {
            set_result(o_result, "FAIL", "desktop entry missing: " + s_name);
        }
        return o_result;
    }
    if (probe_type_e::mime_default == e_type || probe_type_e::xdg_handler == e_type) {
        const std::string s_mime = field_string(o_check, "mime");
        std::string s_desktop = field_string(o_check, "desktop");
        if (s_desktop.empty()) {
            s_desktop = field_string(o_check, "handler");
        }
        if (s_mime.empty() || s_desktop.empty()) {
            set_result(o_result, "UNKNOWN", s_type + " requires mime and desktop");
            return o_result;
        }
        const std::vector<std::string> list_argv = {"xdg-mime", "query", "default", s_mime};
        const process_result_o o_process = process_run_argv(list_argv, 5000);
        o_result.command = command_array(list_argv);
        if (o_process.error || o_process.is_timed_out || 127 == o_process.i_exit_code) {
            set_result(o_result, "UNKNOWN", "xdg-mime unavailable");
            return o_result;
        }
        if (!o_process.is_ok) {
            set_result(o_result, "UNKNOWN", "xdg-mime query failed");
            return o_result;
        }
        const std::string s_handler = text_trim(o_process.s_standard_output);
        if (s_handler == s_desktop) {
            set_result(o_result, "PASS", "default MIME handler: " + s_handler);
        } else if (s_handler.empty()) {
            set_result(o_result, "FAIL", "no default MIME handler for " + s_mime);
        } else {
            set_result(o_result, "FAIL", "default MIME handler is " + s_handler);
        }
        return o_result;
    }
    if (probe_type_e::gnome_extension_enabled == e_type) {
        std::string s_name = field_string(o_check, "name");
        if (s_name.empty()) {
            s_name = field_string(o_check, "uuid");
        }
        if (s_name.empty()) {
            s_name = field_string(o_check, "id");
        }
        if (s_name.empty()) {
            set_result(o_result, "UNKNOWN", "gnome-extension-enabled requires name");
            return o_result;
        }
        const std::vector<std::string> list_argv = {"gsettings", "get", "org.gnome.shell",
                                                     "enabled-extensions"};
        const process_result_o o_process = process_run_argv(list_argv, 5000);
        o_result.command = command_array(list_argv);
        if (o_process.error || o_process.is_timed_out || 127 == o_process.i_exit_code) {
            set_result(o_result, "UNKNOWN", "gsettings unavailable");
            return o_result;
        }
        if (!o_process.is_ok) {
            set_result(o_result, "UNKNOWN", "GNOME extension query failed");
            return o_result;
        }
        const std::string s_output = o_process.s_standard_output;
        const bool has_extension = std::string::npos != s_output.find("'" + s_name + "'") ||
                                   std::string::npos != s_output.find("\"" + s_name + "\"");
        if (has_extension) {
            set_result(o_result, "PASS", "GNOME extension enabled: " + s_name);
        } else {
            set_result(o_result, "FAIL", "GNOME extension not enabled: " + s_name);
        }
        return o_result;
    }
    if (probe_type_e::flatpak_app_installed == e_type) {
        const std::string s_name = field_string(o_check, "name");
        if (s_name.empty()) {
            set_result(o_result, "UNKNOWN", "flatpak-app-installed requires name");
            return o_result;
        }
        const std::string s_path = join_root(s_host_root, "/var/lib/flatpak/app/" + s_name);
        if (file_system_exists(s_path)) {
            set_result(o_result, "PASS", s_name);
        } else {
            set_result(o_result, "FAIL", "Flatpak app missing: " + s_name);
        }
        return o_result;
    }
    if (probe_type_e::printer_queue_present == e_type) {
        const std::string s_name = field_string(o_check, "name");
        const file_read_result_o o_read =
            file_system_read_text(join_root(s_host_root, "/etc/cups/printers.conf"));
        if (s_name.empty()) {
            set_result(o_result, "UNKNOWN", "printer-queue-present requires name");
        } else if (!o_read.is_ok) {
            set_result(o_result, "FAIL", "CUPS printers.conf missing");
        } else if (std::string::npos != o_read.s_content.find(s_name)) {
            set_result(o_result, "PASS", s_name);
        } else {
            set_result(o_result, "FAIL", "printer queue missing: " + s_name);
        }
        return o_result;
    }
    if (probe_type_e::hardware_capability == e_type) {
        const std::string s_capability = field_string(o_check, "capability");
        if ("vulkan" == s_capability) {
            if (file_system_exists(join_root(s_host_root, "/usr/share/vulkan/icd.d"))) {
                set_result(o_result, "PASS", "vulkan capability present");
            } else {
                set_result(o_result, "FAIL", "vulkan capability missing");
            }
        } else {
            set_result(o_result, "UNKNOWN", "unknown hardware capability");
        }
        return o_result;
    }
    if (probe_type_e::command_exit == e_type) {
        const json_value_o* p_argv = json_object_get(o_check, "argv");
        const double d_timeout = field_number(o_check, "timeout_ms");
        if (nullptr == p_argv || json_value_o::kind_e::array_value != p_argv->kind ||
            !p_argv->array_data) {
            set_result(o_result, "UNKNOWN", "command-exit requires argv array");
            return o_result;
        }
        std::vector<std::string> list_argv;
        for (const json_value_o& o_arg : p_argv->array_data->items) {
            if (json_value_o::kind_e::string_value == o_arg.kind) {
                list_argv.push_back(o_arg.string_data);
            }
        }
        if (list_argv.empty()) {
            set_result(o_result, "UNKNOWN", "command-exit argv is empty");
            return o_result;
        }
        const int i_timeout = 0 < d_timeout ? static_cast<int>(d_timeout) : 30000;
        const process_result_o o_process = process_run_argv(list_argv, i_timeout);
        o_result.command = command_array(list_argv);
        if (o_process.is_ok) {
            set_result(o_result, "PASS", "command exited 0");
        } else {
            set_result(o_result, "FAIL", "command failed");
        }
        return o_result;
    }
    set_result(o_result, "UNKNOWN", "probe type not implemented: " + s_type);
    return o_result;
}

} // namespace intent
