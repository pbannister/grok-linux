# Project Structure

## Project Structure

- `LICENSE` — the licence this project ships under.
- `.clang-format` — C++ formatting configuration.
- `guidance.lock` — pinned shared writing-guidance bundle version and digests.
- `guidance.in/` — imported shared writing guidance; not version-controlled.

## Capabilities In Use

- `common.in/prompts/capabilities/execution/06-execution-boundary.md` — host inspection commands run against the examined machine.

## Writing Guidance

Always-loaded context budget: 51200 bytes.

- Use the pinned shared writing guidance in `guidance.in/` when generating prose that a human will read: documents, README and prompt prose, UI strings, warnings, errors, help text, command output, and release notes.
- Load `guidance.in/checklist/writing-checklist.md` before drafting human-facing prose, and load the relevant `guidance.in/guidance/*.md` file when the task needs detail.
- The shared guidance is pinned in `guidance.lock` and imported into `guidance.in/` by `scripts/guidance-import.sh`; never edit files under `guidance.in/`.
- A shared writing-guidance change belongs in `00-guidance-writing`, followed by a bundle release and a recorded `guidance.lock` update.
- Record a project-specific deviation from shared guidance in a local style note under `documents/` with the guidance file anchor, one verbatim quoted line, the reason, and a review date; do not place guidance anchors in the shared-rule deviation file, which is reserved for `common.in/` rule deviations.
