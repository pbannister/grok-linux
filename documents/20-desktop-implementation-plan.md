# Desktop implementation plan

Deliver browsing, editing, and selection in D0–D3 before adding live machine workflows.
Track progress in [TODO](../TODO.md#desktop-tool) and review [feature 05](../prompts/features/05-desktop-tool.md) before implementation.

## First release

| Milestone | Deliverable | Acceptance check |
|---|---|---|
| D0 | Optional desktop build, XDG storage, and CLI adapter | Does the CLI build alone, and does the desktop report a missing executable without losing a draft? |
| D1 | Library and document inspection | Can a user search two selected sources, inspect invalid documents, and leave both sources unchanged? |
| D2 | Structured editor, JSON view, and recovery | Can a user undo edits, recover a draft, and reopen a validated copy with unfamiliar fields intact? |
| D3 | CLI composition and conflict review | Can a user combine selected development and CAD abilities while preserving both source files? |

The [interface walkthrough](18-desktop-interface-design.md#compose-a-draft) is the first release acceptance scenario.
Include conflicting preferences, a partially selected intent, and an optional intent in the fixtures.
Verify that unresolved conflicts block approval and that saved output passes the real CLI validator.

## Later milestones

| Milestone | Deliverable | Acceptance check |
|---|---|---|
| D4 | Discovery, approval, import, and export | Can a user reject a proposal, export approved content, and detect a changed import? |
| D5 | Plan comparison and drift | Can a user compare Ubuntu and Fedora plans and inspect a failed or unavailable check? |
| D6 | Confirmed apply and recovery | Does a changed plan stop before mutation, and does interrupted work resume only after required review? |
| D7 | Distribution packages and desktop integration | Can a user launch, open, edit, and save by keyboard while retaining the default JSON handler? |

D3 depends on the [composition contract](19-desktop-command-integration.md#proposed-cli-extensions).
D6 depends on a privilege review and items 1, 3, and 4 in the [CLI backlog](16-tool-improvement-backlog.md).
Exercise real changes only in an explicitly authorized disposable environment.

## Verification across milestones

- **XDG paths:** Isolate `HOME` and all XDG bases under the test directory, including a private runtime directory.
  Exercise custom absolute paths, unset and empty variables, relative values, missing runtime storage, and competing system defaults.
  Check precedence, permissions, cleanup, and the absence of writes outside the fixture.
- **Persistence:** Clear cache and runtime directories between sessions and recover a draft with its collection and preferences intact.
- **CLI integration:** Simulate slow, failed, canceled, and incompatible responses, then run real CLI operations against fixtures.
  Change the target mid-request and confirm the previous result cannot authorize an operation.
- **Document integrity:** Compare source bytes before and after composition and verify that external edits trigger conflict review.
- **Packaging:** Stage the launcher and icon under a test data root and validate the desktop entry with `desktop-file-validate` when available.
  Test user and system installations without changing the host's desktop settings.
