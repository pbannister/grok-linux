cmake_minimum_required(VERSION 3.16)
project(intent_configuration_tool LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_compile_options(-Wall -Wextra -Wpedantic -Werror)

option(INTENT_STATIC_LINK "Link tool binaries statically when supported" ON)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")

add_library(intent_support STATIC
    core/intent_version.cpp
    util/checksum.cpp
    util/clock.cpp
    util/file_system.cpp
    util/json.cpp
    util/process.cpp
    util/text.cpp
)
target_include_directories(intent_support PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")

add_executable(intent
    main.cpp
    cli/intent_cli.cpp
)
target_link_libraries(intent PRIVATE intent_support)

add_executable(util_tests
    tests/util_tests.cpp
)
target_link_libraries(util_tests PRIVATE intent_support)

if(INTENT_STATIC_LINK)
    target_link_options(intent PRIVATE -static)
    target_link_options(util_tests PRIVATE -static)
endif()
