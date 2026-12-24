# Task: Implement M6 minimal-dependency bootstrap

## TASK-DESCRIPTION
- Create: `prompts/tasks/09-intent-configuration-bootstrap.md`
- Modify: `prompts/tasks/00-tasks.md`
- Modify: `documents/07-distribution-agnostic-intent-tool.md`
- Create: `scripts/program-release.sh`
- Create: `scripts/program-install.sh`
- Modify: `Makefile`
- Create: `tests/63-program-bootstrap.sh`
- Create: `tests/live/52-program-bootstrap-live.sh`
- Modify: `TODO.md`
Implement milestone M6 in `documents/08-cpp-implementation-plan.md`: produce a static release binary with a strict SHA-256 sidecar, add the non-interactive checksum-verifying `scripts/program-install.sh`, document USB bootstrap and the `--root` experiment, and verify the release binary runs in a minimal environment.

## TASK-OUTPUT
* Report the created and modified files, verification results, and any bootstrap gaps found.
* End with the `VERIFICATION:` line.

## TASK-CONTEXT
<constraint>
Follow `documents/08-cpp-implementation-plan.md` M6 and Minimal-Dependency Bootstrap and Early Installation, plus `prompts/features/04-intent-configuration-tool.md`.
`program-install.sh` must never prompt or read stdin, must fail closed on a missing, malformed, or mismatched checksum, and must verify the binary is static when `ldd` is available.
`make test` covers the bootstrap script with local files under `tests.out/63-program-bootstrap/`; the live-state check stays outside the `tests/*.sh` glob.
</constraint>

## TASK-FILES

| Operation | Path |
|---|---|
| create | `prompts/tasks/09-intent-configuration-bootstrap.md` |
| modify | `prompts/tasks/00-tasks.md` |
| modify | `documents/07-distribution-agnostic-intent-tool.md` |
| create | `scripts/program-release.sh` |
| create | `scripts/program-install.sh` |
| modify | `Makefile` |
| create | `tests/63-program-bootstrap.sh` |
| create | `tests/live/52-program-bootstrap-live.sh` |
| modify | `TODO.md` |

## TASK-VERIFY
- Run: `make test` from the repository root.
- Expected: exit status 0; `make test` reports all tests passed including `63-program-bootstrap.sh`.

## TASK-FEATURES
- `prompts/features/04-intent-configuration-tool.md`

## TASK-ACCEPTANCE
- `INTENT-CONFIG-R011`
- `INTENT-CONFIG-R034`

OUTPUT: the summary of created and modified files, verification results, and any bootstrap gaps, ending with the `VERIFICATION:` line.
