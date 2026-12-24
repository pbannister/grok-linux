# Feature: Desktop Tool

## Purpose

Let users browse engrams, select capabilities, and edit portable configurations from a Linux desktop.

## Requirements

- `DESKTOP-TOOL-R001` — The desktop application runs as an ordinary user and leaves the CLI independently buildable without desktop dependencies.
- `DESKTOP-TOOL-R002` — The application delegates validation, composition, discovery, planning, checks, import, export, and apply to `linux-engram`.
- `DESKTOP-TOOL-R003` — A missing CLI, unsupported response schema, or failed command leaves unsaved edits intact and identifies the unavailable operation.
- `DESKTOP-TOOL-R004` — The application follows the XDG Base Directory Specification for configuration, data, state, cache, and runtime files, including defaults and absolute paths.
- `DESKTOP-TOOL-R005` — Removing cache and runtime files between sessions preserves saved documents, collections, preferences, and recoverable drafts.
- `DESKTOP-TOOL-R006` — The library searches only user-selected engrams and designated engram locations, excludes private files, and runs no host probes on open.
- `DESKTOP-TOOL-R007` — Users can select entire intents or individual abilities independently of each intent's `required` value.
- `DESKTOP-TOOL-R008` — Composition preserves source documents and identifies conflicting values and their origins for explicit resolution.
- `DESKTOP-TOOL-R009` — Structured and JSON editing support undo, preserve untouched fields, and flag external changes before replacement.
- `DESKTOP-TOOL-R010` — Editing approved content creates an unapproved draft, and saving it neither approves the draft nor modifies the host configuration.
- `DESKTOP-TOOL-R011` — Only results for the current document revision and target can authorize the next operation.
- `DESKTOP-TOOL-R012` — Discovery, host checks, and apply each require an explicit user action.
- `DESKTOP-TOOL-R013` — Apply requires a reviewed plan, a successful preview, fresh confirmation, and CLI verification that the plan still matches.
- `DESKTOP-TOOL-R014` — Desktop installation follows the freedesktop.org Desktop Entry and Icon Theme specifications and preserves existing default file handlers.
- `DESKTOP-TOOL-R015` — Users can browse, select, edit, and save by keyboard and distinguish all statuses without color.

## Behavior

Users select capabilities from several engrams and review a combined draft before saving a new document.
The library keeps local navigation preferences separate from portable content.

## Dependencies

- `prompts/features/04-intent-configuration-tool.md`
