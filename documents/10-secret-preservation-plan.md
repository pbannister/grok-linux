# Secret Preservation Plan

Plan verified 2026-12-23.
This document defines how the intent configuration tool preserves secrets in a plaintext file that is never stored in Git, and how that file is transported and applied on a new Linux installation.

## Decision

- Secrets are stored in one user-managed **plaintext file**, separate from the manifest and outside every repository.
- The manifest contains only secret IDs, purpose text, required flags, and descriptions; it never contains values or backend-specific credentials.
- The tool does not encrypt the secrets file. Confidentiality comes from file permissions, physical control, and the transport medium (for example an encrypted USB stick or encrypted backup volume).
- The file is small enough to copy to a USB stick, an encrypted backup, or a password-manager attachment; it is not suitable for unencrypted cloud sync, email, chat, or repository history.
- Losing the file means rotating the affected secrets; the tool should make that consequence explicit.

## File Format

- Default filename: `intent-secrets.json`; default host path: `${XDG_CONFIG_HOME:-$HOME/.config}/intent/intent-secrets.json`, overridable with `--secrets-file PATH`.
- Wire format: plaintext JSON, versioned, using the internal JSON parser so the C++ tool has no extra dependency:

```json
{
    "schema": "intent-secrets/v1",
    "values": {
        "github_token": "replace-me",
        "huggingface_token": "replace-me",
        "ssh_ed25519_key": "multiline private-key text, JSON-escaped"
    }
}
```

- Values are UTF-8 strings. Multiline key material is stored as JSON strings with `\n` escapes; binary material is first converted to ASCII armor or base64 text.
- The manifest declares the expected IDs:

```json
{
    "secrets": [
        {
            "id": "github_token",
            "purpose": "GitHub CLI and repository access",
            "required": true
        },
        {
            "id": "huggingface_token",
            "purpose": "Model downloads",
            "required": false
        }
    ]
}
```

- A generated template file contains IDs and empty strings only; it contains no secret values and may be reviewed before filling.
- The tool rejects unknown schema versions, duplicate IDs, non-string values, and files with unexpected top-level keys.

## Permissions and Transport

- Create the file with mode `0600` and its directory with mode `0700`; use an atomic temp-file-plus-rename update that preserves `0600`.
- On load, verify the file is a regular file owned by the invoking user and has no group or other permission bits. Refuse to proceed otherwise.
- On filesystems that cannot represent Unix ownership or modes (for example FAT/exFAT USB media), require an explicit `--allow-insecure-permissions` acknowledgement and tell the user to copy the file to a local `0600` path before applying.
- Transport by trusted physical media or an encrypted backup volume. Do not upload the plaintext file to a repository, paste it into chat, pass it through a shell argument, or record it in logs.
- Treat transport copies as sensitive: delete temporary copies, avoid cloud sync of the plaintext file, and rotate secrets if the medium is lost.
- An external wrapper may encrypt the medium or archive containing the plaintext file; the tool neither requires nor implements that encryption.

## Privilege and Ownership

- `linux-engram apply` never escalates privileges itself; the administrator invokes it through `sudo` or as root.
- When `SUDO_USER` or `SUDO_UID` identifies the invoking user, the loaded secrets file must be a regular file owned by that invoking user with mode `0600`.
- When invoked directly as root without an invoking user, the secrets file must be a regular root-owned file with mode `0600` at the default path or an explicit `--secrets-file` path.
- Secret-bearing file-template actions set the target owner and mode before content is written, write through a `0600` temp file in the target directory, and never let a privileged apply create a world-readable or wrongly owned secret file.
- User systemd service actions drop privileges to the invoking user and preserve that user's `XDG_RUNTIME_DIR` and `DBUS_SESSION_BUS_ADDRESS`; when the user session cannot be reached safely, the action is reported as unsupported or manual before mutation rather than run as root.

## Tool Commands and Integration

