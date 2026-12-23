# Task: Implement M1 manifest core and validation

## TASK-DESCRIPTION
- Create: `sources/core/intent_model.cpp`
- Create: `sources/core/intent_model.h`
- Create: `sources/core/intent_manifest.cpp`
- Create: `sources/core/intent_manifest.h`
- Create: `sources/core/intent_schema.cpp`
- Create: `sources/core/intent_schema.h`
- Create: `sources/core/intent_result.h`
- Create: `sources/data/intent_catalog.json`
- Create: `sources/tests/manifest_tests.cpp`
- Create: `dataflow.in/intent-v0-example.json`
- Create: `tests/15-manifest-validate.sh`
- Modify: `sources/CMakeLists.txt`
- Modify: `sources/cli/intent_cli.cpp`
- Modify: `sources/cli/intent_cli.h`
Implement milestone M1 in `documents/08-cpp-implementation-plan.md`: the `intent/v0` model, catalog and rule-catalog provenance fields, attestation structure and active-entry validation, schema validation, canonical manifest bytes and SHA-256 checksum, the `intent validate` command, and the `intent-v0-example.json` fixture using portable catalog slug IDs with host-local aliases and a sample attestation for the fixed test clock `2026-12-23`.

## TASK-OUTPUT
* Report the created and modified files and the verification results.
* End with the `VERIFICATION:` line.

## TASK-CONTEXT
<constraint>
Follow `documents/08-cpp-implementation-plan.md` M1, Manifest and Checks, and Test Strategy, plus `prompts/features/04-intent-configuration-tool.md`.
Validation checks structure, required-constraint binding, active-entry resolution, `renewed_from` links, and date ordering without comparing expiry against today.
`tests/15-manifest-validate.sh` runs in the repository test suite and writes only under `tests.out/15-manifest-validate/`.
</constraint>

## TASK-FILES

| Operation | Path |
|---|---|
| create | `sources/core/intent_model.cpp` |
| create | `sources/core/intent_model.h` |
| create | `sources/core/intent_manifest.cpp` |
| create | `sources/core/intent_manifest.h` |
| create | `sources/core/intent_schema.cpp` |
| create | `sources/core/intent_schema.h` |
| create | `sources/core/intent_result.h` |
| create | `sources/data/intent_catalog.json` |
| create | `sources/tests/manifest_tests.cpp` |
| create | `dataflow.in/intent-v0-example.json` |
| create | `tests/15-manifest-validate.sh` |
| modify | `sources/CMakeLists.txt` |
| modify | `sources/cli/intent_cli.cpp` |
| modify | `sources/cli/intent_cli.h` |

## TASK-VERIFY
- Run: `make program-build` from the repository root.
- Run: `dataflow.out/build/bin/intent validate --manifest dataflow.in/intent-v0-example.json --json` from the repository root.
- Run: `make test` from the repository root.
- Expected: exit status 0; `intent validate` emits `intent-validate/v1` JSON, rejects malformed fixtures with exit 2, `make test` reports all tests passed, and `tests/15-manifest-validate.sh` checks the accepted fixture and rejected malformed cases.

## TASK-FEATURES
- `prompts/features/04-intent-configuration-tool.md`

## TASK-ACCEPTANCE
- `INTENT-CONFIG-R004`
- `INTENT-CONFIG-R023`
- `INTENT-CONFIG-R029`

OUTPUT: the summary of created and modified files and verification results, ending with the `VERIFICATION:` line.
