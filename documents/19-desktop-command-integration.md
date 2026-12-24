# Desktop integration with linux-engram

The desktop application calls `linux-engram` with separate arguments through `GSubprocess`.
The table lists existing command forms after the executable name.
Uppercase words stand for explicit file paths or a supported distribution name.

| Operation | Arguments | Result |
|---|---|---|
| Identify CLI | `--version` | Version text |
| Validate a snapshot | `validate --manifest FILE --json` | `intent-validate/v1` |
| Review proposals | `discover --json` | `intent-discover/v1` |
| Verify an import | `import --input FILE --checksum SIDECAR --output COPY --json` | `intent-import/v1` |
| Export approved content | `export --manifest FILE --output COPY --checksum SIDECAR` | Canonical document and checksum files |
| Preview providers | `plan --manifest FILE --distro DISTRO --json` | `intent-plan/v1` |
| Run checks | `check --manifest FILE --json` | `intent-check/v1` |
| Compare against the host | `diff --manifest FILE --json` | `intent-diff/v1` |
| Preview application | `apply --manifest FILE --distro DISTRO --dry-run --json` | `intent-report/v1` in dry-run mode |

## Process and document handling

1. Resolve the executable independently of the document directory and run it without a shell.
2. For an edited document, write a private [runtime snapshot](17-desktop-tool-design.md#xdg-storage) and record its revision and target.
3. Read stdout and stderr separately without blocking the window.
4. Check the exit status and expected schema, including structured failures on nonzero exits.
5. Discard results for a previous revision or target and remove temporary files.

Show a concise diagnostic for a missing executable, unsupported response, timeout, or malformed JSON.
Keep the current draft available for local editing and disable actions that need the unavailable command.
Allow cancellation of read-only work and handle interrupted apply through the CLI recovery workflow.
Opening a document never starts discovery, planning, or acceptance probes.

## Proposed CLI extensions

These names are design proposals, not available commands.
Agree on versioned inputs, outputs, failure cases, and fixtures before enabling each dependent control.

| Need | Proposed interface | Timing |
|---|---|---|
| Enumerate supported operations and providers | `capabilities`, `catalog` | Optional for D0–D2 |
| Summarize a document or validate partial edits | `inspect`, `validate --draft` | Optional for D1–D2 |
| Merge selected abilities and report conflicts | `compose` | Required for D3 |
| Compare documents independently of host state | `compare` | D3 review |
| Record human approval | `approve` | D4 |
| Explain provider choices | `plan --explain` | D5 |
| Verify reviewed actions and show progress | `apply --plan`, `apply --progress-json`, `reports` | D6 |

For composition, pass source snapshots, selected intent and ability IDs, and explicit conflict decisions.
Expect a draft with source attribution for review or a list of conflicts identifying both values and their origins.
Keep attribution outside the frozen manifest unless the schema already supports it.
If composition is unavailable, preserve the selection and disable merging.

Before enabling real apply, complete the [CLI safeguards](16-tool-improvement-backlog.md) and review how privileges will be granted.
Pass the reviewed plan and matching snapshot to the CLI after explicit confirmation.
Never pass a preview report to `--resume` or run package managers from the desktop application.
