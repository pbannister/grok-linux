#include "discover/service_probe.h"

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

void collect_services(const std::string& s_directory, std::vector<std::string>& list_evidence) {
    DIR* p_directory = ::opendir(s_directory.c_str());
    if (nullptr == p_directory) {
        return;
    }
    while (struct dirent* p_entry = ::readdir(p_directory)) {
        const std::string s_name = p_entry->d_name;
        if ("." == s_name || ".." == s_name) {
            continue;
        }
        if (text_ends_with(s_name, ".service")) {
            list_evidence.push_back("service:" + s_name);
        }
    }
    ::closedir(p_directory);
}

} // namespace

std::vector<std::string> service_probe_run(const std::string& s_host_root) {
    std::vector<std::string> list_evidence;
    collect_services(join_path(s_host_root, "etc/systemd/system"), list_evidence);
    collect_services(join_path(s_host_root, "etc/systemd/user"), list_evidence);
    std::sort(list_evidence.begin(), list_evidence.end());
    list_evidence.erase(std::unique(list_evidence.begin(), list_evidence.end()),
                        list_evidence.end());
    return list_evidence;
}

} // namespace intent
