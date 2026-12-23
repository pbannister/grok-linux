# C++ Implementation Plan: Intent Configuration Tool

Implementation plan verified 2026-12-23.
This plan turns `documents/07-distribution-agnostic-intent-tool.md` into a C++17 implementation with concrete modules, build rules, milestones, and verification.

## Goals and Constraints

- Language: C++17, matching the sibling C++ project and kept portable across current distributions.
- Deliverable: one statically linked `intent` binary with no daemon and no interpreter dependency.
- Runtime dependencies: C++ standard library, Linux `/proc` and `/sys`, `/etc/os-release`, XDG paths, native package-manager commands, and systemd commands where present.
- Build dependencies: CMake, a C++17 compiler, Ninja or Make, and `clang-format`; no third-party runtime libraries.
- No YAML, libcurl, libsystemd, or external JSON library in v0; use an internal JSON parser/writer and embedded provider catalog.
- Read-only commands (`discover`, `validate`, `plan`, `check`, `diff`, `export`) run unprivileged and never mutate the host.
- `apply` is privileged and mutates only through typed actions and native tools.
- Configuration intent is portable; distribution-specific rendering belongs in adapters and provider definitions.
- Secrets remain references in the manifest; values live in a separate plaintext `intent-secrets.json` file outside Git, transported by the user and never encrypted by the tool (`documents/10-secret-preservation-plan.md`).
- Large data and backups remain outside the tool.

## Style and Build Rules

- Follow `common.in/prompts/flavors/02-cpp-conventions.md` for naming and comparisons.
- Compare constants first and write relational comparisons lesser-to-greater.
- Suffix structs and classes with `_o`; prefix index variables with `i_`, strings with `s_`, pointers with `p_`, and objects with `o_`.
- Use long descriptive names in broad scopes and semantic-sort filenames.
- Create a root `.clang-format` in the first implementation milestone and declare it in `prompts/10-project.md`.
- Compile with `-Wall -Wextra -Wpedantic -Werror`.
- Use `std::error_code` and explicit result structs for I/O, parsing, and command failures; reserve exceptions for programming errors.
- Keep one statement per line and one sentence per line in Markdown.
- Invoke external tools with `fork`/`exec` argv arrays and captured output; never route untrusted values through a shell.
- Use 4-space indents in C++ and Markdown.

## Build System

- Put the build definition in `sources/CMakeLists.txt` with `CMAKE_CXX_STANDARD 17` and `CMAKE_CXX_EXTENSIONS OFF`.
- Build output goes under `dataflow.out/build/`, never in source directories; `make clean` removes it.
- Add `scripts/program-build.sh` as the canonical build driver and wire `make build` and `make test` to it.
- Link release builds statically (`-static` where the toolchain permits; otherwise static libstdc++/libgcc plus a documented libc dependency).
- Provide a check that the release binary has no dynamic dependencies (`ldd` reports "not a dynamic executable").
- Keep `intent` as a single executable with static libraries for modules; no runtime data files outside the binary except user-provided manifests and optional catalogs.
- Tests: self-contained C++ unit executables built by CMake plus shell/CLI tests under `tests/`; no external test framework required.
- Use CMake/CTest only if it stays optional; `make test` must run the project's existing test runner and include the new tests.
- Add `scripts/program-install.sh` in a later milestone for release installation; it verifies checksums and never prompts.

## Source Layout

Semantic-sort directories under `sources/`:

```text
sources/
    main.cpp
    cli/
        intent_cli.cpp
        intent_cli.h
    core/
        intent_model.cpp
        intent_model.h
        intent_manifest.cpp
        intent_manifest.h
        intent_schema.cpp
        intent_schema.h
        intent_result.h
        intent_version.cpp
        intent_version.h
    util/
        json.cpp
        json.h
        process.cpp
        process.h
        file_system.cpp
        file_system.h
        text.cpp
        text.h
        checksum.cpp
        checksum.h
    discover/
        host_probe.cpp
        host_probe.h
        package_probe.cpp
        package_probe.h
        desktop_probe.cpp
        desktop_probe.h
        service_probe.cpp
        service_probe.h
        intent_rule_catalog.cpp
        intent_rule_catalog.h
        discovery_engine.cpp
        discovery_engine.h
    plan/
        provider_catalog.cpp
        provider_catalog.h
        provider_resolver.cpp
        provider_resolver.h
        intent_plan.cpp
        intent_plan.h
    apply/
        action.cpp
        action.h
        action_executor.cpp
        action_executor.h
        intent_apply.cpp
        intent_apply.h
        undo_record.cpp
        undo_record.h
    check/
        probe_type.cpp
        probe_type.h
        probe_runner.cpp
        probe_runner.h
        intent_check.cpp
        intent_check.h
    adapters/
        adapter_contract.h
        adapter_apt.cpp
        adapter_apt.h
        adapter_dnf.cpp
        adapter_dnf.h
        adapter_systemd.cpp
        adapter_systemd.h
    data/
        provider_catalog.json
        intent_rules.json
```

