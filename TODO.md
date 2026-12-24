# TODO

## Next

* [x] Start the first rebuild gate before M0: add encrypted backup and restore, decide disk encryption and snapshot strategy, and test a restore (2026-12-23).
* [x] Review `prompts/features/04-intent-configuration-tool.md`, including requirements `R001` through `R041`, and ratify its requirements before M0.
* [x] Review `documents/09-open-questions.md` and decide or accept the proposed defaults for OQ-01 through OQ-23 and HQ-01 through HQ-06 before M0. (Accept proposed defaults.)
* [x] Confirm the C++17 implementation plan in `documents/08-cpp-implementation-plan.md`, including the M1.5 vertical slice and feature requirements `R020`-`R041`, and the first milestone task scope before M0.
* [x] Draft and ratify conforming task files in `prompts/tasks/` for M0, M1, and M1.5 after the feature and open-question reviews (drafted; awaiting ratification).
* [x] After ratifying feature `04`, the open questions, and the C++ plan, write the outcome record under `records/` per `common.in/records/README.md` before starting M0.
* [x] Execute the low-risk cleanup list after review: disabled snap revisions, stale Docker images, old AppImages, duplicate CUPS, unused PulseAudio, and residual-config packages (2026-12-23).
* [x] Review `documents/02-deducing-intent.md` with the owner and confirm or correct the intent confidence ratings (2026-12-23).
* [x] Choose the target distribution and the primary packaging/container policy for the rebuild (2026-12-24).
* [x] Pick one or two adjacent intents from `documents/05-adjacent-intents-and-additions.md` and run one small experiment each before expanding the stack (2026-12-24).
* [x] Run the two candidate configuration experiments from `documents/06-intent-configuration-practices.md`: Home Manager/NixOS VM and Bluefin DX/bootc VM, against the same acceptance checks (2026-12-24, headless smoke scope).

## Tool Implementation

Plan: `documents/08-cpp-implementation-plan.md`.
Requirements: `prompts/features/04-intent-configuration-tool.md`.

* [x] M0 — C++ build skeleton: `.clang-format`, CMake, `make program-build`, static build script, tool-gated C++ test wrapper, CLI help/version, UTC clock, JSON/file/process utilities, static binary check.
* [x] M1 — Manifest core: `intent/v0` model, catalog and rule-catalog provenance, attestation validation, schema validation, canonical checksum, `linux-engram validate`, example fixture.
* [x] M1.5 — Manifest-to-check vertical slice: narrow `linux-engram plan --json`, typed `linux-engram check`, and `linux-engram apply --dry-run` on Ubuntu and Fedora fixtures.
* [x] M2 — Read-only discovery: host/package/desktop/service/hardware probes, rule catalog and fired-rule provenance, sanitized evidence/confidence/residue output, privacy tests, live-state current-host check.
* [x] M3 — Provider catalog and planner: embedded and override catalog validation, apt and dnf adapters, stable action IDs, `linux-engram plan --json` with `intent-plan/v1`, hardware requirement checks, fixture tests.
* [x] M4 — Apply and check MVP: typed actions, confirmation, dry-run, lock, `intent-report/v1` and resume validation, default and explicit report paths, `linux-engram check` probes with expiry/clock checks, protected secret-bearing file output, disposable VM/container tests.
* [x] M5 — Approval, export, and backup workflow: canonical manifest, export/import checksum, `intent-bundle/v1` offline bundle format and template trust, plaintext secrets file template/check/set and permission/redaction tests, `linux-engram diff`; detached signatures deferred beyond v0.
* [x] M6 — Minimal-dependency bootstrap: static release binary verification, USB bootstrap, `scripts/program-install.sh`, `--root` experiment.
* [x] M7 — Distribution breadth: Arch and openSUSE adapters, optional Flatpak/Nix/chezmoi backends, distro fixture sweep.
* [x] M8 — Drift checks and stabilization: read-only check timer example, failure hardening, declared JSON schema freeze (`intent-*` and file formats), support matrix.

## Improvements

Acceptance checks are in [documents/16-tool-improvement-backlog.md](documents/16-tool-improvement-backlog.md).

### Completed improvements

* [x] Guard `apply` with a reviewed plan file: `apply --plan FILE` verifies the plan digest before mutation (2026-12-24).
* [x] Complete the desktop probe set: validate desktop check fields and implement the `xdg-handler` probe (2026-12-24).
* [x] Handle SIGINT and SIGTERM during apply so the report records interruption and the lock is released safely (2026-12-24).
* [x] Run acceptance checks after apply and include a post-apply check summary in `intent-report/v1` (2026-12-24).
* [x] Resolve secret IDs from the plaintext secrets file into secret-bearing file-template actions without exposing values (2026-12-24).
* [x] Extend discovery package evidence beyond dpkg to pacman, rpm, and zypper fixtures for Arch/Omarchy, Fedora, and openSUSE (2026-12-24).
* [x] Reject dry-run reports and reports with missing or unknown modes before `apply --resume` skips any actions (2026-12-24).
* [x] Verify that `apply --dry-run` runs no package or service changes by enabling command logging in `tests/31-apply-check.sh` (2026-12-24).
* [x] Save apply progress before the first change and after each action so interrupted runs can resume from disk (2026-12-24).
* [x] Implement `mime-default` and `gnome-extension-enabled` checks with fixtures for matching, mismatched, and unavailable desktop state (2026-12-24).
* [x] Make `json_value_o` copy nested arrays and objects by value instead of sharing mutable pointers.
* [x] Validate an optional manifest `provider_catalog` pin against the embedded provider catalog.
* [x] Make `linux-engram check` honor the `required` flag for exit status and overall report status.

