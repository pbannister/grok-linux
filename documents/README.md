# README for documents

Documents this project writes for human readers live here.

The inherited documents that explain the shared rules arrive with the pinned
bundle in `common.in/documents/`, which is not version-controlled.
Their index is `common.in/documents/README.md`; run `make rules` or `make test`
once on a fresh checkout to unpack it.

The LLM does not read these files as instructions.

## Index

These filenames are canonical.
Do not rename or duplicate one without an explicit task.

- `01-host-configuration-inventory.md` — what was installed and configured on the examined host (verified 2026-12-23).
- `02-deducing-intent.md` — the intent model inferred from the installed set, with confidence and non-intents.
- `03-component-fit-inventory.md` — how well installed components serve the intents, cleanup candidates, and alternatives.
- `04-rebuild-capability-map.md` — a distribution-portable capability map, rebuild sequence, backup matrix, and rebuild acceptance checklist.
- `05-adjacent-intents-and-additions.md` — useful additions and adjacent intents the present setup nearly serves.
- `06-intent-configuration-practices.md` — existing practices and research for intent-based host configuration (verified 2026-12-23).
- `07-distribution-agnostic-intent-tool.md` — design, trust model, typed manifest, discovery, and apply semantics for the standalone tool.
- `08-cpp-implementation-plan.md` — C++17 implementation plan, source layout, build and test rules, vertical slice, milestones, and test strategy.
- `09-open-questions.md` — consolidated tool and host intent open questions, including taxonomy, attestation, and compatibility defaults.
- `10-secret-preservation-plan.md` — plaintext secrets file format, permissions, privilege, transport, and restore plan outside Git.
- `11-intent-v0-freeze-and-support.md` — frozen `intent/v0` schemas, migration notes, support matrix, drift timer, and known limitations.
- `12-backup-encryption-plan.md` — first rebuild gate plan for encrypted external restic backup, restore drill, disk encryption, and snapshot strategy.
- `13-intent-tool-howto.md` — concise general usage guide for building, running, verifying, and troubleshooting the intent tool.
- `14-capture-howto-by-distribution.md` — concise capture guide and distribution differences for Ubuntu, Fedora, Arch, Omarchy, and openSUSE.
- `15-apply-howto-by-distribution.md` — concise apply guide and distribution differences for Ubuntu, Fedora, Arch, Omarchy, and openSUSE.
- `16-tool-improvement-backlog.md` — prioritized follow-up improvements and acceptance checks for the intent tool.
- [17-desktop-tool-design.md](17-desktop-tool-design.md) — architecture and XDG conventions.
- [18-desktop-interface-design.md](18-desktop-interface-design.md) — user workflows and document states.
- [19-desktop-command-integration.md](19-desktop-command-integration.md) — available commands and proposed CLI extensions.
- [20-desktop-implementation-plan.md](20-desktop-implementation-plan.md) — delivery order and acceptance checks.

When you add a document, add it here.