- Embed `sources/data/provider_catalog.json` and `intent_rules.json` at build time through a generated C++ header; runtime must not depend on the source tree.
- Keep adapter contracts narrow: query state, render plan actions, apply actions, record undo notes.
- Avoid over-general interfaces; add a module only when it owns a real behavior.

## Manifest and Checks

- `intent/v0` is JSON. Write a small, well-tested internal JSON parser/writer with strict duplicate-key, nesting, and number validation.
- The model has: schema version, catalog namespace and version, host label, approved date, intents, abilities, provider hints, constraints, secret references, data backup references, and checks.
- Stable catalog IDs: namespaced slug IDs for intents and abilities (for example `development-workstation` and `parametric-cad`); host-local `INTENT-*` labels are optional aliases only.
- The manifest records the catalog namespace and version; validation refuses an unknown or incompatible catalog version and reports a migration path instead of guessing.
- Provider hints are advisory; constraints (native-first, open-source, version floor, offline, no-snap) and provider metadata determine selection.
- Checks are typed probes, not shell strings:
    - `binary-present` / `binary-version-at-least`
    - `package-installed`
    - `service-active` / `service-enabled`
    - `path-exists` / `file-contains`
    - `port-listening-loopback`
    - `command-exit` only with policy opt-in and an argv array, timeout, and no shell
- Secret entries have IDs, purpose, and required flags only; the tool refuses to serialize secret values.
- The plaintext secrets file (`intent-secrets/v1`) lives outside the repository, defaults to `${XDG_CONFIG_HOME:-$HOME/.config}/intent/intent-secrets.json`, and is loaded only through an explicit `--secrets-file PATH` or that default path.
- Secret values never appear in `argv`, child environments, JSON reports, undo records, logs, error messages, or `intent export`; secret-bearing output files default to mode `0600`.
- Every check returns PASS/WARN/FAIL/UNKNOWN with evidence, command/argv, and timestamp.

## Discovery and Review

- Probes are read-only and use explicit allowlists: `/etc/os-release`, package-manager queries, desktop entries, systemd unit state, hardware files, XDG config names, running process names/ports, and selected tool markers.
- Probes never read browser history, shell history, browser profiles, secret files, document contents, process argument lists, or arbitrary files by default.
- Usage evidence probes for install dates, file access or modification times, recent project markers, service or timer activity, printer job history, and preset or model access are opt-in, report aggregate or redacted observations, and remain separate from installed-state evidence.
- Discovery maps evidence to candidate intents with confidence and references to the rule that fired.
- Residue candidates are reported separately and never auto-approved.
- `intent discover` writes a proposal to stdout or a named file; it never writes a manifest in place.
- Human confirmation is an explicit act: edit the proposal and run `intent validate`, or use the optional interactive review command later.
- The approved manifest records a checksum of its own canonical form and the tool/catalog version that approved it.

## Planning and Applying

