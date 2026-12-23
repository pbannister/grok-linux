#ifndef INTENT_UTIL_FILE_SYSTEM_H
#define INTENT_UTIL_FILE_SYSTEM_H

#include <string>
#include <system_error>

namespace intent {

struct file_read_result_o {
    bool is_ok = false;
    std::string s_content;
    std::error_code error;
};

struct file_write_result_o {
    bool is_ok = false;
    std::error_code error;
};

file_read_result_o file_system_read_text(const std::string& s_path);
file_write_result_o file_system_write_text(const std::string& s_path, const std::string& s_content);
file_write_result_o file_system_write_text_atomic(const std::string& s_path,
                                                  const std::string& s_content,
                                                  unsigned int u_mode);
bool file_system_exists(const std::string& s_path);
file_write_result_o file_system_remove(const std::string& s_path);

} // namespace intent

#endif // INTENT_UTIL_FILE_SYSTEM_H
