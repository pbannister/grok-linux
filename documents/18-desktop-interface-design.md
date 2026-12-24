# Browse, select, and edit engrams

The first release takes a user from two existing documents to one validated draft.
For example, select development tools from a workstation and CAD abilities from a laptop.

## Browse the library

On first launch, offer **Open engram** and **Add folder** with a short explanation of what each action makes searchable.
After opening a file, show its contents beside the library.
Keep source details read-only and offer **Edit a copy** for users working with one document.

```text
  Linux Engram               [Open engram]   [Search library]   [Menu]
 ────────────────────┬─────────────────────────────────────────────────
  Library            │ Workstation                         [Edit a copy]
  All engrams     3  │ Source · Valid                      [Details]
  Favorites       1  │
  Recent             │ Include in draft                 [Selected only]
                     │
  Sources            │ ▾ [−] Development                    1 of 2
  › Workstation   1  │       [✓] Build C/C++
    Laptop        2  │       [ ] Edit code
    Studio           │
                     │ ▸ [ ] Multimedia                     0 of 3
 ────────────────────┴─────────────────────────────────────────────────
  3 abilities from 2 sources      [Review selection]     [Create draft]
```

The source counts show included abilities across the entire selection.
The highlighted row identifies the open source, even when it contributes no abilities.
Keep titles prominent and place provenance, aliases, and provider hints in **Details**.
Use the desktop accent for the primary action and native checkboxes for inclusion.

Search matches source names, hosts, intents, and abilities.
Show the source and parent intent beside each matching ability.
When a search hides selected items, keep the total visible and offer **Clear search**.
**Review selection** lists all included abilities by source, including those outside the current search.
Removing one there updates its source checkbox and offers **Undo**.

## Compose a draft

1. Open **Workstation** and include **Build C/C++** under **Development**.
2. Open **Laptop** and include both abilities under **CAD and manufacturing**.
3. Choose **Review selection** and confirm that three abilities appear across two sources.
4. Choose **Create draft** to combine them through the CLI.
5. Resolve any conflicts, then choose **Edit draft**.
6. Validate the draft and choose **Save as** to write a new file.

Activate a row to inspect it, its arrow to expand it, or its checkbox to change inclusion.
An intent checkbox shows empty, partial, or complete selection with a count that screen readers can announce.
During a search, offer **Include matches** with the exact count instead of changing hidden abilities.
The editor's **Required** field controls how a failed check affects the result.

## Resolve conflicts in context

Show the affected field, both sources, and the effect of each choice.
Leave conflicting choices unselected until the user decides.

```text
  Conflict 1 of 2                                      [Back to selection]

  Which editor preference should the draft use?
  Development › Preferences › Editors

  ( ) Workstation     Neovim, VS Code
  ( ) Laptop          VS Code

  Only the new draft will use this preference.
                                                    [Use selected value]
```

For a missing reference, link to the affected ability and explain which dependency is missing.
Preserve decisions when navigating back, and reopen only conflicts affected by a changed selection.
When the CLI cannot compose the selection, keep the source list available and show **Retry** beside the reason.

## Edit and recover

Replace the source list with a draft outline so the destination stays clear while editing.
Show one section at a time, with **Fields** and **JSON** views of the same draft.

```text
  [Back]   Engineering laptop · Draft          [Undo] [Redo] [Save as]
 ────────────────────┬─────────────────────────────────────────────────
  Draft sections     │ Development                      [Fields | JSON]
  General            │
  › Development      │ Title
    CAD              │ [Development workstation                       ]
    Constraints      │ [✓] Required
    Attestations  1  │     Failures count toward the overall result.
                     │
                     │ Abilities                         [Add ability]
                     │ Build C/C++                         3 checks  ›
 ────────────────────┴─────────────────────────────────────────────────
  Unsaved changes       [Review issues (1)]                 [Validate]
```

Group fields under identity, intents, abilities, preferences, constraints, checks, attestations, and data references.
Keep catalog provenance visible and show only references for private inputs.
Share one undo history between the form and JSON views.
If JSON cannot be parsed, retain the text and pause form editing until the user repairs or undoes the change.

Show save state, validation, and approval separately.
After an edit, replace the previous validation result with **Needs validation**.
During validation, keep editing available and discard results for older revisions.
**Review issues** lists errors by section and moves focus to the affected control when selected.
Show the correction beside the field, such as “Enter an expiration date after the attestation date.”

Offer **Save draft**, **Discard changes**, and **Cancel** when closing a modified document.
If the source changes on disk, offer comparison, reload with confirmation, or saving a separate copy.
After a crash, offer recovery alongside the saved version before replacing anything.

## Small windows and keyboard navigation

When both panes no longer fit, show the source or draft section with a labeled **Back** action.
Restore the previous search, expansion, scroll position, and keyboard focus on return.
Keep the selection count and primary action visible as secondary actions move into the menu.
Allow labels and error messages to wrap at large text sizes.

| Shortcut | Action |
|---|---|
| `Ctrl+O` | Open an engram |
| `Ctrl+F` | Focus search in the current view |
| `Space` | Toggle the focused checkbox |
| `Enter` | Open the focused row or activate the focused action |
| `Esc` | Close the current overlay and return focus to its opener |
| `Ctrl+Z` / `Ctrl+Shift+Z` | Undo or redo a change |
| `Ctrl+S` / `Ctrl+Shift+S` | Save the draft or choose **Save as** |

Use the native light, dark, and high-contrast styles.
Announce selection totals and validation results without moving focus as the user types.

## Later workflows

- **Discover** shows evidence and confidence for proposals and keeps residue separate.
- **Plan** groups proposed changes by intent and distribution and highlights removals and unresolved abilities.
- **Status** displays `PASS`, `FAIL`, or `UNKNOWN` with the evidence from each requested check.
- **Apply** identifies the target and reviewed changes before confirmation, then presents the CLI report and recovery options.

See the [implementation plan](20-desktop-implementation-plan.md) for the release boundaries.
