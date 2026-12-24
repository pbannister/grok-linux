#include "apply/action_executor.h"

#include "util/file_system.h"
#include "util/process.h"

#include <cerrno>
#include <string>
#include <sys/stat.h>
#include <unistd.h>
#include <vector>

namespace intent {

namespace {

std::string join_root(const std::string& s_root, const std::string& s_path) {
    if (s_root.empty() || "/" == s_root) {
        return s_path;
    }
    if ('/' == s_path.front()) {
        return '/' == s_root.back() ? s_root.substr(0, s_root.size() - 1) + s_path
                                    : s_root + s_path;
    }
    return '/' == s_root.back() ? s_root + s_path : s_root + "/" + s_path;
}

bool path_has_parent_reference(const std::string& s_path) {
    size_t i_start = 0;
    while (i_start <= s_path.size()) {
        const size_t i_end = s_path.find('/', i_start);
        const std::string s_component = std::string::npos == i_end
                                            ? s_path.substr(i_start)
                                            : s_path.substr(i_start, i_end - i_start);
        if (".." == s_component) {
            return true;
        }
        if (std::string::npos == i_end) {
            break;
        }
        i_start = i_end + 1;
    }
    return false;
}

bool has_symlink_component(const std::string& s_path, std::string& s_error) {
    std::string s_prefix;
    size_t i_start = 0;
    if (!s_path.empty() && '/' == s_path.front()) {
        s_prefix = "/";
        i_start = 1;
    }
    while (i_start <= s_path.size()) {
        const size_t i_end = s_path.find('/', i_start);
        const std::string s_component = std::string::npos == i_end
                                            ? s_path.substr(i_start)
                                            : s_path.substr(i_start, i_end - i_start);
        if (!s_component.empty()) {
            if (!s_prefix.empty() && '/' != s_prefix.back()) {
                s_prefix += '/';
            }
            s_prefix += s_component;
            struct stat o_stat{};
            if (0 == ::lstat(s_prefix.c_str(), &o_stat) && S_ISLNK(o_stat.st_mode)) {
                s_error = "refusing symlink path component: " + s_prefix;
                return true;
            }
        }
        if (std::string::npos == i_end) {
            break;
        }
        i_start = i_end + 1;
    }
    return false;
}

bool run_argv_ok(const std::vector<std::string>& list_argv, std::string& s_error) {
    const process_result_o o_process = process_run_argv(list_argv, 120000);
    if (o_process.error) {
        s_error = o_process.error.message();
        return false;
    }
    if (o_process.is_timed_out) {
        s_error = "command timed out";
        return false;
    }
    if (!o_process.is_ok) {
        s_error = "command failed with exit " + std::to_string(o_process.i_exit_code);
        return false;
    }
    return true;
}

bool execute_package(const action_o& o_action, const action_executor_options_o& o_options,
                     std::string& s_error) {
    const bool is_install = "package-install" == o_action.s_type;
    std::vector<std::string> list_argv;
    if ("apt" == o_action.s_provider) {
        list_argv.push_back("apt-get");
        if (!o_options.s_host_root.empty() && "/" != o_options.s_host_root) {
            list_argv.push_back("-o");
            list_argv.push_back("RootDir=" + o_options.s_host_root);
        }
        list_argv.push_back(is_install ? "install" : "remove");
        list_argv.push_back("-y");
        list_argv.push_back(o_action.s_target);
    } else if ("dnf" == o_action.s_provider) {
        list_argv.push_back("dnf");
        if (!o_options.s_host_root.empty() && "/" != o_options.s_host_root) {
            list_argv.push_back("--installroot=" + o_options.s_host_root);
        }
        list_argv.push_back(is_install ? "install" : "remove");
        list_argv.push_back("-y");
        list_argv.push_back(o_action.s_target);
    } else if ("pacman" == o_action.s_provider) {
        list_argv.push_back("pacman");
        if (!o_options.s_host_root.empty() && "/" != o_options.s_host_root) {
            list_argv.push_back("-r");
            list_argv.push_back(o_options.s_host_root);
        }
        list_argv.push_back(is_install ? "-S" : "-R");
        list_argv.push_back("--noconfirm");
        list_argv.push_back(o_action.s_target);
    } else if ("zypper" == o_action.s_provider) {
        list_argv.push_back("zypper");
        if (!o_options.s_host_root.empty() && "/" != o_options.s_host_root) {
            list_argv.push_back("--root");
            list_argv.push_back(o_options.s_host_root);
        }
        list_argv.push_back("--non-interactive");
        list_argv.push_back(is_install ? "install" : "remove");
        list_argv.push_back(o_action.s_target);
    } else {
        s_error = "unsupported package provider: " + o_action.s_provider;
        return false;
    }
    return run_argv_ok(list_argv, s_error);
}

bool execute_service(const action_o& o_action, std::string& s_error) {
    std::vector<std::string> list_argv = {"systemctl"};
    if ("user" == o_action.s_scope) {
        list_argv.push_back("--user");
    }
    std::string s_verb;
    if ("service-enable" == o_action.s_type) {
        s_verb = "enable";
    } else if ("service-disable" == o_action.s_type) {
        s_verb = "disable";
    } else if ("service-restart" == o_action.s_type) {
        s_verb = "restart";
    } else {
        s_error = "unsupported service action";
        return false;
    }
    list_argv.push_back(s_verb);
    list_argv.push_back("--now");
    list_argv.push_back(o_action.s_target);
    return run_argv_ok(list_argv, s_error);
}

bool execute_file_template(const action_o& o_action, const action_executor_options_o& o_options,
                           std::string& s_error) {
    if (o_action.s_target.empty()) {
        s_error = "file-template requires a target path";
        return false;
    }
    if (path_has_parent_reference(o_action.s_target)) {
        s_error = "file-template target contains parent traversal";
        return false;
    }
    std::string s_target = o_action.s_target;
    if (!o_options.s_host_root.empty() && "/" != o_options.s_host_root && '/' == s_target.front()) {
        s_target = join_root(o_options.s_host_root, s_target);
    } else if ('/' != s_target.front()) {
        s_target = join_root(o_options.s_host_root, s_target);
    }
    if (!o_action.s_allowed_root.empty()) {
        std::string s_allowed = o_action.s_allowed_root;
        if ('/' != s_allowed.front() && !o_options.s_host_root.empty() &&
            "/" != o_options.s_host_root) {
            s_allowed = join_root(o_options.s_host_root, s_allowed);
        }
        if (0 != s_target.compare(0, s_allowed.size(), s_allowed)) {
            s_error = "file-template target is outside allowed root";
            return false;
        }
    }
    if (has_symlink_component(s_target, s_error)) {
        return false;
    }
    if (file_system_exists(s_target)) {
        const file_read_result_o o_existing = file_system_read_text(s_target);
        if (o_existing.is_ok && o_existing.s_content == o_action.s_content) {
            return true;
        }
        if (!o_action.is_replace) {
            s_error = "file-template target exists with different content";
            return false;
        }
    }
    unsigned int u_mode = o_action.is_secret_bearing ? 0600 : o_action.u_mode;
    if (0 == u_mode) {
        u_mode = 0644;
    }
    if (o_action.is_secret_bearing) {
        u_mode = 0600;
    }
    const file_write_result_o o_write =
        file_system_write_text_atomic(s_target, o_action.s_content, u_mode);
    if (!o_write.is_ok) {
        s_error = "file-template write failed: " + o_write.error.message();
        return false;
    }
    return true;
}

} // namespace

action_executor_result_o action_executor_run(const action_o& o_action, bool is_dry_run) {
    action_executor_options_o o_options;
    o_options.is_dry_run = is_dry_run;
    return action_executor_run_with_options(o_action, o_options);
}

action_executor_result_o
action_executor_run_with_options(const action_o& o_action,
                                 const action_executor_options_o& o_options) {
    action_executor_result_o o_result;
    if (!action_is_known_type(o_action.s_type)) {
        o_result.is_ok = false;
        o_result.s_message = "unsupported action type: " + o_action.s_type;
        return o_result;
    }
    if (o_options.is_dry_run) {
        o_result.is_ok = true;
        o_result.s_message = "dry-run: " + o_action.s_type + " " + o_action.s_target;
        return o_result;
    }
    if ("manual" == o_action.s_type) {
        o_result.is_ok = false;
        o_result.s_message = "manual step requires owner action";
        return o_result;
    }
    if ("setting" == o_action.s_type) {
        o_result.is_ok = false;
        o_result.s_message = "setting action is not implemented in M4";
        return o_result;
    }
    std::string s_error;
    bool is_ok = false;
    if ("package-install" == o_action.s_type || "package-remove" == o_action.s_type) {
        is_ok = execute_package(o_action, o_options, s_error);
    } else if ("service-enable" == o_action.s_type || "service-disable" == o_action.s_type ||
               "service-restart" == o_action.s_type) {
        is_ok = execute_service(o_action, s_error);
    } else if ("file-template" == o_action.s_type) {
        is_ok = execute_file_template(o_action, o_options, s_error);
    } else {
        s_error = "unsupported action type: " + o_action.s_type;
    }
    o_result.is_ok = is_ok;
    o_result.s_message = is_ok ? "applied: " + o_action.s_type + " " + o_action.s_target : s_error;
    return o_result;
}

} // namespace intent
