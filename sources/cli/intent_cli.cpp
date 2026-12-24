#include "cli/intent_cli.h"

#include "core/intent_manifest.h"
#include "core/intent_result.h"
#include "core/intent_schema.h"
#include "core/intent_version.h"
#include "util/json.h"

#include <iostream>
#include <string>

namespace intent {

namespace {

const char* const A_USAGE = "Usage: intent <command> [options]\n"
                            "\n"
                            "Commands:\n"
                            "  validate    Validate an intent manifest.\n"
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
    std::cerr << "intent: unsupported command or option: " << s_argument << "\n";
    std::cerr << A_USAGE;
    return 2;
}

} // namespace intent
