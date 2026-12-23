#ifndef INTENT_UTIL_PROCESS_H
#define INTENT_UTIL_PROCESS_H

#include <string>
#include <system_error>
#include <vector>

namespace intent {

struct process_result_o {
    bool is_ok = false;
    bool is_timed_out = false;
    int i_exit_code = -1;
    std::string s_standard_output;
    std::string s_standard_error;
    std::error_code error;
};

process_result_o process_run_argv(const std::vector<std::string>& list_arguments, int i_timeout_ms);

} // namespace intent

#endif // INTENT_UTIL_PROCESS_H
