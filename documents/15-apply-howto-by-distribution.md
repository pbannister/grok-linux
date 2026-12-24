# Apply How-To by Distribution

This How-To describes how to apply an approved intent manifest to each supported Linux distribution.
Complete the backup and restore gate before any destructive change.
Keep the external backup or snapshot available until the rebuilt host passes acceptance checks.

## Before apply

- Validate the manifest with `linux-engram validate --manifest FILE`.
- Confirm the backup and encryption attestations are current; `plan` and `apply` fail closed on missing or expired required constraints.
- Prepare `intent-secrets.json` with mode `0600` when the manifest declares required secrets.
- Review the plan and dry-run before mutating the host.

## Shared apply workflow

1. Plan with `linux-engram plan --manifest FILE --distro auto --json`.
   Review actions, already-satisfied abilities, and gaps; exit 3 means unresolved gaps.
2. Preview with `linux-engram apply --manifest FILE --dry-run`.
   Add `--secrets-file FILE` when the manifest declares required secrets.
   Dry-run runs preflight and executes no package or file changes.
3. Check secrets with `linux-engram secrets check --manifest FILE --secrets-file FILE`.
   Under `sudo`, the secrets file must be owned by the invoking user with mode `0600`.
   A direct root run requires a root-owned `0600` file.
4. Apply with `sudo linux-engram apply --manifest FILE --yes --report FILE`.
   Omit `--yes` only when an interactive terminal confirmation is wanted.
   The tool never self-escalates; it delegates package changes to the native manager.
5. Verify with `linux-engram check --manifest FILE` and `linux-engram diff --manifest FILE`.
   `check` exits 1 when a required check fails; `diff` exits 1 on drift.
6. If apply exits 4, open the printed report path, fix the failed action, then run `sudo linux-engram apply --manifest FILE --resume REPORT`.
   Resume re-runs preflight and skips actions already recorded as complete.

## Distribution differences

| Distribution | `--distro` | Provider | Native apply command | Package check behavior |
|---|---|---|---|---|
| Ubuntu or Debian | `ubuntu` | `apt` | `apt-get install/remove -y` | `package-installed` uses `dpkg-query` |
| Fedora, RHEL, or CentOS | `fedora` | `dnf` | `dnf install/remove -y` | `package-installed` uses `rpm -q` |
| Arch, Manjaro, or EndeavourOS | `arch` | `pacman` | `pacman -S/-R --noconfirm` | `package-installed` is UNKNOWN; use binary or path checks |
| Omarchy | `omarchy` | `pacman` | `pacman -S/-R --noconfirm` | `package-installed` is UNKNOWN; use binary or path checks |
| openSUSE or SLES | `opensuse` | `zypper` | `zypper --non-interactive install/remove` | `package-installed` uses `rpm -q` |

### Ubuntu and Debian

- `--distro ubuntu` or `auto` selects `apt`.
- Plan queries installed packages with `dpkg-query`; apply runs `apt-get install` or `apt-get remove` with `-y`.
- With `--root PATH`, apply adds `-o RootDir=PATH` to `apt-get`.
- Systemd service actions use `systemctl` or `systemctl --user` when present.

### Fedora, RHEL, and CentOS

- `--distro fedora` or `auto` selects `dnf`.
- Plan queries installed packages with `rpm`; apply runs `dnf install` or `dnf remove` with `-y`.
- With `--root PATH`, apply adds `--installroot=PATH` to `dnf`.
- Systemd service actions use `systemctl` or `systemctl --user` when present.
- Pass `--distro fedora` explicitly for derivatives whose `/etc/os-release` ID is not `fedora`, `rhel`, or `centos`.

### Arch

- `--distro arch` or `auto` selects `pacman`.
- Plan queries installed packages with `pacman -Q`; apply runs `pacman -S --noconfirm` or `pacman -R --noconfirm`.
- With `--root PATH`, apply adds `-r PATH` to `pacman`.
- The `package-installed` check does not query pacman and returns UNKNOWN; use `binary-present` or `path-exists` checks for appliances installed through pacman.
- Review the plan for duplicate CAD or slicer channels before applying.

### Omarchy

- `--distro omarchy` or `auto` selects `pacman` through the Omarchy provider entries.
- Plan and apply use the same `pacman` commands as Arch; older Omarchy hosts with `ID=arch` use the `arch` target.
- The `package-installed` check returns UNKNOWN on Omarchy; use `binary-present`, `path-exists`, or `service-active`.
- Do not use the tool for Omarchy system updates or migrations; run `omarchy-update` separately so snapshots and Omarchy migrations run correctly.
- Limine bootloader changes, LUKS, btrfs snapshots with snapper, and Hyprland/Quickshell configuration remain owner or installer responsibilities.
- Desktop acceptance checks should use Hyprland/Quickshell equivalents rather than GNOME-specific checks.

### openSUSE

- `--distro opensuse` or `auto` selects `zypper`.
- Plan queries installed packages with `rpm`; apply runs `zypper --non-interactive install` or `zypper --non-interactive remove`.
- With `--root PATH`, apply adds `--root PATH` to `zypper`.
- Systemd service actions use `systemctl` or `systemctl --user` when present.

## Scope and safety limits

- The shipped provider catalog maps `build-c-cpp`, `edit-code`, `parametric-cad`, and `slicing` to native package actions on each target.
  Abilities without provider entries report gaps and exit 3.
- Apply plans a reviewed provider set; it does not translate package names between distributions.
- Apply holds a lock, records an `intent-report/v1` report, and stops at the first failed action.
- Reports are local workflow state with mode `0600`; they are never exported or included in bundles.
- Rollback depends on the package manager and on the external backup or snapshot; the tool does not promise cross-distribution automatic rollback.
- Use `linux-engram diff --manifest FILE --json` from a timer for drift reporting only; keep apply human-approved.
