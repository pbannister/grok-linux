# Task: Implement M3 provider catalog and planner

## TASK-DESCRIPTION
- Create: `prompts/tasks/06-intent-configuration-provider-planner.md`
- Modify: `prompts/tasks/00-tasks.md`
- Modify: `sources/plan/provider_catalog.h`
- Modify: `sources/plan/provider_catalog.cpp`
- Modify: `sources/plan/provider_resolver.h`
- Modify: `sources/plan/provider_resolver.cpp`
- Modify: `sources/plan/intent_plan.h`
- Modify: `sources/plan/intent_plan.cpp`
- Modify: `sources/core/intent_schema.h`
- Modify: `sources/core/intent_schema.cpp`
- Modify: `sources/cli/intent_cli.cpp`
- Create: `tests/20-provider-plan.sh`
- Modify: `TODO.md`
Implement milestone M3 in `documents/08-cpp-implementation-plan.md`: provider catalog override validation with schema/version/raw-file SHA-256 checksum provenance, native-first provider selection with explicit pins, fallback and conflict reporting, hardware requirement checks against the host root, and plan provenance fields.
Add `intent plan`/`apply`/`validate` support for `--provider-catalog FILE` and `--root PATH` where applicable, with fixture tests for the planner cases.

## TASK-OUTPUT
* Report the created and modified files, verification results, and any provider or planner gaps found.
* End with the `VERIFICATION:` line.

## TASK-CONTEXT
<constraint>
Follow `documents/08-cpp-implementation-plan.md` M3, Planning and Applying, Distribution Adapters, and Test Strategy, plus `prompts/features/04-intent-configuration-tool.md`.
A local provider-catalog override loads only through `--provider-catalog FILE`, must pass schema and version validation, records its namespace, version, and raw-file SHA-256 checksum in plan provenance, and is refused when incompatible with the manifest.
`tests/20-provider-plan.sh` runs in `make test`, uses synthetic fixture roots and command shims, writes only under `tests.out/20-provider-plan/`, and never mutates the host.
</constraint>

## TASK-FILES

| Operation | Path |
|---|---|
| create | `prompts/tasks/06-intent-configuration-provider-planner.md` |
| modify | `prompts/tasks/00-tasks.md` |
| modify | `sources/plan/provider_catalog.h` |
| modify | `sources/plan/provider_catalog.cpp` |
| modify | `sources/plan/provider_resolver.h` |
| modify | `sources/plan/provider_resolver.cpp` |
| modify | `sources/plan/intent_plan.h` |
| modify | `sources/plan/intent_plan.cpp` |
| modify | `sources/core/intent_schema.h` |
| modify | `sources/core/intent_schema.cpp` |
| modify | `sources/cli/intent_cli.cpp` |
| create | `tests/20-provider-plan.sh` |
| modify | `TODO.md` |

## TASK-VERIFY
- Run: `make program-build` from the repository root.
- Run: `make test` from the repository root.
- Expected: exit status 0; `make test` reports all tests passed including `20-provider-plan.sh`.

## TASK-FEATURES
- `prompts/features/04-intent-configuration-tool.md`

## TASK-ACCEPTANCE
- `INTENT-CONFIG-R006`
- `INTENT-CONFIG-R012`
- `INTENT-CONFIG-R025`
- `INTENT-CONFIG-R036`

OUTPUT: the summary of created and modified files, verification results, and any provider or planner gaps, ending with the `VERIFICATION:` line.
