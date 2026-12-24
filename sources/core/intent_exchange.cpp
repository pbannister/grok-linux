#include "core/intent_exchange.h"

#include "util/checksum.h"
#include "util/file_system.h"

#include <cerrno>
#include <string>
#include <sys/stat.h>
#include <unistd.h>

namespace intent {

namespace {

bool ensure_parent(const std::string& s_path, std::string& s_error) {
    const size_t i_slash = s_path.find_last_of('/');
    if (std::string::npos == i_slash || 0 == i_slash) {
        return true;
    }
    const std::string s_directory = s_path.substr(0, i_slash);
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
            if (0 != ::mkdir(s_prefix.c_str(), 0755) && EEXIST != errno) {
                s_error = "cannot create directory: " + s_prefix;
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

bool is_symlink(const std::string& s_path) {
    struct stat o_stat{};
    return 0 == ::lstat(s_path.c_str(), &o_stat) && S_ISLNK(o_stat.st_mode);
}

bool path_exists(const std::string& s_path) {
    struct stat o_stat{};
    return 0 == ::lstat(s_path.c_str(), &o_stat);
}

bool is_valid_sidecar(const std::string& s_text) {
    if (65 != s_text.size() || '\n' != s_text[64]) {
        return false;
    }
    for (size_t i_index = 0; i_index < 64; ++i_index) {
        const char c_value = s_text[i_index];
        if (!(('0' <= c_value && '9' >= c_value) || ('a' <= c_value && 'f' >= c_value))) {
            return false;
        }
    }
    return true;
}

} // namespace

intent_export_result_o intent_exchange_export(const intent_validate_result_o& o_valid,
                                              const std::string& s_output_path,
                                              bool is_output_explicit,
                                              const std::string& s_checksum_path,
                                              bool is_checksum_explicit) {
    intent_export_result_o o_result;
    o_result.s_manifest_path = s_output_path;
    o_result.s_checksum_path = s_checksum_path;
    if (!o_valid.is_ok) {
        o_result.s_error = "cannot export an invalid manifest";
        return o_result;
    }
    if (!is_output_explicit && path_exists(s_output_path)) {
        o_result.s_error = "refusing to overwrite existing manifest without explicit --output";
        return o_result;
    }
    if (!is_checksum_explicit && path_exists(s_checksum_path)) {
        o_result.s_error = "refusing to overwrite existing checksum without explicit --checksum";
        return o_result;
    }
    if (is_symlink(s_output_path) || is_symlink(s_checksum_path)) {
        o_result.s_error = "refusing symlink export target";
        return o_result;
    }
    if (!ensure_parent(s_output_path, o_result.s_error) ||
        !ensure_parent(s_checksum_path, o_result.s_error)) {
        return o_result;
    }
    const std::string s_checksum = o_valid.s_checksum_sha256 + "\n";
    const file_write_result_o o_manifest_write =
        file_system_write_text_atomic(s_output_path, o_valid.s_canonical_json, 0644);
    if (!o_manifest_write.is_ok) {
        o_result.s_error = "cannot write manifest: " + o_manifest_write.error.message();
        return o_result;
    }
    const file_write_result_o o_checksum_write =
        file_system_write_text_atomic(s_checksum_path, s_checksum, 0644);
    if (!o_checksum_write.is_ok) {
        (void)file_system_remove(s_output_path);
        o_result.s_error = "cannot write checksum: " + o_checksum_write.error.message();
        return o_result;
    }
    o_result.is_ok = true;
    return o_result;
}

intent_import_result_o intent_exchange_import(const std::string& s_input_path,
                                              const std::string& s_checksum_path,
                                              const std::string& s_provider_catalog_id) {
    intent_import_result_o o_result;
    o_result.s_manifest_path = s_input_path;
    const file_read_result_o o_manifest = file_system_read_text(s_input_path);
    if (!o_manifest.is_ok) {
        o_result.s_error = "cannot read manifest: " + s_input_path;
        return o_result;
    }
    const file_read_result_o o_checksum = file_system_read_text(s_checksum_path);
    if (!o_checksum.is_ok) {
        o_result.s_error = "cannot read checksum: " + s_checksum_path;
        return o_result;
    }
    if (!is_valid_sidecar(o_checksum.s_content)) {
        o_result.s_error =
            "checksum sidecar must contain only 64 lowercase hex digits and a newline";
        return o_result;
    }
    const std::string s_expected = o_checksum.s_content.substr(0, 64);
    const std::string s_actual = checksum_sha256_hex(o_manifest.s_content);
    if (s_actual != s_expected) {
        o_result.s_error = "manifest checksum does not match sidecar";
        return o_result;
    }
    o_result.validation = intent_validate_text(o_manifest.s_content, s_provider_catalog_id);
    if (!o_result.validation.is_ok) {
        o_result.s_error = "manifest validation failed";
        return o_result;
    }
    if (o_result.validation.s_canonical_json != o_manifest.s_content) {
        o_result.s_error = "manifest is not in canonical form";
        return o_result;
    }
    o_result.is_ok = true;
    return o_result;
}

} // namespace intent
