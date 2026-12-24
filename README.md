# Grok Linux

Grok Linux examines a running Linux host and describes the intent behind its installed packages and applications.
The goal is not to clone the exact package list: it is to understand the abilities the host provides, so a new installation on the same or a different distribution can offer an equivalent set of abilities.

The current host is treated as an inexact match.
Some installed components are unneeded, some capabilities are missing, and some alternatives fit the intent better.

## Status

Initial inventory and intent analysis are complete (verified 2026-12-23).
The encrypted external `restic` backup and restore drill, reviewed low-risk cleanup, owner intent review, Ubuntu 26.04 LTS target policy, and adjacent-intent and headless configuration experiments are recorded (2026-12-24).
The standalone intent configuration tool is implemented through M8 with all repository tests passing.
The [desktop tool](documents/17-desktop-tool-design.md) is planned for browsing, selecting, and editing engrams through the existing CLI.
Project documents:

- [`documents/01-host-configuration-inventory.md`](documents/01-host-configuration-inventory.md) — observed hardware, OS, packages, services, and application inventory.
- [`documents/02-deducing-intent.md`](documents/02-deducing-intent.md) — inferred intents, confidence, and what the host is not.
- [`documents/03-component-fit-inventory.md`](documents/03-component-fit-inventory.md) — how well components meet intent, cleanup candidates, and alternatives.
- [`documents/04-rebuild-capability-map.md`](documents/04-rebuild-capability-map.md) — a distribution-portable capability map, rebuild sequence, backup matrix, and acceptance checklist.
- [`documents/05-adjacent-intents-and-additions.md`](documents/05-adjacent-intents-and-additions.md) — useful additions and adjacent intents.
- [`documents/06-intent-configuration-practices.md`](documents/06-intent-configuration-practices.md) — existing practices and research for intent-based host configuration.
- [`documents/07-distribution-agnostic-intent-tool.md`](documents/07-distribution-agnostic-intent-tool.md) — design, trust model, typed manifest, discovery, and apply semantics for the standalone tool.
- [`documents/08-cpp-implementation-plan.md`](documents/08-cpp-implementation-plan.md) — C++17 module layout, build and test rules, vertical slice, milestones, and verification plan for the tool.
- [`documents/09-open-questions.md`](documents/09-open-questions.md) — consolidated tool and host intent questions, including taxonomy, attestation, and compatibility defaults.
- [`documents/10-secret-preservation-plan.md`](documents/10-secret-preservation-plan.md) — plaintext secrets file plan outside Git, including permissions, privilege, transport, and restore.
- [`documents/11-intent-v0-freeze-and-support.md`](documents/11-intent-v0-freeze-and-support.md) — frozen `intent/v0` schemas, migration notes, support matrix, drift timer, and known limitations.
- [`documents/12-backup-encryption-plan.md`](documents/12-backup-encryption-plan.md) — first rebuild gate plan for encrypted external restic backup, restore drill, disk encryption, and snapshot strategy.
- [`documents/13-intent-tool-howto.md`](documents/13-intent-tool-howto.md) — concise general usage guide for building, running, verifying, and troubleshooting the intent tool.
- [`documents/14-capture-howto-by-distribution.md`](documents/14-capture-howto-by-distribution.md) — concise capture guide and distribution differences for Ubuntu, Fedora, Arch, Omarchy, and openSUSE.
- [`documents/15-apply-howto-by-distribution.md`](documents/15-apply-howto-by-distribution.md) — concise apply guide and distribution differences for Ubuntu, Fedora, Arch, Omarchy, and openSUSE.
- [`documents/16-tool-improvement-backlog.md`](documents/16-tool-improvement-backlog.md) — prioritized follow-up tool improvements with acceptance checks.
- [Desktop tool design](documents/17-desktop-tool-design.md) — architecture, document ownership, and XDG paths.
- [Desktop interface](documents/18-desktop-interface-design.md) — browsing, selection, editing, and review.
- [Desktop command integration](documents/19-desktop-command-integration.md) — CLI commands and proposed extensions.
- [Desktop implementation plan](documents/20-desktop-implementation-plan.md) — milestones and acceptance checks.

