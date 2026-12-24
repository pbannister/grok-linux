#include "desktop/desktop_core.h"
#include "util/file_system.h"

#include <cstdlib>
#include <iostream>
#include <string>

namespace {

int fail(const std::string& s_message) {
    std::cerr << "desktop_tests: " << s_message << "\n";
    return 1;
}

} // namespace

int main(int i_argument_count, char** p_arguments) {
    if (2 > i_argument_count) {
        return fail("missing output directory");
    }
    const std::string s_root = p_arguments[1];
    std::string s_error;
    if (!intent::desktop_prepare_directory(s_root, s_error)) {
        return fail(s_error);
    }
    const std::string s_home = s_root + "/home";
    ::setenv("HOME", s_home.c_str(), 1);
    ::setenv("XDG_CONFIG_HOME", "relative/path", 1);
    ::setenv("XDG_DATA_HOME", "", 1);
    ::setenv("XDG_STATE_HOME", (s_root + "/state").c_str(), 1);
    ::unsetenv("XDG_CACHE_HOME");
    ::unsetenv("XDG_RUNTIME_DIR");
    const intent::desktop_paths_o o_paths = intent::desktop_paths_resolve();
    if (o_paths.s_config_home != s_home + "/.config") {
        return fail("relative XDG_CONFIG_HOME was not ignored");
    }
    if (o_paths.s_data_home != s_home + "/.local/share") {
        return fail("empty XDG_DATA_HOME did not fall back");
    }
    if (o_paths.s_cache_home != s_home + "/.cache") {
        return fail("unset XDG_CACHE_HOME did not fall back");
    }
    if (!o_paths.is_runtime_fallback || "/" != o_paths.s_runtime_dir.substr(0, 1)) {
        return fail("runtime fallback is not absolute");
    }
    if (!intent::desktop_is_private_filename(s_root + "/intent-secrets.json") ||
        !intent::desktop_is_private_filename(s_root + "/.private-doc.json")) {
        return fail("private filenames were not excluded");
    }
    const std::string s_original_path = intent::desktop_env_value("PATH");
    ::setenv("PATH", "/nonexistent", 1);
    const intent::desktop_cli_adapter_o o_missing =
        intent::desktop_cli_resolve(o_paths);
    if (!o_missing.s_executable.empty() || o_missing.s_diagnostic.empty()) {
        return fail("missing CLI was not diagnosed");
    }
    ::setenv("PATH", s_original_path.c_str(), 1);
    const std::string s_valid = s_root + "/workstation.json";
    const std::string s_invalid = s_root + "/broken.json";
    std::string s_write_error;
    if (!intent::desktop_write_private_file(
            s_valid,
            "{\"schema\":\"intent/v0\",\"host\":\"laptop\",\"intents\":[{\"id\":\"development-workstation\",\"title\":\"Workstation\",\"required\":true,\"abilities\":[{\"id\":\"build-c-cpp\"}]}]}",
            s_write_error) ||
        !intent::desktop_write_private_file(s_invalid, "{not json", s_write_error)) {
        return fail("fixture write failed");
    }
    intent::desktop_document_o o_document;
    if (!intent::desktop_document_open(s_valid, o_document) || !o_document.is_valid ||
        o_document.list_abilities.size() != 1) {
        return fail("valid document did not load");
    }
    if (!intent::desktop_document_search(o_document, "build-c-cpp") ||
        intent::desktop_document_search(o_document, "missing")) {
        return fail("document search is wrong");
    }
    intent::desktop_document_o o_invalid;
    if (!intent::desktop_document_open(s_invalid, o_invalid) || o_invalid.is_valid) {
        return fail("invalid document was not reported invalid");
    }
    std::vector<intent::desktop_document_o> list_documents;
    if (!intent::desktop_library_add(s_valid, list_documents, s_error) ||
        intent::desktop_library_add(s_root + "/.private.json", list_documents, s_error)) {
        return fail("library filtering is wrong");
    }
    intent::desktop_draft_state_o o_draft;
    intent::desktop_draft_from_manifest(s_valid, "{\"intents\":[{\"title\":\"One\"}]}\n", o_draft);
    if (!intent::desktop_draft_apply_json(o_draft, "{\"intents\":[{\"title\":\"Two\"}]}\n",
                                          s_error)) {
        return fail("draft edit failed");
    }
    if (o_draft.revision != 2.0 || !intent::desktop_draft_undo(o_draft) ||
        o_draft.s_text.find("One") == std::string::npos ||
        !intent::desktop_draft_redo(o_draft) ||
        o_draft.s_text.find("Two") == std::string::npos) {
        return fail("draft undo or redo failed");
    }
    if (!intent::desktop_draft_store_recovery(o_paths, o_draft, s_error)) {
        return fail("recovery store failed");
    }
    intent::desktop_draft_state_o o_recovered;
    if (!intent::desktop_draft_recover(o_paths, o_recovered, s_error) ||
        o_recovered.s_text != o_draft.s_text) {
        return fail("recovery load failed");
    }
    const std::string s_saved = s_root + "/saved.json";
    if (!intent::desktop_draft_save_as(o_draft, s_saved, s_error)) {
        return fail("save as failed");
    }
    const intent::file_write_result_o o_overwrite =
        intent::file_system_write_text_atomic(s_valid, "{\"external\":true}", 0600);
    if (!o_overwrite.is_ok || !intent::desktop_draft_external_changed(o_draft)) {
        return fail("external change was not detected");
    }
    std::cout << "desktop_tests: ok\n";
    return 0;
}
