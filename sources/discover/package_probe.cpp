#include "discover/package_probe.h"

#include "util/file_system.h"

#include <algorithm>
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

} // namespace

std::vector<std::string> package_probe_run(const std::string& s_host_root) {
    std::vector<std::string> list_evidence;
    const file_read_result_o o_status =
        file_system_read_text(join_path(s_host_root, "var/lib/dpkg/status"));
    if (!o_status.is_ok) {
        return list_evidence;
    }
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
    std::sort(list_evidence.begin(), list_evidence.end());
    list_evidence.erase(std::unique(list_evidence.begin(), list_evidence.end()),
                        list_evidence.end());
    return list_evidence;
}

} // namespace intent
