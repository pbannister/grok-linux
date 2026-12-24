#include "cli/intent_cli.h"

#include "apply/intent_apply.h"
#include "apply/intent_report.h"
#include "check/intent_check.h"
#include "core/intent_manifest.h"
#include "core/intent_result.h"
#include "core/intent_schema.h"
#include "core/intent_version.h"
#include "discover/discovery_engine.h"
#include "plan/intent_plan.h"
#include "plan/provider_catalog.h"
#include "util/clock.h"
#include "util/file_system.h"
#include "util/json.h"

#include <iostream>
#include <string>

namespace intent {

namespace {

const char* const A_USAGE = "Usage: intent <command> [options]\n"
                            "\n"
                            "Commands:\n"
                            "  discover    Propose intents from the host (read-only).\n"
                            "  validate    Validate an intent manifest.\n"
                            "  plan        Resolve providers into a plan.\n"
                            "  check       Run acceptance probes against the manifest.\n"
                            "  apply       Apply a plan (dry-run in this milestone).\n"
                            "\n"
                            "Options:\n"
                            "  --help, -h       Show this help.\n"
                            "  --version, -V    Show the tool version.\n";

const char* const A_DISCOVER_USAGE =
    "Usage: intent discover [--root PATH] [--format text|json] [--json] [--output FILE]\n"
    "\n"
    "Options:\n"
    "  --root PATH       Host root to inspect (default: /).\n"
    "  --format FORMAT   Output format: text or json.\n"
    "  --json            Alias for --format json.\n"
    "  --output FILE     Write the sanitized proposal to FILE.\n"
    "  --help, -h        Show this help.\n";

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

std::string proposal_to_text(const json_value_o& o_proposal) {
    std::string s_output = "discovery proposal\n";
    const json_value_o* p_intents = json_object_get(o_proposal, "intents");
    if (nullptr != p_intents && json_value_o::kind_e::array_value == p_intents->kind &&
        p_intents->array_data) {
        for (const json_value_o& o_intent : p_intents->array_data->items) {
            const json_value_o* p_id = json_object_get(o_intent, "id");
            const json_value_o* p_title = json_object_get(o_intent, "title");
            const json_value_o* p_confidence = json_object_get(o_intent, "confidence");
            if (nullptr != p_id && json_value_o::kind_e::string_value == p_id->kind) {
                s_output += "intent " + p_id->string_data;
                if (nullptr != p_confidence &&
                    json_value_o::kind_e::string_value == p_confidence->kind) {
                    s_output += " (" + p_confidence->string_data + ")";
                }
                if (nullptr != p_title && json_value_o::kind_e::string_value == p_title->kind) {
                    s_output += ": " + p_title->string_data;
                }
                s_output += "\n";
            }
        }
    }
    const json_value_o* p_residue = json_object_get(o_proposal, "residue");
    if (nullptr != p_residue && json_value_o::kind_e::array_value == p_residue->kind &&
        p_residue->array_data) {
        for (const json_value_o& o_entry : p_residue->array_data->items) {
            const json_value_o* p_id = json_object_get(o_entry, "id");
            if (nullptr != p_id && json_value_o::kind_e::string_value == p_id->kind) {
                s_output += "residue " + p_id->string_data + "\n";
            }
        }
    }
    return s_output;
}

int run_discover(int i_argument_count, char** p_arguments) {
    std::string s_root = "/";
    std::string s_format = "text";
    std::string s_output_path;
    for (int i_index = 2; i_index < i_argument_count; ++i_index) {
        const std::string s_argument = p_arguments[i_index];
        if ("--root" == s_argument || "--format" == s_argument || "--output" == s_argument) {
            if (i_argument_count <= i_index + 1) {
                std::cerr << "intent: " << s_argument << " requires a value\n";
                return 2;
            }
            ++i_index;
            if ("--root" == s_argument) {
                s_root = p_arguments[i_index];
            } else if ("--format" == s_argument) {
                s_format = p_arguments[i_index];
            } else {
                s_output_path = p_arguments[i_index];
            }
            continue;
        }
        if ("--json" == s_argument) {
            s_format = "json";
            continue;
        }
        if ("--interactive" == s_argument) {
            continue;
        }
        if ("--help" == s_argument || "-h" == s_argument) {
            std::cout << A_DISCOVER_USAGE;
            return 0;
        }
        std::cerr << "intent: unsupported discover option: " << s_argument << "\n";
        return 2;
    }
    if ("text" != s_format && "json" != s_format) {
        std::cerr << "intent: --format must be text or json\n";
        return 2;
    }
    const intent_discovery_result_o o_result = intent_discovery_run(s_root);
    if (!o_result.is_ok) {
        std::cerr << "intent: discovery failed: " << o_result.s_error << "\n";
        return 2;
    }
    const std::string s_content = "json" == s_format ? json_write_compact(o_result.proposal)
                                                     : proposal_to_text(o_result.proposal);
    if (!s_output_path.empty()) {
        const file_write_result_o o_write =
            file_system_write_text_atomic(s_output_path, s_content, 0600);
        if (!o_write.is_ok) {
            std::cerr << "intent: cannot write output: " << o_write.error.message() << "\n";
            return 2;
        }
        std::cout << "discovery proposal written: " << s_output_path << "\n";
        return 0;
    }
    std::cout << s_content << "\n";
    return 0;
}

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

bool load_provider_catalog_id(const std::string& s_path, std::string& s_catalog_id,
                              std::string& s_error) {
    provider_catalog_o o_catalog;
    std::string s_checksum;
    std::vector<intent_error_o> list_errors;
    if (!provider_catalog_load_file(s_path, o_catalog, s_checksum, list_errors)) {
        s_error =
            list_errors.empty() ? "provider catalog load failed" : list_errors.front().s_message;
        return false;
    }
    s_catalog_id = o_catalog.s_namespace + "/" + o_catalog.s_version;
    return true;
}

int run_validate(int i_argument_count, char** p_arguments) {
    std::string s_manifest_path = intent_manifest_default_path();
    std::string s_provider_catalog_path;
    bool is_json = false;
    for (int i_index = 2; i_index < i_argument_count; ++i_index) {
        const std::string s_argument = p_arguments[i_index];
        if ("--manifest" == s_argument || "--provider-catalog" == s_argument) {
            if (i_argument_count <= i_index + 1) {
                std::cerr << "intent: " << s_argument << " requires a path\n";
                return 2;
            }
            ++i_index;
            if ("--manifest" == s_argument) {
                s_manifest_path = p_arguments[i_index];
            } else {
                s_provider_catalog_path = p_arguments[i_index];
            }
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
    std::string s_provider_catalog_id;
    if (!s_provider_catalog_path.empty()) {
        std::string s_error;
        if (!load_provider_catalog_id(s_provider_catalog_path, s_provider_catalog_id, s_error)) {
            std::cerr << "intent: provider catalog: " << s_error << "\n";
            return 2;
        }
    }
    const intent_validate_result_o o_result =
        intent_validate_file(s_manifest_path, s_provider_catalog_id);
    if (!o_result.is_ok) {
        if (is_json) {
            print_validation_json(s_manifest_path, o_result);
        } else {
            for (const intent_error_o& o_error : o_result.list_errors) {
                std::cerr << "intent: " << intent_error_kind_name(o_error.kind) << ": "
                          << o_error.s_message << "\n";
            }
        }
        return 2;
    }
    if (is_json) {
        print_validation_json(s_manifest_path, o_result);
    } else {
        std::cout << "manifest valid: " << s_manifest_path << "\n";
    }
    return 0;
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
    std::string s_host_root = "/";
    std::string s_provider_catalog_path;
    bool is_json = false;
    for (int i_index = 2; i_index < i_argument_count; ++i_index) {
        const std::string s_argument = p_arguments[i_index];
        if ("--manifest" == s_argument || "--distro" == s_argument || "--root" == s_argument ||
            "--provider-catalog" == s_argument) {
            if (i_argument_count <= i_index + 1) {
                std::cerr << "intent: " << s_argument << " requires a value\n";
                return 2;
            }
            ++i_index;
            if ("--manifest" == s_argument) {
                s_manifest_path = p_arguments[i_index];
            } else if ("--distro" == s_argument) {
                s_distro = p_arguments[i_index];
            } else if ("--root" == s_argument) {
                s_host_root = p_arguments[i_index];
            } else {
                s_provider_catalog_path = p_arguments[i_index];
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
    std::string s_provider_catalog_id;
    if (!s_provider_catalog_path.empty()) {
        std::string s_error;
        if (!load_provider_catalog_id(s_provider_catalog_path, s_provider_catalog_id, s_error)) {
            std::cerr << "intent: provider catalog: " << s_error << "\n";
            return 2;
        }
    }
    const intent_validate_result_o o_valid =
        intent_validate_file(s_manifest_path, s_provider_catalog_id);
    if (!o_valid.is_ok) {
        print_manifest_errors(o_valid);
        return 2;
    }
    if ("auto" == s_distro) {
        s_distro = intent_plan_detect_distro(s_host_root);
    }
    intent_plan_options_o o_options;
    o_options.s_distro = s_distro;
    o_options.s_host_root = s_host_root;
    o_options.s_provider_catalog_path = s_provider_catalog_path;
    const intent_plan_result_o o_plan =
        intent_plan_build_with_options(o_valid.manifest, o_valid.s_checksum_sha256, o_options);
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
    std::string s_host_root = "/";
    std::string s_provider_catalog_path;
    bool is_dry_run = false;
    bool is_json = false;
    for (int i_index = 2; i_index < i_argument_count; ++i_index) {
        const std::string s_argument = p_arguments[i_index];
        if ("--manifest" == s_argument || "--distro" == s_argument || "--today" == s_argument ||
            "--root" == s_argument || "--provider-catalog" == s_argument) {
            if (i_argument_count <= i_index + 1) {
                std::cerr << "intent: " << s_argument << " requires a value\n";
                return 2;
            }
            ++i_index;
            if ("--manifest" == s_argument) {
                s_manifest_path = p_arguments[i_index];
            } else if ("--distro" == s_argument) {
                s_distro = p_arguments[i_index];
            } else if ("--today" == s_argument) {
                s_today = p_arguments[i_index];
            } else if ("--root" == s_argument) {
                s_host_root = p_arguments[i_index];
            } else {
                s_provider_catalog_path = p_arguments[i_index];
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
    std::string s_provider_catalog_id;
    if (!s_provider_catalog_path.empty()) {
        std::string s_error;
        if (!load_provider_catalog_id(s_provider_catalog_path, s_provider_catalog_id, s_error)) {
            std::cerr << "intent: provider catalog: " << s_error << "\n";
            return 2;
        }
    }
    const intent_validate_result_o o_valid =
        intent_validate_file(s_manifest_path, s_provider_catalog_id);
    if (!o_valid.is_ok) {
        print_manifest_errors(o_valid);
        return 2;
    }
    if ("auto" == s_distro) {
        s_distro = intent_plan_detect_distro(s_host_root);
    }
    intent_plan_options_o o_options;
    o_options.s_distro = s_distro;
    o_options.s_host_root = s_host_root;
    o_options.s_provider_catalog_path = s_provider_catalog_path;
    const intent_plan_result_o o_plan =
        intent_plan_build_with_options(o_valid.manifest, o_valid.s_checksum_sha256, o_options);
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
    if ("discover" == s_argument) {
        return run_discover(i_argument_count, p_arguments);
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
