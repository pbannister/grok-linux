# Intent Tool How-To

This How-To shows how to build, run, and verify the standalone intent tool.
The tool is a single static C++17 binary named `linux-engram`.
It has no daemon and no runtime dependency on Python, Node, jq, or curl.

## Build and install

- Build the local binary with `make program-build`.
  The binary is `dataflow.out/build/bin/linux-engram`.
- Stage a release binary and sidecar with `make program-release`.
  The files are `dataflow.out/release/linux-engram` and `dataflow.out/release/linux-engram.sha256`.
- Install a verified release with `PREFIX=$HOME/.local sh scripts/program-install.sh dataflow.out/release/linux-engram dataflow.out/release/linux-engram.sha256`.
  The installer verifies the checksum sidecar and static linkage, then installs `$PREFIX/bin/linux-engram` without prompting.

## Default paths

| Item | Default |
|---|---|
| Manifest | `${XDG_CONFIG_HOME:-$HOME/.config}/intent/intent.json` |
| Manifest checksum | `<manifest>.sha256` |
| Secrets file | `${XDG_CONFIG_HOME:-$HOME/.config}/intent/intent-secrets.json` |
| Apply reports | `${XDG_STATE_HOME:-$HOME/.local/state}/intent/reports/` |
| Offline bundle | No default; pass `--offline-bundle FILE` |

## Standard workflow

1. Discover candidate intents with `linux-engram discover --format text`.
   Use `linux-engram discover --json --output "$HOME/intent-proposal.json"` for a sanitized JSON proposal.
   Discovery is read-only and does not write a manifest.
2. Draft the manifest from the proposal or `dataflow.in/intent-v0-example.json`.
   Record abilities, typed checks, constraints, owner attestations, data backup references, and secret IDs only.
3. Validate the manifest with `linux-engram validate --manifest FILE`.
   Add `--json` for `intent-validate/v1` output.
4. Export the approved manifest with `linux-engram export --manifest FILE --output FILE --checksum FILE`.
   Use `--offline-bundle FILE` for an `intent-bundle/v1` reference.
   Export refuses to overwrite an existing output unless the matching flag is explicit.
5. Import an exported manifest with `linux-engram import --input FILE --checksum FILE`.
   Import verifies the checksum sidecar and canonical form, and prints the manifest unless `--output` or `--json` is given.
6. Plan the target with `linux-engram plan --manifest FILE --distro auto --json`.
   Supported target names are `ubuntu`, `fedora`, `arch`, `omarchy`, and `opensuse`; `auto` reads `/etc/os-release`.
   Plan is read-only and exits 3 when it reports gaps.
7. Preview changes with `linux-engram apply --manifest FILE --dry-run`.
   Dry-run runs preflight and prints actions without mutating the host.
8. Prepare secrets outside Git when the manifest declares any.
   Run `linux-engram secrets template --manifest FILE --secrets-file FILE` to create a `0600` template.
   Fill values with `linux-engram secrets set --secrets-file FILE ID < value-file`, never through command-line arguments.
   Check with `linux-engram secrets check --manifest FILE --secrets-file FILE`.
9. Apply with `sudo linux-engram apply --manifest FILE --yes --report FILE`.
   The tool never self-escalates; package changes require an existing privileged session.
   Use `--secrets-file FILE` when the manifest declares secrets.
10. Verify with `linux-engram check --manifest FILE` and `linux-engram diff --manifest FILE`.
    `check` prints PASS, WARN, FAIL, or UNKNOWN for each check; `diff` reports `clean` or `drift`.

## Apply reports and resume

- Pass `--plan FILE` with `apply` to verify a reviewed `intent-plan/v1` document before mutation.
- Apply writes an `intent-report/v1` JSON report to `--report FILE` or the default report directory, saves progress after each action, and includes the post-apply check summary.
- Report files use mode `0600`; the default report directory uses mode `0700`.
- Exit 4 means apply failed partway through and printed the report path.
- Fix the reported action, then resume with `sudo linux-engram apply --manifest FILE --resume REPORT`.
- `linux-engram apply --resume REPORT` re-runs preflight and skips completed action IDs.
- Add `--json` to any report-producing command to emit stable JSON instead of text.

## Supported checks

The manifest supports these typed checks: `binary-present`, `binary-version-at-least`, `package-installed`, `service-active`, `service-enabled`, `path-exists`, `file-contains`, `port-listening-loopback`, `block-device-encrypted`, `memory-at-least`, `disk-free-at-least`, `desktop-entry-present`, `mime-default`, `xdg-handler`, `gnome-extension-enabled`, `flatpak-app-installed`, `printer-queue-present`, `hardware-capability`, and `command-exit`.

Use `command-exit` only in a trusted manifest with an explicit policy opt-in and timeout.
`package-installed` uses `dpkg-query` or `rpm`; on Arch and Omarchy it reports UNKNOWN, so prefer `binary-present` or `path-exists` there.
`block-device-encrypted` reads `/etc/crypttab`; use an owner attestation when that file does not describe the host's encryption.

## Drift timer

- Example user units live in `scripts/intent-check-timer.service` and `scripts/intent-check-timer.timer`.
- The timer runs read-only `linux-engram check --manifest FILE --json` daily.
- It never runs `linux-engram apply`; a human reviews drift before changing the host.

## Exit codes

| Code | Meaning |
|---:|---|
| 0 | Command succeeded and required checks passed |
| 1 | Policy refusal, required check failure, or drift |
| 2 | Usage error, malformed input, validation failure, or missing confirmation |
| 3 | Plan or apply reported an unsupported ability, provider, or gap |
| 4 | Apply failed and left a resumable report |

## Safety and privacy

- `discover`, `validate`, `export`, `import`, `plan`, `check`, and `diff` never mutate the host.
- `apply` is the only mutating command and requires interactive confirmation or `--yes`.
- The manifest, exports, bundles, reports, and logs never contain secret values.
- Keep `intent-secrets.json` outside Git, owned by the invoking user with mode `0600`, and transport it on trusted media.
- Discovery sanitizes output and skips browser history, shell history, browser profiles, document contents, environment dumps, process arguments, and secret files.
- The manifest checksum proves integrity, not authorship; unattended apply needs local approval or a checksum from a trusted channel.

## Current v0 limitations

- The shipped provider catalog maps `build-c-cpp`, `edit-code`, `parametric-cad`, and `slicing` to native packages for each target.
  Other abilities report gaps until provider entries exist.
- The provider catalog uses `apt`, `dnf`, `pacman`, and `zypper`; all other backends remain deferred.
- Detached manifest signatures are deferred beyond v0.
- Rollback depends on the distribution package manager and any backup or snapshot taken outside the tool.