## Desktop Tool

Review the [desktop requirements](prompts/features/05-desktop-tool.md) and [milestone acceptance checks](documents/20-desktop-implementation-plan.md).
The proposed first release covers D0 through D3.

* [x] Review the [design and XDG conventions](documents/17-desktop-tool-design.md), [interface](documents/18-desktop-interface-design.md), and [CLI extensions](documents/19-desktop-command-integration.md) (2026-12-24).
* [x] D0 — Build the optional desktop application, asynchronous CLI adapter, and isolated XDG tests (2026-12-24).
* [x] D1 — Browse selected engrams, search their contents, and show CLI validation results (2026-12-24).
* [x] D2 — Edit structured fields and JSON with undo, draft recovery, and safe Save As (2026-12-24).
* [x] D3 — Compose selected intents and abilities through the CLI and review conflicts before saving (2026-12-24).
* [x] D4 — Review discovery proposals, approve drafts, and import and export verified engrams (2026-12-24).
* [x] D5 — Compare distribution plans and display check results and drift (2026-12-24).
* [x] D6 — Review privileges and gate apply on reviewed plans, interruption recovery, and post-apply checks (2026-12-24).
* [x] D7 — Package the desktop tool and verify XDG desktop integration, accessibility, and distribution compatibility (2026-12-24).

## Host Open Questions

See `documents/09-open-questions.md` (HQ-01 through HQ-06) for the host intent questions on telephony, Nix, ROCm, multilingual input, Wine, and OVS/LXC.

## Recently Completed

* [x] Start `grok-linux` from `00-project-skeleton` and replace skeleton placeholders (2026-12-23).
* [x] Execute the encrypted external `restic` backup and restore drill for the first rebuild gate (2026-12-23).
* [x] Execute the reviewed low-risk host cleanup: residual configs, disabled snap revisions, old AppImages, stale Docker storage, PulseAudio packages, and duplicate snap CUPS proxy (2026-12-23).
* [x] Review and confirm all 14 intent confidence ratings and the HQ-01 through HQ-06 defaults with the owner (2026-12-23).
* [x] Choose Ubuntu 26.04 LTS baseline and the rebuild packaging, container, and toolchain policy (2026-12-24).
* [x] Run electronics and local-AI adjacent-intent experiments and record results (2026-12-24).
* [x] Run NixOS/Home Manager VM and Bluefin DX/bootc headless configuration experiments against the shared acceptance smoke checks (2026-12-24).
* [x] Add Omarchy as a supported Arch-based `pacman` target (2026-12-24).
* [x] Add concise general, capture, and apply How-To documents (2026-12-24).
* [x] Rename the executable from `intent` to `linux-engram` (2026-12-24).
* [x] Rename the GitHub repository to `linux-engram` and update the remote (2026-12-24).
* [x] Capture the host configuration inventory in `documents/01-host-configuration-inventory.md` (verified 2026-12-23).
* [x] Deduce and document the intent model in `documents/02-deducing-intent.md` (2026-12-23).
* [x] Inventory component fit, cleanup candidates, and alternatives in `documents/03-component-fit-inventory.md` (2026-12-23).
* [x] Write the distribution-portable rebuild capability map in `documents/04-rebuild-capability-map.md` (2026-12-23).
* [x] Document useful additions and adjacent intents in `documents/05-adjacent-intents-and-additions.md` (2026-12-23).
* [x] Replace project pages and extend live-state dashboard for the host summary (2026-12-23).
* [x] Research intent-based host configuration practices in `documents/06-intent-configuration-practices.md` (2026-12-23).
* [x] Design the distribution-agnostic intent configuration tool in `documents/07-distribution-agnostic-intent-tool.md` (2026-12-23).
* [x] Add the C++ implementation plan in `documents/08-cpp-implementation-plan.md`, the consolidated open questions in `documents/09-open-questions.md`, and feature requirements in `prompts/features/04-intent-configuration-tool.md` (2026-12-23).
* [x] Add the plaintext secret preservation plan in `documents/10-secret-preservation-plan.md`, ignore secret filename patterns, and update the tool requirements and open questions (2026-12-23).
* [x] Implement M0 build skeleton and utility foundation with the C++17 tool and tool-gated tests (2026-12-23).
* [x] Implement M1 manifest core, validation, canonical checksum, and example fixture (2026-12-23).
* [x] Implement M1.5 manifest-to-check vertical slice with plan, check, and dry-run apply (2026-12-23).
* [x] Implement M2 read-only discovery with probes, rule catalog, sanitized proposals, residue separation, and fixture/live-state tests (2026-12-23).
* [x] Implement M3 provider catalog overrides, native-first plan resolution, hardware checks, and planner fixture tests (2026-12-23).
* [x] Implement M4 typed probes, constraint expiry checks, apply reports/locks/resume, and plaintext secrets commands (2026-12-23).
* [x] Implement M5 canonical export/import, offline bundle trust, diff reporting, and secret-hygiene tests (2026-12-23).
* [x] Implement M6 static release staging and checksum-verified minimal bootstrap (2026-12-23).
* [x] Implement M7 Arch/openSUSE adapters, provider entries, and distro matrix tests (2026-12-23).
* [x] Implement M8 v0 schema freeze, support matrix, read-only drift timer, and stabilization tests (2026-12-23).
