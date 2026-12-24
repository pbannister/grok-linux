# Open Questions

Consolidated open questions for the distribution-agnostic intent tool and the host intent model, verified 2026-12-23.
Each item has a proposed default so work can proceed if the human does not override it.
When an item is decided, update this document and write the outcome record under `records/` after human review.

## Tool Decisions

### OQ-01 — Manifest expressiveness

- Question: what is the smallest `intent/v0` schema that expresses "equivalent ability" without becoming a programming language?
- Proposed default: abilities with stable IDs, provider hints, constraints, typed checks, and secret/data references only; no arbitrary scripting.
- Impact: schema, discovery output, planner design.

### OQ-02 — Exact versus equivalent providers

- Question: when may the planner substitute a different provider than the one on the old host?
- Proposed default: provider hints are advisory; exact providers require an explicit pin, while abilities may be satisfied by any allowed provider that passes the acceptance checks.
- Impact: manifest fields, plan reporting, user trust.

### OQ-03 — Scope boundary for base install, backup, secrets, and dotfiles

- Question: how much does the tool own versus delegate?
- Proposed default: delegate disk encryption/partitioning/boot to the installer, backups to restic/borg, and dotfiles to chezmoi/Home Manager unless a built-in minimal template layer is added later; the tool owns only the plaintext secrets file workflow and manifest references, not encryption or password-manager integration.
- Impact: feature scope and minimal-dependency promise.

### OQ-04 — GUI and desktop acceptance checks

- Question: how should checks verify desktop abilities without coupling to GNOME, KDE, or a headless host?
- Proposed default: prefer binary/version, package, system and user service, file, loopback port, desktop entry, MIME/default handler, GNOME extension, printer queue, hardware capability, and disk probes; run optional desktop-session probes only when a session exists and report `UNKNOWN` or `WARN` otherwise.
- Impact: check schema and provider acceptance quality.

### OQ-05 — First supported distributions

- Question: which distributions are required first, and what is the support policy?
- Proposed default: Ubuntu/Debian (`apt`) and Fedora (`dnf`) first; Arch and openSUSE after the adapter contract and fixtures are stable.
- Impact: adapter work, CI matrix, provider catalog content.

### OQ-06 — Offline trust anchor and signing

- Question: how is an offline USB manifest or binary trusted: checksum in manifest, signed release, signature on manifest, or both?
- Proposed default: checksum the manifest and verify the release binary checksum; treat a manifest checksum as integrity only, so unattended `--yes` apply requires an explicit trust anchor: local human approval or a checksum transported out-of-band through a trusted channel.
- Proposed default: the plaintext secrets file is transported outside Git by trusted media, optionally inside an externally encrypted volume; add optional detached signature later with an external `gpg`/`minisign` helper rather than shipping a crypto stack in v0.
- Status: v0 does not claim signed manifests.
- Impact: security model, offline workflow, minimal dependencies.

### OQ-07 — Rollback guarantees

- Question: what rollback promise is honest when apt, dnf, pacman, and systemd differ?
- Proposed default: always record an undo report and require snapshot/backup for destructive changes; never promise automatic rollback beyond typed file-template undo and package-manager capabilities.
- Impact: apply UX, failure messages, safety policy.

### OQ-08 — Human review interface

- Question: is editing a generated proposal file sufficient, or is a built-in interactive/TUI review required?
- Proposed default: v0 writes a reviewable proposal and requires the human to edit/approve plus `linux-engram validate`; add `linux-engram review` only if that proves awkward.
- Impact: dependency footprint, UX, testability.

### OQ-09 — Discovery privacy allowlist

- Question: which host surfaces may discovery inspect by default?
- Proposed default: OS, package databases, desktop entries, systemd units, listening sockets, hardware files, and named config paths; never browser history, shell history, browser profiles, document contents, environment values, process argument lists, or secret files.
- Proposed default: discovery output is sanitized before writing or display, and raw evidence stays local and outside the repository.
- Impact: discovery rules, privacy boundary, user trust.

### OQ-10 — Residue classification and rule governance

