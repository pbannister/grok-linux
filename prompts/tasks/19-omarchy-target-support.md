# Task: Support Omarchy as an Arch-based target

## TASK-DESCRIPTION
- Create: `prompts/tasks/19-omarchy-target-support.md`
- Modify: `prompts/tasks/00-tasks.md`
- Modify: `sources/plan/intent_plan.cpp`
- Modify: `sources/data/provider_catalog.json`
- Modify: `sources/cli/intent_cli.cpp`
- Modify: `tests/21-distro-matrix.sh`
- Modify: `documents/04-rebuild-capability-map.md`
- Modify: `documents/07-distribution-agnostic-intent-tool.md`
- Modify: `documents/11-intent-v0-freeze-and-support.md`
- Modify: `TODO.md`
Add explicit Omarchy support as an Arch-based target: detect `ID=omarchy` from `/etc/os-release`, add Omarchy provider catalog entries using the native `pacman` provider, update CLI help, extend the distribution matrix test for explicit and auto-detected Omarchy planning, and document Omarchy's target traits and limitations.

## TASK-OUTPUT
* Report the Omarchy detection and provider support, test coverage, documentation updates, and modified files.
* End with the `VERIFICATION:` line.

## TASK-CONTEXT
<constraint>
Keep the Ubuntu 26.04 LTS target baseline unchanged; Omarchy is an additional supported target.
Use the existing `pacman` adapter and provider rather than duplicating package manager logic.
Keep the provider catalog schema and version compatible with existing `intent-provider-catalog/v1` manifests.
Record Omarchy's own updater, Limine bootloader, LUKS/btrfs/snapper, and Hyprland/Quickshell desktop as owner or installer responsibilities.
Use the writing guidance for human-facing prose, including one sentence per line and US spelling.
</constraint>
<note>
Omarchy reports `ID=omarchy` and `ID_LIKE=arch`, uses `pacman` with the Omarchy package repository and optional AUR via `yay`, and defaults to LUKS/btrfs/snapper with the Limine bootloader.
Older Omarchy releases that report `ID=arch` already plan through the existing Arch entries.
</note>

## TASK-FILES

| Operation | Path |
|---|---|
| create | `prompts/tasks/19-omarchy-target-support.md` |
| modify | `prompts/tasks/00-tasks.md` |
| modify | `sources/plan/intent_plan.cpp` |
| modify | `sources/data/provider_catalog.json` |
| modify | `sources/cli/intent_cli.cpp` |
| modify | `tests/21-distro-matrix.sh` |
| modify | `documents/04-rebuild-capability-map.md` |
| modify | `documents/07-distribution-agnostic-intent-tool.md` |
| modify | `documents/11-intent-v0-freeze-and-support.md` |
| modify | `TODO.md` |

## TASK-VERIFY
- Run: `make test` from the repository root.
- Expected: exit status 0; `make test` reports all tests passed including `21-distro-matrix.sh` with explicit and auto-detected Omarchy coverage.

OUTPUT: the summary of Omarchy detection and provider support, test coverage, documentation updates, and modified files, ending with the `VERIFICATION:` line.
