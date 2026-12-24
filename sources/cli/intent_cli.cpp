#include "cli/intent_cli.h"

#include "apply/intent_apply.h"
#include "apply/intent_report.h"
#include "apply/intent_secrets.h"
#include "check/constraint_check.h"
#include "check/intent_check.h"
#include "check/intent_diff.h"
#include "core/intent_bundle.h"
#include "core/intent_exchange.h"
#include "core/intent_manifest.h"
#include "core/intent_result.h"
#include "core/intent_schema.h"
#include "core/intent_version.h"
#include "discover/discovery_engine.h"
#include "plan/intent_plan.h"
#include "plan/provider_catalog.h"
#include "util/checksum.h"
#include "util/clock.h"
#include "util/file_system.h"
#include "util/json.h"

#include <algorithm>
#include <iostream>
#include <map>
#include <set>
#include <string>
#include <unistd.h>
#include <vector>

namespace intent {

namespace {

const char* const A_USAGE = "Usage: linux-engram <command> [options]\n"
                            "\n"
                            "Commands:\n"
                            "  discover    Propose intents from the host (read-only).\n"
                            "  validate    Validate an intent manifest.\n"
                            "  export      Export the approved manifest and checksum.\n"
                            "  import      Import and validate an exported manifest.\n"
                            "  plan        Resolve providers into a plan.\n"
                            "  check       Run acceptance probes against the manifest.\n"
                            "  diff        Compare live state with the approved intent.\n"
                            "  apply       Apply a plan or preview it with --dry-run.\n"
                            "  compose     Compose selected abilities from source engrams.\n"
                            "  secrets     Manage the plaintext secrets file.\n"
                            "\n"
                            "Options:\n"
                            "  --help, -h       Show this help.\n"
                            "  --version, -V    Show the tool version.\n";

const char* const A_DISCOVER_USAGE =
    "Usage: linux-engram discover [--root PATH] [--format text|json] [--json] [--output FILE]\n"
    "\n"
    "Options:\n"
    "  --root PATH       Host root to inspect (default: /).\n"
    "  --format FORMAT   Output format: text or json.\n"
    "  --json            Alias for --format json.\n"
    "  --output FILE     Write the sanitized proposal to FILE.\n"
    "  --help, -h        Show this help.\n";

const char* const A_VALIDATE_USAGE =
    "Usage: linux-engram validate [--manifest FILE] [--provider-catalog FILE] [--json]\n"
    "\n"
    "Options:\n"
    "  --manifest FILE        Manifest path.\n"
    "  --provider-catalog FILE  Validate against a provider catalog override.\n"
    "  --json                 Emit intent-validate/v1 JSON.\n"
    "  --help, -h             Show this help.\n";

const char* const A_EXPORT_USAGE =
    "Usage: linux-engram export [--manifest FILE] [--output FILE] [--checksum FILE]\n"
    "                     [--offline-bundle FILE] [--provider-catalog FILE]\n"
    "\n"
    "Options:\n"
    "  --manifest FILE          Manifest path.\n"
    "  --output FILE            Manifest output path.\n"
    "  --checksum FILE          Checksum sidecar output path.\n"
    "  --offline-bundle FILE    Write an intent-bundle/v1 JSON manifest.\n"
    "  --provider-catalog FILE  Provider catalog override.\n";

const char* const A_IMPORT_USAGE =
    "Usage: linux-engram import [--input FILE] [--checksum FILE] [--output FILE]\n"
    "                     [--provider-catalog FILE] [--json]\n"
    "\n"
    "Options:\n"
    "  --input FILE             Manifest input path.\n"
    "  --checksum FILE          Checksum sidecar path.\n"
    "  --output FILE            Write validated manifest to FILE.\n"
    "  --provider-catalog FILE  Provider catalog override.\n"
    "  --json                   Emit intent-import/v1 JSON.\n";

const char* const A_DIFF_USAGE =
    "Usage: linux-engram diff [--manifest FILE] [--root PATH] [--today DATE] [--json]\n"
    "\n"
    "Options:\n"
    "  --manifest FILE   Manifest path.\n"
    "  --root PATH       Host root for probes.\n"
    "  --today DATE      ISO date override.\n"
    "  --json            Emit intent-diff/v1 JSON.\n";

const char* const A_PLAN_USAGE =
    "Usage: linux-engram plan [--manifest FILE] [--distro auto|DISTRO] [--root PATH]\n"
    "                   [--provider-catalog FILE] [--today DATE] [--json]\n"
    "\n"
    "Options:\n"
    "  --manifest FILE          Manifest path.\n"
    "  --distro NAME            Target distribution: auto, ubuntu, fedora, arch, opensuse, or "
    "omarchy.\n"
    "  --root PATH              Host root for hardware and constraint checks.\n"
    "  --provider-catalog FILE  Provider catalog override.\n"
    "  --today DATE             ISO date override.\n"
    "  --json                   Emit intent-plan/v1 JSON.\n";

const char* const A_CHECK_USAGE =
    "Usage: linux-engram check [--manifest FILE] [--root PATH] [--today DATE] [--json]\n"
    "\n"
    "Options:\n"
    "  --manifest FILE   Manifest path.\n"
    "  --root PATH       Host root for probes.\n"
    "  --today DATE      ISO date override for timestamps and expiry.\n"
    "  --json            Emit intent-check/v1 JSON.\n";

const char* const A_APPLY_USAGE =
    "Usage: linux-engram apply [--manifest FILE] [--plan FILE] [--distro auto|DISTRO]\n"
    "                    [--root PATH] [--provider-catalog FILE] [--today DATE]\n"
    "                    [--dry-run] [--yes] [--secrets-file PATH] [--report FILE]\n"
    "                    [--resume REPORT] [--json]\n"
    "\n"
    "Options:\n"
    "  --manifest FILE          Manifest path.\n"
    "  --plan FILE              Reviewed intent-plan/v1 manifest to verify before apply.\n"
    "  --distro NAME            Target distribution: auto, ubuntu, fedora, arch, opensuse, or "
    "omarchy.\n"
    "  --root PATH              Host root for preflight and actions.\n"
    "  --provider-catalog FILE  Provider catalog override.\n"
    "  --today DATE             ISO date override.\n"
    "  --dry-run                Print the plan and change nothing.\n"
    "  --yes                    Confirm unattended apply.\n"
    "  --secrets-file PATH      Plaintext secrets file.\n"
    "  --report FILE            Write intent-report/v1 to FILE.\n"
    "  --resume REPORT          Resume from a previous apply report.\n"
    "  --json                   Emit intent-report/v1 JSON.\n";

const char* const A_COMPOSE_USAGE =
    "Usage: linux-engram compose --source FILE --source FILE --selection FILE\n"
    "                           [--output FILE] [--json]\n"
    "\n"
    "Options:\n"
    "  --source FILE      Source manifest (repeat for each source).\n"
    "  --selection FILE   intent-selection/v1 selection and conflict decisions.\n"
    "  --output FILE      Write the composed draft manifest to FILE.\n"
    "  --json             Emit intent-compose/v1 JSON.\n";

const char* const A_SECRETS_USAGE =
    "Usage: linux-engram secrets template|check|set [options]\n"
    "\n"
    "Options:\n"
    "  --manifest FILE          Manifest path.\n"
    "  --secrets-file PATH      Secrets file path.\n"
    "  --output FILE            Template output path.\n"
    "  --allow-insecure-permissions  Allow media without Unix permissions.\n"
    "  --json                   Emit intent-secrets-report/v1 JSON.\n";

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
                std::cerr << "linux-engram: " << s_argument << " requires a value\n";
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
        std::cerr << "linux-engram: unsupported discover option: " << s_argument << "\n";
        return 2;
    }
    if ("text" != s_format && "json" != s_format) {
        std::cerr << "linux-engram: --format must be text or json\n";
        return 2;
    }
    const intent_discovery_result_o o_result = intent_discovery_run(s_root);
    if (!o_result.is_ok) {
        std::cerr << "linux-engram: discovery failed: " << o_result.s_error << "\n";
        return 2;
    }
    const std::string s_content = "json" == s_format ? json_write_compact(o_result.proposal)
                                                     : proposal_to_text(o_result.proposal);
    if (!s_output_path.empty()) {
        const file_write_result_o o_write =
            file_system_write_text_atomic(s_output_path, s_content, 0600);
        if (!o_write.is_ok) {
            std::cerr << "linux-engram: cannot write output: " << o_write.error.message() << "\n";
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
                std::cerr << "linux-engram: " << s_argument << " requires a path\n";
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
        std::cerr << "linux-engram: unsupported validate option: " << s_argument << "\n";
        return 2;
    }
    std::string s_provider_catalog_id;
    if (!s_provider_catalog_path.empty()) {
        std::string s_error;
        if (!load_provider_catalog_id(s_provider_catalog_path, s_provider_catalog_id, s_error)) {
            std::cerr << "linux-engram: provider catalog: " << s_error << "\n";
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
                std::cerr << "linux-engram: " << intent_error_kind_name(o_error.kind) << ": "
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
        std::cerr << "linux-engram: " << intent_error_kind_name(o_error.kind) << ": " << o_error.s_message
                  << "\n";
    }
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

bool preflight_constraints_and_secrets(const intent_manifest_o& o_manifest,
                                       const std::string& s_today, const std::string& s_host_root,
                                       const std::string& s_secrets_file,
                                       bool is_allow_insecure_secrets, bool is_check_secrets,
                                       std::string& s_error) {
    const constraint_eval_o o_constraints =
        constraint_check_evaluate(o_manifest, s_today, s_host_root);
    if (!o_constraints.is_ok) {
        for (const constraint_result_o& o_result : o_constraints.list_results) {
            if ("FAIL" == o_result.s_status) {
                s_error = o_result.s_evidence;
                return false;
            }
        }
        s_error = "required constraint check failed";
        return false;
    }
    if (!is_check_secrets) {
        return true;
    }
    bool has_required = false;
    for (const intent_secret_o& o_secret : o_manifest.list_secrets) {
        if (o_secret.is_required) {
            has_required = true;
            break;
        }
    }
    if (has_required || !s_secrets_file.empty()) {
        if (s_secrets_file.empty()) {
            s_error = "required secrets file not provided";
            return false;
        }
        const intent_secrets_result_o o_secrets =
            intent_secrets_check_file(s_secrets_file, o_manifest, is_allow_insecure_secrets);
        if (!o_secrets.is_valid) {
            s_error = "secrets check failed";
            return false;
        }
    }
    return true;
}

int run_plan(int i_argument_count, char** p_arguments) {
    std::string s_manifest_path = intent_manifest_default_path();
    std::string s_distro = "auto";
    std::string s_today;
    std::string s_host_root = "/";
    std::string s_provider_catalog_path;
    bool is_json = false;
    for (int i_index = 2; i_index < i_argument_count; ++i_index) {
        const std::string s_argument = p_arguments[i_index];
        if ("--manifest" == s_argument || "--distro" == s_argument || "--root" == s_argument ||
            "--provider-catalog" == s_argument || "--today" == s_argument) {
            if (i_argument_count <= i_index + 1) {
                std::cerr << "linux-engram: " << s_argument << " requires a value\n";
                return 2;
            }
            ++i_index;
            if ("--manifest" == s_argument) {
                s_manifest_path = p_arguments[i_index];
            } else if ("--distro" == s_argument) {
                s_distro = p_arguments[i_index];
            } else if ("--root" == s_argument) {
                s_host_root = p_arguments[i_index];
            } else if ("--today" == s_argument) {
                s_today = p_arguments[i_index];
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
        std::cerr << "linux-engram: unsupported plan option: " << s_argument << "\n";
        return 2;
    }
    std::string s_error;
    if (0 != parse_today(s_today, s_error)) {
        std::cerr << "linux-engram: " << s_error << "\n";
        return 2;
    }
    std::string s_provider_catalog_id;
    if (!s_provider_catalog_path.empty()) {
        if (!load_provider_catalog_id(s_provider_catalog_path, s_provider_catalog_id, s_error)) {
            std::cerr << "linux-engram: provider catalog: " << s_error << "\n";
            return 2;
        }
    }
    const intent_validate_result_o o_valid =
        intent_validate_file(s_manifest_path, s_provider_catalog_id);
    if (!o_valid.is_ok) {
        print_manifest_errors(o_valid);
        return 2;
    }
    if (!preflight_constraints_and_secrets(o_valid.manifest, s_today, s_host_root, "", false, false,
                                           s_error)) {
        std::cerr << "linux-engram: preflight failed: " << s_error << "\n";
        return 1;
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
        std::cerr << "linux-engram: plan failed: " << o_plan.s_error << "\n";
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
            std::cerr << "linux-engram: plan has unsupported gaps\n";
        }
    }
    return o_plan.has_gaps ? 3 : 0;
}

int run_check(int i_argument_count, char** p_arguments) {
    std::string s_manifest_path = intent_manifest_default_path();
    std::string s_today;
    std::string s_host_root = "/";
    bool is_json = false;
    for (int i_index = 2; i_index < i_argument_count; ++i_index) {
        const std::string s_argument = p_arguments[i_index];
        if ("--manifest" == s_argument || "--today" == s_argument || "--root" == s_argument) {
            if (i_argument_count <= i_index + 1) {
                std::cerr << "linux-engram: " << s_argument << " requires a value\n";
                return 2;
            }
            ++i_index;
            if ("--manifest" == s_argument) {
                s_manifest_path = p_arguments[i_index];
            } else if ("--root" == s_argument) {
                s_host_root = p_arguments[i_index];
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
        std::cerr << "linux-engram: unsupported check option: " << s_argument << "\n";
        return 2;
    }
    std::string s_error;
    if (0 != parse_today(s_today, s_error)) {
        std::cerr << "linux-engram: " << s_error << "\n";
        return 2;
    }
    const intent_validate_result_o o_valid = intent_validate_file(s_manifest_path);
    if (!o_valid.is_ok) {
        print_manifest_errors(o_valid);
        return 2;
    }
    const intent_check_result_o o_check =
        intent_check_run(o_valid.manifest, o_valid.s_checksum_sha256, s_today, s_host_root);
    if (is_json) {
        std::cout << json_write_compact(o_check.report) << "\n";
    } else {
        std::cout << "check status: " << o_check.s_status << "\n";
    }
    return o_check.is_ok ? 0 : 1;
}

bool verify_reviewed_plan(const std::string& s_path, const std::string& s_current_digest,
                          std::string& s_error) {
    const file_read_result_o o_read = file_system_read_text(s_path);
    if (!o_read.is_ok) {
        s_error = "cannot read reviewed plan: " + s_path;
        return false;
    }
    const json_parse_result_o o_parse = json_parse(o_read.s_content);
    if (!o_parse.is_ok) {
        s_error = "malformed reviewed plan JSON: " + o_parse.s_error;
        return false;
    }
    if (json_value_o::kind_e::object_value != o_parse.value.kind || !o_parse.value.object_data) {
        s_error = "reviewed plan must be a JSON object";
        return false;
    }
    const json_value_o* p_schema = json_object_get(o_parse.value, "schema");
    if (nullptr == p_schema || json_value_o::kind_e::string_value != p_schema->kind ||
        "intent-plan/v1" != p_schema->string_data) {
        s_error = "reviewed plan is not an intent-plan/v1 document";
        return false;
    }
    const json_value_o* p_digest = json_object_get(o_parse.value, "plan_digest");
    if (nullptr == p_digest || json_value_o::kind_e::string_value != p_digest->kind ||
        p_digest->string_data.empty()) {
        s_error = "reviewed plan is missing plan_digest";
        return false;
    }
    json_value_o o_plan = o_parse.value;
    o_plan.object_data->fields.erase("plan_digest");
    const std::string s_file_digest = checksum_sha256_hex(json_write_canonical(o_plan));
    if (s_file_digest != p_digest->string_data) {
        s_error = "reviewed plan digest does not match its contents";
        return false;
    }
    if (s_file_digest != s_current_digest) {
        s_error = "reviewed plan digest does not match the current plan";
        return false;
    }
    return true;
}

int run_apply(int i_argument_count, char** p_arguments) {
    std::string s_manifest_path = intent_manifest_default_path();
    std::string s_plan_path;
    std::string s_distro = "auto";
    std::string s_today;
    std::string s_host_root = "/";
    std::string s_provider_catalog_path;
    std::string s_secrets_file;
    std::string s_report_path;
    std::string s_resume_report;
    bool is_dry_run = false;
    bool is_yes = false;
    bool is_allow_insecure_secrets = false;
    bool is_json = false;
    for (int i_index = 2; i_index < i_argument_count; ++i_index) {
        const std::string s_argument = p_arguments[i_index];
        if ("--manifest" == s_argument || "--plan" == s_argument || "--distro" == s_argument ||
            "--today" == s_argument || "--root" == s_argument ||
            "--provider-catalog" == s_argument || "--secrets-file" == s_argument ||
            "--report" == s_argument || "--resume" == s_argument) {
            if (i_argument_count <= i_index + 1) {
                std::cerr << "linux-engram: " << s_argument << " requires a value\n";
                return 2;
            }
            ++i_index;
            if ("--manifest" == s_argument) {
                s_manifest_path = p_arguments[i_index];
            } else if ("--plan" == s_argument) {
                s_plan_path = p_arguments[i_index];
            } else if ("--distro" == s_argument) {
                s_distro = p_arguments[i_index];
            } else if ("--today" == s_argument) {
                s_today = p_arguments[i_index];
            } else if ("--root" == s_argument) {
                s_host_root = p_arguments[i_index];
            } else if ("--provider-catalog" == s_argument) {
                s_provider_catalog_path = p_arguments[i_index];
            } else if ("--secrets-file" == s_argument) {
                s_secrets_file = p_arguments[i_index];
            } else if ("--report" == s_argument) {
                s_report_path = p_arguments[i_index];
            } else {
                s_resume_report = p_arguments[i_index];
            }
            continue;
        }
        if ("--dry-run" == s_argument) {
            is_dry_run = true;
            continue;
        }
        if ("--yes" == s_argument) {
            is_yes = true;
            continue;
        }
        if ("--allow-insecure-permissions" == s_argument) {
            is_allow_insecure_secrets = true;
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
        std::cerr << "linux-engram: unsupported apply option: " << s_argument << "\n";
        return 2;
    }
    std::string s_error;
    if (0 != parse_today(s_today, s_error)) {
        std::cerr << "linux-engram: " << s_error << "\n";
        return 2;
    }
    if (!is_dry_run && !is_yes && s_resume_report.empty()) {
        if (0 != ::isatty(STDIN_FILENO)) {
            std::cerr << "Apply actions? [y/N] ";
            std::string s_answer;
            if (!std::getline(std::cin, s_answer) ||
                ("y" != s_answer && "Y" != s_answer && "yes" != s_answer && "YES" != s_answer)) {
                std::cerr << "linux-engram: apply cancelled\n";
                return 2;
            }
            is_yes = true;
        } else {
            std::cerr << "linux-engram: use --yes for unattended apply\n";
            return 2;
        }
    }
    std::string s_provider_catalog_id;
    if (!s_provider_catalog_path.empty()) {
        if (!load_provider_catalog_id(s_provider_catalog_path, s_provider_catalog_id, s_error)) {
            std::cerr << "linux-engram: provider catalog: " << s_error << "\n";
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
        std::cerr << "linux-engram: plan failed: " << o_plan.s_error << "\n";
        return 2;
    }
    if (!s_plan_path.empty()) {
        if (!verify_reviewed_plan(s_plan_path, o_plan.s_plan_digest, s_error)) {
            std::cerr << "linux-engram: reviewed plan refused: " << s_error << "\n";
            return 2;
        }
    }
    if (is_dry_run) {
        if (!preflight_constraints_and_secrets(o_valid.manifest, s_today, s_host_root,
                                               s_secrets_file, is_allow_insecure_secrets, true,
                                               s_error)) {
            std::cerr << "linux-engram: preflight failed: " << s_error << "\n";
            return 1;
        }
        const intent_apply_result_o o_apply = intent_apply_dry_run(
            o_valid.manifest, o_valid.s_checksum_sha256, o_plan.s_plan_digest, o_plan.list_actions);
        if (!o_apply.is_ok) {
            std::cerr << "linux-engram: apply failed: " << o_apply.s_error << "\n";
            return 4;
        }
        if (is_json) {
            std::cout << json_write_compact(intent_report_to_json(o_apply.report)) << "\n";
        } else {
            std::cout << "dry-run: " << o_apply.report.list_actions.size() << " action(s)\n";
        }
        return o_plan.has_gaps ? 3 : 0;
    }
    intent_apply_options_o o_apply_options;
    o_apply_options.is_dry_run = false;
    o_apply_options.is_yes = is_yes;
    o_apply_options.is_resume = !s_resume_report.empty();
    o_apply_options.is_allow_insecure_secrets = is_allow_insecure_secrets;
    o_apply_options.s_host_root = s_host_root;
    o_apply_options.s_report_path = s_report_path;
    o_apply_options.s_resume_report = s_resume_report;
    o_apply_options.s_today = s_today;
    o_apply_options.s_secrets_file = s_secrets_file;
    const intent_apply_result_o o_apply =
        intent_apply_run(o_valid.manifest, o_valid.s_checksum_sha256, o_plan.s_plan_digest,
                         o_plan.list_actions, o_apply_options);
    if (4 == o_apply.i_exit_code && !o_apply.s_report_path.empty()) {
        std::cerr << "linux-engram: report: " << o_apply.s_report_path << "\n";
    }
    if (!o_apply.s_error.empty()) {
        std::cerr << "linux-engram: apply failed: " << o_apply.s_error << "\n";
    }
    if (is_json) {
        std::cout << json_write_compact(intent_report_to_json(o_apply.report)) << "\n";
    } else if (0 == o_apply.i_exit_code) {
        std::cout << "apply succeeded: " << o_apply.report.list_completed_action_ids.size()
                  << " action(s)\n";
    }
    return o_apply.i_exit_code;
}

int run_export(int i_argument_count, char** p_arguments) {
    std::string s_manifest_path = intent_manifest_default_path();
    std::string s_output_path;
    std::string s_checksum_path;
    std::string s_bundle_path;
    std::string s_provider_catalog_path;
    bool is_output_explicit = false;
    bool is_checksum_explicit = false;
    for (int i_index = 2; i_index < i_argument_count; ++i_index) {
        const std::string s_argument = p_arguments[i_index];
        if ("--manifest" == s_argument || "--output" == s_argument || "--checksum" == s_argument ||
            "--offline-bundle" == s_argument || "--provider-catalog" == s_argument) {
            if (i_argument_count <= i_index + 1) {
                std::cerr << "linux-engram: " << s_argument << " requires a value\n";
                return 2;
            }
            ++i_index;
            if ("--manifest" == s_argument) {
                s_manifest_path = p_arguments[i_index];
            } else if ("--output" == s_argument) {
                s_output_path = p_arguments[i_index];
                is_output_explicit = true;
            } else if ("--checksum" == s_argument) {
                s_checksum_path = p_arguments[i_index];
                is_checksum_explicit = true;
            } else if ("--offline-bundle" == s_argument) {
                s_bundle_path = p_arguments[i_index];
            } else {
                s_provider_catalog_path = p_arguments[i_index];
            }
            continue;
        }
        if ("--help" == s_argument || "-h" == s_argument) {
            std::cout << A_EXPORT_USAGE;
            return 0;
        }
        std::cerr << "linux-engram: unsupported export option: " << s_argument << "\n";
        return 2;
    }
    if (s_output_path.empty()) {
        s_output_path = intent_manifest_default_path();
    }
    if (s_checksum_path.empty()) {
        s_checksum_path = s_output_path + ".sha256";
    }
    std::string s_provider_catalog_id;
    if (!s_provider_catalog_path.empty()) {
        std::string s_error;
        if (!load_provider_catalog_id(s_provider_catalog_path, s_provider_catalog_id, s_error)) {
            std::cerr << "linux-engram: provider catalog: " << s_error << "\n";
            return 2;
        }
    }
    const intent_validate_result_o o_valid =
        intent_validate_file(s_manifest_path, s_provider_catalog_id);
    if (!o_valid.is_ok) {
        print_manifest_errors(o_valid);
        return 2;
    }
    const intent_export_result_o o_export = intent_exchange_export(
        o_valid, s_output_path,
        is_output_explicit || s_output_path != intent_manifest_default_path(), s_checksum_path,
        is_checksum_explicit || s_checksum_path != s_output_path + ".sha256");
    if (!o_export.is_ok) {
        std::cerr << "linux-engram: export failed: " << o_export.s_error << "\n";
        return 2;
    }
    if (!s_bundle_path.empty()) {
        intent_bundle_o o_bundle;
        o_bundle.s_created_on = clock_utc_today();
        o_bundle.s_manifest_checksum = o_valid.s_checksum_sha256;
        o_bundle.s_transport_note = "carry the plaintext secrets file separately";
        std::string s_error;
        if (!intent_bundle_write_file(s_bundle_path, o_bundle, s_error)) {
            std::cerr << "linux-engram: export bundle failed: " << s_error << "\n";
            return 2;
        }
    }
    std::cout << "manifest exported: " << s_output_path << "\n"
              << "checksum exported: " << s_checksum_path << "\n";
    return 0;
}

int run_import(int i_argument_count, char** p_arguments) {
    std::string s_input_path = intent_manifest_default_path();
    std::string s_checksum_path;
    std::string s_output_path;
    std::string s_provider_catalog_path;
    bool is_json = false;
    for (int i_index = 2; i_index < i_argument_count; ++i_index) {
        const std::string s_argument = p_arguments[i_index];
        if ("--input" == s_argument || "--checksum" == s_argument || "--output" == s_argument ||
            "--provider-catalog" == s_argument) {
            if (i_argument_count <= i_index + 1) {
                std::cerr << "linux-engram: " << s_argument << " requires a value\n";
                return 2;
            }
            ++i_index;
            if ("--input" == s_argument) {
                s_input_path = p_arguments[i_index];
            } else if ("--checksum" == s_argument) {
                s_checksum_path = p_arguments[i_index];
            } else if ("--output" == s_argument) {
                s_output_path = p_arguments[i_index];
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
            std::cout << A_IMPORT_USAGE;
            return 0;
        }
        std::cerr << "linux-engram: unsupported import option: " << s_argument << "\n";
        return 2;
    }
    if (s_checksum_path.empty()) {
        s_checksum_path = s_input_path + ".sha256";
    }
    std::string s_provider_catalog_id;
    if (!s_provider_catalog_path.empty()) {
        std::string s_error;
        if (!load_provider_catalog_id(s_provider_catalog_path, s_provider_catalog_id, s_error)) {
            std::cerr << "linux-engram: provider catalog: " << s_error << "\n";
            return 2;
        }
    }
    const intent_import_result_o o_import =
        intent_exchange_import(s_input_path, s_checksum_path, s_provider_catalog_id);
    if (o_import.is_ok && !s_output_path.empty()) {
        const file_write_result_o o_write = file_system_write_text_atomic(
            s_output_path, o_import.validation.s_canonical_json, 0644);
        if (!o_write.is_ok) {
            std::cerr << "linux-engram: cannot write imported manifest: " << o_write.error.message()
                      << "\n";
            return 2;
        }
    }
    if (is_json) {
        json_value_o o_report = json_make_object();
        json_object_set(o_report, "schema", json_make_string("intent-import/v1"));
        json_object_set(o_report, "manifest_path", json_make_string(s_input_path));
        json_object_set(o_report, "valid", json_make_bool(o_import.is_ok));
        json_object_set(o_report, "checksum_status",
                        json_make_string(o_import.is_ok ? "ok" : "failed"));
        json_object_set(o_report, "schema_status",
                        json_make_string(o_import.is_ok ? "ok" : "failed"));
        json_object_set(o_report, "catalog_status",
                        json_make_string(o_import.is_ok ? "ok" : "failed"));
        json_object_set(o_report, "validation_status",
                        json_make_string(o_import.is_ok ? "ok" : "failed"));
        json_value_o o_errors = json_make_array();
        if (!o_import.is_ok && !o_import.s_error.empty()) {
            json_array_push(o_errors, json_make_string(o_import.s_error));
        }
        json_object_set(o_report, "errors", std::move(o_errors));
        std::cout << json_write_compact(o_report) << "\n";
    } else if (!o_import.is_ok) {
        std::cerr << "linux-engram: import failed: " << o_import.s_error << "\n";
    } else if (s_output_path.empty()) {
        std::cout << o_import.validation.s_canonical_json;
    } else {
        std::cout << "manifest imported: " << s_output_path << "\n";
    }
    return o_import.is_ok ? 0 : 2;
}

int run_diff(int i_argument_count, char** p_arguments) {
    std::string s_manifest_path = intent_manifest_default_path();
    std::string s_today;
    std::string s_host_root = "/";
    bool is_json = false;
    for (int i_index = 2; i_index < i_argument_count; ++i_index) {
        const std::string s_argument = p_arguments[i_index];
        if ("--manifest" == s_argument || "--root" == s_argument || "--today" == s_argument) {
            if (i_argument_count <= i_index + 1) {
                std::cerr << "linux-engram: " << s_argument << " requires a value\n";
                return 2;
            }
            ++i_index;
            if ("--manifest" == s_argument) {
                s_manifest_path = p_arguments[i_index];
            } else if ("--root" == s_argument) {
                s_host_root = p_arguments[i_index];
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
            std::cout << A_DIFF_USAGE;
            return 0;
        }
        std::cerr << "linux-engram: unsupported diff option: " << s_argument << "\n";
        return 2;
    }
    std::string s_error;
    if (0 != parse_today(s_today, s_error)) {
        std::cerr << "linux-engram: " << s_error << "\n";
        return 2;
    }
    const intent_validate_result_o o_valid = intent_validate_file(s_manifest_path);
    if (!o_valid.is_ok) {
        print_manifest_errors(o_valid);
        return 2;
    }
    const intent_diff_result_o o_diff =
        intent_diff_run(o_valid.manifest, o_valid.s_checksum_sha256, s_today, s_host_root);
    if (!o_diff.is_ok) {
        std::cerr << "linux-engram: diff failed: " << o_diff.s_error << "\n";
        return 2;
    }
    if (is_json) {
        std::cout << json_write_compact(o_diff.report) << "\n";
    } else {
        std::cout << "diff status: " << (o_diff.has_drift ? "drift" : "clean") << "\n";
    }
    return o_diff.has_drift ? 1 : 0;
}

bool compose_sources(const std::vector<std::string>& list_source_paths,
                     const std::string& s_selection_path, json_value_o& o_result,
                     json_value_o& o_draft, std::string& s_error, bool& has_conflicts) {
    has_conflicts = false;
    std::vector<std::string> list_names;
    std::vector<json_value_o> list_sources;
    for (const std::string& s_path : list_source_paths) {
        const file_read_result_o o_read = file_system_read_text(s_path);
        if (!o_read.is_ok) {
            s_error = "cannot read source: " + s_path;
            return false;
        }
        const json_parse_result_o o_parse = json_parse(o_read.s_content);
        if (!o_parse.is_ok || json_value_o::kind_e::object_value != o_parse.value.kind ||
            !o_parse.value.object_data) {
            s_error = "malformed source JSON: " + s_path;
            return false;
        }
        list_names.push_back(s_path);
        list_sources.push_back(o_parse.value);
    }
    if (list_sources.empty()) {
        s_error = "compose requires at least one --source";
        return false;
    }
    const file_read_result_o o_selection_read = file_system_read_text(s_selection_path);
    if (!o_selection_read.is_ok) {
        s_error = "cannot read selection: " + s_selection_path;
        return false;
    }
    const json_parse_result_o o_selection_parse = json_parse(o_selection_read.s_content);
    if (!o_selection_parse.is_ok ||
        json_value_o::kind_e::object_value != o_selection_parse.value.kind ||
        !o_selection_parse.value.object_data) {
        s_error = "malformed selection JSON";
        return false;
    }
    const json_value_o& o_selection = o_selection_parse.value;
    const json_value_o* p_schema = json_object_get(o_selection, "schema");
    if (nullptr == p_schema || json_value_o::kind_e::string_value != p_schema->kind ||
        "intent-selection/v1" != p_schema->string_data) {
        s_error = "selection must use schema intent-selection/v1";
        return false;
    }
    const json_value_o* p_items = json_object_get(o_selection, "items");
    if (nullptr == p_items || json_value_o::kind_e::array_value != p_items->kind ||
        !p_items->array_data || p_items->array_data->items.empty()) {
        s_error = "selection must contain non-empty items";
        return false;
    }
    const json_value_o* p_decisions = json_object_get(o_selection, "decisions");
    std::map<std::string, int> map_decisions;
    if (nullptr != p_decisions) {
        if (json_value_o::kind_e::object_value != p_decisions->kind || !p_decisions->object_data) {
            s_error = "selection decisions must be an object";
            return false;
        }
        for (const auto& o_field : p_decisions->object_data->fields) {
            if (json_value_o::kind_e::number_value != o_field.second.kind) {
                s_error = "decision value must be a source index: " + o_field.first;
                return false;
            }
            map_decisions[o_field.first] = static_cast<int>(o_field.second.number_data);
        }
    }

    struct merged_intent_o {
        std::string s_id;
        std::vector<int> list_source_indices;
        json_value_o intent;
        std::map<std::string, json_value_o> map_abilities;
    };
    std::vector<merged_intent_o> list_merged;
    for (const json_value_o& o_item : p_items->array_data->items) {
        if (json_value_o::kind_e::object_value != o_item.kind || !o_item.object_data) {
            s_error = "selection item must be an object";
            return false;
        }
        std::string s_intent;
        std::string s_ability;
        std::string s_source_path;
        const json_value_o* p_intent = json_object_get(o_item, "intent");
        const json_value_o* p_ability = json_object_get(o_item, "ability");
        const json_value_o* p_source = json_object_get(o_item, "source");
        if (nullptr == p_intent || json_value_o::kind_e::string_value != p_intent->kind ||
            nullptr == p_ability || json_value_o::kind_e::string_value != p_ability->kind) {
            s_error = "selection item requires string intent and ability";
            return false;
        }
        if (nullptr != p_source && json_value_o::kind_e::string_value == p_source->kind) {
            s_source_path = p_source->string_data;
        }
        s_intent = p_intent->string_data;
        s_ability = p_ability->string_data;
        bool is_found = false;
        for (size_t i_source = 0; i_source < list_sources.size() && !is_found; ++i_source) {
            if (!s_source_path.empty() && list_names[i_source] != s_source_path) {
                continue;
            }
            const json_value_o* p_intents = json_object_get(list_sources[i_source], "intents");
            if (nullptr == p_intents || json_value_o::kind_e::array_value != p_intents->kind ||
                !p_intents->array_data) {
                continue;
            }
            for (const json_value_o& o_intent : p_intents->array_data->items) {
                const json_value_o* p_id = json_object_get(o_intent, "id");
                if (nullptr == p_id || json_value_o::kind_e::string_value != p_id->kind ||
                    s_intent != p_id->string_data) {
                    continue;
                }
                const json_value_o* p_abilities = json_object_get(o_intent, "abilities");
                if (nullptr == p_abilities ||
                    json_value_o::kind_e::array_value != p_abilities->kind ||
                    !p_abilities->array_data) {
                    continue;
                }
                for (const json_value_o& o_ability : p_abilities->array_data->items) {
                    const json_value_o* p_ability_id = json_object_get(o_ability, "id");
                    if (nullptr == p_ability_id ||
                        json_value_o::kind_e::string_value != p_ability_id->kind ||
                        s_ability != p_ability_id->string_data) {
                        continue;
                    }
                    merged_intent_o* p_merged = nullptr;
                    for (merged_intent_o& o_merged : list_merged) {
                        if (o_merged.s_id == s_intent) {
                            p_merged = &o_merged;
                            break;
                        }
                    }
                    if (nullptr == p_merged) {
                        merged_intent_o o_new;
                        o_new.s_id = s_intent;
                        o_new.intent = o_intent;
                        json_value_o o_empty = json_make_array();
                        json_object_set(o_new.intent, "abilities", std::move(o_empty));
                        list_merged.push_back(std::move(o_new));
                        p_merged = &list_merged.back();
                    }
                    if (0 == p_merged->map_abilities.count(s_ability)) {
                        p_merged->map_abilities[s_ability] = o_ability;
                    }
                    if (std::find(p_merged->list_source_indices.begin(),
                                  p_merged->list_source_indices.end(),
                                  static_cast<int>(i_source)) ==
                        p_merged->list_source_indices.end()) {
                        p_merged->list_source_indices.push_back(static_cast<int>(i_source));
                    }
                    is_found = true;
                    break;
                }
                if (is_found) {
                    break;
                }
            }
        }
        if (!is_found) {
            s_error = "selected ability not found: " + s_intent + "/" + s_ability;
            return false;
        }
    }

    json_value_o o_conflicts = json_make_array();
    std::map<std::string, json_value_o> map_resolved;
    for (merged_intent_o& o_merged : list_merged) {
        const auto check_field = [&](const std::string& s_field, const json_value_o* p_default) {
            std::string s_path = "intents." + o_merged.s_id + "." + s_field;
            const json_value_o* p_first = p_default;
            bool has_first = nullptr != p_first;
            json_value_o o_options = json_make_array();
            for (int i_source : o_merged.list_source_indices) {
                const json_value_o* p_intents = json_object_get(list_sources[i_source], "intents");
                if (nullptr == p_intents || json_value_o::kind_e::array_value != p_intents->kind ||
                    !p_intents->array_data) {
                    continue;
                }
                for (const json_value_o& o_intent : p_intents->array_data->items) {
                    const json_value_o* p_id = json_object_get(o_intent, "id");
                    if (nullptr == p_id || json_value_o::kind_e::string_value != p_id->kind ||
                        o_merged.s_id != p_id->string_data) {
                        continue;
                    }
                    const json_value_o* p_value = json_object_get(o_intent, s_field);
                    if (nullptr == p_value) {
                        continue;
                    }
                    if (!has_first) {
                        p_first = p_value;
                        has_first = true;
                    }
                    json_value_o o_option = json_make_object();
                    json_object_set(o_option, "source_index", json_make_number(i_source));
                    json_object_set(o_option, "source", json_make_string(list_names[i_source]));
                    json_object_set(o_option, "value", *p_value);
                    json_array_push(o_options, std::move(o_option));
                }
            }
            if (nullptr == p_first) {
                return;
            }
            if (1 >= o_options.array_data->items.size()) {
                map_resolved[s_path] = *p_first;
                return;
            }
            bool is_same = true;
            const std::string s_canonical = json_write_canonical(*p_first);
            for (const json_value_o& o_option : o_options.array_data->items) {
                const json_value_o* p_value = json_object_get(o_option, "value");
                if (nullptr == p_value || json_write_canonical(*p_value) != s_canonical) {
                    is_same = false;
                    break;
                }
            }
            if (is_same) {
                map_resolved[s_path] = *p_first;
                return;
            }
            const auto o_decision = map_decisions.find(s_path);
            if (map_decisions.end() != o_decision) {
                for (const json_value_o& o_option : o_options.array_data->items) {
                    const json_value_o* p_index = json_object_get(o_option, "source_index");
                    if (nullptr != p_index && json_value_o::kind_e::number_value == p_index->kind &&
                        static_cast<int>(p_index->number_data) == o_decision->second) {
                        const json_value_o* p_value = json_object_get(o_option, "value");
                        if (nullptr != p_value) {
                            map_resolved[s_path] = *p_value;
                        }
                        break;
                    }
                }
                if (map_resolved.count(s_path)) {
                    return;
                }
            }
            has_conflicts = true;
            json_value_o o_conflict = json_make_object();
            json_object_set(o_conflict, "path", json_make_string(s_path));
            json_object_set(o_conflict, "values", std::move(o_options));
            json_array_push(o_conflicts, std::move(o_conflict));
        };
        const json_value_o* p_first_intent = json_object_get(o_merged.intent, "title");
        check_field("title", p_first_intent);
        check_field("required", json_object_get(o_merged.intent, "required"));
        check_field("aliases", json_object_get(o_merged.intent, "aliases"));
        const json_value_o* p_preferences = json_object_get(o_merged.intent, "preferences");
        if (nullptr != p_preferences && json_value_o::kind_e::object_value == p_preferences->kind &&
            p_preferences->object_data) {
            for (const auto& o_field : p_preferences->object_data->fields) {
                const std::string s_field = "preferences." + o_field.first;
                std::string s_path = "intents." + o_merged.s_id + "." + s_field;
                json_value_o o_options = json_make_array();
                const json_value_o* p_first = nullptr;
                for (int i_source : o_merged.list_source_indices) {
                    const json_value_o* p_intents =
                        json_object_get(list_sources[i_source], "intents");
                    if (nullptr == p_intents ||
                        json_value_o::kind_e::array_value != p_intents->kind ||
                        !p_intents->array_data) {
                        continue;
                    }
                    for (const json_value_o& o_intent : p_intents->array_data->items) {
                        const json_value_o* p_id = json_object_get(o_intent, "id");
                        if (nullptr == p_id || json_value_o::kind_e::string_value != p_id->kind ||
                            o_merged.s_id != p_id->string_data) {
                            continue;
                        }
                        const json_value_o* p_prefs = json_object_get(o_intent, "preferences");
                        if (nullptr == p_prefs ||
                            json_value_o::kind_e::object_value != p_prefs->kind ||
                            !p_prefs->object_data) {
                            continue;
                        }
                        const json_value_o* p_value =
                            json_object_get(*p_prefs, o_field.first);
                        if (nullptr == p_value) {
                            continue;
                        }
                        if (nullptr == p_first) {
                            p_first = p_value;
                        }
                        json_value_o o_option = json_make_object();
                        json_object_set(o_option, "source_index", json_make_number(i_source));
                        json_object_set(o_option, "source", json_make_string(list_names[i_source]));
                        json_object_set(o_option, "value", *p_value);
                        json_array_push(o_options, std::move(o_option));
                    }
                }
                if (nullptr == p_first) {
                    continue;
                }
                bool is_same = true;
                const std::string s_canonical = json_write_canonical(*p_first);
                for (const json_value_o& o_option : o_options.array_data->items) {
                    const json_value_o* p_value = json_object_get(o_option, "value");
                    if (nullptr == p_value || json_write_canonical(*p_value) != s_canonical) {
                        is_same = false;
                        break;
                    }
                }
                if (is_same) {
                    map_resolved[s_path] = *p_first;
                    continue;
                }
                const auto o_decision = map_decisions.find(s_path);
                if (map_decisions.end() != o_decision) {
                    for (const json_value_o& o_option : o_options.array_data->items) {
                        const json_value_o* p_index = json_object_get(o_option, "source_index");
                        if (nullptr != p_index &&
                            json_value_o::kind_e::number_value == p_index->kind &&
                            static_cast<int>(p_index->number_data) == o_decision->second) {
                            const json_value_o* p_value = json_object_get(o_option, "value");
                            if (nullptr != p_value) {
                                map_resolved[s_path] = *p_value;
                            }
                            break;
                        }
                    }
                    if (map_resolved.count(s_path)) {
                        continue;
                    }
                }
                has_conflicts = true;
                json_value_o o_conflict = json_make_object();
                json_object_set(o_conflict, "path", json_make_string(s_path));
                json_object_set(o_conflict, "values", std::move(o_options));
                json_array_push(o_conflicts, std::move(o_conflict));
            }
        }
    }

    o_result = json_make_object();
    json_object_set(o_result, "schema", json_make_string("intent-compose/v1"));
    json_value_o o_source_array = json_make_array();
    for (const std::string& s_name : list_names) {
        json_array_push(o_source_array, json_make_string(s_name));
    }
    json_object_set(o_result, "sources", std::move(o_source_array));
    if (has_conflicts) {
        json_object_set(o_result, "status", json_make_string("conflicts"));
        json_object_set(o_result, "conflicts", std::move(o_conflicts));
        json_object_set(o_result, "draft", json_make_null());
        return true;
    }
    o_draft = list_sources.front();
    json_value_o o_intents = json_make_array();
    for (const merged_intent_o& o_merged : list_merged) {
        json_value_o o_intent = o_merged.intent;
        for (const auto& o_path_value : map_resolved) {
            const std::string s_prefix = "intents." + o_merged.s_id + ".";
            if (0 != o_path_value.first.compare(0, s_prefix.size(), s_prefix)) {
                continue;
            }
            const std::string s_field = o_path_value.first.substr(s_prefix.size());
            if (0 == s_field.compare(0, 12, "preferences.")) {
                const json_value_o* p_prefs = json_object_get(o_intent, "preferences");
                json_value_o o_prefs = nullptr != p_prefs ? *p_prefs : json_make_object();
                json_object_set(o_prefs, s_field.substr(12), o_path_value.second);
                json_object_set(o_intent, "preferences", std::move(o_prefs));
            } else {
                json_object_set(o_intent, s_field, o_path_value.second);
            }
        }
        json_value_o o_abilities = json_make_array();
        for (const auto& o_ability : o_merged.map_abilities) {
            json_array_push(o_abilities, o_ability.second);
        }
        json_object_set(o_intent, "abilities", std::move(o_abilities));
        json_array_push(o_intents, std::move(o_intent));
    }
    json_object_set(o_draft, "intents", std::move(o_intents));
    json_object_set(o_result, "status", json_make_string("ok"));
    json_object_set(o_result, "conflicts", json_make_array());
    json_object_set(o_result, "draft", o_draft);
    return true;
}

int run_compose(int i_argument_count, char** p_arguments) {
    std::vector<std::string> list_source_paths;
    std::string s_selection_path;
    std::string s_output_path;
    bool is_json = false;
    for (int i_index = 2; i_index < i_argument_count; ++i_index) {
        const std::string s_argument = p_arguments[i_index];
        if ("--source" == s_argument || "--selection" == s_argument ||
            "--output" == s_argument) {
            if (i_argument_count <= i_index + 1) {
                std::cerr << "linux-engram: " << s_argument << " requires a value\n";
                return 2;
            }
            ++i_index;
            if ("--source" == s_argument) {
                list_source_paths.push_back(p_arguments[i_index]);
            } else if ("--selection" == s_argument) {
                s_selection_path = p_arguments[i_index];
            } else {
                s_output_path = p_arguments[i_index];
            }
            continue;
        }
        if ("--json" == s_argument) {
            is_json = true;
            continue;
        }
        if ("--help" == s_argument || "-h" == s_argument) {
            std::cout << A_COMPOSE_USAGE;
            return 0;
        }
        std::cerr << "linux-engram: unsupported compose option: " << s_argument << "\n";
        return 2;
    }
    if (list_source_paths.empty() || s_selection_path.empty()) {
        std::cerr << A_COMPOSE_USAGE;
        return 2;
    }
    json_value_o o_result;
    json_value_o o_draft;
    std::string s_error;
    bool has_conflicts = false;
    if (!compose_sources(list_source_paths, s_selection_path, o_result, o_draft, s_error,
                         has_conflicts)) {
        std::cerr << "linux-engram: compose failed: " << s_error << "\n";
        return 2;
    }
    if (!has_conflicts && !s_output_path.empty()) {
        const file_write_result_o o_write = file_system_write_text_atomic(
            s_output_path, json_write_canonical(o_draft) + "\n", 0600);
        if (!o_write.is_ok) {
            std::cerr << "linux-engram: cannot write composed draft: "
                      << o_write.error.message() << "\n";
            return 2;
        }
    }
    if (is_json) {
        std::cout << json_write_compact(o_result) << "\n";
    } else if (has_conflicts) {
        std::cout << "compose conflicts: " << "unresolved\n";
    } else {
        std::cout << "composed draft: " << list_source_paths.size() << " source(s)\n";
    }
    return has_conflicts ? 1 : 0;
}

int run_secrets(int i_argument_count, char** p_arguments) {
    if (3 > i_argument_count) {
        std::cerr << A_SECRETS_USAGE;
        return 2;
    }
    const std::string s_command = p_arguments[2];
    std::string s_manifest_path = intent_manifest_default_path();
    std::string s_secrets_file;
    std::string s_output_path;
    std::string s_id;
    bool is_json = false;
    bool is_allow_insecure = false;
    for (int i_index = 3; i_index < i_argument_count; ++i_index) {
        const std::string s_argument = p_arguments[i_index];
        if ("--manifest" == s_argument || "--secrets-file" == s_argument ||
            "--output" == s_argument) {
            if (i_argument_count <= i_index + 1) {
                std::cerr << "linux-engram: " << s_argument << " requires a value\n";
                return 2;
            }
            ++i_index;
            if ("--manifest" == s_argument) {
                s_manifest_path = p_arguments[i_index];
            } else if ("--secrets-file" == s_argument) {
                s_secrets_file = p_arguments[i_index];
            } else {
                s_output_path = p_arguments[i_index];
            }
            continue;
        }
        if ("--json" == s_argument) {
            is_json = true;
            continue;
        }
        if ("--allow-insecure-permissions" == s_argument) {
            is_allow_insecure = true;
            continue;
        }
        if ("--help" == s_argument || "-h" == s_argument) {
            std::cout << A_SECRETS_USAGE;
            return 0;
        }
        if ("set" == s_command && s_id.empty() && '-' != s_argument.front()) {
            s_id = s_argument;
            continue;
        }
        std::cerr << "linux-engram: unsupported secrets option: " << s_argument << "\n";
        return 2;
    }
    if (s_secrets_file.empty()) {
        s_secrets_file = intent_secrets_default_path();
    }
    intent_secrets_result_o o_result;
    if ("template" == s_command) {
        const intent_validate_result_o o_valid = intent_validate_file(s_manifest_path);
        if (!o_valid.is_ok) {
            print_manifest_errors(o_valid);
            return 2;
        }
        if (s_output_path.empty()) {
            s_output_path = s_secrets_file;
        }
        o_result = intent_secrets_template(o_valid.manifest, s_output_path);
    } else if ("check" == s_command) {
        const intent_validate_result_o o_valid = intent_validate_file(s_manifest_path);
        if (!o_valid.is_ok) {
            print_manifest_errors(o_valid);
            return 2;
        }
        o_result = intent_secrets_check_file(s_secrets_file, o_valid.manifest, is_allow_insecure);
    } else if ("set" == s_command) {
        if (s_id.empty()) {
            std::cerr << "linux-engram: secrets set requires an ID\n";
            return 2;
        }
        if (0 != ::isatty(STDIN_FILENO)) {
            std::cerr << "linux-engram: secrets set requires redirected stdin\n";
            return 2;
        }
        std::string s_value;
        if (!std::getline(std::cin, s_value)) {
            std::cerr << "linux-engram: cannot read secret value from stdin\n";
            return 2;
        }
        if (!s_value.empty() && '\r' == s_value.back()) {
            s_value.pop_back();
        }
        o_result = intent_secrets_set(s_secrets_file, s_id, s_value);
    } else {
        std::cerr << "linux-engram: unsupported secrets command: " << s_command << "\n";
        return 2;
    }
    if (is_json) {
        std::cout << json_write_compact(o_result.report) << "\n";
    } else if (o_result.is_valid) {
        std::cout << "secrets " << s_command << ": valid\n";
    } else {
        for (const std::string& s_error : o_result.list_errors) {
            std::cerr << "linux-engram: secrets: " << s_error << "\n";
        }
        for (const std::string& s_missing : o_result.list_missing_required) {
            std::cerr << "linux-engram: secrets missing required id: " << s_missing << "\n";
        }
    }
    return o_result.is_valid ? 0 : 1;
}

} // namespace

int intent_cli_run(int i_argument_count, char** p_arguments) {
    if (1 == i_argument_count) {
        std::cerr << A_USAGE;
        return 2;
    }
    const std::string s_argument = p_arguments[1];
    if ("--version" == s_argument || "-V" == s_argument) {
        std::cout << "linux-engram " << intent_version_string() << "\n";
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
    if ("export" == s_argument) {
        return run_export(i_argument_count, p_arguments);
    }
    if ("import" == s_argument) {
        return run_import(i_argument_count, p_arguments);
    }
    if ("plan" == s_argument) {
        return run_plan(i_argument_count, p_arguments);
    }
    if ("check" == s_argument) {
        return run_check(i_argument_count, p_arguments);
    }
    if ("diff" == s_argument) {
        return run_diff(i_argument_count, p_arguments);
    }
    if ("apply" == s_argument) {
        return run_apply(i_argument_count, p_arguments);
    }
    if ("secrets" == s_argument) {
        return run_secrets(i_argument_count, p_arguments);
    }
    if ("compose" == s_argument) {
        return run_compose(i_argument_count, p_arguments);
    }
    std::cerr << "linux-engram: unsupported command or option: " << s_argument << "\n";
    std::cerr << A_USAGE;
    return 2;
}

} // namespace intent
