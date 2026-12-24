#ifndef INTENT_CORE_INTENT_MANIFEST_H
#define INTENT_CORE_INTENT_MANIFEST_H

#include <string>

namespace intent {

std::string intent_manifest_default_path();
bool intent_manifest_read_file_text(const std::string& s_path, std::string& s_text,
                                    std::string& s_error);

} // namespace intent

#endif // INTENT_CORE_INTENT_MANIFEST_H
