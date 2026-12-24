# Task: Implement M4 apply and check MVP

## TASK-DESCRIPTION
- Create: `prompts/tasks/07-intent-configuration-apply-check-mvp.md`
- Modify: `prompts/tasks/00-tasks.md`
- Modify: `documents/07-distribution-agnostic-intent-tool.md`
- Modify: `sources/CMakeLists.txt`
- Modify: `sources/check/probe_runner.h`
- Modify: `sources/check/probe_runner.cpp`
- Create: `sources/check/constraint_check.h`
- Create: `sources/check/constraint_check.cpp`
- Modify: `sources/check/intent_check.h`
- Modify: `sources/check/intent_check.cpp`
- Modify: `sources/apply/action.h`
- Modify: `sources/apply/action.cpp`
- Modify: `sources/apply/action_executor.h`
- Modify: `sources/apply/action_executor.cpp`
- Modify: `sources/apply/intent_report.h`
- Modify: `sources/apply/intent_report.cpp`
- Create: `sources/apply/intent_lock.h`
- Create: `sources/apply/intent_lock.cpp`
- Create: `sources/apply/intent_secrets.h`
- Create: `sources/apply/intent_secrets.cpp`
- Modify: `sources/apply/intent_apply.h`
- Modify: `sources/apply/intent_apply.cpp`
- Modify: `sources/plan/provider_catalog.h`
- Modify: `sources/plan/provider_catalog.cpp`
- Modify: `sources/plan/intent_plan.cpp`
- Modify: `sources/cli/intent_cli.cpp`
- Create: `tests/30-secrets.sh`
- Create: `tests/31-apply-check.sh`
- Create: `tests/live/51-apply-live.sh`
- Modify: `tests/16-vertical-slice.sh`
- Modify: `tests/20-provider-plan.sh`
- Modify: `TODO.md`
Implement milestone M4 in `documents/08-cpp-implementation-plan.md`: expanded typed probes, constraint and attestation expiry evaluation in check and preflight, typed apply actions with package/service/file-template execution, lock handling, report paths/modes/symlink checks, resumable report validation, and plaintext secrets template/check/set commands. Add fixture tests and keep the live-state check outside `make test`.

## TASK-OUTPUT
* Report the created and modified files, verification results, and any apply/check gaps found.
* End with the `VERIFICATION:` line.

## TASK-CONTEXT
<constraint>
Follow `documents/08-cpp-implementation-plan.md` M4, Planning and Applying, Output and Exit Codes, and Test Strategy, plus `prompts/features/04-intent-configuration-tool.md`.
`make test` must use synthetic fixture roots, PATH shims, and sandboxed XDG state, and must never mutate the host.
Secrets values must never appear in reports, logs, stdout, stderr, argv, or child environments.
</constraint>

## TASK-FILES

| Operation | Path |
|---|---|
| create | `prompts/tasks/07-intent-configuration-apply-check-mvp.md` |
| modify | `prompts/tasks/00-tasks.md` |
| modify | `documents/07-distribution-agnostic-intent-tool.md` |
| modify | `sources/CMakeLists.txt` |
| modify | `sources/check/probe_runner.h` |
| modify | `sources/check/probe_runner.cpp` |
| create | `sources/check/constraint_check.h` |
| create | `sources/check/constraint_check.cpp` |
| modify | `sources/check/intent_check.h` |
| modify | `sources/check/intent_check.cpp` |
| modify | `sources/apply/action.h` |
| modify | `sources/apply/action.cpp` |
| modify | `sources/apply/action_executor.h` |
| modify | `sources/apply/action_executor.cpp` |
| modify | `sources/apply/intent_report.h` |
| modify | `sources/apply/intent_report.cpp` |
| create | `sources/apply/intent_lock.h` |
| create | `sources/apply/intent_lock.cpp` |
| create | `sources/apply/intent_secrets.h` |
| create | `sources/apply/intent_secrets.cpp` |
| modify | `sources/apply/intent_apply.h` |
| modify | `sources/apply/intent_apply.cpp` |
| modify | `sources/plan/provider_catalog.h` |
| modify | `sources/plan/provider_catalog.cpp` |
| modify | `sources/plan/intent_plan.cpp` |
| modify | `sources/cli/intent_cli.cpp` |
| create | `tests/30-secrets.sh` |
| create | `tests/31-apply-check.sh` |
| create | `tests/live/51-apply-live.sh` |
| modify | `tests/16-vertical-slice.sh` |
| modify | `tests/20-provider-plan.sh` |
| modify | `TODO.md` |

## TASK-VERIFY
- Run: `make program-build` from the repository root.
- Run: `make test` from the repository root.
- Expected: exit status 0; `make test` reports all tests passed including `30-secrets.sh` and `31-apply-check.sh`.

## TASK-FEATURES
- `prompts/features/04-intent-configuration-tool.md`

## TASK-ACCEPTANCE
- `INTENT-CONFIG-R007`
- `INTENT-CONFIG-R008`
- `INTENT-CONFIG-R009`
- `INTENT-CONFIG-R017`
- `INTENT-CONFIG-R018`
- `INTENT-CONFIG-R026`
- `INTENT-CONFIG-R037`
- `INTENT-CONFIG-R038`
- `INTENT-CONFIG-R039`

OUTPUT: the summary of created and modified files, verification results, and any apply or check gaps, ending with the `VERIFICATION:` line.
