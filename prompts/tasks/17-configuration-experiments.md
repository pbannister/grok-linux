# Task: Run NixOS/Home Manager and Bluefin DX configuration experiments

## TASK-DESCRIPTION
- Host: `configuration-experiment-workspace`
- Host: `nixos-experiment-vm`
- Host: `bluefin-dx-image`
- Host: `local-acceptance-checks`
- Modify: `documents/06-intent-configuration-practices.md`
- Modify: `prompts/tasks/00-tasks.md`
- Modify: `TODO.md`
Run the two candidate configuration experiments from `documents/06-intent-configuration-practices.md` as headless smoke experiments, as selected by the owner on 2026-12-24.
Boot a NixOS 25.11-cloud-based VM with KVM and headless serial access, apply a small declarative flake with Home Manager, verify generation creation and rollback, and run shared acceptance smoke checks inside the VM.
Pull the Bluefin DX bootc OCI image, run the same acceptance smoke checks inside a non-privileged container, and inspect its OS, image, package, and developer-tool baseline.
Record the scope, commands, results, limitations, and recommendation in `documents/06-intent-configuration-practices.md`, and mark the configuration-experiment item complete in `TODO.md`.

## TASK-OUTPUT
* Report the NixOS/Home Manager result, Bluefin DX result, shared acceptance-check findings, limitations, recommendation, and modified files.
* End with the `VERIFICATION:` line.

## TASK-CONTEXT
<constraint>
Use headless smoke experiments only; do not boot full desktop GUI VMs.
Use KVM for the NixOS VM and a non-privileged Docker container for the Bluefin DX check.
Keep experiment artifacts and ephemeral SSH keys outside the repository and never commit secrets or private host details.
Stop any temporary VM and remove temporary artifacts after results are captured; leave existing host services and the restic backup drive untouched.
Use the writing guidance for human-facing prose, including one sentence per line and US spelling.
</constraint>
<note>
Host RAM is limited, so run the NixOS VM and Bluefin DX container sequentially.
The owner baseline remains Ubuntu 26.04 LTS; these experiments test whether either candidate should displace it.
</note>

## TASK-FILES

| Operation | Path |
|---|---|
| host | `configuration-experiment-workspace` |
| host | `nixos-experiment-vm` |
| host | `bluefin-dx-image` |
| host | `local-acceptance-checks` |
| modify | `documents/06-intent-configuration-practices.md` |
| modify | `prompts/tasks/00-tasks.md` |
| modify | `TODO.md` |

## TASK-VERIFY
- Run: shared acceptance smoke checks inside the NixOS VM and the Bluefin DX container, plus NixOS generation rollback verification.
- Expected: both environments emit acceptance status lines, the NixOS VM lists at least two system generations after rollback testing, and the results are recorded in `documents/06-intent-configuration-practices.md`.

OUTPUT: the summary of the NixOS/Home Manager result, Bluefin DX result, shared acceptance-check findings, limitations, recommendation, and modified files, ending with the `VERIFICATION:` line.
