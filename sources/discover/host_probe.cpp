#include "discover/host_probe.h"

#include "util/file_system.h"
#include "util/text.h"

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

std::vector<std::string> host_probe_run(const std::string& s_host_root) {
    std::vector<std::string> list_evidence;
    const file_read_result_o o_release =
        file_system_read_text(join_path(s_host_root, "etc/os-release"));
    if (o_release.is_ok) {
        size_t i_start = 0;
        while (i_start < o_release.s_content.size()) {
            const size_t i_end = o_release.s_content.find('\n', i_start);
            const std::string s_line = std::string::npos == i_end
                                           ? o_release.s_content.substr(i_start)
                                           : o_release.s_content.substr(i_start, i_end - i_start);
            if (0 == s_line.compare(0, 3, "ID=")) {
                std::string s_id = s_line.substr(3);
                if (2 <= s_id.size() && '"' == s_id.front() && '"' == s_id.back()) {
                    s_id = s_id.substr(1, s_id.size() - 2);
                }
                if (!s_id.empty()) {
                    list_evidence.push_back("os:" + s_id);
                }
                break;
            }
            if (std::string::npos == i_end) {
                break;
            }
            i_start = i_end + 1;
        }
    }
    const file_read_result_o o_kernel =
        file_system_read_text(join_path(s_host_root, "proc/sys/kernel/osrelease"));
    if (o_kernel.is_ok) {
        const std::string s_kernel = text_trim(o_kernel.s_content);
        if (!s_kernel.empty()) {
            list_evidence.push_back("kernel:" + s_kernel);
        }
    }
    const file_read_result_o o_meminfo =
        file_system_read_text(join_path(s_host_root, "proc/meminfo"));
    if (o_meminfo.is_ok) {
        size_t i_start = 0;
        while (i_start < o_meminfo.s_content.size()) {
            const size_t i_end = o_meminfo.s_content.find('\n', i_start);
            const std::string s_line = std::string::npos == i_end
                                           ? o_meminfo.s_content.substr(i_start)
                                           : o_meminfo.s_content.substr(i_start, i_end - i_start);
            if (0 == s_line.compare(0, 8, "MemTotal:")) {
                list_evidence.push_back("memory:" + text_trim(s_line.substr(9)));
                break;
            }
            if (std::string::npos == i_end) {
                break;
            }
            i_start = i_end + 1;
        }
    }
    return list_evidence;
}

} // namespace intent
