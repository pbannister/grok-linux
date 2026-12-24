#include "discover/package_probe.h"

#include "util/file_system.h"
#include "util/process.h"
#include "util/text.h"

#include <algorithm>
#include <dirent.h>
#include <string>
#include <vector>

namespace intent {

namespace {

std::string join_path(const std::string& s_root, const std::string& s_relative) {
    if (s_root.empty() || "/" == s_root) {
        return "/" + s_relative;
    }
    if ('/' == s_root.back()) {
        return s_root + s_relative;
    }
    return s_root + "/" + s_relative;
}

std::string read_os_release_id(const std::string& s_host_root) {
    const file_read_result_o o_read =
        file_system_read_text(join_path(s_host_root, "etc/os-release"));
    if (!o_read.is_ok) {
        return std::string();
    }
    size_t i_start = 0;
    while (i_start < o_read.s_content.size()) {
        const size_t i_end = o_read.s_content.find('\n', i_start);
        const std::string s_line = std::string::npos == i_end
                                       ? o_read.s_content.substr(i_start)
                                       : o_read.s_content.substr(i_start, i_end - i_start);
        if (0 == s_line.compare(0, 3, "ID=")) {
            std::string s_id = s_line.substr(3);
            if (2 <= s_id.size() && '"' == s_id.front() && '"' == s_id.back()) {
                s_id = s_id.substr(1, s_id.size() - 2);
            }
            return s_id;
        }
        if (std::string::npos == i_end) {
            break;
        }
        i_start = i_end + 1;
    }
    return std::string();
}

void append_line_evidence(const std::string& s_text,
                          std::vector<std::string>& list_evidence) {
    size_t i_start = 0;
    while (i_start < s_text.size()) {
        const size_t i_end = s_text.find('\n', i_start);
        const std::string s_line = text_trim(
            std::string::npos == i_end ? s_text.substr(i_start)
                                       : s_text.substr(i_start, i_end - i_start));
        if (!s_line.empty()) {
            list_evidence.push_back("package:" + s_line);
        }
        if (std::string::npos == i_end) {
            break;
        }
        i_start = i_end + 1;
    }
}

void read_pacman_packages(const std::string& s_host_root,
                          std::vector<std::string>& list_evidence) {
    const std::string s_directory =
        join_path(s_host_root, "var/lib/pacman/local");
    DIR* p_directory = ::opendir(s_directory.c_str());
    if (nullptr == p_directory) {
        return;
    }
    while (struct dirent* p_entry = ::readdir(p_directory)) {
        const std::string s_name = p_entry->d_name;
        if ("." == s_name || ".." == s_name) {
            continue;
        }
        const file_read_result_o o_desc =
            file_system_read_text(s_directory + "/" + s_name + "/desc");
        if (!o_desc.is_ok) {
            continue;
        }
        size_t i_start = 0;
        bool is_name_next = false;
        while (i_start < o_desc.s_content.size()) {
            const size_t i_end = o_desc.s_content.find('\n', i_start);
            const std::string s_line = std::string::npos == i_end
                                           ? o_desc.s_content.substr(i_start)
                                           : o_desc.s_content.substr(i_start, i_end - i_start);
            if ("%NAME%" == s_line) {
                is_name_next = true;
            } else if (is_name_next && !s_line.empty()) {
                list_evidence.push_back("package:" + s_line);
                break;
            }
            if (std::string::npos == i_end) {
                break;
            }
            i_start = i_end + 1;
        }
    }
    ::closedir(p_directory);
}

void read_rpm_packages(std::vector<std::string>& list_evidence) {
    const process_result_o o_process =
        process_run_argv({"rpm", "-qa", "--qf", "%{NAME}\\n"}, 5000);
    if (o_process.is_ok && !o_process.error) {
        append_line_evidence(o_process.s_standard_output, list_evidence);
    }
}

void read_zypper_packages(std::vector<std::string>& list_evidence) {
    const process_result_o o_process =
        process_run_argv({"zypper", "--non-interactive", "--quiet", "packages",
                          "--installed-only"},
                         5000);
    if (!o_process.is_ok || o_process.error) {
        return;
    }
    size_t i_start = 0;
    while (i_start < o_process.s_standard_output.size()) {
        const size_t i_end = o_process.s_standard_output.find('\n', i_start);
        const std::string s_line = std::string::npos == i_end
                                       ? o_process.s_standard_output.substr(i_start)
                                       : o_process.s_standard_output.substr(i_start, i_end - i_start);
        const size_t i_bar = s_line.find('|');
        if (std::string::npos != i_bar) {
            const size_t i_bar_next = s_line.find('|', i_bar + 1);
            if (std::string::npos != i_bar_next) {
                const std::string s_name =
                    text_trim(s_line.substr(i_bar + 1, i_bar_next - i_bar - 1));
                if (!s_name.empty()) {
                    list_evidence.push_back("package:" + s_name);
                }
            }
        }
        if (std::string::npos == i_end) {
            break;
        }
        i_start = i_end + 1;
    }
}

} // namespace

std::vector<std::string> package_probe_run(const std::string& s_host_root) {
    std::vector<std::string> list_evidence;
    const file_read_result_o o_status =
        file_system_read_text(join_path(s_host_root, "var/lib/dpkg/status"));
    if (o_status.is_ok) {
        size_t i_start = 0;
        std::string s_package;
        bool is_installed = false;
        auto flush_entry = [&]() {
            if (!s_package.empty() && is_installed) {
                list_evidence.push_back("package:" + s_package);
            }
            s_package.clear();
            is_installed = false;
        };
        while (i_start <= o_status.s_content.size()) {
            const size_t i_end = o_status.s_content.find('\n', i_start);
            const std::string s_line = std::string::npos == i_end
                                           ? o_status.s_content.substr(i_start)
                                           : o_status.s_content.substr(i_start, i_end - i_start);
            if (s_line.empty()) {
                flush_entry();
            } else if (0 == s_line.compare(0, 9, "Package: ")) {
                s_package = s_line.substr(9);
            } else if (0 == s_line.compare(0, 8, "Status: ")) {
                is_installed = std::string::npos != s_line.find("install ok installed");
            }
            if (std::string::npos == i_end) {
                flush_entry();
                break;
            }
            i_start = i_end + 1;
        }
    }
    read_pacman_packages(s_host_root, list_evidence);
    const std::string s_distro = read_os_release_id(s_host_root);
    if ("fedora" == s_distro || "rhel" == s_distro || "centos" == s_distro) {
        read_rpm_packages(list_evidence);
    }
    if ("opensuse" == s_distro || "opensuse-leap" == s_distro ||
        "opensuse-tumbleweed" == s_distro || "sles" == s_distro) {
        read_zypper_packages(list_evidence);
    }
    std::sort(list_evidence.begin(), list_evidence.end());
    list_evidence.erase(std::unique(list_evidence.begin(), list_evidence.end()),
                        list_evidence.end());
    return list_evidence;
}

} // namespace intent
