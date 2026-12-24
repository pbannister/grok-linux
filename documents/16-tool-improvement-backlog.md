# Tool Improvement Backlog

This document records follow-up improvements for the `linux-engram` tool.
The items are ordered by risk reduction and user value, and the [TODO](../TODO.md#improvements) tracks their status.
All six items are implemented as of 2026-12-24.
Each item names the behavior, why it matters, and the acceptance checks used to verify completion.

## 1. Guard apply with a reviewed plan file

The design in `documents/07-distribution-agnostic-intent-tool.md` describes `apply --plan FILE`, but the CLI does not accept it yet.
Apply recomputes the plan in-process, so a changed host or provider catalog can alter the actions after the owner reviewed a plan.
Add `--plan FILE` to `apply`, recompute the current `intent-plan/v1` digest, and refuse with exit 2 when the plan differs from the reviewed file.

Acceptance checks:

- Export a plan with `linux-engram plan --json` and apply with the matching `--plan FILE`.
- Edit the plan or change the host fixture and verify `apply --plan FILE` refuses before the first mutation.
- Verify the refusal message names the plan digest mismatch and leaves the report and host state unchanged.

## 2. Complete the desktop probe set

`xdg-handler` is recognized by `sources/check/probe_type.cpp` and the schema allowlist, but the probe runner still returns `UNKNOWN`.
The `mime-default` and `gnome-extension-enabled` fields also accept loose inputs without schema validation.
Define the required fields for each desktop probe, validate them during manifest validation, and implement `xdg-handler` with matching, mismatched, and unavailable fixtures.

Acceptance checks:

- A manifest with a valid desktop check validates, and a missing required field is rejected by `validate`.
- `xdg-handler` emits `PASS`, `FAIL`, and `UNKNOWN` against fixture command shims in `check --json`.
- The new checks remain portable and never require a live desktop session under `make test`.

## 3. Handle interruption signals cleanly

Apply now writes progress and marks an in-progress action, but SIGINT or SIGTERM still terminates the process without a controlled final report update.
Add signal handling so an interrupt is recorded in the report, the lock is released when safe, and an action already started remains marked for review.
A signal between actions should leave a resumable report without requiring retry review.

Acceptance checks:

- Interrupt a fixture apply between actions and verify the lock is removed and the report is resumable.
- Interrupt during an action fixture and verify the report requires review before retrying that action.
- A second apply starts cleanly after the interrupted run exits.

## 4. Run acceptance checks after apply

The design says apply verifies the resulting abilities, but `intent_apply_run` currently reports success after the action loop without running `check`.
Run the manifest acceptance checks after a successful apply and include a concise post-apply check summary in `intent-report/v1`.
A failed required check must produce exit 4 with a report that identifies the failing ability or constraint.

Acceptance checks:

- A fixture apply whose shims satisfy the checks reports `success` and includes the check summary.
- A fixture apply whose post-check fails returns exit 4 and names the failing check.
- Dry-run still runs no post-apply check.

## 5. Consume secrets in secret-bearing file templates

The manifest and secrets commands manage secret IDs, and the design allows secrets only in typed file-template actions, but apply does not yet substitute secret values into target content.
Define a non-ambiguous template reference such as `{{secret:id}}`, resolve it only for actions marked `secret_bearing`, and refuse unknown or missing secret IDs before any mutation.
Keep secret values out of argv, logs, reports, and error messages, and preserve mode `0600` on the target file.

Acceptance checks:

- A fixture file-template action renders a secret value into a `0600` target file.
- Missing or unknown secret IDs fail preflight with zero mutations.
- Reports, logs, and failure messages contain no secret value.

## 6. Extend discovery package evidence beyond dpkg

`package_probe_run` reads only `/var/lib/dpkg/status`, so Fedora, Arch, Omarchy, and openSUSE discovery has no package evidence despite planning support.
Add read-only package evidence for pacman databases and query shims for rpm and zypper, with sanitized fixtures for each distribution.
Keep discovery independent of live host state under `make test` and record the package source in evidence provenance.

Acceptance checks:

- Discovery fixtures for Arch/Omarchy, Fedora, and openSUSE produce package evidence without a live host.
- Existing privacy and sanitization tests still pass.
- A missing or unreadable package source degrades to no evidence instead of failing discovery.
