#include "cli/intent_cli.h"

#include "core/intent_version.h"

#include <iostream>
#include <string>

namespace intent {

namespace {

const char* const A_USAGE = "Usage: intent <command> [options]\n"
                            "\n"
                            "Commands are added by later milestones.\n"
                            "Options:\n"
                            "  --help, -h       Show this help.\n"
                            "  --version, -V    Show the tool version.\n";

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
    std::cerr << "intent: unsupported command or option: " << s_argument << "\n";
    std::cerr << A_USAGE;
    return 2;
}

} // namespace intent
