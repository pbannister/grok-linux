#ifndef INTENT_CORE_INTENT_BUNDLE_H
#define INTENT_CORE_INTENT_BUNDLE_H

#include <string>
#include <vector>

namespace intent {

struct bundle_template_o {
    std::string s_path;
    std::string s_checksum;
};

struct intent_bundle_o {
    std::string s_schema = "intent-bundle/v1";
    std::string s_created_on;
    std::string s_manifest_checksum;
    std::vector<bundle_template_o> list_templates;
    std::string s_package_cache_reference;
    std::string s_package_cache_checksum;
    std::string s_transport_note;
};

bool intent_bundle_write_file(const std::string& s_path, const intent_bundle_o& o_bundle,
                              std::string& s_error);
bool intent_bundle_validate_file(const std::string& s_path, const std::string& s_manifest_checksum,
                                 const std::vector<std::string>& list_allowed_template_paths,
                                 std::string& s_error);

} // namespace intent

#endif // INTENT_CORE_INTENT_BUNDLE_H