- Question: how are residue rules versioned and reviewed so discovery does not copy accidents as intent?
- Proposed default: versioned `intent_rules.json` with explicit evidence patterns and tests; residue never auto-approves; new rules ship with fixtures; discovery proposals record the rule-catalog version and fired-rule identifiers.
- Impact: discovery accuracy and maintenance.

### OQ-11 — Manifest format and migration

- Question: should `intent/v0` remain JSON, or gain YAML/TOML authoring later?
- Proposed default: JSON wire format in v0 with canonical serializer; add an optional YAML front end only after a real authoring pain point appears.
- Impact: C++ parser dependency, human editability.

### OQ-12 — C++ standard and static linking target

- Question: stay on C++17, and what libc/link strategy is required for the shipped binary?
- Proposed default: C++17 for portability and sibling-project consistency; release binary statically linked, tested on a minimal VM; use a musl/static toolchain only if glibc static issues appear.
- Impact: build tooling, release artifact, supported distros.

### OQ-13 — Provider catalog updates

- Question: is the provider catalog embedded in each binary, external, or both with a signed/supplemental update path?
- Proposed default: embed a versioned catalog in the binary for v0; allow an explicit local override only through `--provider-catalog FILE` on `validate`, `plan`, and `apply`, require schema and catalog-version validation against the manifest and tool, record its namespace, version, and SHA-256 lowercase-hex raw-file checksum in plan provenance, and refuse an incompatible override. See OQ-23 for catalog version compatibility.
- Impact: release cadence, determinism, offline behavior.

### OQ-14 — Application layer policy

- Question: which app layers are in scope and in what priority: native, Flatpak, Homebrew, AppImage, containers, Nix?
- Proposed default: native first; Flatpak as optional second layer; AppImage/container/Homebrew/Nix as explicit provider layers added after v0.
- Impact: provider catalog and apply actions.

### OQ-15 — System settings scope in v0

- Question: do services, firewall, printers, udev, kernel modules, and sysctl belong in v0 or later?
- Proposed default: packages, services, and simple file templates in v0; firewall/sysctl/printing/udev as typed actions after v0 once the action model stabilizes.
- Impact: action schema and safety testing.

### OQ-16 — Command checks and escape hatches

- Question: may a manifest request an arbitrary command check or action?
- Proposed default: no arbitrary shell; provide typed probes and typed actions, with `command-exit`/argv only under an explicit policy opt-in for trusted manifests.
- Impact: security model, provider coverage for niche tools.

### OQ-17 — Plaintext secrets file details

- Question: confirm the plaintext secrets file format, path, permission policy, and whether a `KEY=value` authoring front end is wanted.
- Proposed default: plaintext JSON `intent-secrets/v1`, default path `${XDG_CONFIG_HOME:-$HOME/.config}/intent/intent-secrets.json`, mode `0600`, explicit `--secrets-file` override, and no tool-provided encryption. See `documents/10-secret-preservation-plan.md`.
- Status: direction set by the owner (plaintext file, never in Git); schema/path details open.
- Impact: manifest schema, CLI verbs, backup/transport UX.

### OQ-18 — Data backup references

- Question: should `intent/v0` carry data backup references or leave that entirely outside?
- Proposed default: carry optional IDs and tool/target references for policy checks, but do not operate backup tools in v0.
- Impact: scope and manifest complexity.

### OQ-19 — `--root` and live-install scope

- Question: when does root/live mode become a requirement?
- Proposed default: after Level 1 apply is reliable on two distros; use autoinstall/Ignition/disko only after that.
- Impact: early-install promise and testing matrix.

### OQ-20 — Tool name and CLI namespace

- Question: is `linux-engram` acceptable as the binary/subcommand name, or does it collide with existing tools?
- Proposed default: use `linux-engram` as the binary name; the executable was renamed from `intent` on 2026-12-24, and schema and file names keep their `intent` identifiers.
- Impact: packaging, install path, docs.

### OQ-21 — Portable intent and ability identifiers

- Question: how do exported manifests keep intent and ability identifiers portable across hosts?
- Proposed default: use a versioned catalog of namespaced slug IDs such as `development-workstation` and `parametric-cad` as the manifest identity, keep host-local `INTENT-*` labels as optional aliases only, record the catalog namespace and version in the manifest, and refuse an unknown or incompatible catalog version with a migration hint instead of guessing.
- Impact: manifest schema, discovery catalog, migration, and provider catalog compatibility.

