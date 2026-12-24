# Task: Refresh project status and close out the episode

## TASK-DESCRIPTION
- Modify: `site.in/index.txt`
- Modify: `README.md`
- Modify: `prompts/tasks/00-tasks.md`
- Create: `records/02-project-closeout.md`
- Host: `labs.bannister.us`
Refresh the project status in `site.in/index.txt` and `README.md` to reflect the completed backup gate, cleanup, owner review, target policy, and experiments.
Build and leak-check the project pages, publish them through the homelab deployment, and create the outcome record after committing the status work.

## TASK-OUTPUT
* Report the status updates, site verification and publishing result, outcome record, and modified files.
* End with the `VERIFICATION:` line.

## TASK-CONTEXT
<constraint>
Use the writing guidance for human-facing prose, including one sentence per line and US spelling.
Keep the outcome record's commit list accurate and cite the status work commit; commit the record separately.
Do not publish any secret, username, home path, private address, or raw host observation.
</constraint>
<note>
The homelab registry reads the project's generated `site.out/` tree and deploys through the homelab project's `make deploy`.
</note>

## TASK-FILES

| Operation | Path |
|---|---|
| modify | `site.in/index.txt` |
| modify | `README.md` |
| modify | `prompts/tasks/00-tasks.md` |
| create | `records/02-project-closeout.md` |
| host | `labs.bannister.us` |

## TASK-VERIFY
- Run: `make test` and `make site && make check` from the repository root, then run `make deploy` from the homelab project and check the published project page.
- Expected: the repository tests pass, the leak gate reports clean, the homelab deployment succeeds, and the published page returns HTTP 200 with the refreshed status text.

OUTPUT: the summary of the status updates, site verification and publishing result, outcome record, and modified files, ending with the `VERIFICATION:` line.
