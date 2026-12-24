# Task: Implement M8 drift checks and stabilization

## TASK-DESCRIPTION
- Create: `prompts/tasks/11-intent-configuration-drift-stabilization.md`
- Modify: `prompts/tasks/00-tasks.md`
- Create: `documents/11-intent-v0-freeze-and-support.md`
- Modify: `documents/README.md`
- Modify: `README.md`
- Create: `scripts/intent-check-timer.service`
- Create: `scripts/intent-check-timer.timer`
- Create: `tests/64-stabilization.sh`
- Modify: `TODO.md`
Implement milestone M8 in `documents/08-cpp-implementation-plan.md`: freeze `intent/v0` and the first-release JSON schemas with migration notes, document the support matrix and known limitations, add a read-only daily `intent check` timer example, and add stabilization tests. Confirm existing adapter timeout and resumable partial-failure behavior is covered by the test suite.

## TASK-OUTPUT
* Report the created and modified files, verification results, and any stabilization gaps found.
* End with the `VERIFICATION:` line.

## TASK-CONTEXT
<constraint>
Follow `documents/08-cpp-implementation-plan.md` M8, Output and Exit Codes, and Test Strategy, plus `prompts/features/04-intent-configuration-tool.md`.
The timer example must run only `intent check`, never `intent apply`, and the freeze document must distinguish `intent/v0` migration from additive changes.
`make test` checks the timer and documentation without starting any service or touching the host.
</constraint>

## TASK-VERIFY
- Run: `make test` from the repository root.
- Expected: exit status 0; `make test` reports all tests passed including `64-stabilization.sh`.

## TASK-FILES

| Operation | Path |
|---|---|
| create | `prompts/tasks/11-intent-configuration-drift-stabilization.md` |
| modify | `prompts/tasks/00-tasks.md` |
| create | `documents/11-intent-v0-freeze-and-support.md` |
| modify | `documents/README.md` |
| modify | `README.md` |
| create | `scripts/intent-check-timer.service` |
| create | `scripts/intent-check-timer.timer` |
| create | `tests/64-stabilization.sh` |
| modify | `TODO.md` |

## TASK-FEATURES
- `prompts/features/04-intent-configuration-tool.md`

## TASK-ACCEPTANCE
- `INTENT-CONFIG-R009`
- `INTENT-CONFIG-R040`

OUTPUT: the summary of created and modified files, verification results, and any stabilization gaps, ending with the `VERIFICATION:` line.
