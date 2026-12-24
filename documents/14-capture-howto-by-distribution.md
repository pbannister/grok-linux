# Capture How-To by Distribution

This How-To describes how to capture an existing Linux configuration into an intent manifest.
Capture is read-only and never edits the host.
Discovery proposes candidate intents and evidence; a human still edits and approves the manifest.

## Shared capture steps

1. Run `linux-engram discover --format text` for a readable summary.
   Run `linux-engram discover --json --output "$HOME/intent-proposal.json"` for a sanitized `intent-discover/v1` proposal.
2. Review the proposal's intents, confidence, evidence, fired rules, and residue candidates.
3. Copy `dataflow.in/intent-v0-example.json` or an existing manifest, then replace its intents with confirmed abilities.
4. Add typed checks, constraints, owner attestations, data backup references, and secret IDs only.
   Never put secret values, browser profiles, or large data into the manifest.
5. Validate with `linux-engram validate --manifest FILE`.
6. Export the approved manifest with `linux-engram export --manifest FILE --output FILE --checksum FILE`.
7. Save `intent-secrets.json` separately with mode `0600`; keep it out of Git and off the manifest.
8. Use `linux-engram discover --root /mnt` to inspect a mounted target root without changing it.

## Distribution differences

| Distribution | Auto target | Discovery package evidence | Native package inventory |
|---|---|---|---|
| Ubuntu or Debian | `ubuntu` | Reads `/var/lib/dpkg/status` | `dpkg-query -W -f='${Status}\t${Package}\n'` |
| Fedora, RHEL, or CentOS | `fedora` | No package database evidence | `rpm -qa` or `dnf list installed` |
| Arch, Manjaro, or EndeavourOS | `arch` | No package database evidence | `pacman -Qqe` |
| Omarchy | `omarchy` | No package database evidence | `pacman -Qqe` |
| openSUSE or SLES | `opensuse` | No package database evidence | `rpm -qa` or `zypper search --installed-only` |

All targets still collect host, kernel, memory, desktop-entry, and systemd-unit evidence.
Capture package lists with the native command only as a review aid; discovery does not import those files.

### Ubuntu and Debian

- Discovery reads installed packages from `/var/lib/dpkg/status`, so proposals include `package:` evidence.
- Ubuntu and Debian both resolve to the `ubuntu` target.
- Use `binary-present`, `package-installed`, `service-active`, and desktop-entry checks for abilities.
- Validate the manifest before export; keep the example attestation pattern for backup and encryption when no typed probe exists.

### Fedora, RHEL, and CentOS

- `ID=fedora`, `ID=rhel`, or `ID=centos` resolves to the `fedora` target.
- Discovery has no RPM package evidence yet; review `rpm -qa` or `dnf list installed` and encode abilities and checks manually.
- `package-installed` checks work through `rpm -q`.
- Use `service-active` and `service-enabled` for systemd units and `desktop-entry-present` for desktop files.

### Arch

- `ID=arch`, `ID=manjaro`, or `ID=endeavouros` resolves to the `arch` target.
- Discovery has no package database evidence; review `pacman -Qqe` and encode the confirmed abilities manually.
- `package-installed` checks report UNKNOWN on a pacman-only host; use `binary-present`, `path-exists`, or `desktop-entry-present` instead.
- Record one FreeCAD channel and one OrcaSlicer channel to avoid capturing duplicate installs as intent.

### Omarchy

- Omarchy reports `ID=omarchy` and `ID_LIKE=arch`; auto-detection resolves it to the `omarchy` target.
- Older Omarchy releases reporting `ID=arch` resolve to `arch` and use the same `pacman` provider.
- Omarchy uses `pacman` with the Omarchy package repository and optional AUR via `yay`; use `pacman -Qqe` for package review.
- Omarchy uses Hyprland and Quickshell rather than GNOME; capture compositor-equivalent desktop abilities and do not expect GNOME-specific checks to pass.
- `package-installed` checks report UNKNOWN on Omarchy; prefer `binary-present`, `path-exists`, or `service-active`.
- Omarchy defaults to LUKS, btrfs snapshots with snapper, and the Limine bootloader; record owner attestations when `/etc/crypttab` does not represent the encryption state.
- Omarchy system updates and migrations run through `omarchy-update`; capture them as owner or installer responsibilities, not tool actions.

### openSUSE

- `ID=opensuse`, `opensuse-leap`, `opensuse-tumbleweed`, or `sles` resolves to the `opensuse` target.
- Discovery has no package database evidence; review `rpm -qa` or `zypper search --installed-only` and encode abilities and checks manually.
- `package-installed` checks work through `rpm -q`.
- Use `service-active` and `service-enabled` for systemd units and `desktop-entry-present` for desktop files.

## Manifest capture checklist

- Confirm each intent and ability ID with the owner; keep host-local labels as aliases only.
- Map every required constraint to a typed check or an unexpired owner attestation.
- Put backup tool and target references under `data`; keep large data out of the manifest and repository.
- List secret IDs, purpose, and required flags only; values stay in `intent-secrets.json`.
- Run `linux-engram validate --manifest FILE`; fix every schema, attestation, catalog, and check error before export.
- Run `linux-engram export --manifest FILE --output FILE --checksum FILE` and commit the small manifest and sidecar only.
