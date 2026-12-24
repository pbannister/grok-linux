#include "desktop/desktop_core.h"

#include "util/checksum.h"
#include "util/file_system.h"
#include "util/process.h"

#include <cstdlib>
#include <map>
#include <string>
#include <sys/stat.h>
#include <unistd.h>
#include <vector>

namespace intent {

namespace {

bool is_absolute_path(const std::string& s_path) {
    return !s_path.empty() && '/' == s_path.front();
}

bool is_executable_file(const std::string& s_path) {
    struct stat o_stat{};
    return 0 == ::stat(s_path.c_str(), &o_stat) && 0 == ::access(s_path.c_str(), X_OK);
}

std::string join_path(const std::string& s_left, const std::string& s_right) {
    if (s_left.empty()) {
        return s_right;
    }
    if (s_right.empty()) {
        return s_left;
    }
    return '/' == s_left.back() ? s_left + s_right : s_left + "/" + s_right;
}

std::string basename_of(const std::string& s_path) {
    const size_t i_slash = s_path.find_last_of('/');
    return std::string::npos == i_slash ? s_path : s_path.substr(i_slash + 1);
}

std::string string_field(const json_value_o& o_object, const std::string& s_key) {
    const json_value_o* p_value = json_object_get(o_object, s_key);
    if (nullptr == p_value || json_value_o::kind_e::string_value != p_value->kind) {
        return std::string();
    }
    return p_value->string_data;
}

bool parse_json_object(const std::string& s_text, json_value_o& o_value, std::string& s_error) {
    const json_parse_result_o o_parse = json_parse(s_text);
    if (!o_parse.is_ok) {
        s_error = "malformed JSON: " + o_parse.s_error;
        return false;
    }
    if (json_value_o::kind_e::object_value != o_parse.value.kind || !o_parse.value.object_data) {
        s_error = "document must be a JSON object";
        return false;
    }
    o_value = o_parse.value;
    return true;
}

desktop_cli_result_o run_json_command(const desktop_cli_adapter_o& o_adapter,
                                      const std::vector<std::string>& list_arguments,
                                      const std::string& s_expected_schema) {
    desktop_cli_result_o o_result;
    if (o_adapter.s_executable.empty()) {
        o_result.s_error = o_adapter.s_diagnostic.empty() ? "linux-engram CLI not found"
                                                          : o_adapter.s_diagnostic;
        return o_result;
    }
    std::vector<std::string> list_argv;
    list_argv.push_back(o_adapter.s_executable);
    list_argv.insert(list_argv.end(), list_arguments.begin(), list_arguments.end());
    const process_result_o o_process = process_run_argv(list_argv, 30000);
    if (o_process.error) {
        o_result.s_error = "cannot run linux-engram: " + o_process.error.message();
        return o_result;
    }
    if (o_process.is_timed_out) {
        o_result.s_error = "linux-engram timed out";
        return o_result;
    }
    o_result.i_exit_code = o_process.i_exit_code;
    o_result.s_output = o_process.s_standard_output;
    o_result.s_error = o_process.s_standard_error;
    const std::string s_trimmed = o_result.s_output;
    if (!s_trimmed.empty()) {
        const json_parse_result_o o_parse = json_parse(s_trimmed);
        if (o_parse.is_ok && json_value_o::kind_e::object_value == o_parse.value.kind) {
            o_result.json = o_parse.value;
            o_result.s_schema = string_field(o_result.json, "schema");
        }
    }
    if (!s_expected_schema.empty() && s_expected_schema != o_result.s_schema) {
        o_result.s_error = "unsupported response schema: " +
                           (o_result.s_schema.empty() ? std::string("missing") : o_result.s_schema);
        o_result.is_ok = false;
        return o_result;
    }
    o_result.is_ok = true;
    return o_result;
}

} // namespace

std::string desktop_env_value(const char* p_name) {
    const char* p_value = std::getenv(p_name);
    return nullptr == p_value ? std::string() : std::string(p_value);
}

std::string desktop_resolve_base(const char* p_variable, const std::string& s_home,
                                 const std::string& s_default_relative) {
    const std::string s_value = desktop_env_value(p_variable);
    if (is_absolute_path(s_value)) {
        return s_value;
    }
    return join_path(s_home, s_default_relative);
}

desktop_paths_o desktop_paths_resolve() {
    desktop_paths_o o_paths;
    o_paths.s_home = desktop_env_value("HOME");
    if (!is_absolute_path(o_paths.s_home)) {
        o_paths.s_home = "/tmp";
    }
    o_paths.s_config_home = desktop_resolve_base("XDG_CONFIG_HOME", o_paths.s_home, ".config");
    o_paths.s_data_home = desktop_resolve_base("XDG_DATA_HOME", o_paths.s_home, ".local/share");
    o_paths.s_state_home = desktop_resolve_base("XDG_STATE_HOME", o_paths.s_home, ".local/state");
    o_paths.s_cache_home = desktop_resolve_base("XDG_CACHE_HOME", o_paths.s_home, ".cache");
    const std::string s_runtime = desktop_env_value("XDG_RUNTIME_DIR");
    struct stat o_stat{};
    const bool is_runtime_ok =
        is_absolute_path(s_runtime) && 0 == ::stat(s_runtime.c_str(), &o_stat) &&
        S_ISDIR(o_stat.st_mode) && o_stat.st_uid == ::getuid() &&
        0 == (o_stat.st_mode & 0077);
    if (is_runtime_ok) {
        o_paths.s_runtime_dir = s_runtime;
    } else {
        o_paths.s_runtime_dir = join_path(o_paths.s_state_home, "linux-engram/runtime");
        o_paths.is_runtime_fallback = true;
    }
    return o_paths;
}

bool desktop_prepare_directory(const std::string& s_path, std::string& s_error) {
    if (s_path.empty()) {
        return true;
    }
    std::string s_prefix;
    size_t i_position = 0;
    if (is_absolute_path(s_path)) {
        s_prefix = "/";
        i_position = 1;
    }
    while (i_position <= s_path.size()) {
        const size_t i_end = s_path.find('/', i_position);
        const std::string s_component = std::string::npos == i_end
                                            ? s_path.substr(i_position)
                                            : s_path.substr(i_position, i_end - i_position);
        if (!s_component.empty()) {
            if (!s_prefix.empty() && '/' != s_prefix.back()) {
                s_prefix += '/';
            }
            s_prefix += s_component;
            struct stat o_stat{};
            if (0 == ::stat(s_prefix.c_str(), &o_stat)) {
                if (!S_ISDIR(o_stat.st_mode)) {
                    s_error = "path component is not a directory: " + s_prefix;
                    return false;
                }
            } else if (0 != ::mkdir(s_prefix.c_str(), 0700)) {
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

bool desktop_write_private_file(const std::string& s_path, const std::string& s_content,
                                std::string& s_error) {
    const size_t i_slash = s_path.find_last_of('/');
    if (std::string::npos != i_slash && 0 < i_slash) {
        if (!desktop_prepare_directory(s_path.substr(0, i_slash), s_error)) {
            return false;
        }
    }
    const file_write_result_o o_write = file_system_write_text_atomic(s_path, s_content, 0600);
    if (!o_write.is_ok) {
        s_error = o_write.error.message();
        return false;
    }
    return true;
}

bool desktop_is_private_filename(const std::string& s_path) {
    const std::string s_name = basename_of(s_path);
    if (s_name.empty() || '.' == s_name.front()) {
        return true;
    }
    if (std::string::npos != s_name.find("secret")) {
        return true;
    }
    if (std::string::npos != s_name.find(".private")) {
        return true;
    }
    return false;
}

std::string desktop_find_system_resource(const std::string& s_relative,
                                         const desktop_paths_o& o_paths) {
    const char* p_name = std::string::npos != s_relative.find("share")
                             ? "XDG_DATA_DIRS"
                             : "XDG_CONFIG_DIRS";
    const std::string s_default = std::string::npos != s_relative.find("share")
                                      ? "/usr/local/share:/usr/share"
                                      : "/etc/xdg";
    std::string s_dirs = desktop_env_value(p_name);
    if (s_dirs.empty()) {
        s_dirs = s_default;
    }
    size_t i_start = 0;
    const std::string s_candidate_relative = join_path("linux-engram", s_relative);
    while (i_start <= s_dirs.size()) {
        const size_t i_end = s_dirs.find(':', i_start);
        const std::string s_dir = std::string::npos == i_end
                                      ? s_dirs.substr(i_start)
                                      : s_dirs.substr(i_start, i_end - i_start);
        if (is_absolute_path(s_dir)) {
            const std::string s_candidate = join_path(s_dir, s_candidate_relative);
            const file_read_result_o o_read = file_system_read_text(s_candidate);
            if (o_read.is_ok) {
                return s_candidate;
            }
        }
        if (std::string::npos == i_end) {
            break;
        }
        i_start = i_end + 1;
    }
    (void)o_paths;
    return std::string();
}

desktop_cli_adapter_o desktop_cli_resolve(const desktop_paths_o& o_paths) {
    desktop_cli_adapter_o o_adapter;
    const std::string s_override = desktop_env_value("LINUX_ENGRAM_CLI");
    if (!s_override.empty() && is_executable_file(s_override)) {
        o_adapter.s_executable = s_override;
        return o_adapter;
    }
    const std::string s_path = desktop_env_value("PATH");
    size_t i_start = 0;
    while (i_start <= s_path.size()) {
        const size_t i_end = s_path.find(':', i_start);
        const std::string s_dir = std::string::npos == i_end
                                      ? s_path.substr(i_start)
                                      : s_path.substr(i_start, i_end - i_start);
        if (is_absolute_path(s_dir)) {
            const std::string s_candidate = join_path(s_dir, "linux-engram");
            if (is_executable_file(s_candidate)) {
                o_adapter.s_executable = s_candidate;
                return o_adapter;
            }
        }
        if (std::string::npos == i_end) {
            break;
        }
        i_start = i_end + 1;
    }
    o_adapter.s_diagnostic = "linux-engram executable not found on PATH";
    (void)o_paths;
    return o_adapter;
}

desktop_cli_result_o desktop_cli_run(const desktop_cli_adapter_o& o_adapter,
                                     const std::vector<std::string>& list_arguments,
                                     int i_timeout_ms) {
    (void)i_timeout_ms;
    return run_json_command(o_adapter, list_arguments, std::string());
}

bool desktop_document_open(const std::string& s_path, desktop_document_o& o_document) {
    o_document = desktop_document_o();
    o_document.s_path = s_path;
    o_document.s_name = basename_of(s_path);
    const size_t i_dot = o_document.s_name.find_last_of('.');
    if (std::string::npos != i_dot) {
        o_document.s_name = o_document.s_name.substr(0, i_dot);
    }
    if (desktop_is_private_filename(s_path)) {
        o_document.is_private = true;
        o_document.s_error = "private file excluded from the library";
        return false;
    }
    const file_read_result_o o_read = file_system_read_text(s_path);
    if (!o_read.is_ok) {
        o_document.s_error = "cannot read document";
        return false;
    }
    std::string s_error;
    if (!parse_json_object(o_read.s_content, o_document.json, s_error)) {
        o_document.is_valid = false;
        o_document.s_error = s_error;
        return true;
    }
    o_document.is_valid = true;
    o_document.s_host = string_field(o_document.json, "host");
    o_document.list_intents.clear();
    o_document.list_abilities.clear();
    o_document.list_ability_refs.clear();
    const json_value_o* p_intents = json_object_get(o_document.json, "intents");
    if (nullptr != p_intents && json_value_o::kind_e::array_value == p_intents->kind &&
        p_intents->array_data) {
        for (const json_value_o& o_intent : p_intents->array_data->items) {
            const std::string s_intent = string_field(o_intent, "id");
            if (!s_intent.empty()) {
                o_document.list_intents.push_back(s_intent);
            }
            const json_value_o* p_abilities = json_object_get(o_intent, "abilities");
            if (nullptr == p_abilities ||
                json_value_o::kind_e::array_value != p_abilities->kind ||
                !p_abilities->array_data) {
                continue;
            }
            for (const json_value_o& o_ability : p_abilities->array_data->items) {
                const std::string s_ability = string_field(o_ability, "id");
                if (s_ability.empty()) {
                    continue;
                }
                o_document.list_abilities.push_back(s_ability);
                o_document.list_ability_refs.push_back({s_intent, s_ability});
            }
        }
    }
    if (o_document.list_intents.empty()) {
        o_document.s_title = o_document.s_name;
    } else {
        o_document.s_title = o_document.list_intents.front();
    }
    return true;
}

bool desktop_document_search(const desktop_document_o& o_document, const std::string& s_query) {
    if (s_query.empty()) {
        return true;
    }
    const std::string s_needle = s_query;
    if (std::string::npos != o_document.s_name.find(s_needle) ||
        std::string::npos != o_document.s_host.find(s_needle) ||
        std::string::npos != o_document.s_title.find(s_needle)) {
        return true;
    }
    for (const std::string& s_intent : o_document.list_intents) {
        if (std::string::npos != s_intent.find(s_needle)) {
            return true;
        }
    }
    for (const std::string& s_ability : o_document.list_abilities) {
        if (std::string::npos != s_ability.find(s_needle)) {
            return true;
        }
    }
    return false;
}

bool desktop_library_add(const std::string& s_path,
                         std::vector<desktop_document_o>& list_documents,
                         std::string& s_error) {
    if (desktop_is_private_filename(s_path)) {
        s_error = "private file excluded from the library";
        return false;
    }
    desktop_document_o o_document;
    if (!desktop_document_open(s_path, o_document)) {
        s_error = o_document.s_error;
        return false;
    }
    for (const desktop_document_o& o_existing : list_documents) {
        if (o_existing.s_path == s_path) {
            s_error = "document already in the library";
            return false;
        }
    }
    list_documents.push_back(o_document);
    return true;
}

void desktop_draft_from_manifest(const std::string& s_path, const std::string& s_manifest_text,
                                 desktop_draft_state_o& o_draft) {
    o_draft = desktop_draft_state_o();
    o_draft.s_path = s_path;
    o_draft.s_original_text = s_manifest_text;
    o_draft.s_text = s_manifest_text;
    o_draft.s_status = "Needs validation";
    o_draft.revision = 1.0;
}

bool desktop_draft_apply_json(desktop_draft_state_o& o_draft, const std::string& s_text,
                              std::string& s_error) {
    if (s_text == o_draft.s_text) {
        return true;
    }
    o_draft.list_undo.push_back(o_draft.s_text);
    o_draft.list_redo.clear();
    o_draft.s_text = s_text;
    o_draft.revision += 1.0;
    o_draft.is_validated = false;
    o_draft.is_approved = false;
    o_draft.s_status = "Needs validation";
    o_draft.is_dirty = true;
    json_value_o o_value;
    if (!parse_json_object(s_text, o_value, s_error)) {
        return false;
    }
    o_draft.s_status = "Needs validation";
    return true;
}

bool desktop_draft_undo(desktop_draft_state_o& o_draft) {
    if (o_draft.list_undo.empty()) {
        return false;
    }
    o_draft.list_redo.push_back(o_draft.s_text);
    o_draft.s_text = o_draft.list_undo.back();
    o_draft.list_undo.pop_back();
    o_draft.revision += 1.0;
    o_draft.is_validated = false;
    o_draft.is_approved = false;
    o_draft.s_status = "Needs validation";
    o_draft.is_dirty = true;
    return true;
}

bool desktop_draft_redo(desktop_draft_state_o& o_draft) {
    if (o_draft.list_redo.empty()) {
        return false;
    }
    o_draft.list_undo.push_back(o_draft.s_text);
    o_draft.s_text = o_draft.list_redo.back();
    o_draft.list_redo.pop_back();
    o_draft.revision += 1.0;
    o_draft.is_validated = false;
    o_draft.is_approved = false;
    o_draft.s_status = "Needs validation";
    o_draft.is_dirty = true;
    return true;
}

bool desktop_draft_save_as(const desktop_draft_state_o& o_draft, const std::string& s_path,
                           std::string& s_error) {
    if (s_path == o_draft.s_path && desktop_draft_external_changed(o_draft)) {
        s_error = "document changed on disk; review before replacement";
        return false;
    }
    return desktop_write_private_file(s_path, o_draft.s_text, s_error);
}

bool desktop_draft_store_recovery(const desktop_paths_o& o_paths,
                                  const desktop_draft_state_o& o_draft, std::string& s_error) {
    const std::string s_path = join_path(o_paths.s_state_home, "linux-engram/draft.json");
    json_value_o o_value = json_make_object();
    json_object_set(o_value, "schema", json_make_string("desktop-draft/v1"));
    json_object_set(o_value, "path", json_make_string(o_draft.s_path));
    json_object_set(o_value, "text", json_make_string(o_draft.s_text));
    json_object_set(o_value, "status", json_make_string(o_draft.s_status));
    json_object_set(o_value, "revision", json_make_number(o_draft.revision));
    return desktop_write_private_file(s_path, json_write_canonical(o_value), s_error);
}

bool desktop_draft_recover(const desktop_paths_o& o_paths, desktop_draft_state_o& o_draft,
                           std::string& s_error) {
    const std::string s_path = join_path(o_paths.s_state_home, "linux-engram/draft.json");
    const file_read_result_o o_read = file_system_read_text(s_path);
    if (!o_read.is_ok) {
        s_error = "no recovery draft";
        return false;
    }
    json_value_o o_value;
    if (!parse_json_object(o_read.s_content, o_value, s_error)) {
        return false;
    }
    desktop_draft_from_manifest(string_field(o_value, "path"), string_field(o_value, "text"),
                                o_draft);
    o_draft.s_status = string_field(o_value, "status");
    const json_value_o* p_revision = json_object_get(o_value, "revision");
    if (nullptr != p_revision && json_value_o::kind_e::number_value == p_revision->kind) {
        o_draft.revision = p_revision->number_data;
    }
    o_draft.is_dirty = true;
    return true;
}

bool desktop_draft_external_changed(const desktop_draft_state_o& o_draft) {
    if (o_draft.s_path.empty()) {
        return false;
    }
    const file_read_result_o o_read = file_system_read_text(o_draft.s_path);
    if (!o_read.is_ok) {
        return !o_draft.s_original_text.empty();
    }
    return o_read.s_content != o_draft.s_original_text;
}

bool desktop_cli_validate(const desktop_cli_adapter_o& o_adapter,
                          desktop_draft_state_o& o_draft,
                          desktop_cli_result_o& o_result) {
    const desktop_paths_o o_paths = desktop_paths_resolve();
    const std::string s_directory = join_path(o_paths.s_runtime_dir, "linux-engram");
    std::string s_error;
    if (!desktop_prepare_directory(s_directory, s_error)) {
        o_result.s_error = s_error;
        return false;
    }
    const std::string s_snapshot =
        join_path(s_directory, "validate-" + std::to_string(::getpid()) + ".json");
    if (!desktop_write_private_file(s_snapshot, o_draft.s_text, s_error)) {
        o_result.s_error = s_error;
        return false;
    }
    o_result = run_json_command(
        o_adapter, {"validate", "--manifest", s_snapshot, "--json"}, "intent-validate/v1");
    ::unlink(s_snapshot.c_str());
    if (!o_result.is_ok) {
        return false;
    }
    const double d_revision = o_draft.revision;
    const json_value_o* p_valid = json_object_get(o_result.json, "valid");
    if (nullptr != p_valid && json_value_o::kind_e::boolean_value == p_valid->kind &&
        p_valid->boolean_data) {
        o_draft.validated_revision = d_revision;
        o_draft.is_validated = true;
        o_draft.s_status = "Valid";
    } else {
        o_draft.validated_revision = d_revision;
        o_draft.is_validated = false;
        o_draft.s_status = "Invalid";
    }
    return true;
}

bool desktop_cli_discover(const desktop_cli_adapter_o& o_adapter,
                          desktop_cli_result_o& o_result) {
    o_result = run_json_command(o_adapter, {"discover", "--json"}, "intent-discover/v1");
    return o_result.is_ok;
}

bool desktop_cli_plan_compare(const desktop_cli_adapter_o& o_adapter,
                              const std::string& s_manifest_path,
                              const std::string& s_distro_a,
                              const std::string& s_distro_b,
                              desktop_cli_result_o& o_compare) {
    desktop_cli_result_o o_plan_a;
    desktop_cli_result_o o_plan_b;
    o_plan_a = run_json_command(
        o_adapter, {"plan", "--manifest", s_manifest_path, "--distro", s_distro_a, "--json"},
        "intent-plan/v1");
    if (!o_plan_a.is_ok) {
        o_compare = o_plan_a;
        return false;
    }
    o_plan_b = run_json_command(
        o_adapter, {"plan", "--manifest", s_manifest_path, "--distro", s_distro_b, "--json"},
        "intent-plan/v1");
    if (!o_plan_b.is_ok) {
        o_compare = o_plan_b;
        return false;
    }
    o_compare = desktop_cli_result_o();
    o_compare.is_ok = true;
    o_compare.s_schema = "desktop-plan-compare/v1";
    o_compare.json = json_make_object();
    json_object_set(o_compare.json, "schema", json_make_string(o_compare.s_schema));
    json_object_set(o_compare.json, "first", o_plan_a.json);
    json_object_set(o_compare.json, "second", o_plan_b.json);
    return true;
}

bool desktop_cli_check(const desktop_cli_adapter_o& o_adapter,
                       const std::string& s_manifest_path,
                       desktop_cli_result_o& o_result) {
    o_result = run_json_command(
        o_adapter, {"check", "--manifest", s_manifest_path, "--json"}, "intent-check/v1");
    return o_result.is_ok;
}

bool desktop_cli_diff(const desktop_cli_adapter_o& o_adapter,
                      const std::string& s_manifest_path,
                      desktop_cli_result_o& o_result) {
    o_result = run_json_command(
        o_adapter, {"diff", "--manifest", s_manifest_path, "--json"}, "intent-diff/v1");
    return o_result.is_ok;
}

bool desktop_cli_export(const desktop_cli_adapter_o& o_adapter,
                        const std::string& s_manifest_path,
                        const std::string& s_output_path,
                        desktop_cli_result_o& o_result) {
    o_result = run_json_command(
        o_adapter,
        {"export", "--manifest", s_manifest_path, "--output", s_output_path, "--checksum",
         s_output_path + ".sha256"},
        std::string());
    return o_result.is_ok;
}

bool desktop_cli_import(const desktop_cli_adapter_o& o_adapter,
                        const std::string& s_input_path,
                        const std::string& s_checksum_path,
                        const std::string& s_output_path,
                        desktop_cli_result_o& o_result) {
    o_result = run_json_command(
        o_adapter,
        {"import", "--input", s_input_path, "--checksum", s_checksum_path, "--output",
         s_output_path, "--json"},
        "intent-import/v1");
    return o_result.is_ok;
}

bool desktop_cli_apply_preview(const desktop_cli_adapter_o& o_adapter,
                               const std::string& s_manifest_path,
                               const std::string& s_distro,
                               const std::string& s_plan_path,
                               desktop_cli_result_o& o_result) {
    desktop_cli_result_o o_plan = run_json_command(
        o_adapter,
        {"plan", "--manifest", s_manifest_path, "--distro", s_distro, "--json"},
        "intent-plan/v1");
    if (!o_plan.is_ok) {
        o_result = o_plan;
        return false;
    }
    std::string s_error;
    if (!desktop_write_private_file(s_plan_path, json_write_canonical(o_plan.json) + "\n",
                                    s_error)) {
        o_result.s_error = s_error;
        return false;
    }
    o_result = run_json_command(
        o_adapter,
        {"apply", "--manifest", s_manifest_path, "--plan", s_plan_path, "--distro", s_distro,
         "--dry-run", "--json"},
        "intent-report/v1");
    if (o_result.is_ok && "dry-run" != string_field(o_result.json, "mode")) {
        o_result.s_error = "apply preview did not return dry-run mode";
        o_result.is_ok = false;
    }
    return o_result.is_ok;
}

bool desktop_cli_apply(const desktop_cli_adapter_o& o_adapter,
                       const std::string& s_manifest_path,
                       const std::string& s_plan_path,
                       const std::string& s_distro,
                       const std::string& s_report_path,
                       desktop_cli_result_o& o_result) {
    o_result = run_json_command(
        o_adapter,
        {"apply", "--manifest", s_manifest_path, "--plan", s_plan_path, "--distro", s_distro,
         "--yes", "--report", s_report_path, "--json"},
        "intent-report/v1");
    return o_result.is_ok;
}

bool desktop_compose(const desktop_cli_adapter_o& o_adapter,
                     const std::vector<std::string>& list_source_paths,
                     const std::vector<desktop_selection_item_o>& list_selection,
                     const std::map<std::string, int>& map_decisions,
                     const std::string& s_output_path,
                     desktop_cli_result_o& o_result) {
    const desktop_paths_o o_paths = desktop_paths_resolve();
    const std::string s_directory = join_path(o_paths.s_runtime_dir, "linux-engram");
    std::string s_error;
    if (!desktop_prepare_directory(s_directory, s_error)) {
        o_result.s_error = s_error;
        return false;
    }
    const std::string s_selection =
        join_path(s_directory, "selection-" + std::to_string(::getpid()) + ".json");
    json_value_o o_selection = json_make_object();
    json_object_set(o_selection, "schema", json_make_string("intent-selection/v1"));
    json_value_o o_items = json_make_array();
    for (const auto& o_item : list_selection) {
        json_value_o o_entry = json_make_object();
        if (!o_item.s_source.empty()) {
            json_object_set(o_entry, "source", json_make_string(o_item.s_source));
        }
        json_object_set(o_entry, "intent", json_make_string(o_item.s_intent));
        json_object_set(o_entry, "ability", json_make_string(o_item.s_ability));
        json_array_push(o_items, std::move(o_entry));
    }
    json_object_set(o_selection, "items", std::move(o_items));
    json_value_o o_decisions = json_make_object();
    for (const auto& o_decision : map_decisions) {
        json_object_set(o_decisions, o_decision.first, json_make_number(o_decision.second));
    }
    json_object_set(o_selection, "decisions", std::move(o_decisions));
    if (!desktop_write_private_file(s_selection, json_write_canonical(o_selection), s_error)) {
        o_result.s_error = s_error;
        return false;
    }
    std::vector<std::string> list_arguments = {"compose"};
    for (const std::string& s_path : list_source_paths) {
        list_arguments.push_back("--source");
        list_arguments.push_back(s_path);
    }
    list_arguments.push_back("--selection");
    list_arguments.push_back(s_selection);
    if (!s_output_path.empty()) {
        list_arguments.push_back("--output");
        list_arguments.push_back(s_output_path);
    }
    list_arguments.push_back("--json");
    o_result = run_json_command(o_adapter, list_arguments, "intent-compose/v1");
    ::unlink(s_selection.c_str());
    return o_result.is_ok;
}

} // namespace intent
