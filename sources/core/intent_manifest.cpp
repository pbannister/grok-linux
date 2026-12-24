#include "core/intent_manifest.h"

#include "util/file_system.h"

#include <cstdlib>
#include <string>

namespace intent {

std::string intent_manifest_default_path() {
    const char* p_xdg = std::getenv("XDG_CONFIG_HOME");
    if (nullptr != p_xdg && '\0' != p_xdg[0]) {
        return std::string(p_xdg) + "/intent/intent.json";
    }
    const char* p_home = std::getenv("HOME");
    if (nullptr != p_home && '\0' != p_home[0]) {
        return std::string(p_home) + "/.config/intent/intent.json";
    }
    return "intent.json";
}

bool intent_manifest_read_file_text(const std::string& s_path, std::string& s_text,
                                    std::string& s_error) {
    const file_read_result_o o_read = file_system_read_text(s_path);
    if (!o_read.is_ok) {
        s_error = "cannot read manifest: " + s_path + ": " + o_read.error.message();
        return false;
    }
    s_text = o_read.s_content;
    return true;
}

} // namespace intent
