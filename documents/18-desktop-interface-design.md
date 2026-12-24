# Browse, select, and edit engrams

The first release takes a user from two existing documents to one validated draft.
For example, select development tools from a workstation and CAD abilities from a laptop.

## Workspace

| Area | Contents | Main actions |
|---|---|---|
| Library | Recent files, collections, favorites, and chosen sources | Open, search, filter, duplicate |
| Composer | Intents and nested abilities from each source | Select, deselect, inspect conflicts |
| Inspector | Properties, preferences, provider hints, and checks | Edit fields, view JSON, undo |
| Review | Source changes, unresolved conflicts, and validation results | Resolve, validate, save as |

On narrow windows, show one pane at a time and preserve selection when navigating back.
Give every control a keyboard action and accessible name.
Show status text alongside icons and move focus to the first error on request.

## Compose a draft

1. Open the source engrams and search by host, intent, or ability.
2. Select an intent to include its abilities, or expand it to select individual abilities.
3. Review partially selected intents and their included ability counts.
4. Choose **Create draft** to combine the selection through the CLI.
5. Review duplicate identifiers, incompatible constraints, and missing references alongside their source values.
6. Resolve each conflict or return to the selection.
7. Edit the draft, validate it, and choose **Save As**.

Selecting an item for inspection leaves its inclusion checkbox unchanged.
The separate **Required** field controls how a failed check affects the result.
For example, including an optional ability does not make its parent intent required.

## Edit and recover

Group fields under identity, intents, abilities, preferences, constraints, checks, attestations, and data references.
Keep catalog provenance visible and show only references for private inputs.
Share one undo history between the form and JSON views.
If JSON cannot be parsed, retain the text and pause form editing until the user repairs or undoes the change.

Show **Modified**, **Invalid**, and **Approved** separately so validation never implies approval.
Offer **Save draft**, **Discard changes**, and **Cancel** when closing a modified document.
If the source changes on disk, offer comparison, reload with confirmation, or saving a separate copy.
After a crash, offer recovery alongside the saved version before replacing anything.

## Later workflows

- **Discover** shows evidence and confidence for proposals and keeps residue separate.
- **Plan** groups proposed changes by intent and distribution and highlights removals and unresolved abilities.
- **Status** displays `PASS`, `FAIL`, or `UNKNOWN` with the evidence from each requested check.
- **Apply** identifies the target and reviewed changes before confirmation, then presents the CLI report and recovery options.

See the [implementation plan](20-desktop-implementation-plan.md) for the release boundaries.
