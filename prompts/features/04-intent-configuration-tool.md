# Feature: Intent Configuration Tool

## Purpose

Provide a standalone C++ tool that discovers the intent behind an existing Linux host, lets the owner confirm that intent, exports a portable manifest, and plans, applies, and verifies an equivalent set of abilities on another Linux distribution.
The tool decouples approved intent from any single distribution and must run with minimal dependencies during early installation.

## Requirements

- `INTENT-CONFIG-R001` — Discovery must be read-only, must never mutate the host, and must propose candidate intents with supporting evidence, confidence, and separately identified residue candidates.
- `INTENT-CONFIG-R002` — A proposed intent must not become an approved manifest without explicit human confirmation or edit-and-validate approval.
- `INTENT-CONFIG-R003` — Discovery must not read browser history, shell history, browser profiles, document contents, environment value dumps, process argument lists, secret files, or private key material by default.
- `INTENT-CONFIG-R004` — The approved manifest must be a small, versioned, declarative JSON document (`intent/v0`) with stable intent and ability identifiers, provider hints, constraints, acceptance checks, data backup references, and secret entries limited to IDs, purpose, and required flags.
- `INTENT-CONFIG-R005` — Acceptance checks must be typed declarative probes; arbitrary shell snippets must not be interpreted by default, and any command probe must require an explicit policy opt-in with an argv array and timeout.
- `INTENT-CONFIG-R006` — Planning must be read-only, must resolve abilities to distribution-specific providers without silent substitution, and must report already satisfied abilities, conflicts, gaps, and manual steps.
- `INTENT-CONFIG-R007` — Applying must require explicit confirmation or an unattended `--yes` flag, support `--dry-run`, be idempotent for the supported actions, and delegate package, service, and configuration changes to the native tools of the target distribution.
- `INTENT-CONFIG-R008` — Applying must use only typed actions, must never run arbitrary shell actions, must record an undo report before mutation, and must fail closed on policy violations or unsupported providers.
- `INTENT-CONFIG-R009` — `intent check` and `intent diff` must run acceptance probes and report PASS, WARN, FAIL, or UNKNOWN evidence per ability, returning a nonzero exit status on required-check failure or refusal.
- `INTENT-CONFIG-R010` — Export and import must round-trip the approved manifest with canonical checksum verification, refuse tampered or unknown-schema input, and never serialize secret values.
- `INTENT-CONFIG-R011` — The tool must be a single statically linked C++17 executable with no daemon and no runtime dependency on Python, Node, jq, curl, or a desktop environment; read-only commands must require no root privileges.
- `INTENT-CONFIG-R012` — Distribution support must use explicit adapters and a versioned provider catalog; the first adapters must cover Debian/Ubuntu (`apt`) and Fedora (`dnf`) plus a `systemd` service adapter, with unsupported targets reported as gaps.
- `INTENT-CONFIG-R013` — Every command must support non-interactive use and stable JSON output for automation; no command may block on standard input except `intent secrets set` reading a value from redirected stdin or an explicit no-echo prompt, and `intent apply` terminal confirmation when `--yes` is absent.
- `INTENT-CONFIG-R014` — The project test suite must use fixtures, shims, and sandboxed paths, never mutate the live host, and keep disposable container or VM tests outside `make test` with declared prerequisites.
- `INTENT-CONFIG-R015` — The tool must support export to a small Git-friendly manifest and an optional checksummed offline bundle reference without storing large data or secrets in the repository.
- `INTENT-CONFIG-R016` — Secret values must live only in a separate plaintext `intent-secrets.json` file outside every repository; manifests, templates, and exports must carry IDs only, and the tool must not claim to encrypt the file.
- `INTENT-CONFIG-R017` — Secret commands must load values only from an explicit `--secrets-file` path or the documented default path, require a user-owned regular file with mode `0600` (refusing insecure permissions unless an explicit acknowledgement is given for media that cannot represent modes), and provide `secrets template`, `secrets check`, and `secrets set` without printing values or accepting secret values in `argv`.
- `INTENT-CONFIG-R018` — Applying must use secret values only in typed file-template actions, force secret-bearing output files to mode `0600`, and never expose values through `argv`, child environments, logs, error messages, JSON reports, undo records, or exported artifacts.
- `INTENT-CONFIG-R019` — Repository and publish hygiene must ignore the secret filename patterns, reject tracked secret files and published secret-file paths in tests, and document transport, loss, and rotation expectations.
- `INTENT-CONFIG-R020` — Manifest integrity checks must distinguish integrity from authenticity; unattended apply must require an explicit trust anchor (local human approval or an out-of-band trusted checksum), and v0 must not claim signature verification.
- `INTENT-CONFIG-R021` — Applying must complete a full preflight before the first mutation (manifest trust, schema, policy constraints, required secrets, provider support, action targets, disk space, package-manager locks, metadata freshness, and network or offline mode), acquire a lock, handle partial failure with an atomic resumable report and an explicit resume path, and apply a reviewed plan only while its digest matches.
- `INTENT-CONFIG-R022` — Typed file-template actions must declare their target, owner, mode, conflict policy, and allowed root; path resolution must refuse traversal and symlink escape, a differing existing file must be refused unless replacement is explicit, and secret-bearing targets must be written atomically with protected permissions before content is written.
- `INTENT-CONFIG-R023` — Portable intent and ability identifiers must be versioned catalog slug IDs with host-local `INTENT-*` labels as optional aliases only; the manifest records the catalog namespace and version, and validation refuses an unknown or incompatible catalog version instead of guessing.
- `INTENT-CONFIG-R024` — Discovery may collect usage evidence only through explicit opt-in probes, must label it separately from installed-state evidence, and must aggregate or redact it without exposing personal paths, process arguments, environment values, or document contents.
- `INTENT-CONFIG-R025` — Acceptance probes must include binary and version, package, system and user service, path and file, loopback port, desktop entry, MIME and default handler, XDG handler, GNOME extension, Flatpak, printer queue, hardware capability (GPU/Vulkan and driver), memory, disk free, block-device encryption, and constraint-attestation probes; provider resolution must reject a provider whose hardware requirements are unmet instead of planning it.
- `INTENT-CONFIG-R026` — Every required constraint must map to a typed probe or an explicit owner attestation in the manifest `attestations` list with `id`, `constraint`, `subject`, `owner`, `date`, optional `expires` defaulting to `date + 90 days`, `evidence`, and optional `renewed_from`; validation must reject an unbacked constraint, one active attestation per constraint must apply with renewal superseding the prior entry, missing or expired attestations must fail closed while a required attestation in the 14-day WARN window must permit apply with a visible warning, and an unmet required installer-owned constraint must exit 1 as a policy refusal before mutation.
- `INTENT-CONFIG-R027` — Discovery, proposals, manifests, reports, and logs must sanitize output before writing or display by replacing home paths and omitting usernames, hostnames, private addresses, MAC addresses, process arguments, environment values, and secret-like values, while raw evidence stays local and outside the repository.
- `INTENT-CONFIG-R028` — Privileged apply must not self-escalate; service actions must declare system or user scope, and user-scope actions must run as the invoking user in that user's session or fail closed before mutation; under `sudo` the secrets file must be owned by the invoking user with mode `0600`, and a direct root invocation must use a regular root-owned `0600` file at the default or an explicit path.
- `INTENT-CONFIG-R029` — JSON parsing and manifest validation must enforce explicit input-size, nesting, duplicate-key, and number limits, ship canonical JSON and checksum test vectors, and refuse unknown or incompatible manifest schema, intent catalog, provider catalog pin, or tool compatibility versions.
- `INTENT-CONFIG-R030` — The current-host discovery verification must be a declared live-state check outside `make test`, while `make test` uses only sanitized fixtures and shims and never reads the real host.
- `INTENT-CONFIG-R031` — Discovery proposals and plan and apply provenance must record the discovery rule-catalog version and the identifiers of rules that fired.
- `INTENT-CONFIG-R032` — Offline bundle templates must be checksum-verified and may populate only manifest-declared file-template actions within allowed roots; a bundle must not introduce actions or paths outside the approved manifest.
- `INTENT-CONFIG-R033` — Static host fixtures must be synthetic or derived from sanitized inputs under `dataflow.in/`; live-state discovery must write raw evidence outside the repository and emit only sanitized output to an explicit path.
- `INTENT-CONFIG-R034` — C++ build and unit-test verification in `make test` must be tool-gated: missing CMake or a C++ compiler reports `SKIP: missing tool: <tool>` without failing, builds inside the test's `tests.out/` directory, and does not require `make program-build` beforehand.
- `INTENT-CONFIG-R035` — Privilege and ownership verification must run portable logic tests with injected metadata and fixture files under `make test`, while real root and `sudo` checks must be declared live-state tests outside `make test`.

## Behavior

- Running discovery on a host produces a reviewable proposal of intents, evidence, confidence, and residue without changing any file.
- Discovery may augment installed-state evidence with explicitly opted-in, separated, and redacted usage evidence, and it rejects manifests with an unknown or incompatible catalog version.
- Discovery and reports are sanitized before writing or display, and raw evidence stays local and outside the repository.
- Planning rejects unmet hardware requirements and unbacked or expired constraints instead of planning around them, while a required attestation in its 14-day WARN window permits apply with a visible warning.
- Editing or approving the proposal produces a validated manifest that can be exported and checksummed.
- Planning the manifest for a supported distribution produces a deterministic action plan and reports unsupported abilities instead of guessing.
- Applying a plan changes only the planned typed actions, records undo information, and verifies the resulting abilities through acceptance checks.
- Applying refuses an untrusted or changed plan, performs full preflight before mutation, refuses unsafe file targets and unapproved replacements, and resumes a failed apply from a recorded report.
- Preparing secrets creates a plaintext template outside Git, validates a user-supplied plaintext secrets file without displaying values, and applies referenced values only to protected output files.
- Checking or diffing a host against the manifest reports drift and failures with evidence and stable exit codes.

## Dependencies

- None.
