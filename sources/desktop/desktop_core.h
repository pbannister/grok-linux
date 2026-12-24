#ifndef INTENT_DESKTOP_DESKTOP_CORE_H
#define INTENT_DESKTOP_DESKTOP_CORE_H

#include "util/json.h"

#include <map>
#include <string>
#include <vector>

namespace intent {

struct desktop_paths_o {
    std::string s_home;
    std::string s_config_home;
    std::string s_data_home;
    std::string s_state_home;
    std::string s_cache_home;
    std::string s_runtime_dir;
    bool is_runtime_fallback = false;
};

struct desktop_document_o {
    std::string s_path;
    std::string s_name;
    std::string s_host;
    std::string s_title;
    bool is_valid = false;
    bool is_private = false;
    bool is_dirty = false;
    double revision = 0.0;
    std::string s_error;
    json_value_o json;
    std::vector<std::string> list_intents;
    std::vector<std::string> list_abilities;
    std::vector<std::pair<std::string, std::string>> list_ability_refs;
};

struct desktop_cli_result_o {
    bool is_ok = false;
    int i_exit_code = 0;
    std::string s_output;
    std::string s_error;
    std::string s_schema;
    json_value_o json;
};

struct desktop_cli_adapter_o {
    std::string s_executable;
    std::string s_diagnostic;
};

struct desktop_selection_item_o {
    std::string s_source;
    std::string s_intent;
    std::string s_ability;
};

struct desktop_draft_state_o {
    std::string s_path;
    std::string s_original_text;
    std::string s_text;
    std::string s_status;
    double revision = 0.0;
    double validated_revision = -1.0;
    unsigned int u_validated_checksum = 0;
    bool is_validated = false;
    bool is_approved = false;
    bool is_dirty = false;
    std::vector<std::string> list_undo;
    std::vector<std::string> list_redo;
};

std::string desktop_env_value(const char* p_name);
std::string desktop_resolve_base(const char* p_variable, const std::string& s_home,
                                 const std::string& s_default_relative);
desktop_paths_o desktop_paths_resolve();
bool desktop_prepare_directory(const std::string& s_path, std::string& s_error);
bool desktop_write_private_file(const std::string& s_path, const std::string& s_content,
                                std::string& s_error);
bool desktop_is_private_filename(const std::string& s_path);
std::string desktop_find_system_resource(const std::string& s_relative,
                                         const desktop_paths_o& o_paths);

desktop_cli_adapter_o desktop_cli_resolve(const desktop_paths_o& o_paths);
desktop_cli_result_o desktop_cli_run(const desktop_cli_adapter_o& o_adapter,
                                     const std::vector<std::string>& list_arguments,
                                     int i_timeout_ms = 30000);

bool desktop_document_open(const std::string& s_path, desktop_document_o& o_document);
bool desktop_document_search(const desktop_document_o& o_document, const std::string& s_query);
bool desktop_library_add(const std::string& s_path, std::vector<desktop_document_o>& list_documents,
                         std::string& s_error);

void desktop_draft_from_manifest(const std::string& s_path, const std::string& s_manifest_text,
                                 desktop_draft_state_o& o_draft);
bool desktop_draft_apply_json(desktop_draft_state_o& o_draft, const std::string& s_text,
                              std::string& s_error);
bool desktop_draft_undo(desktop_draft_state_o& o_draft);
bool desktop_draft_redo(desktop_draft_state_o& o_draft);
bool desktop_draft_save_as(const desktop_draft_state_o& o_draft, const std::string& s_path,
                           std::string& s_error);
bool desktop_draft_recover(const desktop_paths_o& o_paths, desktop_draft_state_o& o_draft,
                           std::string& s_error);
bool desktop_draft_store_recovery(const desktop_paths_o& o_paths,
                                  const desktop_draft_state_o& o_draft, std::string& s_error);
bool desktop_draft_external_changed(const desktop_draft_state_o& o_draft);

bool desktop_cli_validate(const desktop_cli_adapter_o& o_adapter,
                          desktop_draft_state_o& o_draft,
                          desktop_cli_result_o& o_result);
bool desktop_cli_discover(const desktop_cli_adapter_o& o_adapter,
                          desktop_cli_result_o& o_result);
bool desktop_cli_plan_compare(const desktop_cli_adapter_o& o_adapter,
                              const std::string& s_manifest_path,
                              const std::string& s_distro_a,
                              const std::string& s_distro_b,
                              desktop_cli_result_o& o_compare);
bool desktop_cli_check(const desktop_cli_adapter_o& o_adapter,
                       const std::string& s_manifest_path,
                       desktop_cli_result_o& o_result);
bool desktop_cli_diff(const desktop_cli_adapter_o& o_adapter,
                      const std::string& s_manifest_path,
                      desktop_cli_result_o& o_result);
bool desktop_cli_export(const desktop_cli_adapter_o& o_adapter,
                        const std::string& s_manifest_path,
                        const std::string& s_output_path,
                        desktop_cli_result_o& o_result);
bool desktop_cli_import(const desktop_cli_adapter_o& o_adapter,
                        const std::string& s_input_path,
                        const std::string& s_checksum_path,
                        const std::string& s_output_path,
                        desktop_cli_result_o& o_result);
bool desktop_cli_apply_preview(const desktop_cli_adapter_o& o_adapter,
                               const std::string& s_manifest_path,
                               const std::string& s_distro,
                               const std::string& s_plan_path,
                               desktop_cli_result_o& o_result);
bool desktop_cli_apply(const desktop_cli_adapter_o& o_adapter,
                       const std::string& s_manifest_path,
                       const std::string& s_plan_path,
                       const std::string& s_distro,
                       const std::string& s_report_path,
                       desktop_cli_result_o& o_result);

bool desktop_compose(const desktop_cli_adapter_o& o_adapter,
                     const std::vector<std::string>& list_source_paths,
                     const std::vector<desktop_selection_item_o>& list_selection,
                     const std::map<std::string, int>& map_decisions,
                     const std::string& s_output_path,
                     desktop_cli_result_o& o_result);

} // namespace intent

#endif
