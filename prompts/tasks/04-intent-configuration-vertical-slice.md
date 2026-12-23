# Task: Implement M1.5 manifest-to-check vertical slice

## TASK-DESCRIPTION
- Create: `sources/data/provider_catalog.json`
- Create: `sources/plan/provider_catalog.cpp`
- Create: `sources/plan/provider_catalog.h`
- Create: `sources/plan/provider_resolver.cpp`
- Create: `sources/plan/provider_resolver.h`
- Create: `sources/plan/intent_plan.cpp`
- Create: `sources/plan/intent_plan.h`
- Create: `sources/check/probe_type.cpp`
- Create: `sources/check/probe_type.h`
- Create: `sources/check/probe_runner.cpp`
- Create: `sources/check/probe_runner.h`
- Create: `sources/check/intent_check.cpp`
- Create: `sources/check/intent_check.h`
- Create: `sources/apply/action.cpp`
- Create: `sources/apply/action.h`
- Create: `sources/apply/action_executor.cpp`
- Create: `sources/apply/action_executor.h`
- Create: `sources/apply/intent_apply.cpp`
- Create: `sources/apply/intent_apply.h`
- Create: `sources/apply/intent_report.cpp`
- Create: `sources/apply/intent_report.h`
- Create: `sources/adapters/adapter_contract.h`
- Create: `sources/adapters/adapter_apt.cpp`
- Create: `sources/adapters/adapter_apt.h`
- Create: `sources/adapters/adapter_dnf.cpp`
- Create: `sources/adapters/adapter_dnf.h`
- Create: `sources/tests/vertical_slice_tests.cpp`
- Create: `tests/16-vertical-slice.sh`
- Modify: `sources/CMakeLists.txt`
- Modify: `sources/cli/intent_cli.cpp`
- Modify: `sources/cli/intent_cli.h`
Implement milestone M1.5 in `documents/08-cpp-implementation-plan.md`: a narrow vertical slice from the M1 example manifest that validates, emits `intent-plan/v1` JSON for one ability on Ubuntu and Fedora fixtures, runs typed `intent-check/v1` probes, and performs `intent apply --dry-run` without mutation. Extend the slice in M3 and M4 rather than duplicating modules, and report any schema, provider, or check gaps found.

## TASK-OUTPUT
* Report the created and modified files, verification results, and any schema, provider, or check gaps found.
* End with the `VERIFICATION:` line.

## TASK-CONTEXT
<constraint>
Follow `documents/08-cpp-implementation-plan.md` M1.5, Planning and Applying, Distribution Adapters, and Test Strategy, plus `prompts/features/04-intent-configuration-tool.md`.
Keep full discovery and broad adapters out of this task.
`tests/16-vertical-slice.sh` runs in the repository test suite, uses fake host roots and command shims, writes only under `tests.out/16-vertical-slice/`, and never mutates the host.
</constraint>

## TASK-FILES

| Operation | Path |
|---|---|
| create | `sources/data/provider_catalog.json` |
| create | `sources/plan/provider_catalog.cpp` |
| create | `sources/plan/provider_catalog.h` |
| create | `sources/plan/provider_resolver.cpp` |
| create | `sources/plan/provider_resolver.h` |
| create | `sources/plan/intent_plan.cpp` |
| create | `sources/plan/intent_plan.h` |
| create | `sources/check/probe_type.cpp` |
| create | `sources/check/probe_type.h` |
| create | `sources/check/probe_runner.cpp` |
| create | `sources/check/probe_runner.h` |
| create | `sources/check/intent_check.cpp` |
| create | `sources/check/intent_check.h` |
| create | `sources/apply/action.cpp` |
| create | `sources/apply/action.h` |
| create | `sources/apply/action_executor.cpp` |
| create | `sources/apply/action_executor.h` |
| create | `sources/apply/intent_apply.cpp` |
| create | `sources/apply/intent_apply.h` |
| create | `sources/apply/intent_report.cpp` |
| create | `sources/apply/intent_report.h` |
| create | `sources/adapters/adapter_contract.h` |
| create | `sources/adapters/adapter_apt.cpp` |
| create | `sources/adapters/adapter_apt.h` |
| create | `sources/adapters/adapter_dnf.cpp` |
| create | `sources/adapters/adapter_dnf.h` |
| create | `sources/tests/vertical_slice_tests.cpp` |
| create | `tests/16-vertical-slice.sh` |
| modify | `sources/CMakeLists.txt` |
| modify | `sources/cli/intent_cli.cpp` |
| modify | `sources/cli/intent_cli.h` |

## TASK-VERIFY
- Run: `make program-build` from the repository root.
- Run: `make test` from the repository root.
- Expected: exit status 0; `make test` reports all tests passed, and `tests/16-vertical-slice.sh` passes the Ubuntu and Fedora fixture plan, check, and dry-run cases without host mutation.

## TASK-FEATURES
- `prompts/features/04-intent-configuration-tool.md`

## TASK-ACCEPTANCE
- `INTENT-CONFIG-R005`
- `INTENT-CONFIG-R006`

OUTPUT: the summary of created and modified files, verification results, and any recorded gaps, ending with the `VERIFICATION:` line.
