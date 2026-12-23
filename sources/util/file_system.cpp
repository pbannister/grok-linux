#include "util/file_system.h"

#include <cerrno>
#include <cstring>
#include <fcntl.h>
#include <string>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

namespace intent {

namespace {

std::error_code current_error() {
    return std::error_code(0 == errno ? static_cast<int>(std::errc::io_error) : errno,
                           std::generic_category());
}

bool write_all(int i_fd, const std::string& s_content) {
    size_t i_written = 0;
    while (i_written < s_content.size()) {
        const ssize_t i_result =
            ::write(i_fd, s_content.data() + i_written, s_content.size() - i_written);
        if (0 > i_result) {
            if (EINTR == errno) {
                continue;
            }
            return false;
        }
        i_written += static_cast<size_t>(i_result);
    }
    return true;
}

} // namespace

file_read_result_o file_system_read_text(const std::string& s_path) {
    file_read_result_o result;
    const int i_fd = ::open(s_path.c_str(), O_RDONLY);
    if (0 > i_fd) {
        result.error = current_error();
        return result;
    }
    std::string s_content;
    char a_buffer[4096];
    for (;;) {
        const ssize_t i_bytes = ::read(i_fd, a_buffer, sizeof(a_buffer));
        if (0 < i_bytes) {
            s_content.append(a_buffer, static_cast<size_t>(i_bytes));
            continue;
        }
        if (0 == i_bytes) {
            break;
        }
        if (EINTR == errno) {
            continue;
        }
        result.error = current_error();
        ::close(i_fd);
        return result;
    }
    ::close(i_fd);
    result.s_content = s_content;
    result.is_ok = true;
    return result;
}

file_write_result_o file_system_write_text(const std::string& s_path,
                                           const std::string& s_content) {
    file_write_result_o result;
    const int i_fd = ::open(s_path.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (0 > i_fd) {
        result.error = current_error();
        return result;
    }
    if (!write_all(i_fd, s_content)) {
        result.error = current_error();
        ::close(i_fd);
        return result;
    }
    if (0 > ::close(i_fd)) {
        result.error = current_error();
        return result;
    }
    result.is_ok = true;
    return result;
}

file_write_result_o file_system_write_text_atomic(const std::string& s_path,
                                                  const std::string& s_content,
                                                  unsigned int u_mode) {
    file_write_result_o result;
    const std::string s_temp =
        s_path + ".tmp." + std::to_string(static_cast<long long>(::getpid()));
    const int i_fd =
        ::open(s_temp.c_str(), O_WRONLY | O_CREAT | O_TRUNC, static_cast<mode_t>(u_mode));
    if (0 > i_fd) {
        result.error = current_error();
        return result;
    }
    if (0 > ::fchmod(i_fd, static_cast<mode_t>(u_mode))) {
        result.error = current_error();
        ::close(i_fd);
        ::unlink(s_temp.c_str());
        return result;
    }
    if (!write_all(i_fd, s_content)) {
        result.error = current_error();
        ::close(i_fd);
        ::unlink(s_temp.c_str());
        return result;
    }
    if (0 > ::fsync(i_fd)) {
        result.error = current_error();
        ::close(i_fd);
        ::unlink(s_temp.c_str());
        return result;
    }
    if (0 > ::close(i_fd)) {
        result.error = current_error();
        ::unlink(s_temp.c_str());
        return result;
    }
    if (0 > ::rename(s_temp.c_str(), s_path.c_str())) {
        result.error = current_error();
        ::unlink(s_temp.c_str());
        return result;
    }
    result.is_ok = true;
    return result;
}

bool file_system_exists(const std::string& s_path) {
    struct stat o_stat{};
    return 0 == ::stat(s_path.c_str(), &o_stat);
}

file_write_result_o file_system_remove(const std::string& s_path) {
    file_write_result_o result;
    if (0 == ::unlink(s_path.c_str()) || ENOENT == errno) {
        result.is_ok = true;
        return result;
    }
    result.error = current_error();
    return result;
}

} // namespace intent
