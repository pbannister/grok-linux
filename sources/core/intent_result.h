#ifndef INTENT_CORE_INTENT_RESULT_H
#define INTENT_CORE_INTENT_RESULT_H

#include <string>

namespace intent {

enum class intent_error_kind_e {
    ok,
    usage,
    schema,
    catalog,
    constraint,
    attestation,
    io,
};

struct intent_error_o {
    intent_error_kind_e kind = intent_error_kind_e::ok;
    std::string s_message;
};

inline const char* intent_error_kind_name(intent_error_kind_e e_kind) {
    switch (e_kind) {
    case intent_error_kind_e::ok:
        return "ok";
    case intent_error_kind_e::usage:
        return "usage";
    case intent_error_kind_e::schema:
        return "schema";
    case intent_error_kind_e::catalog:
        return "catalog";
    case intent_error_kind_e::constraint:
        return "constraint";
    case intent_error_kind_e::attestation:
        return "attestation";
    case intent_error_kind_e::io:
        return "io";
    }
    return "schema";
}

} // namespace intent

#endif // INTENT_CORE_INTENT_RESULT_H
