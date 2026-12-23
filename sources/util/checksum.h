#ifndef INTENT_UTIL_CHECKSUM_H
#define INTENT_UTIL_CHECKSUM_H

#include <string>
#include <system_error>

namespace intent {

std::string checksum_sha256_hex(const std::string& s_bytes);

struct checksum_result_o {
    bool is_ok = false;
    std::string s_hex;
    std::error_code error;
};

checksum_result_o checksum_sha256_file(const std::string& s_path);

} // namespace intent

#endif // INTENT_UTIL_CHECKSUM_H
