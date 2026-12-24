cmake_minimum_required(VERSION 3.16)
project(intent_configuration_tool LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_compile_options(-Wall -Wextra -Wpedantic -Werror)

option(INTENT_STATIC_LINK "Link tool binaries statically when supported" ON)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")

file(READ "${CMAKE_CURRENT_SOURCE_DIR}/data/intent_catalog.json" INTENT_CATALOG_JSON)
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/data/provider_catalog.json" INTENT_PROVIDER_CATALOG_JSON)
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/data/intent_rules.json" INTENT_RULES_JSON)
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/generated")
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/generated/intent_catalog_data.h"
    "inline const char* const A_INTENT_CATALOG_JSON = R\"INTENT_CATALOG(${INTENT_CATALOG_JSON})INTENT_CATALOG\";\n")
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/generated/provider_catalog_data.h"
    "inline const char* const A_PROVIDER_CATALOG_JSON = R\"PROVIDER_CATALOG(${INTENT_PROVIDER_CATALOG_JSON})PROVIDER_CATALOG\";\n")
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/generated/intent_rules_data.h"
    "inline const char* const A_INTENT_RULES_JSON = R\"INTENT_RULES(${INTENT_RULES_JSON})INTENT_RULES\";\n")

add_library(intent_support STATIC
    adapters/adapter_apt.cpp
    adapters/adapter_dnf.cpp
    adapters/adapter_pacman.cpp
    adapters/adapter_zypper.cpp
    apply/action.cpp
    apply/action_executor.cpp
    apply/intent_apply.cpp
    apply/intent_lock.cpp
    apply/intent_report.cpp
    apply/intent_secrets.cpp
    check/constraint_check.cpp
    check/intent_check.cpp
    check/intent_diff.cpp
    check/probe_runner.cpp
    check/probe_type.cpp
    core/intent_bundle.cpp
    core/intent_exchange.cpp
    core/intent_manifest.cpp
    core/intent_model.cpp
    core/intent_schema.cpp
    core/intent_version.cpp
    discover/desktop_probe.cpp
    discover/discovery_engine.cpp
    discover/host_probe.cpp
    discover/intent_rule_catalog.cpp
    discover/package_probe.cpp
    discover/service_probe.cpp
    plan/intent_plan.cpp
    plan/provider_catalog.cpp
    plan/provider_resolver.cpp
    util/checksum.cpp
    util/clock.cpp
    util/file_system.cpp
    util/json.cpp
    util/process.cpp
    util/text.cpp
)
target_include_directories(intent_support PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_include_directories(intent_support PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/generated")

add_executable(linux-engram
    main.cpp
    cli/intent_cli.cpp
)
target_link_libraries(linux-engram PRIVATE intent_support)

add_executable(util_tests
    tests/util_tests.cpp
)
target_link_libraries(util_tests PRIVATE intent_support)

add_executable(manifest_tests
    tests/manifest_tests.cpp
)
target_link_libraries(manifest_tests PRIVATE intent_support)

add_executable(vertical_slice_tests
    tests/vertical_slice_tests.cpp
)
target_link_libraries(vertical_slice_tests PRIVATE intent_support)

add_executable(discovery_tests
    tests/discovery_tests.cpp
)
target_link_libraries(discovery_tests PRIVATE intent_support)

add_executable(export_tests
    tests/export_tests.cpp
)
target_link_libraries(export_tests PRIVATE intent_support)

add_executable(desktop_tests
    tests/desktop_tests.cpp
    desktop/desktop_core.cpp
)
target_link_libraries(desktop_tests PRIVATE intent_support)

option(INTENT_BUILD_DESKTOP "Build the optional GTK 4 desktop application" ON)
find_package(PkgConfig QUIET)
if(PkgConfig_FOUND)
    pkg_check_modules(GTK4 QUIET IMPORTED_TARGET gtk4)
endif()
if(INTENT_BUILD_DESKTOP AND GTK4_FOUND)
    add_executable(linux-engram-desktop
        desktop/desktop_app.cpp
        desktop/desktop_core.cpp
    )
    target_link_libraries(linux-engram-desktop PRIVATE intent_support PkgConfig::GTK4)
    set_target_properties(linux-engram-desktop PROPERTIES POSITION_INDEPENDENT_CODE ON)
else()
    message(STATUS "Desktop application skipped: GTK 4 or build option unavailable")
endif()

if(INTENT_STATIC_LINK)
    target_link_options(linux-engram PRIVATE -static)
    target_link_options(util_tests PRIVATE -static)
    target_link_options(manifest_tests PRIVATE -static)
    target_link_options(vertical_slice_tests PRIVATE -static)
    target_link_options(discovery_tests PRIVATE -static)
    target_link_options(export_tests PRIVATE -static)
endif()
