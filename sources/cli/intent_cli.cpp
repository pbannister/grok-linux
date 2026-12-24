#include "cli/intent_cli.h"

#include "apply/intent_apply.h"
#include "apply/intent_report.h"
#include "check/intent_check.h"
#include "core/intent_manifest.h"
#include "core/intent_result.h"
#include "core/intent_schema.h"
#include "core/intent_version.h"
#include "plan/intent_plan.h"
#include "util/clock.h"
#include "util/json.h"

#include <iostream>
#include <string>

namespace intent {

namespace {

const char* const A_USAGE = "Usage: intent <command> [options]\n"
                            "\n"
                            "Commands:\n"
                            "  validate    Validate an intent manifest.\n"
                            "  plan        Resolve providers into a plan.\n"
                            "  check       Run acceptance probes against the manifest.\n"
                            "  apply       Apply a plan (dry-run in this milestone).\n"
                            "\n"
                            "Options:\n"
                            "  --help, -h       Show this help.\n"
                            "  --version, -V    Show the tool version.\n";

const char* const A_VALIDATE_USAGE = "Usage: intent validate [--manifest FILE] [--json]\n"
                                     "\n"
                                     "Options:\n"
                                     "  --manifest FILE   Manifest path (default: "
                                     "${XDG_CONFIG_HOME:-$HOME/.config}/intent/intent.json).\n"
                                     "  --json            Emit intent-validate/v1 JSON.\n"
                                     "  --help, -h        Show this help.\n";

const char* const A_PLAN_USAGE =
    "Usage: intent plan [--manifest FILE] [--distro auto|ubuntu|fedora] [--json]\n"
    "\n"
    "Options:\n"
    "  --manifest FILE   Manifest path.\n"
    "  --distro NAME     Target distribution (default: auto).\n"
    "  --json            Emit intent-plan/v1 JSON.\n";

const char* const A_CHECK_USAGE = "Usage: intent check [--manifest FILE] [--today DATE] [--json]\n"
                                  "\n"
                                  "Options:\n"
                                  "  --manifest FILE   Manifest path.\n"
                                  "  --today DATE      ISO date override for timestamps.\n"
                                  "  --json            Emit intent-check/v1 JSON.\n";

const char* const A_APPLY_USAGE = "Usage: intent apply [--manifest FILE] [--distro "
                                  "auto|ubuntu|fedora] [--today DATE] --dry-run [--json]\n"
                                  "\n"
                                  "Options:\n"
                                  "  --manifest FILE   Manifest path.\n"
                                  "  --distro NAME     Target distribution (default: auto).\n"
                                  "  --today DATE      ISO date override.\n"
                                  "  --dry-run         Print the plan and change nothing.\n"
                                  "  --json            Emit intent-report/v1 JSON.\n";

void print_validation_json(const std::string& s_manifest_path,
                           const intent_validate_result_o& o_result) {
    json_value_o o_output = json_make_object();
    json_object_set(o_output, "schema", json_make_string("intent-validate/v1"));
    json_object_set(o_output, "valid", json_make_bool(o_result.is_ok));
    json_object_set(o_output, "manifest", json_make_string(s_manifest_path));
    json_object_set(o_output, "checksum", json_make_string(o_result.s_checksum_sha256));
    json_value_o o_errors = json_make_array();
    for (const intent_error_o& o_error : o_result.list_errors) {
        json_value_o o_entry = json_make_object();
        json_object_set(o_entry, "kind", json_make_string(intent_error_kind_name(o_error.kind)));
        json_object_set(o_entry, "message", json_make_string(o_error.s_message));
        json_array_push(o_errors, std::move(o_entry));
    }
    json_object_set(o_output, "errors", std::move(o_errors));
    std::cout << json_write_compact(o_output) << "\n";
}

int run_validate(int i_argument_count, char** p_arguments) {
    std::string s_manifest_path = intent_manifest_default_path();
    bool is_json = false;
    for (int i_index = 2; i_index < i_argument_count; ++i_index) {
        const std::string s_argument = p_arguments[i_index];
        if ("--manifest" == s_argument) {
            if (i_argument_count <= i_index + 1) {
                std::cerr << "intent: --manifest requires a path\n";
                return 2;
            }
            ++i_index;
            s_manifest_path = p_arguments[i_index];
            continue;
        }
        if ("--json" == s_argument) {
            is_json = true;
            continue;
        }
        if ("--help" == s_argument || "-h" == s_argument) {
            std::cout << A_VALIDATE_USAGE;
            return 0;
        }
        std::cerr << "intent: unsupported validate option: " << s_argument << "\n";
        return 2;
    }
    const intent_validate_result_o o_result = intent_validate_file(s_manifest_path);
    if (is_json) {
        print_validation_json(s_manifest_path, o_result);
    } else if (o_result.is_ok) {
        std::cout << "manifest valid: " << s_manifest_path << "\n";
    } else {
        for (const intent_error_o& o_error : o_result.list_errors) {
            std::cerr << "intent: " << intent_error_kind_name(o_error.kind) << ": "
                      << o_error.s_message << "\n";
        }
    }
    return o_result.is_ok ? 0 : 2;
}

void print_manifest_errors(const intent_validate_result_o& o_result) {
    for (const intent_error_o& o_error : o_result.list_errors) {
        std::cerr << "intent: " << intent_error_kind_name(o_error.kind) << ": " << o_error.s_message
                  << "\n";
    }
}

int run_plan(int i_argument_count, char** p_arguments) {
    std::string s_manifest_path = intent_manifest_default_path();
    std::string s_distro = "auto";
    bool is_json = false;
    for (int i_index = 2; i_index < i_argument_count; ++i_index) {
        const std::string s_argument = p_arguments[i_index];
        if ("--manifest" == s_argument || "--distro" == s_argument) {
            if (i_argument_count <= i_index + 1) {
                std::cerr << "intent: " << s_argument << " requires a value\n";
                return 2;
            }
            ++i_index;
            if ("--manifest" == s_argument) {
                s_manifest_path = p_arguments[i_index];
            } else {
                s_distro = p_arguments[i_index];
            }
            continue;
        }
        if ("--json" == s_argument) {
            is_json = true;
            continue;
        }
        if ("--help" == s_argument || "-h" == s_argument) {
            std::cout << A_PLAN_USAGE;
            return 0;
        }
        std::cerr << "intent: unsupported plan option: " << s_argument << "\n";
        return 2;
    }
    const intent_validate_result_o o_valid = intent_validate_file(s_manifest_path);
    if (!o_valid.is_ok) {
        print_manifest_errors(o_valid);
        return 2;
    }
    if ("auto" == s_distro) {
        s_distro = intent_plan_detect_distro();
    }
    const intent_plan_result_o o_plan =
        intent_plan_build(o_valid.manifest, o_valid.s_checksum_sha256, s_distro);
    if (!o_plan.is_ok) {
        std::cerr << "intent: plan failed: " << o_plan.s_error << "\n";
        return 2;
    }
    if (is_json) {
        std::cout << json_write_compact(o_plan.plan) << "\n";
    } else {
        std::cout << "plan " << s_distro << ": " << o_plan.list_actions.size() << " action(s)\n";
        for (const action_o& o_action : o_plan.list_actions) {
            std::cout << "  " << o_action.s_id << ": " << o_action.s_type << " "
                      << o_action.s_target << " (" << o_action.s_provider << ")"
                      << (o_action.is_already_satisfied ? " [satisfied]" : "") << "\n";
        }
        if (o_plan.has_gaps) {
            std::cerr << "intent: plan has unsupported gaps\n";
        }
    }
    return o_plan.has_gaps ? 3 : 0;
}

int parse_today(const std::string& s_today, std::string& s_error) {
    if (s_today.empty()) {
        return 0;
    }
    if (!clock_utc_is_valid_date(s_today)) {
        s_error = "--today must be an ISO date: " + s_today;
        return 2;
    }
    return 0;
}

int run_check(int i_argument_count, char** p_arguments) {
    std::string s_manifest_path = intent_manifest_default_path();
    std::string s_today;
    bool is_json = false;
    for (int i_index = 2; i_index < i_argument_count; ++i_index) {
        const std::string s_argument = p_arguments[i_index];
        if ("--manifest" == s_argument || "--today" == s_argument) {
            if (i_argument_count <= i_index + 1) {
                std::cerr << "intent: " << s_argument << " requires a value\n";
                return 2;
            }
            ++i_index;
            if ("--manifest" == s_argument) {
                s_manifest_path = p_arguments[i_index];
            } else {
                s_today = p_arguments[i_index];
            }
            continue;
        }
        if ("--json" == s_argument) {
            is_json = true;
            continue;
        }
        if ("--help" == s_argument || "-h" == s_argument) {
            std::cout << A_CHECK_USAGE;
            return 0;
        }
        std::cerr << "intent: unsupported check option: " << s_argument << "\n";
        return 2;
    }
    std::string s_error;
    if (0 != parse_today(s_today, s_error)) {
        std::cerr << "intent: " << s_error << "\n";
        return 2;
    }
    const intent_validate_result_o o_valid = intent_validate_file(s_manifest_path);
    if (!o_valid.is_ok) {
        print_manifest_errors(o_valid);
        return 2;
    }
    const intent_check_result_o o_check =
        intent_check_run(o_valid.manifest, o_valid.s_checksum_sha256, s_today);
    if (is_json) {
        std::cout << json_write_compact(o_check.report) << "\n";
    } else {
        std::cout << "check status: " << o_check.s_status << "\n";
    }
    return o_check.is_ok ? 0 : 1;
}

int run_apply(int i_argument_count, char** p_arguments) {
    std::string s_manifest_path = intent_manifest_default_path();
    std::string s_distro = "auto";
    std::string s_today;
    bool is_dry_run = false;
    bool is_json = false;
    for (int i_index = 2; i_index < i_argument_count; ++i_index) {
        const std::string s_argument = p_arguments[i_index];
        if ("--manifest" == s_argument || "--distro" == s_argument || "--today" == s_argument) {
            if (i_argument_count <= i_index + 1) {
                std::cerr << "intent: " << s_argument << " requires a value\n";
                return 2;
            }
            ++i_index;
            if ("--manifest" == s_argument) {
                s_manifest_path = p_arguments[i_index];
            } else if ("--distro" == s_argument) {
                s_distro = p_arguments[i_index];
            } else {
                s_today = p_arguments[i_index];
            }
            continue;
        }
        if ("--dry-run" == s_argument) {
            is_dry_run = true;
            continue;
        }
        if ("--json" == s_argument) {
            is_json = true;
            continue;
        }
        if ("--help" == s_argument || "-h" == s_argument) {
            std::cout << A_APPLY_USAGE;
            return 0;
        }
        std::cerr << "intent: unsupported apply option: " << s_argument << "\n";
        return 2;
    }
    std::string s_error;
    if (0 != parse_today(s_today, s_error)) {
        std::cerr << "intent: " << s_error << "\n";
        return 2;
    }
    if (!is_dry_run) {
        std::cerr << "intent: mutation requires later milestones; use --dry-run\n";
        return 2;
    }
    const intent_validate_result_o o_valid = intent_validate_file(s_manifest_path);
    if (!o_valid.is_ok) {
        print_manifest_errors(o_valid);
        return 2;
    }
    if ("auto" == s_distro) {
        s_distro = intent_plan_detect_distro();
    }
    const intent_plan_result_o o_plan =
        intent_plan_build(o_valid.manifest, o_valid.s_checksum_sha256, s_distro);
    if (!o_plan.is_ok) {
        std::cerr << "intent: plan failed: " << o_plan.s_error << "\n";
        return 2;
    }
    const intent_apply_result_o o_apply = intent_apply_dry_run(
        o_valid.manifest, o_valid.s_checksum_sha256, o_plan.s_plan_digest, o_plan.list_actions);
    if (!o_apply.is_ok) {
        std::cerr << "intent: apply failed: " << o_apply.s_error << "\n";
        return 2;
    }
    if (is_json) {
        std::cout << json_write_compact(intent_report_to_json(o_apply.report)) << "\n";
    } else {
        std::cout << "dry-run: " << o_apply.report.list_actions.size() << " action(s)\n";
    }
    return o_plan.has_gaps ? 3 : 0;
}

} // namespace

int intent_cli_run(int i_argument_count, char** p_arguments) {
    if (1 == i_argument_count) {
        std::cerr << A_USAGE;
        return 2;
    }
    const std::string s_argument = p_arguments[1];
    if ("--version" == s_argument || "-V" == s_argument) {
        std::cout << "intent " << intent_version_string() << "\n";
        return 0;
    }
    if ("--help" == s_argument || "-h" == s_argument) {
        std::cout << A_USAGE;
        return 0;
    }
    if ("validate" == s_argument) {
        return run_validate(i_argument_count, p_arguments);
    }
    if ("plan" == s_argument) {
        return run_plan(i_argument_count, p_arguments);
    }
    if ("check" == s_argument) {
        return run_check(i_argument_count, p_arguments);
    }
    if ("apply" == s_argument) {
        return run_apply(i_argument_count, p_arguments);
    }
    std::cerr << "intent: unsupported command or option: " << s_argument << "\n";
    std::cerr << A_USAGE;
    return 2;
}

} // namespace intent