- `linux-engram secrets template --manifest intent.json --output intent-secrets.json` — create an empty template with declared IDs, mode `0600`, refusing to overwrite an existing file.
- `linux-engram secrets check --manifest intent.json --secrets-file PATH` — report schema validity, permissions, missing required IDs, and empty values without printing any secret value.
- `linux-engram secrets set --secrets-file PATH ID` — read one value from redirected standard input or an explicitly interactive no-echo prompt, update atomically, never accept the value in `argv`, and never print it; redirected stdin is the non-interactive path and the prompt is used only when explicitly invoked.
- `linux-engram plan --manifest intent.json --secrets-file PATH` — report missing required secrets as plan gaps; no value is printed or written by planning.
- `linux-engram apply --manifest intent.json --secrets-file PATH` — load only referenced IDs, substitute values only into typed file-template actions, and force secret-bearing output files to mode `0600` unless the manifest explicitly declares a stricter policy.
- Secret-bearing temp files use mode `0600` before content is written and replace the target atomically; undo records for secret-bearing targets report path and action only, and any protected backup outside the report stays mode `0600` and is never exported.
- `linux-engram check` does not print secret values; if a typed probe needs a secret, it reports PASS/FAIL with a redacted reason.
- Secret values are never passed as command-line arguments, never placed in process environment for child commands, never included in JSON reports, undo records, logs, or error messages, and never included in `linux-engram export`.
- The manifest export records only the secret IDs and a statement that values are external; it never serializes the secrets file or its values.

## Repository and Publish Hygiene

- Add repository ignore patterns for the secrets file and transport copies (for example `intent-secrets*.json` and `*.secrets.json`), and document that a template with IDs is not a secret.
- Keep the secrets file outside Git history even in private repositories; if a value is ever committed, treat it as compromised and rotate it.
- The existing publish leak gate must continue to pass; add a repository test in the implementation milestone that fails if a tracked file matches the secret filename patterns or if rendered site output contains a secret-file path.
- The README privacy boundary names the plaintext secrets file and its transport copies as off-limits content for discovery, indexing, repository tasks, and publication.

## What to Preserve from This Host

Candidate locations to review manually; discovery must not read their values automatically:

- SSH private keys and key configuration: `~/.ssh/` (public keys and `known_hosts` are not secrets).
- GPG secret keys and revocation material: `~/.gnupg/` (export selected secret keys as ASCII armor; do not copy the whole keyring blindly).
- GitHub CLI and Git service tokens: `~/.config/gh/` and credential-helper configuration.
- Local agent and AI service credentials: `~/.hermes/auth.json`, Hugging Face token locations, and tool-specific API key files or environment files.
- Container registry and cloud credentials: `~/.docker/config.json`, cloud CLI credential directories, and any explicitly named API key files.
- Certificate or service private keys used by local development services.
- Recovery codes, service passwords, and passphrases the owner wants to carry; keep these in the same file only if the transport risk is acceptable.

Do not copy into this file automatically:

- Browser profiles, cookies, saved passwords, and history; treat them as user data or re-login on the new host.
- GNOME Keyring or other binary keyring databases; either recreate entries, export selected items individually, or back up the encrypted keyring as a separate artifact.
- SSH host keys; generate new host keys on the new installation.
- Model files, project data, Steam library data, and package caches; back these up separately.
- Non-secret configuration such as public keys, editor settings without tokens, and desktop preferences; these belong in the manifest or normal dotfiles.

## Restore Workflow on a New Installation

1. Install the target distribution and base system with encryption and a tested recovery path.
2. Copy the static `linux-engram` binary and the approved manifest to the new host.
3. Copy `intent-secrets.json` from the USB or encrypted backup to the local default path (or pass its path explicitly) and set mode `0600`.
4. Run `linux-engram secrets check --manifest intent.json --secrets-file PATH`; fix missing required IDs before planning.
5. Run `linux-engram plan --manifest intent.json --secrets-file PATH` and review gaps, manual steps, and actions that use secrets.
6. Run `linux-engram apply --manifest intent.json --secrets-file PATH --dry-run`, then apply with confirmation.
7. Restore non-secret data from the normal backup, rotate any secret exposed during transport, and delete temporary copies of the plaintext file.

## Tests and Milestones

- Unit tests: schema validation, permission checks, duplicate IDs, empty values, atomic write with `0600`, injected ownership and UID checks for direct root and `sudo` logic, no value in error/log/output.
- CLI tests: template creation, `secrets check` pass/fail, `secrets set` from stdin, refusal of insecure permissions, refusal to overwrite, redaction in JSON reports, and refusal of ambiguous ownership under `sudo` using fixture metadata.
- Security tests: a tracked-file scan rejects secret filenames; rendered site output contains no secrets-file path; leak gate remains clean.
- Real root and `sudo` ownership and mode checks are declared live-state tests outside `make test`; no live secret copy is used in `make test`.

## Limitations

- Plaintext storage means local read access equals secret access; file permissions and media protection are the only barriers.
- The tool cannot recover a forgotten secret value, a lost plaintext file, or a rotated credential; the owner must keep a separate recovery process.
- Passing secrets through environment variables or command lines is deliberately unsupported to avoid process-list and environment leakage.