### OQ-22 — Constraint enforcement and attestations

- Question: how are constraints such as encryption and backup enforced when no reliable typed probe exists?
- Proposed default: required constraints map to a typed probe when one exists, such as `block-device-encrypted`; otherwise they require an explicit owner attestation in the manifest `attestations` list with `id`, `constraint`, `subject`, `owner`, `date`, `expires`, `evidence`, and optional `renewed_from`.
- Proposed default: attestations use ISO dates; `expires` is optional and defaults to `date + 90 days`, and when present must be a valid ISO date after `date`; validation checks structure, required binding, single-active resolution, `renewed_from` links, and date ordering without evaluating expiry against today, while check, plan, and apply preflight compare against the current or `--today` UTC date.
- Proposed default: only one attestation per constraint is active; an entry referenced by another active entry's `renewed_from` is superseded and inactive; validation rejects multiple active attestations, missing or cyclic `renewed_from` links, and renewals that do not supersede their predecessor; a superseded entry is ignored rather than failed; check reports PASS outside 14 days of expiry, WARN within 14 days, and FAIL when missing or expired, and a required attestation in the WARN window still permits planning and apply with a visible warning.
- Proposed default: date comparisons use UTC calendar dates and plan, check, and apply accept `--today DATE` for tests and reproducible runs; tests inject a fixed clock so checked-in fixtures never become time-stale.
- Proposed default: an unmet required installer-owned constraint such as encryption or backup is a policy refusal with exit 1 and a manual prerequisite gap before mutation, while exit 3 remains for an unsupported provider or ability.
- Impact: schema, check types, apply refusal, and host verification.

### OQ-23 — Schema, catalog, and tool version compatibility

- Question: how do manifest schema version, intent catalog version, provider catalog version, and tool version interact across upgrades?
- Proposed default: validation checks manifest schema, intent catalog namespace and version, and any manifest-pinned provider catalog version; `sources/data/intent_catalog.json` owns the intent catalog namespace and version and `sources/data/provider_catalog.json` owns the provider catalog version; plan and apply provenance record tool version, intent catalog version, provider catalog version, and distro release; unknown or incompatible versions fail with exit 2 and a migration hint. See OQ-13 for embedded versus external provider catalog updates.
- Impact: validation, migrations, provenance, and offline workflow.

## Host Intent Questions

### HQ-01 — GNOME Calls / telephony

- Question: is GNOME Calls and telephony intended, or residual? The Calls daemon is failed.
- Proposed default: treat as residue until a call workflow is confirmed.
- Impact: keep/remove packages and intent entry.

### HQ-02 — Nix workflow

- Question: is Nix intended as a future workflow or an experiment to remove?
- Proposed default: keep Nix available for the NixOS/Home Manager experiment, but do not count it as current intent.
- Impact: cleanup decision and rebuild path.

### HQ-03 — ROCm host stack

- Question: is `/opt/rocm` required beyond Vulkan llama.cpp?
- Proposed default: keep if Unsloth/PyTorch work needs it; otherwise mark for removal after an experiment.
- Impact: about 16 GiB reclaimable and provider catalog for local AI.

### HQ-04 — Multilingual input

- Question: is CJK/Thai input intended? Fonts and IBus tables exist, but only a US layout is active.
- Proposed default: treat as latent intent; enable one East Asian input source in a trial before deciding.
- Impact: intent confidence and desktop configuration.

### HQ-05 — Wine scope

- Question: is standalone Wine needed beyond Steam Proton?
- Proposed default: keep only if a specific Windows application is identified; otherwise residue.
- Impact: gaming intent and cleanup list.

### HQ-06 — OVS and standalone LXC

- Question: are Open vSwitch and standalone LXC still used, or do Incus and libvirt cover the lab?
- Proposed default: keep Incus and libvirt; remove OVS/LXC if a container/VM inventory confirms no dependency.
- Impact: networking intent and package cleanup.
