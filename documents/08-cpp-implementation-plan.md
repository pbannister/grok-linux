# C++ Implementation Plan: Intent Configuration Tool

Implementation plan verified 2026-12-23.
This plan turns `documents/07-distribution-agnostic-intent-tool.md` into a C++17 implementation with concrete modules, build rules, milestones, and verification.

## Goals and Constraints

- Language: C++17, kept portable across current distributions.
- Deliverable: one statically linked `linux-engram` binary with no daemon and no interpreter dependency.
- Runtime dependencies: C++ standard library, Linux `/proc` and `/sys`, `/etc/os-release`, XDG paths, native package-manager commands, and systemd commands where present.
- Build dependencies: CMake, a C++17 compiler, Ninja or Make, and `clang-format`; no third-party runtime libraries.
- No YAML, libcurl, libsystemd, or external JSON library in v0; use an internal JSON parser/writer and embedded provider catalog.
- Read-only commands (`discover`, `validate`, `plan`, `check`, `diff`, `export`) run unprivileged and never mutate system state; commands that write output write only explicitly requested files.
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
- Default build output goes under `dataflow.out/build/`, never in source directories; tool-gated C++ tests build under their own `tests.out/<test-name>/build/` directory; `make clean` removes the default build tree.
- Add `scripts/program-build.sh` as the canonical build driver, expose it through a dedicated `make program-build` target, and include program build and unit tests in `make test` without replacing the existing site `build` target.
- `scripts/program-build.sh` accepts an explicit output directory, defaulting to `dataflow.out/build/`, so tests can build inside their own `tests.out/<test-name>/` working directory.
- C++ build and unit-test verification is tool-gated: when CMake or a C++ compiler is absent, the wrapper test reports `SKIP: missing tool: <tool>` without failing `make test`, and `make test` does not assume `make program-build` ran first.
- Link release builds statically (`-static` where the toolchain permits; otherwise static libstdc++/libgcc plus a documented libc dependency).
- Provide a check that the release binary has no dynamic dependencies (`ldd` reports "not a dynamic executable").
- Keep `linux-engram` as a single executable with static libraries for modules; no runtime data files outside the binary except user-provided manifests and optional catalogs.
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
        clock.cpp
        clock.h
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
        intent_report.cpp
        intent_report.h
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
        intent_catalog.json
        intent_rules.json
        provider_catalog.json
