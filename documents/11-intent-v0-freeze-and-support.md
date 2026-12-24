# Intent v0 Freeze and Support Matrix

Freeze date: 2026-12-23.
This document freezes the `intent/v0` manifest and the first-release machine-readable schemas, records the supported distributions and actions, and lists known limitations.

## Frozen Schemas

- Manifest wire format: `intent/v0`; canonical UTF-8 JSON with sorted keys, no insignificant whitespace, minimal escaping, canonical numbers, no duplicate keys, and one trailing newline; SHA-256 lowercase-hex sidecar contains only the digest plus one newline.
- Secrets file format: `intent-secrets/v1`; plaintext JSON outside Git, mode `0600`.
- Offline bundle format: `intent-bundle/v1`.
- Command JSON schemas: `intent-discover/v1`, `intent-validate/v1`, `intent-import/v1`, `intent-plan/v1`, `intent-check/v1`, `intent-diff/v1`, `intent-report/v1`, and `intent-secrets-report/v1`.
- Unknown or incompatible manifest, catalog, provider-catalog, or bundle version values fail closed with exit 2 and a migration hint.
- Additive target support: Omarchy (Arch-based, `pacman`) was added after the freeze on 2026-12-24 without changing existing schema meanings.

## Migration Notes

- `intent/v0` is frozen for the first useful release; additive features must not change existing field meanings or required canonicalization rules.
- Any incompatible manifest change creates `intent/v1` with a documented migration path; `intent/v0` validation must remain available for existing manifests.
- Catalog and provider-catalog version changes are recorded in plan and apply provenance; a manifest pin remains authoritative and incompatible overrides are refused.
- Detached manifest signature verification is deferred beyond v0 and does not alter the v0 checksum or sidecar rules.

## Distribution and Action Support

| Area | Support |
|---|---|
| Native package adapters | Ubuntu/Debian (`apt`), Fedora/RHEL (`dnf`), Arch and Omarchy (`pacman`), openSUSE (`zypper`) |
| Service adapter | `systemd` system and user scope |
| Optional backends | Flatpak, Nix/Home Manager, and chezmoi remain deferred until adapter contract tests exist |
| Typed actions | package install/remove, service enable/disable/restart, file template, and manual steps; sysctl/settings remain limited |
| Checks | binary, package, service, path/file, loopback port, desktop entry, Flatpak, printer queue, hardware/memory/disk, block-device encryption, attestation, and opt-in command-exit probes |
| Secrets | plaintext `intent-secrets/v1` template/check/set with `0600` enforcement and no value output |
| Export/import | canonical manifest, strict SHA-256 sidecar, and `intent-bundle/v1` offline bundle output |

## Read-Only Drift Timer

`scripts/intent-check-timer.service` and `scripts/intent-check-timer.timer` are user-systemd examples for a read-only periodic `linux-engram check --json` run.
They never call `linux-engram apply`; drift results stay in the journal until a human reviews and approves an apply.

## Known Limitations

- Base installation, disk encryption, partitioning, and bootloader management remain installer responsibilities.
- Backups and large user data remain outside the tool; manifests carry references only.
- Secrets are plaintext by design; confidentiality depends on file permissions and trusted transport.
- Package-manager rollback differs by distribution; apply records undo information and a resumable report instead of promising universal rollback.
- Desktop-session and hardware checks may return `UNKNOWN` on headless or minimal hosts; live-state probe coverage varies by distribution.
- Optional Flatpak, Nix/Home Manager, and chezmoi backends are not merged until their adapter contract tests exist.
- Omarchy uses `pacman` provider actions for package installs; system updates, Limine bootloader changes, LUKS/btrfs/snapper rollback, and Hyprland/Quickshell configuration remain owner or installer responsibilities.

## Proposed improvements

Start with resume because a saved preview can cause `apply` to skip work that never ran.
The following checks correspond to the [open improvements](../TODO.md#improvements) in priority order.

### Reject previews on resume

In `sources/apply/intent_apply.cpp`, a dry run lists simulated actions in `completed_action_ids`.
The resume reader accepts those IDs without checking `mode`.
Until this changes, resume only from a report produced by a real apply.

- Save `apply --dry-run --json` output and pass it to `apply --resume` with the same manifest, plan, and host.
- Expect a nonzero exit, a message identifying the invalid mode, and an unchanged input report.
- Repeat with a missing or unrecognized `mode`.
- Confirm that a partial `apply` report still works and that each previously completed action stays skipped.

### Verify dry-run behavior

The command shims in `tests/31-apply-check.sh` log calls only when `TEST_LOG` is set.
The dry-run invocation omits that setting, so an empty log alone proves little.

- Set `TEST_LOG` for both runs of the same fixture and use a fresh log for each run.
- Check that the preview lists planned changes and records no calls to change packages or services.
- Run a confirmed apply against the shims and verify that the log contains the expected calls.

### Preserve progress across interruptions

`sources/apply/intent_apply.cpp` writes the report after the action loop.
An interruption can leave the owner without a record of completed changes.

- Confirm that an unwritable report destination stops apply before the first change.
- Interrupt a fixture run after the first successful action reaches disk and before the next action starts.
- Resume from the saved report and verify that only unfinished actions run.
- If a change may have occurred before its result reached disk, require review before retrying that action.

### Complete desktop checks

`sources/check/probe_type.cpp` recognizes `mime-default` and `gnome-extension-enabled`.
Both currently reach the unimplemented `UNKNOWN` result in `sources/check/probe_runner.cpp`.

For each probe, simulate the desktop query in a fixture without a live desktop session.
Expect `PASS` for a match, `FAIL` for a confirmed mismatch, and `UNKNOWN` when the query cannot run.
Check the individual results in `check --json` before listing either probe as supported.