- `intent plan` resolves providers in this order: explicit provider pin, ability preference, distro-native default, optional app layer, then unsupported/manual gap.
- The plan lists each action with type, target, provider, reason, already-satisfied state, and acceptance checks.
- Typed actions only: package install/remove, service enable/disable/restart, file create/modify from template, sysctl/setting, Flatpak install (optional), and `manual` steps.
- No arbitrary shell action exists in v0. If an ability cannot be expressed as typed actions, the plan reports a manual step.
- File-template actions declare the target path, owner, mode, conflict policy, and allowed root; path resolution rejects traversal and symlink escapes, a differing existing file is refused unless replacement is explicit, and secret-bearing targets use mode `0600` before content is written.
- `intent apply` requires `--yes` or interactive confirmation and enforces the trust anchors in `documents/07-distribution-agnostic-intent-tool.md`; `--dry-run` prints the plan and changes nothing.
- Preflight runs before the first mutation: it revalidates manifest trust and schema, policy constraints, required secrets, provider support, action targets and path policy, disk space, package-manager locks, metadata freshness, and network or offline mode; any failure stops with zero mutations.
- Package metadata refresh runs through the native manager only when network is permitted and the manifest is not offline; offline apply requires a declared cache or fails closed.
- `intent plan --json` emits a canonical plan digest; `intent apply --plan FILE` refuses when the current plan digest differs from the reviewed plan unless the human re-approves it.
- `intent plan` and `intent apply` accept `--secrets-file PATH`; planning validates schema, ownership, permissions, and required IDs without printing values.
- Apply checks privileges, acquires a lock with owner and process identity and explicit stale-lock recovery, handles signals, writes an atomic journal and resumable report, executes idempotently, and refuses to claim success until `intent check` passes.
- `intent apply --resume REPORT` continues only actions not yet verified, re-runs preflight for remaining actions, and refuses an invalid or changed manifest.
- Secrets are used only by typed file-template actions; apply refuses insecure secret-file permissions and never writes values to world-readable files.
- Package-manager rollback differs by distro; the undo record lists exact commands/files changed and any snapshot prerequisite that was not met.
- Partial failures leave a resumable report and never silently continue to dependent actions.

## Distribution Adapters

- `adapter_apt`: query installed packages, candidate versions, native repos; plan install/remove; detect Ubuntu/Debian via `/etc/os-release` and `dpkg`/`apt`.
- `adapter_dnf`: query installed packages and repos; plan install/remove; detect Fedora/RHEL family via `/etc/os-release` and `dnf`/`rpm`.
- `adapter_systemd`: query and change unit state through `systemctl` when present; on non-systemd hosts report an unsupported action rather than faking it.
- `adapter_flatpak` is a later optional layer; do not make it a prerequisite for native providers.
- Add adapters only after the provider catalog schema is stable and tested on fixtures.
- Provider definitions include distro applicability, package name, app layer, version floor, proprietary flag, manual steps, and check references.

## Output and Exit Codes

- Human-readable output by default; `--json` outputs stable schema-tagged JSON for automation.
- Exit 0: success (all required checks PASS; WARN allowed only when no required check fails).
- Exit 1: verification/check failure or policy refusal.
- Exit 2: usage, schema, or malformed manifest.
- Exit 3: unsupported provider or ability on this distribution.
- Exit 4: apply failure needing attention, with a resumable state report.
- Every command supports `--help` and prints the tool version; no command reads stdin unless interactive review is explicitly invoked.

## Milestones

### M0 — Build skeleton and utility foundation

- Add `.clang-format`, `sources/CMakeLists.txt`, `sources/main.cpp`, `scripts/program-build.sh`, and Makefile build/test wiring.
- Implement `util/` text, filesystem, process argv execution, version, and JSON parser/writer with unit tests.
- Deliverable: `make build` produces `dataflow.out/build/bin/intent --version`; `make test` passes.
- Exit criteria: warnings-as-errors clean; no external runtime libraries; static-link check documented.

### M1 — Manifest core and validation

- Implement `core/` model, schema, manifest read/write, canonical checksum, and `intent validate`.
- Add round-trip, malformed JSON, duplicate-key, missing-field, unknown-schema, unknown-catalog, and incompatible-catalog tests.
- Create `dataflow.in/intent-v0-example.json` as a fixture derived from the host intent model.
- Exit criteria: validate accepts the example and rejects malformed fixtures with exit 2.

### M2 — Read-only discovery

- Implement `discover/` probes and versioned rule catalog; add fixture host trees for Ubuntu, Fedora, and a minimal system.
- `intent discover` emits proposed intents, evidence, confidence, and residue candidates without touching the host.
- Add tests for privacy exclusions, opt-in usage evidence, missing tools, and rule matching.
- Exit criteria: running on the current host produces reviewable proposals and no files are changed.

### M3 — Provider catalog and planner

- Implement `plan/` catalog loader, resolver, constraint checks, and `intent plan --json`.
- Add `adapter_apt` and `adapter_dnf` query/render support with fixture package databases or fake command shims.
- Add tests for native-first selection, explicit pin, fallback, conflict, and unsupported ability.
- Exit criteria: same manifest plans cleanly for Ubuntu and Fedora fixtures without hidden package translation.

### M4 — Apply and check MVP