```

- Embed `sources/data/provider_catalog.json`, `intent_catalog.json`, and `intent_rules.json` at build time through a generated C++ header; runtime must not depend on the source tree.
- Keep adapter contracts narrow: query state, render plan actions, apply actions, record undo notes.
- Avoid over-general interfaces; add a module only when it owns a real behavior.

## Manifest and Checks

- `intent/v0` is JSON. Write a small, well-tested internal JSON parser/writer with strict duplicate-key, nesting, number, and input-size limits, and ship canonical serializer and checksum test vectors.
- Canonical manifest bytes are UTF-8 JSON with object keys sorted by UTF-8 byte order, no insignificant whitespace, minimal standard string escaping, canonical number formatting, no duplicate keys, and a single trailing newline; the manifest checksum is SHA-256 lowercase hexadecimal over those exact bytes, written as a sidecar by default and verified on import.
- The checksum sidecar contains only the lowercase hex digest followed by one newline; import rejects missing, truncated, uppercase, or extra-content sidecars. Export creates the parent directory, validates before writing, writes manifest and checksum atomically through temp files and renames, and refuses to overwrite an existing target unless the corresponding path flag was explicit.
- The model has: schema version, catalog namespace and version, discovery rule-catalog version, host label, approved date, intents, abilities, provider hints, constraints, attestations, secret references, data backup references, and checks.
- Stable catalog IDs: namespaced slug IDs for intents and abilities (for example `development-workstation` and `parametric-cad`); host-local `INTENT-*` labels are optional aliases only.
- The manifest records the catalog namespace and version; validation refuses an unknown or incompatible catalog version and reports a migration path instead of guessing.
- Version compatibility checks manifest schema, intent catalog namespace and version, and any manifest-pinned provider catalog version; `sources/data/intent_catalog.json` owns the intent catalog namespace and version and `sources/data/provider_catalog.json` owns the provider catalog version; plan and apply provenance use `intent_catalog: {namespace, version}`, `provider_catalog: {namespace, version, checksum}` where `checksum` is present for a local override, `rule_catalog: {version, rules}`, `tool_version`, `distro`, and `check_results`; unknown or incompatible versions fail with exit 2 and a migration hint.
- A local provider-catalog override loads only through an explicit `--provider-catalog FILE` on `validate`, `plan`, and `apply`, must pass schema and version compatibility validation against the manifest and tool, has its SHA-256 lowercase-hex checksum over raw file bytes recorded in `provider_catalog.checksum` with `provider_catalog.namespace` and `provider_catalog.version`, and is refused when incompatible.
- Provider hints are advisory; constraints (native-first, open-source, version floor, offline, no-snap) and provider metadata determine selection.
- Every required constraint maps to a typed probe or to an explicit owner attestation in the manifest `attestations` list with `id`, `constraint`, `subject`, `owner`, `date`, `expires`, `evidence`, and optional `renewed_from`; validation rejects an unbacked constraint, and check fails when a probe fails or an attestation is missing or expired.
- Attestations use ISO dates: `expires` is optional and defaults to `date + 90 days`; when present it must be a valid ISO date after `date`. Only one attestation per constraint is active; renewal records a new date and expiry with `renewed_from` pointing to the prior `id`, supersedes the prior entry, and a superseded entry is ignored rather than failed. An entry referenced by another active entry's `renewed_from` is superseded and inactive. Manifest validation rejects multiple active attestations for one constraint, missing or cyclic `renewed_from` links, and a renewal that does not supersede its predecessor.
- `linux-engram validate` checks attestation structure, required-constraint binding, active-entry resolution, `renewed_from` links, and date ordering without comparing against today; an entry referenced by another active entry's `renewed_from` is superseded and inactive. `linux-engram check`, plan, and apply preflight compare expiry against the current or `--today` UTC date, report PASS outside 14 days, WARN within 14 days, and FAIL when missing or expired, and a required attestation in the 14-day WARN window still permits apply with a visible warning while missing or expired blocks both.
- `--today DATE` uses ISO `YYYY-MM-DD`, and a malformed or invalid date on plan, check, or apply exits 2 without mutation; `linux-engram discover` accepts `--json` as an alias for `--format json`.
- Date comparisons use UTC calendar dates; `--today DATE` on plan, check, and apply overrides the current UTC date, and tests inject a fixed clock so checked-in fixtures never become time-stale.
- Checks are typed probes, not shell strings:
    - `binary-present` / `binary-version-at-least`
    - `package-installed`
    - `service-active` / `service-enabled` with system or user scope
    - `path-exists` / `file-contains`
    - `port-listening-loopback`
    - `desktop-entry-present`, `mime-default`, `xdg-handler`, `gnome-extension-enabled`
    - `flatpak-app-installed`
    - `printer-queue-present`
    - `hardware-capability` (GPU/Vulkan and driver), `memory-at-least`, `disk-free-at-least`
    - `block-device-encrypted`
    - `constraint-attestation` with `id`, `constraint`, `subject`, `owner`, `date`, `expires`, `evidence`, and optional `renewed_from`
    - `command-exit` only with policy opt-in and an argv array, timeout, and no shell
- Secret entries have IDs, purpose, and required flags only; the tool refuses to serialize secret values.
- The plaintext secrets file (`intent-secrets/v1`) lives outside the repository, defaults to `${XDG_CONFIG_HOME:-$HOME/.config}/intent/intent-secrets.json`, and is loaded only through an explicit `--secrets-file PATH` or that default path.
- Secret values never appear in `argv`, child environments, JSON reports, undo records, logs, error messages, or `linux-engram export`; secret-bearing output files default to mode `0600`.
- Every check returns PASS/WARN/FAIL/UNKNOWN with evidence, command/argv, and timestamp.

## Discovery and Review

- Probes are read-only and use explicit allowlists: `/etc/os-release`, package-manager queries, desktop entries, systemd unit state, hardware files, XDG config names, running process names/ports, and selected tool markers.
- Probes never read browser history, shell history, browser profiles, secret files, document contents, process argument lists, or arbitrary files by default.
- Usage evidence probes for install dates, file access or modification times, recent project markers, service or timer activity, printer job history, and preset or model access are opt-in, report aggregate or redacted observations, and remain separate from installed-state evidence.
- Discovery, proposals, manifests, reports, and logs are sanitized before writing or display: replace home paths with `~`, and omit usernames, hostnames, private network addresses, MAC addresses, process arguments, environment values, and secret-like values; raw evidence stays local and outside Git.
- `intent_catalog.json` owns the intent catalog namespace and version and `sources/data/provider_catalog.json` owns the provider catalog version; discovery proposals record the `intent_rules.json` rule-catalog version and fired-rule identifiers, the approved manifest retains that rule-catalog version as provenance, and plan and apply reports record it with tool, intent catalog, provider catalog, and distro versions.
- Discovery maps evidence to candidate intents with confidence and references to the rule that fired.
- Residue candidates are reported separately and never auto-approved.
- `linux-engram discover` writes a proposal to stdout or a named file; it never writes a manifest in place.
- Human confirmation is an explicit act: edit the proposal and run `linux-engram validate`, or use the optional interactive review command later.
- The approved manifest records a checksum of its own canonical form and the tool/catalog version that approved it.

## Planning and Applying

- `linux-engram plan` resolves providers in this order: explicit provider pin, ability preference, distro-native default, optional app layer, then unsupported/manual gap.
- The plan lists each action with a stable action ID, type, target, provider, reason, already-satisfied state, and acceptance checks.
- Typed actions only: package install/remove, service enable/disable/restart, file create/modify from template, sysctl/setting, Flatpak install (optional), and `manual` steps.
- Service actions declare system or user scope; user-scope actions run as the invoking user with that user's `XDG_RUNTIME_DIR` and `DBUS_SESSION_BUS_ADDRESS` through `systemctl --user`, and adapters report unsupported or manual before mutation when the requested scope cannot be reached safely.
- No arbitrary shell action exists in v0. If an ability cannot be expressed as typed actions, the plan reports a manual step.
- File-template actions declare the target path, owner, mode, conflict policy, and allowed root; path resolution rejects traversal and symlink escapes, a differing existing file is refused unless replacement is explicit, and secret-bearing targets use mode `0600` before content is written.
- `linux-engram apply` requires `--yes` or interactive confirmation and enforces the trust anchors in `documents/07-distribution-agnostic-intent-tool.md`; `--dry-run` prints the plan and changes nothing.
- Privilege model: apply never self-escalates; privileged runs start through `sudo` or as root. Under `sudo`, the secrets file must be a regular file owned by the invoking user with mode `0600`; a direct root invocation requires the default or explicit `--secrets-file` path to be a regular root-owned file with mode `0600`.
- Preflight runs before the first mutation: it revalidates manifest trust and schema, policy constraints and required attestations, required secrets, provider support and hardware requirements, action targets and path policy, disk space, package-manager locks, metadata freshness, and network or offline mode; any failure stops with zero mutations.
- Package metadata refresh runs through the native manager only when network is permitted and the manifest is not offline; offline apply requires a declared cache or fails closed.
- `linux-engram plan --json` emits a canonical plan digest: SHA-256 lowercase hex over canonical JSON of the `intent-plan/v1` payload with the `plan_digest` field omitted, using the same canonicalization rules as the manifest; `linux-engram apply --plan FILE` recomputes the digest and refuses when the current plan differs from the reviewed plan unless the human re-approves it.
- `linux-engram plan` and `linux-engram apply` accept `--secrets-file PATH`; planning validates schema, ownership, permissions, and required IDs without printing values.
- Apply checks privileges, acquires a lock with owner and process identity and explicit stale-lock recovery, handles signals, writes an atomic journal and `intent-report/v1` JSON report, executes idempotently, and refuses to claim success until `linux-engram check` passes.
- Resumable reports record `manifest_checksum`, `plan_digest`, host label, lock identity, timestamps, completed/pending/failed action IDs, and redacted failure reasons; secrets and raw personal data never appear. Apply writes to an explicit `--report FILE` or the default `${XDG_STATE_HOME:-$HOME/.local/state}/intent/reports/` directory and prints the path on exit 4. The default directory is created with mode `0700` and the report file with mode `0600`; under `sudo`, ownership follows the invoking user from `SUDO_UID` and `SUDO_GID`, while direct root invocation leaves the report root-owned. Explicit `--report FILE` uses the same modes and ownership rule, creates a missing parent with mode `0700`, preserves an existing parent directory's mode, and refuses symlink target or parent components. Reports are local workflow state outside the repository, never exported, and never included in offline bundles; display and JSON output remain sanitized.
- `linux-engram apply --resume REPORT` validates the report version and fields, refuses a tampered, incomplete, stale, or mismatched report, re-runs preflight, and continues only actions not yet verified.
- Secrets are used only by typed file-template actions; apply refuses insecure secret-file permissions and never writes values to world-readable files.
- Package-manager rollback differs by distro; the undo record lists exact commands/files changed and any snapshot prerequisite that was not met.
- Partial failures leave a resumable report and never silently continue to dependent actions.

## Distribution Adapters

- `adapter_apt`: query installed packages, candidate versions, native repos; plan install/remove; detect Ubuntu/Debian via `/etc/os-release` and `dpkg`/`apt`.
- `adapter_dnf`: query installed packages and repos; plan install/remove; detect Fedora/RHEL family via `/etc/os-release` and `dnf`/`rpm`.
- `adapter_systemd`: query and change system and user unit state through `systemctl` and `systemctl --user` when present; user scope runs as the invoking user with that user's session environment, and unsupported or unavailable scope or systemd is reported as manual rather than faked.
- `adapter_flatpak` is a later optional layer; do not make it a prerequisite for native providers.
- Add adapters only after the provider catalog schema is stable and tested on fixtures.
- Provider definitions include distro applicability, package name, app layer, version floor, proprietary flag, hardware requirements (GPU/Vulkan and driver, kernel, memory, disk), manual steps, and check references.

## Output and Exit Codes

- Human-readable output by default; `--json` outputs stable schema-tagged JSON for automation.
- Machine-readable outputs use schema tags fixed before implementation: `intent-discover/v1` for proposals, `intent-validate/v1` for validation, `intent-import/v1` for import results, `intent-plan/v1` for plans, `intent-check/v1` for check runs, `intent-diff/v1` for diffs, `intent-report/v1` for apply and resume, `intent-secrets-report/v1` for secrets command status, and `intent-bundle/v1` for offline bundles; manifest and secrets file formats remain `intent/v0` and `intent-secrets/v1`; M8 freezes these schemas rather than introducing new formats.
- `intent-import/v1` records the manifest path, checksum status, schema status, catalog status, validation status, and errors without secret values; `linux-engram import --output FILE --json` writes the manifest and emits only the JSON object, while `--json` alone suppresses the raw manifest.
- JSON reports and logs use sanitized evidence and never include raw home paths, usernames, hostnames, private addresses, MAC addresses, process arguments, environment values, or secret values.
- Exit 0: success (all required checks PASS; WARN allowed when no required check fails and any required constraint probe or attestation is unexpired, including required attestations in the 14-day WARN window).
- Exit 1: verification/check failure, policy refusal, or unmet required installer-owned constraint reported as a manual prerequisite gap before mutation.
- Exit 2: usage, schema, or malformed manifest.
- Exit 3: unsupported provider or ability on this distribution.
- Exit 4: apply failure needing attention, with a resumable state report.
- Every command supports `--help` and prints the tool version; commands are non-interactive unless an explicit interactive option is used. Only `linux-engram secrets set` may read a secret value from redirected standard input or an explicitly interactive no-echo prompt, and `linux-engram apply` may request terminal confirmation when `--yes` is absent; all other commands fail rather than block on stdin.

## Milestones

### M0 — Build skeleton and utility foundation

- Add `.clang-format`, `sources/CMakeLists.txt`, `sources/main.cpp`, `scripts/program-build.sh`, Makefile `program-build` target, and `make test` wiring that preserves the existing site `build` target.
- Add the tool-gated C++ unit-test wrapper in a free `tests/60-79` slot; it builds inside `tests.out/<test-name>/build` and skips with the standard message when CMake or a C++ compiler is absent.
- Implement `util/` text, filesystem, process argv execution, version, UTC clock/date handling, and JSON parser/writer with unit tests, fuzz or property tests, and explicit input-size and nesting limits.
- Deliverable: `make program-build` produces `dataflow.out/build/bin/linux-engram --version`; `make test` passes.
- Exit criteria: warnings-as-errors clean; no external runtime libraries; static-link check documented; parser limits and fuzz/property tests pass.

### M1 — Manifest core and validation

- Implement `core/` model, schema, manifest read/write, canonical checksum, and `linux-engram validate`.
- Add round-trip, malformed JSON, duplicate-key, missing-field, unknown-schema, unknown-catalog, incompatible-catalog, unbacked-constraint, attestation structure/date-ordering, multiple-active, cyclic-renewal, and expired-superseded-entry tests; validation accepts structurally valid expired attestations and does not compare against today.
- Add `--json` validation tests asserting `intent-validate/v1` schema tags and error reporting.
- Add canonical JSON and checksum test vectors and a version-compatibility test matrix.
- Create `dataflow.in/intent-v0-example.json` as a fixture derived from the host intent model using portable catalog slug IDs with `INTENT-*` aliases and a sample attestation dated for the fixed test clock `2026-12-23`, so validation, checksum, and lifecycle tests exercise the full schema; tests pass `--today 2026-12-23` or an injected clock so the checked-in fixture never becomes time-stale.
- Exit criteria: validate accepts the example and rejects malformed fixtures with exit 2, including unknown or incompatible versions and unenforceable required constraints.

### M1.5 — Manifest-to-check vertical slice

- Build a minimal slice from the M1 example manifest: `linux-engram validate`, narrow `linux-engram plan --json` for one ability on Ubuntu and Fedora fixtures, `linux-engram check` with typed probes, and `linux-engram apply --dry-run`.
- Keep full discovery and broad adapters out of this spike; extend the slice in M3 and M4 rather than duplicating it.
- For this host's rebuild, `documents/02-deducing-intent.md` supplies the candidate manifest while discovery waits.
- Exit criteria: one hand-written manifest validates, plans, checks, and dry-runs on Ubuntu and Fedora fixtures, and any schema, provider, or check gaps are recorded before M2-M4 continue.

### M2 — Read-only discovery

- Implement `discover/` probes and versioned rule catalog; add fixture host trees for Ubuntu, Fedora, and a minimal system, including desktop-entry, user-service, printer, and hardware fixtures. Static fixtures live under `dataflow.in/` or are generated synthetically from test data, never copied from raw host output.
- `linux-engram discover` emits proposed intents, evidence, confidence, and residue candidates without touching the host; it sanitizes output before writing and keeps raw evidence local and outside Git.
- Add tests for privacy exclusions, opt-in usage evidence, output sanitization, hardware and desktop probes, missing tools, rule matching, rule-catalog version and fired-rule provenance, and `intent-discover/v1` schema tagging.
- Run a separate current-host discovery check declared with prerequisites and kept outside `make test` in an explicit live-state runner; it writes raw evidence outside the repository and writes only a sanitized proposal to an explicit output path.
- Exit criteria: `make test` passes against sanitized fixtures with no host reads; the live-state current-host check produces reviewable redacted proposals and no files are changed.

### M3 — Provider catalog and planner

- Implement `plan/` catalog loader, resolver, constraint checks, and `linux-engram plan --json`.
- Add `adapter_apt` and `adapter_dnf` query/render support with fixture package databases or fake command shims.
- Add tests for native-first selection, explicit pin, fallback, conflict, unsupported ability, provider catalog version compatibility, local provider-catalog override schema/version/raw-file-SHA-256 checksum validation and changed-checksum refusal, unmet hardware requirements, stable action IDs, `intent-plan/v1` schema tagging, `plan_digest` golden vectors, and provenance field names `intent_catalog`, `provider_catalog`, `rule_catalog`, `tool_version`, `distro`, and `check_results`.
- Exit criteria: the same manifest plans cleanly for Ubuntu and Fedora fixtures without hidden package translation and reports unmet hardware requirements as gaps.

### M4 — Apply and check MVP

- Implement typed actions, permission checks, lock, dry-run, confirmation, undo notes, and `linux-engram check` probe runner.
- Implement the full typed probe set: binary/version, package, system and user service, path/file, loopback port, desktop entry, MIME/default handler, XDG handler, GNOME extension, Flatpak, printer queue, hardware capability, memory, disk free, block-device encryption, and constraint attestation.
- Support packages, system and user services, simple file templates, and attestation expiry checks for apt/dnf/systemd.
- Add `linux-engram secrets template`, `secrets check`, and `secrets set` with mode `0600` enforcement, atomic writes, no-value-output tests, and refusal of group/other-readable files.
- Add a privilege and ownership test matrix: portable unit tests inject ownership and UID metadata with ordinary fixture files; real root and `sudo` ownership and mode checks belong to a declared live-state test kept outside `make test`.
- Add resumable-report schema, tamper, mismatch, and resume-preflight tests plus UTC, `--today`, and malformed-`--today` exit-2 tests; add default and explicit `--report FILE` path tests under sandboxed `XDG_STATE_HOME`, exit-4 path reporting tests, report directory `0700`, file `0600`, missing-parent creation, existing-parent-mode preservation, symlink target and parent-component refusal, and `sudo` ownership tests.
- Add check, plan, and apply preflight expiry tests: structurally valid expired attestations fail check and preflight with nonzero exit, while validation accepts them and a superseded expired entry is ignored; add `intent-validate/v1`, `intent-import/v1`, `intent-check/v1`, `intent-diff/v1`, `intent-report/v1`, and `intent-secrets-report/v1` schema-tag tests.
- Add container/VM live-state tests kept outside `make test`; `make test` uses shims and never mutates the host.
- Exit criteria: apply is idempotent on a disposable fixture, dry-run changes nothing, preflight refusal and file-template path or conflict violations leave zero mutations, a changed plan digest is refused, tampered, incomplete, stale, or mismatched resume reports are refused, `--resume` continues a simulated partial apply after preflight, report `0700`/`0600` mode, symlink-refusal, and ownership tests pass, expired attestations and failed required probes exit nonzero, attestation default-expiry, invalid-expiry, renewal-supersession, PASS/WARN/FAIL, validate-versus-check expiry, UTC/`--today` clock, and WARN-permits-apply tests pass, and no test prints or stores a real secret.

### M5 — Approval, export, and backup workflow

- Add manifest canonicalization test vectors for UTF-8 key ordering, whitespace, escaping, numbers, and trailing newline; verify export/import SHA-256 sidecar round-trip, strict sidecar format (reject missing, truncated, uppercase, and extra-content files), default manifest/checksum paths, parent-directory creation, atomic pair writes, overwrite refusal on default targets, and explicit-path overwrite behavior; add `linux-engram import` round-trip, missing-checksum, tamper, unknown-schema, `--output + --json` combination, and `intent-import/v1` field and no-secret tests; add `linux-engram diff`; detached signature verification with an external `gpg`/`minisign` helper is deferred beyond v0 per OQ-06.
- Add the `intent-bundle/v1` offline bundle manifest format with schema version, creation date, manifest checksum, optional template path and checksum entries, optional package cache reference and checksum, and a transport note; secrets are never included, bundle templates are checksum-verified and bound only to manifest-declared file-template actions within allowed roots, and bundle encryption is an external wrapper with no keys embedded in the schema.
- Add repository hygiene tests for ignored secret filenames, trackable secret-file detection, and sanitized export output; keep the publish leak gate clean.
- Refine review workflow text output; add `linux-engram review` only if editing a proposal file proves insufficient.
- Exit criteria: export and import round-trip; tampered manifest/checksum is refused; secrets and raw personal paths never appear in output; secret-file permission or schema failures exit nonzero; sanitized manifests and reports pass the leak gate; bundle template checksum or path-policy violations are refused.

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

- Freeze the declared JSON schemas (`intent-discover/v1`, `intent-validate/v1`, `intent-import/v1`, `intent-plan/v1`, `intent-check/v1`, `intent-diff/v1`, `intent-report/v1`, `intent-secrets-report/v1`, `intent-bundle/v1`, plus `intent/v0` and `intent-secrets/v1` file formats) and add a read-only `linux-engram check` timer example.
- Harden adapter error handling, timeouts, cancellation, and partial-failure recovery.
- Freeze `intent/v0` with migration notes before adding `intent/v1` features.
- Exit criteria: repeatable checks on two distro fixtures; documented support matrix and limitations.

## Test Strategy

- Unit tests cover JSON, manifest validation, checksum, rule matching, provider resolution, action rendering, sanitization, constraint checks, clock/date handling, report validation, and probe parsing.
- Time-dependent tests inject a fixed UTC clock or `--today DATE` and use fixture dates valid for that clock; no portable test depends on the live wall-clock date.
- JSON parser tests include canonical writer round-trip, checksum test vectors, explicit input-size and nesting limits, and fuzz or property cases.
- C++ unit tests built by CMake run through the project runner and are included in `make test` without replacing the existing suite; the wrapper is tool-gated and skips with `SKIP: missing tool: <tool>` when CMake or a C++ compiler is absent.
- Place portable tool tests in the reserved bands without colliding with existing tests: `tests/15-19` for parsers, manifest, schema, and checksum (existing `11`, `12`, and `14` occupy their slots); `tests/20-29` for catalog and provider resolution; `tests/30-49` for probe and action formats; `tests/60-79` for CLI, integration, and the tool-gated C++ unit-test wrapper.
- Keep live-state scripts in an explicit runner outside the `tests/*.sh` glob, under the `50-59` band, so `make test` never invokes them.
- Fixture tests use fake host roots and shim executables; never read the real host in `make test`.
- Static host fixtures are synthetic or derived from sanitized inputs under `dataflow.in/`; raw host snapshots never enter the repository.
- Shell/CLI tests run the built binary in `tests.out/<test-name>/` with sandboxed `HOME` and XDG paths.
- Live-state tests (container/VM boots, package installs, real root and `sudo` ownership checks, and the M2 current-host discovery run) are separate and declare prerequisites; they are never part of `make test`.
- Regression tests accompany every behavioral bug fix.
- Each milestone's acceptance checks must be observable exit statuses or output, not prose judgments.

## Risks and Mitigations

- Internal JSON parser bugs: strict tests, input-size and nesting limits, fuzz or property tests, and canonical writer round-trip; keep schema small.
- Static-linking quirks (glibc/NSS): avoid user database lookups where possible; test a musl or static build and document limits.
- Package-manager output drift: prefer machine-readable queries (`dpkg-query`, `rpm -q`, `dnf repoquery`) and version-gated parsing; fail closed on unrecognized formats.
- Provider catalog maintenance: keep catalog versioned, tested on fixtures, and let plans report unsupported abilities instead of guessing.
- GUI/desktop checks: keep probes headless and declarative; optional desktop-session checks run only when a session is present.
- Accidental personal data in proposals, manifests, reports, or logs: sanitize output by default, keep raw evidence local, test redaction, and run the publish leak gate.
- Over-scoping into installer/backup/secrets: keep those boundaries explicit in the plan and docs.
- Plaintext secrets exposure or loss: enforce `0600`/owner checks, atomic writes, redaction tests, no `argv`/environment/log leakage, repository ignore tests, and clear transport guidance; rotation is the user's recovery path.
- Security of external manifests: typed actions/checks only, no arbitrary shell, explicit trust for opt-in commands, checksum verification and optional external signature verification beyond v0.

## Definition of Done for the First Useful Release

- `linux-engram validate`, `linux-engram discover`, `linux-engram plan`, `linux-engram check`, `linux-engram apply --dry-run`, and `linux-engram apply --yes` work for Ubuntu/Debian and Fedora fixtures.
- The approved manifest for this host round-trips through export/import and validates, and discovery and reports are sanitized.
- The plaintext secrets file template/check/set workflow works outside Git, refuses insecure permissions, and never leaks values into output.
- Required constraints are enforced by typed probes or unexpired owner attestations.
- Apply is idempotent in a disposable VM/container; a failed required check yields a nonzero exit.
- The release binary is single-file, static, and has no interpreter or daemon dependency.
- `make test` passes with no host mutation, and the documentation explains supported distros, limitations, and rollback behavior.
