# Task: Implement M5 approval and export workflow

## TASK-DESCRIPTION
- Create: `prompts/tasks/08-intent-configuration-export-diff.md`
- Modify: `prompts/tasks/00-tasks.md`
- Modify: `documents/07-distribution-agnostic-intent-tool.md`
- Modify: `sources/CMakeLists.txt`
- Create: `sources/core/intent_exchange.h`
- Create: `sources/core/intent_exchange.cpp`
- Create: `sources/core/intent_bundle.h`
- Create: `sources/core/intent_bundle.cpp`
- Create: `sources/check/intent_diff.h`
- Create: `sources/check/intent_diff.cpp`
- Modify: `sources/cli/intent_cli.cpp`
- Create: `sources/tests/export_tests.cpp`
- Create: `tests/61-export-import-diff.sh`
- Create: `tests/62-secret-hygiene.sh`
- Modify: `TODO.md`
Implement milestone M5 in `documents/08-cpp-implementation-plan.md`: canonical manifest export with SHA-256 sidecar, strict import verification and output behavior, `intent-bundle/v1` offline bundle output with template trust validation, `intent diff` clean/drift reporting, and repository secret-hygiene checks.

## TASK-OUTPUT
* Report the created and modified files, verification results, and any export/import/gap findings.
* End with the `VERIFICATION:` line.

## TASK-CONTEXT
<constraint>
Follow `documents/08-cpp-implementation-plan.md` M5, Manifest and Checks, Output and Exit Codes, and Test Strategy, plus `prompts/features/04-intent-configuration-tool.md`.
Export writes canonical manifest bytes and a strict lowercase-hex plus newline checksum sidecar; import refuses tampered, missing-checksum, or unknown-schema input and never prints secret values.
`make test` uses synthetic fixtures and shims; the host is never mutated.
</constraint>

## TASK-FILES

| Operation | Path |
|---|---|
| create | `prompts/tasks/08-intent-configuration-export-diff.md` |
| modify | `prompts/tasks/00-tasks.md` |
| modify | `documents/07-distribution-agnostic-intent-tool.md` |
| modify | `sources/CMakeLists.txt` |
| create | `sources/core/intent_exchange.h` |
| create | `sources/core/intent_exchange.cpp` |
| create | `sources/core/intent_bundle.h` |
| create | `sources/core/intent_bundle.cpp` |
| create | `sources/check/intent_diff.h` |
| create | `sources/check/intent_diff.cpp` |
| modify | `sources/cli/intent_cli.cpp` |
| create | `sources/tests/export_tests.cpp` |
| create | `tests/61-export-import-diff.sh` |
| create | `tests/62-secret-hygiene.sh` |
| modify | `TODO.md` |

## TASK-VERIFY
- Run: `make program-build` from the repository root.
- Run: `make test` from the repository root.
- Expected: exit status 0; `make test` reports all tests passed including `61-export-import-diff.sh` and `62-secret-hygiene.sh`.

## TASK-FEATURES
- `prompts/features/04-intent-configuration-tool.md`

## TASK-ACCEPTANCE
- `INTENT-CONFIG-R010`
- `INTENT-CONFIG-R015`
- `INTENT-CONFIG-R019`
- `INTENT-CONFIG-R032`
- `INTENT-CONFIG-R041`

OUTPUT: the summary of created and modified files, verification results, and any export/import findings, ending with the `VERIFICATION:` line.
