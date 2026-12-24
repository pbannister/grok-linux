#include "adapters/adapter_pacman.h"

#include "util/process.h"

#include <string>

namespace intent {

std::string adapter_pacman_distro_id() { return "arch"; }

adapter_query_o adapter_pacman_query_package(const std::string& s_package) {
    adapter_query_o o_result;
    const process_result_o o_process = process_run_argv({"pacman", "-Q", s_package}, 5000);
    if (!o_process.error) {
        if (o_process.is_ok) {
            o_result.is_ok = true;
            o_result.is_installed = true;
            return o_result;
        }
        if (!o_process.is_timed_out && 127 != o_process.i_exit_code) {
            o_result.is_ok = true;
            o_result.is_installed = false;
            return o_result;
        }
        o_result.s_error = "pacman unavailable or timed out";
        return o_result;
    }
    o_result.s_error = o_process.error.message();
    return o_result;
}

adapter_render_o adapter_pacman_render_install(const std::string& s_package) {
    adapter_render_o o_result;
    o_result.is_ok = true;
    o_result.s_type = "package-install";
    o_result.s_target = s_package;
    o_result.s_provider = "pacman";
    o_result.s_reason = "distro-native default";
    return o_result;
}

} // namespace intent
