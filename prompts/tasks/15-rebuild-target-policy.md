# Task: Record rebuild target and packaging policy

## TASK-DESCRIPTION
- Modify: `documents/04-rebuild-capability-map.md`
- Modify: `prompts/tasks/00-tasks.md`
- Modify: `TODO.md`
Record the owner's 2026-12-24 decision for the rebuild target, desktop application packaging, container and VM stack, and user toolchain managers.
Mark the target distribution and packaging policy item complete in `TODO.md`.

## TASK-OUTPUT
* Report the recorded target distribution, packaging policy, container policy, toolchain policy, and modified files.
* End with the `VERIFICATION:` line.

## TASK-CONTEXT
<constraint>
Record the owner's selected options: Ubuntu 26.04 LTS baseline; native distribution packages first with optional Flatpak and no snapd; Docker CE plus Incus plus libvirt/KVM for the Windows guest; `uv` plus `mise`.
Keep the existing acceptance checklist and rebuild sequence intact.
Use the writing guidance for human-facing prose, including one sentence per line and US spelling.
</constraint>
<note>
The owner chose Ubuntu 26.04 LTS as the baseline on 2026-12-24, subject to revisiting if the NixOS/Home Manager or Bluefin/bootc VM experiments show a better fit.
</note>

## TASK-FILES

| Operation | Path |
|---|---|
| modify | `documents/04-rebuild-capability-map.md` |
| modify | `prompts/tasks/00-tasks.md` |
| modify | `TODO.md` |

## TASK-VERIFY
- Run: `make test` from the repository root.
- Expected: exit status 0.

OUTPUT: the summary of the recorded target distribution, packaging policy, container policy, toolchain policy, and modified files, ending with the `VERIFICATION:` line.
