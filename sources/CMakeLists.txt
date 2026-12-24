cmake_minimum_required(VERSION 3.16)
project(intent_configuration_tool LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_compile_options(-Wall -Wextra -Wpedantic -Werror)

option(INTENT_STATIC_LINK "Link tool binaries statically when supported" ON)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")

file(READ "${CMAKE_CURRENT_SOURCE_DIR}/data/intent_catalog.json" INTENT_CATALOG_JSON)
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/generated")
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/generated/intent_catalog_data.h"
    "inline const char* const A_INTENT_CATALOG_JSON = R\"INTENT_CATALOG(${INTENT_CATALOG_JSON})INTENT_CATALOG\";\n")

add_library(intent_support STATIC
    core/intent_manifest.cpp
    core/intent_model.cpp
    core/intent_schema.cpp
    core/intent_version.cpp
    util/checksum.cpp
    util/clock.cpp
    util/file_system.cpp
    util/json.cpp
    util/process.cpp
    util/text.cpp
)
target_include_directories(intent_support PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_include_directories(intent_support PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/generated")

add_executable(intent
    main.cpp
    cli/intent_cli.cpp
)
target_link_libraries(intent PRIVATE intent_support)

add_executable(util_tests
    tests/util_tests.cpp
)
target_link_libraries(util_tests PRIVATE intent_support)

add_executable(manifest_tests
    tests/manifest_tests.cpp
)
target_link_libraries(manifest_tests PRIVATE intent_support)

if(INTENT_STATIC_LINK)
    target_link_options(intent PRIVATE -static)
    target_link_options(util_tests PRIVATE -static)
    target_link_options(manifest_tests PRIVATE -static)
endif()
