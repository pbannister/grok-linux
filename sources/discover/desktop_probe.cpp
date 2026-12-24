#include "discover/desktop_probe.h"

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

} // namespace

std::vector<std::string> desktop_probe_run(const std::string& s_host_root) {
    std::vector<std::string> list_evidence;
    const std::string s_directory = join_path(s_host_root, "usr/share/applications");
    DIR* p_directory = ::opendir(s_directory.c_str());
    if (nullptr == p_directory) {
        return list_evidence;
    }
    while (struct dirent* p_entry = ::readdir(p_directory)) {
        const std::string s_name = p_entry->d_name;
        if ("." == s_name || ".." == s_name) {
            continue;
        }
        if (text_ends_with(s_name, ".desktop")) {
            list_evidence.push_back("desktop:" + s_name);
        }
    }
    ::closedir(p_directory);
    std::sort(list_evidence.begin(), list_evidence.end());
    list_evidence.erase(std::unique(list_evidence.begin(), list_evidence.end()),
                        list_evidence.end());
    return list_evidence;
}

} // namespace intent
