# Task: Rename GitHub repository to linux-engram

## TASK-DESCRIPTION
- Create: `prompts/tasks/22-rename-github-repository.md`
- Modify: `prompts/tasks/00-tasks.md`
- Modify: `records/01-intent-tool-planning.md`
- Modify: `TODO.md`
- Host: `github.com/pbannister/linux-engram`
Rename the GitHub repository from `pbannister/grok-linux` to `pbannister/linux-engram`, update the local `origin` remote, append a dated correction to the stale repository URL in the first outcome record, and mark the repository rename complete.

## TASK-OUTPUT
* Report the new GitHub repository name and URL, the updated remote, the record correction, and modified files.
* End with the `VERIFICATION:` line.

## TASK-CONTEXT
<constraint>
Rename only the GitHub repository and its remote URL; keep the local checkout path, project page path, and existing schema identifiers unchanged.
Do not rewrite the old record text; append a dated correction instead.
</constraint>
<note>
The GitHub rename was completed with `gh repo rename linux-engram --yes`; `gh` updated the local `origin` remote URL.
</note>

## TASK-FILES

| Operation | Path |
|---|---|
| create | `prompts/tasks/22-rename-github-repository.md` |
| modify | `prompts/tasks/00-tasks.md` |
| modify | `records/01-intent-tool-planning.md` |
| modify | `TODO.md` |
| host | `github.com/pbannister/linux-engram` |

## TASK-VERIFY
- Run: `gh repo view --json nameWithOwner,url` and `git remote -v`.
- Expected: repository name is `pbannister/linux-engram` and both fetch and push URLs use `https://github.com/pbannister/linux-engram.git`.

OUTPUT: the summary of the new GitHub repository name and URL, updated remote, record correction, and modified files, ending with the `VERIFICATION:` line.
