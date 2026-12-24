# Task: Rename executable to linux-engram

## TASK-DESCRIPTION
- Create: `prompts/tasks/21-rename-executable-linux-engram.md`
- Modify: `prompts/tasks/00-tasks.md`
- Modify: `sources/CMakeLists.txt`
- Modify: `sources/cli/intent_cli.cpp`
- Modify: `scripts/program-build.sh`
- Modify: `scripts/program-release.sh`
- Modify: `scripts/program-install.sh`
- Modify: `scripts/intent-check-timer.service`
- Modify: `Makefile`
- Modify: `tests/15-manifest-validate.sh`
- Modify: `tests/16-vertical-slice.sh`
- Modify: `tests/17-discovery.sh`
- Modify: `tests/20-provider-plan.sh`
- Modify: `tests/21-distro-matrix.sh`
- Modify: `tests/30-secrets.sh`
- Modify: `tests/31-apply-check.sh`
- Modify: `tests/60-program-unit.sh`
- Modify: `tests/61-export-import-diff.sh`
- Modify: `tests/63-program-bootstrap.sh`
- Modify: `tests/64-stabilization.sh`
- Modify: `tests/live/50-discovery-live.sh`
- Modify: `tests/live/51-apply-live.sh`
- Modify: `tests/live/52-program-bootstrap-live.sh`
- Modify: `tests/live/53-distro-sweep-live.sh`
- Modify: `prompts/features/04-intent-configuration-tool.md`
- Modify: `documents/04-rebuild-capability-map.md`
- Modify: `documents/07-distribution-agnostic-intent-tool.md`
- Modify: `documents/08-cpp-implementation-plan.md`
- Modify: `documents/09-open-questions.md`
- Modify: `documents/10-secret-preservation-plan.md`
- Modify: `documents/11-intent-v0-freeze-and-support.md`
- Modify: `documents/13-intent-tool-howto.md`
- Modify: `documents/14-capture-howto-by-distribution.md`
- Modify: `documents/15-apply-howto-by-distribution.md`
- Modify: `TODO.md`
Rename the executable, CLI usage and error prefix, release artifacts, install target, timer command, tests, and current documentation from `intent` to `linux-engram`.
Keep JSON schemas, manifest formats, secret filenames, and XDG data paths unchanged.

## TASK-OUTPUT
* Report the executable, CLI, script, test, and documentation changes and verification results.
* End with the `VERIFICATION:` line.

## TASK-CONTEXT
<constraint>
Rename only the executable name, command examples, release filenames, and user-facing CLI prefixes.
Keep `intent/v0`, `intent-*` schemas, `intent-secrets.json`, and `~/.config/intent` / `~/.local/state/intent` data paths unchanged.
Update current documentation and tests so all commands and paths refer to `linux-engram`.
Run the full test suite, release staging, and install checks after the rename.
Use the writing guidance for any prose changes, including one sentence per line and US spelling.
</constraint>
<note>
Historical task files and records keep their original wording unless a current command reference must change.
</note>

## TASK-FILES

| Operation | Path |
|---|---|
| create | `prompts/tasks/21-rename-executable-linux-engram.md` |
| modify | `prompts/tasks/00-tasks.md` |
| modify | `sources/CMakeLists.txt` |
| modify | `sources/cli/intent_cli.cpp` |
| modify | `scripts/program-build.sh` |
| modify | `scripts/program-release.sh` |
| modify | `scripts/program-install.sh` |
| modify | `scripts/intent-check-timer.service` |
| modify | `Makefile` |
| modify | `tests/15-manifest-validate.sh` |
| modify | `tests/16-vertical-slice.sh` |
| modify | `tests/17-discovery.sh` |
| modify | `tests/20-provider-plan.sh` |
| modify | `tests/21-distro-matrix.sh` |
| modify | `tests/30-secrets.sh` |
| modify | `tests/31-apply-check.sh` |
| modify | `tests/60-program-unit.sh` |
| modify | `tests/61-export-import-diff.sh` |
| modify | `tests/63-program-bootstrap.sh` |
| modify | `tests/64-stabilization.sh` |
| modify | `tests/live/50-discovery-live.sh` |
| modify | `tests/live/51-apply-live.sh` |
| modify | `tests/live/52-program-bootstrap-live.sh` |
| modify | `tests/live/53-distro-sweep-live.sh` |
| modify | `prompts/features/04-intent-configuration-tool.md` |
| modify | `documents/04-rebuild-capability-map.md` |
| modify | `documents/07-distribution-agnostic-intent-tool.md` |
| modify | `documents/08-cpp-implementation-plan.md` |
| modify | `documents/09-open-questions.md` |
| modify | `documents/10-secret-preservation-plan.md` |
| modify | `documents/11-intent-v0-freeze-and-support.md` |
| modify | `documents/13-intent-tool-howto.md` |
| modify | `documents/14-capture-howto-by-distribution.md` |
| modify | `documents/15-apply-howto-by-distribution.md` |
| modify | `TODO.md` |

## TASK-VERIFY
- Run: `make test` and a local release/install smoke check from the repository root.
- Expected: exit status 0; `make test` reports all tests passed; release staging produces `linux-engram` and `linux-engram.sha256`; installed `linux-engram --version` prints the new name.

## TASK-FEATURES
- `prompts/features/04-intent-configuration-tool.md`

## TASK-ACCEPTANCE
- `INTENT-CONFIG-R009`
- `INTENT-CONFIG-R010`
- `INTENT-CONFIG-R013`

OUTPUT: the summary of executable, CLI, script, test, and documentation changes and verification results, ending with the `VERIFICATION:` line.
