#include "adapters/adapter_zypper.h"

#include "util/process.h"

#include <string>

namespace intent {

std::string adapter_zypper_distro_id() { return "opensuse"; }

adapter_query_o adapter_zypper_query_package(const std::string& s_package) {
    adapter_query_o o_result;
    const process_result_o o_process = process_run_argv({"rpm", "-q", "--quiet", s_package}, 5000);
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
        o_result.s_error = "rpm unavailable or timed out";
        return o_result;
    }
    o_result.s_error = o_process.error.message();
    return o_result;
}

adapter_render_o adapter_zypper_render_install(const std::string& s_package) {
    adapter_render_o o_result;
    o_result.is_ok = true;
    o_result.s_type = "package-install";
    o_result.s_target = s_package;
    o_result.s_provider = "zypper";
    o_result.s_reason = "distro-native default";
    return o_result;
}

} // namespace intent
