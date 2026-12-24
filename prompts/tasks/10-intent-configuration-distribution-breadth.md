# Task: Implement M7 distribution breadth

## TASK-DESCRIPTION
- Create: `prompts/tasks/10-intent-configuration-distribution-breadth.md`
- Modify: `prompts/tasks/00-tasks.md`
- Modify: `documents/07-distribution-agnostic-intent-tool.md`
- Modify: `sources/CMakeLists.txt`
- Create: `sources/adapters/adapter_pacman.h`
- Create: `sources/adapters/adapter_pacman.cpp`
- Create: `sources/adapters/adapter_zypper.h`
- Create: `sources/adapters/adapter_zypper.cpp`
- Modify: `sources/adapters/adapter_contract.h`
- Modify: `sources/plan/intent_plan.cpp`
- Modify: `sources/apply/action_executor.cpp`
- Modify: `sources/data/provider_catalog.json`
- Create: `tests/21-distro-matrix.sh`
- Create: `tests/live/53-distro-sweep-live.sh`
- Modify: `TODO.md`
Implement milestone M7 in `documents/08-cpp-implementation-plan.md`: add Arch (`pacman`) and openSUSE (`zypper`) adapters and provider catalog entries, extend distro detection and apply execution, add a fixture matrix test for Ubuntu, Fedora, Arch, and openSUSE, document optional backend deferral, and add an explicit live-state container sweep runner.

## TASK-OUTPUT
* Report the created and modified files, verification results, and any distribution gaps found.
* End with the `VERIFICATION:` line.

## TASK-CONTEXT
<constraint>
Follow `documents/08-cpp-implementation-plan.md` M7 and Distribution Adapters, plus `prompts/features/04-intent-configuration-tool.md`.
`make test` uses fixture roots and shims and never mutates the host; the container sweep runner stays outside `tests/*.sh`.
Optional Flatpak, Nix/Home Manager, and chezmoi adapters must not be merged until contract tests exist.
</constraint>

## TASK-VERIFY
- Run: `make test` from the repository root.
- Expected: exit status 0; `make test` reports all tests passed including `21-distro-matrix.sh`.

## TASK-FILES

| Operation | Path |
|---|---|
| create | `prompts/tasks/10-intent-configuration-distribution-breadth.md` |
| modify | `prompts/tasks/00-tasks.md` |
| modify | `documents/07-distribution-agnostic-intent-tool.md` |
| modify | `sources/CMakeLists.txt` |
| create | `sources/adapters/adapter_pacman.h` |
| create | `sources/adapters/adapter_pacman.cpp` |
| create | `sources/adapters/adapter_zypper.h` |
| create | `sources/adapters/adapter_zypper.cpp` |
| modify | `sources/adapters/adapter_contract.h` |
| modify | `sources/plan/intent_plan.cpp` |
| modify | `sources/apply/action_executor.cpp` |
| modify | `sources/data/provider_catalog.json` |
| create | `tests/21-distro-matrix.sh` |
| create | `tests/live/53-distro-sweep-live.sh` |
| modify | `TODO.md` |

## TASK-FEATURES
- `prompts/features/04-intent-configuration-tool.md`

## TASK-ACCEPTANCE
- `INTENT-CONFIG-R012`
- `INTENT-CONFIG-R014`
- `INTENT-CONFIG-R025`

OUTPUT: the summary of created and modified files, verification results, and any distribution gaps, ending with the `VERIFICATION:` line.