## Project Structure

This repository follows the `00-project-skeleton` pattern for collaborative development with a Large Language Model (LLM).

A coding agent begins at `AGENTS.md`, the tool-neutral entry point.
Shared rules are imported from a versioned bundle into `common.in/` (not version-controlled) per `rules.lock`, keeping `prompts/` strictly for project-specific rules, features, tasks, episodes, and glossary terms.
Shared writing guidance is imported from a versioned bundle into `guidance.in/` (not version-controlled) per `guidance.lock`, and is used whenever generating prose that a human will read.

The mandatory load order is in `common.in/prompts/02-workflow.md` section 1:

- `common.in/prompts/01-contract.md` defines the interaction, authority, and safety rules.
- `common.in/prompts/02-workflow.md` defines the execution sequence for every task.
- `common.in/prompts/03-conventions.md` defines formatting and repository conventions.

Human contributors should begin with:

- `common.in/prompts/README.md` (run `make rules` or `make test` first on a fresh checkout)
- `common.in/documents/README.md` (the inherited documents; `documents/README.md` indexes this project's own)
- `guidance.in/checklist/writing-checklist.md` (writing guidance; run `make guidance` or `make test` first on a fresh checkout)

Project-specific features are defined in `prompts/features/` and tasks in `prompts/tasks/`.

## Writing Guidance

Human-facing prose in this repository follows the pinned shared writing guidance in `guidance.in/`.
Start with `guidance.in/checklist/writing-checklist.md`; the detailed guidance files live under `guidance.in/guidance/`.
The project rule for using the guidance is in `prompts/10-project.md`.

## Top-Level Map

The directories and their purposes are listed in `common.in/prompts/01-contract.md` section 7; this map names the root files and points that need explaining.

- `README.md` is the project overview.
- `AGENTS.md` is the coding-agent entry point; it points at `common.in/prompts/` and `prompts/` and defines no rule.
- `rules.lock` pins the versioned shared-rules bundle unpacked into `common.in/` by `scripts/rules-import.sh`.
- `guidance.lock` pins the versioned shared writing-guidance bundle unpacked into `guidance.in/` by `scripts/guidance-import.sh`.
- `guidance.in/` holds imported shared writing guidance; it is never version-controlled and never edited.
- `documents/` holds this project's own documents; `common.in/documents/` holds the inherited documents.
- `prompts/` holds project-specific rules, features, tasks, episodes, and glossary terms.
- `records/` holds outcome, incident, and handoff records.
- `TODO.md` tracks pending and completed project tasks.
- `Makefile` drives bundle imports (`make rules`, `make guidance`), the site (`make site`), state capture (`make state`), the tests (`make test`), and cleanup (`make clean`).
- `site.in/` and `site.out/` hold static-site input and generated output.
- `scripts/`, `tests/`, `dataflow.in/`, and `dataflow.out/` hold scripts, validation, input data, and generated data products.

## Privacy Boundary

The host inventory is published with the project pages, so the repository must not contain credentials, keys, usernames, home-directory paths, private network addresses, or MAC addresses.
Raw host observations stay outside the repository; documents summarize sanitized facts.
Secret values live only in a separate plaintext `intent-secrets.json` file outside Git (see `documents/10-secret-preservation-plan.md`), never in the manifest or repository.
Off-limits content: `intent-secrets.json` and its transport copies are never read by discovery, indexed, committed, or published; only an explicit task that names the secret workflow may touch its path or format.
`make check` runs `scripts/leak-gate.sh` over `site.out/`.

## Project Settings

- Automatic task commits: enabled (see `common.in/prompts/02-workflow.md` §7.1).

## License

MIT. See [LICENSE](LICENSE).