- Implement typed actions, permission checks, lock, dry-run, confirmation, undo notes, and `intent check` probe runner.
- Support packages, services, and simple file templates for apt/dnf/systemd.
- Add `intent secrets template`, `secrets check`, and `secrets set` with mode `0600` enforcement, atomic writes, no-value-output tests, and refusal of group/other-readable files.
- Add container/VM live-state tests kept outside `make test`; `make test` uses shims and never mutates the host.
- Exit criteria: apply is idempotent on a disposable fixture, dry-run changes nothing, preflight refusal and file-template path or conflict violations leave zero mutations, a changed plan digest is refused, `--resume` continues a simulated partial apply, failed checks exit nonzero, and no test prints or stores a real secret.

### M5 — Approval, export, and backup workflow

- Add manifest canonicalization, checksum/signature verification, secret-reference validation, and `intent diff`.
- Add offline bundle manifest format and checksum (large data stays external; the plaintext secrets file is never included; the bundle may reference its external transport).
- Add repository hygiene tests for ignored secret filenames and trackable secret-file detection; keep the publish leak gate clean.
- Refine review workflow text output; add `intent review` only if editing a proposal file proves insufficient.
- Exit criteria: export and import round-trip; tampered manifest/checksum is refused; secrets never appear in output; secret-file permission or schema failures exit nonzero.

### M6 — Minimal-dependency bootstrap and early install

- Produce static release binary and verify no dynamic dependency.
- Document USB bootstrap and add `scripts/program-install.sh` with checksum verification.
- Experiment with `--root PATH` on a mounted target from a live environment; keep Level 3 installer integration out of scope.
- Exit criteria: binary runs on a minimal fresh VM with no Python/Node/curl; `make test` covers bootstrap script safely.

### M7 — Distribution breadth and optional backends

- Add Arch and openSUSE adapters/provider entries.
- Evaluate optional adapters for Flatpak, Nix/Home Manager, and chezmoi; do not merge an adapter before its contract tests exist.
- Add provider sweeps on distribution containers in CI or a documented live-state test runner.
- Exit criteria: plan/check matrix passes for supported distros or reports explicit gaps.

### M8 — Drift checks and stabilization

- Add read-only `intent check` timer example and JSON report schema.
- Harden adapter error handling, timeouts, cancellation, and partial-failure recovery.
- Freeze `intent/v0` with migration notes before adding `intent/v1` features.
- Exit criteria: repeatable checks on two distro fixtures; documented support matrix and limitations.

## Test Strategy

- Unit tests cover JSON, manifest validation, checksum, rule matching, provider resolution, action rendering, and probe parsing.
- Fixture tests use fake host roots and shim executables; never read the real host in `make test`.
- Shell/CLI tests run the built binary in `tests.out/<test-name>/` with sandboxed `HOME` and XDG paths.
- Live-state tests (container/VM boots, package installs) are separate and declare prerequisites; they are never part of `make test`.
- Regression tests accompany every behavioral bug fix.
- Each milestone's acceptance checks must be observable exit statuses or output, not prose judgments.

## Risks and Mitigations

- Internal JSON parser bugs: strict tests and canonical writer round-trip; keep schema small.
- Static-linking quirks (glibc/NSS): avoid user database lookups where possible; test a musl or static build and document limits.
- Package-manager output drift: prefer machine-readable queries (`dpkg-query`, `rpm -q`, `dnf repoquery`) and version-gated parsing; fail closed on unrecognized formats.
- Provider catalog maintenance: keep catalog versioned, tested on fixtures, and let plans report unsupported abilities instead of guessing.
- GUI/desktop checks: keep probes headless and declarative; optional desktop-session checks run only when a session is present.
- Over-scoping into installer/backup/secrets: keep those boundaries explicit in the plan and docs.
- Plaintext secrets exposure or loss: enforce `0600`/owner checks, atomic writes, redaction tests, no `argv`/environment/log leakage, repository ignore tests, and clear transport guidance; rotation is the user's recovery path.
- Security of external manifests: typed actions/checks only, no arbitrary shell, explicit trust for opt-in commands, checksum/signature verification.

## Definition of Done for the First Useful Release

- `intent validate`, `intent discover`, `intent plan`, `intent check`, `intent apply --dry-run`, and `intent apply --yes` work for Ubuntu/Debian and Fedora fixtures.
- The approved manifest for this host round-trips through export/import and validates.
- The plaintext secrets file template/check/set workflow works outside Git, refuses insecure permissions, and never leaks values into output.
- Apply is idempotent in a disposable VM/container; a failed required check yields a nonzero exit.
- The release binary is single-file, static, and has no interpreter or daemon dependency.
- `make test` passes with no host mutation, and the documentation explains supported distros, limitations, and rollback behavior.
