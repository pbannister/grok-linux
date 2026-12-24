#include "apply/intent_lock.h"

#include "util/clock.h"

#include <cerrno>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <string>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

namespace intent {

namespace {

bool ensure_directory(const std::string& s_directory, std::string& s_error) {
    if (s_directory.empty()) {
        return true;
    }
    std::string s_prefix;
    size_t i_position = 0;
    if ('/' == s_directory.front()) {
        s_prefix = "/";
        i_position = 1;
    }
    while (i_position <= s_directory.size()) {
        const size_t i_end = s_directory.find('/', i_position);
        const std::string s_component = std::string::npos == i_end
                                            ? s_directory.substr(i_position)
                                            : s_directory.substr(i_position, i_end - i_position);
        if (!s_component.empty()) {
            if (!s_prefix.empty() && '/' != s_prefix.back()) {
                s_prefix += '/';
            }
            s_prefix += s_component;
            if (0 != ::mkdir(s_prefix.c_str(), 0700) && EEXIST != errno) {
                s_error = "cannot create lock directory: " + s_prefix;
                return false;
            }
        }
        if (std::string::npos == i_end) {
            break;
        }
        i_position = i_end + 1;
    }
    return true;
}

} // namespace

std::string intent_lock_default_path() {
    const char* p_xdg = std::getenv("XDG_STATE_HOME");
    if (nullptr != p_xdg && '\0' != p_xdg[0]) {
        return std::string(p_xdg) + "/intent/apply.lock";
    }
    const char* p_home = std::getenv("HOME");
    if (nullptr != p_home && '\0' != p_home[0]) {
        return std::string(p_home) + "/.local/state/intent/apply.lock";
    }
    return "intent-apply.lock";
}

intent_lock_result_o intent_lock_acquire(const std::string& s_lock_path) {
    intent_lock_result_o o_result;
    o_result.s_path = s_lock_path.empty() ? intent_lock_default_path() : s_lock_path;
    const size_t i_slash = o_result.s_path.find_last_of('/');
    if (std::string::npos != i_slash && 0 < i_slash) {
        if (!ensure_directory(o_result.s_path.substr(0, i_slash), o_result.s_error)) {
            return o_result;
        }
    }
    for (int i_attempt = 0; i_attempt < 2; ++i_attempt) {
        const int i_fd = ::open(o_result.s_path.c_str(), O_WRONLY | O_CREAT | O_EXCL, 0600);
        if (0 <= i_fd) {
            const std::string s_identity =
                std::to_string(static_cast<long long>(::getpid())) + "@" + clock_utc_timestamp();
            const std::string s_content =
                "pid=" + std::to_string(static_cast<long long>(::getpid())) +
                "\nstarted=" + clock_utc_timestamp() + "\n";
            const ssize_t i_written = ::write(i_fd, s_content.data(), s_content.size());
            ::close(i_fd);
            if (i_written != static_cast<ssize_t>(s_content.size())) {
                ::unlink(o_result.s_path.c_str());
                o_result.s_error = "cannot write lock file";
                return o_result;
            }
            o_result.is_ok = true;
            o_result.s_identity = s_identity;
            return o_result;
        }
        if (EEXIST != errno) {
            o_result.s_error = std::string("cannot create lock file: ") + std::strerror(errno);
            return o_result;
        }
        const char* p_content = nullptr;
        FILE* p_file = std::fopen(o_result.s_path.c_str(), "r");
        if (nullptr == p_file) {
            o_result.s_error = "cannot read existing lock file";
            return o_result;
        }
        char a_buffer[256] = {0};
        const size_t i_size = std::fread(a_buffer, 1, sizeof(a_buffer) - 1, p_file);
        std::fclose(p_file);
        (void)i_size;
        p_content = a_buffer;
        long long i_pid = -1;
        if (0 == std::strncmp(p_content, "pid=", 4)) {
            i_pid = std::strtoll(p_content + 4, nullptr, 10);
        }
        bool is_alive = false;
        if (0 < i_pid) {
            if (0 == ::kill(static_cast<pid_t>(i_pid), 0) || EPERM == errno) {
                is_alive = true;
            }
        }
        if (is_alive) {
            o_result.s_error = "another apply process holds the lock";
            return o_result;
        }
        ::unlink(o_result.s_path.c_str());
    }
    o_result.s_error = "could not acquire apply lock";
    return o_result;
}

void intent_lock_release(const std::string& s_lock_path) {
    if (!s_lock_path.empty()) {
        ::unlink(s_lock_path.c_str());
    }
}

} // namespace intent
