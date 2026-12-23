# Task: Implement M0 build skeleton and utility foundation

## TASK-DESCRIPTION
- Create: `.clang-format`
- Create: `sources/CMakeLists.txt`
- Create: `sources/main.cpp`
- Create: `sources/cli/intent_cli.cpp`
- Create: `sources/cli/intent_cli.h`
- Create: `sources/core/intent_version.cpp`
- Create: `sources/core/intent_version.h`
- Create: `sources/util/clock.cpp`
- Create: `sources/util/clock.h`
- Create: `sources/util/json.cpp`
- Create: `sources/util/json.h`
- Create: `sources/util/process.cpp`
- Create: `sources/util/process.h`
- Create: `sources/util/file_system.cpp`
- Create: `sources/util/file_system.h`
- Create: `sources/util/text.cpp`
- Create: `sources/util/text.h`
- Create: `sources/util/checksum.cpp`
- Create: `sources/util/checksum.h`
- Create: `sources/tests/util_tests.cpp`
- Create: `scripts/program-build.sh`
- Create: `tests/60-program-unit.sh`
- Modify: `Makefile`
- Modify: `prompts/10-project.md`
Implement milestone M0 in `documents/08-cpp-implementation-plan.md`: the C++17 build skeleton, static build driver, CLI help and version, UTC clock handling, and JSON, process, file, text, and checksum utilities with CMake unit tests and a tool-gated test wrapper.
Add the `make program-build` target while preserving the existing site `build` target, and declare `.clang-format` in the project structure.

## TASK-OUTPUT
* Report the created and modified files and the verification results.
* End with the `VERIFICATION:` line.

## TASK-CONTEXT
<constraint>
Follow `documents/08-cpp-implementation-plan.md` M0, Build System, Style and Build Rules, and Test Strategy, plus `prompts/features/04-intent-configuration-tool.md`.
The C++ test wrapper is tool-gated: use the shared `skip_unless_tool` helper for CMake and the C++ compiler, build under `tests.out/<test-name>/build/`, and report `SKIP: missing tool: <tool>` when absent.
Do not modify `common.in/` or `guidance.in/`.
</constraint>

## TASK-FILES

| Operation | Path |
|---|---|
| create | `.clang-format` |
| create | `sources/CMakeLists.txt` |
| create | `sources/main.cpp` |
| create | `sources/cli/intent_cli.cpp` |
| create | `sources/cli/intent_cli.h` |
| create | `sources/core/intent_version.cpp` |
| create | `sources/core/intent_version.h` |
| create | `sources/util/clock.cpp` |
| create | `sources/util/clock.h` |
| create | `sources/util/json.cpp` |
| create | `sources/util/json.h` |
| create | `sources/util/process.cpp` |
| create | `sources/util/process.h` |
| create | `sources/util/file_system.cpp` |
| create | `sources/util/file_system.h` |
| create | `sources/util/text.cpp` |
| create | `sources/util/text.h` |
| create | `sources/util/checksum.cpp` |
| create | `sources/util/checksum.h` |
| create | `sources/tests/util_tests.cpp` |
| create | `scripts/program-build.sh` |
| create | `tests/60-program-unit.sh` |
| modify | `Makefile` |
| modify | `prompts/10-project.md` |

## TASK-VERIFY
- Run: `make program-build` from the repository root.
- Run: `make test` from the repository root.
- Expected: exit status 0; `dataflow.out/build/bin/intent --version` prints a version string; `make test` reports all tests passed and the C++ wrapper either passes or prints `SKIP: missing tool:` when CMake or a C++ compiler is absent.

## TASK-FEATURES
- `prompts/features/04-intent-configuration-tool.md`

## TASK-ACCEPTANCE
- `INTENT-CONFIG-R011`
- `INTENT-CONFIG-R034`

OUTPUT: the summary of created and modified files and verification results, ending with the `VERIFICATION:` line.
