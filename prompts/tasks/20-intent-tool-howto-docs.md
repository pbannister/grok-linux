# Task: Add concise intent-tool How-To documents

## TASK-DESCRIPTION
- Create: `prompts/tasks/20-intent-tool-howto-docs.md`
- Modify: `prompts/tasks/00-tasks.md`
- Create: `documents/13-intent-tool-howto.md`
- Create: `documents/14-capture-howto-by-distribution.md`
- Create: `documents/15-apply-howto-by-distribution.md`
- Modify: `documents/README.md`
- Modify: `README.md`
- Modify: `site.in/index.txt`
- Modify: `TODO.md`
- Host: `labs.bannister.us`
Add a concise general-usage How-To and distribution-specific capture and apply How-To guides for Ubuntu/Debian, Fedora/RHEL, Arch, Omarchy, and openSUSE.
Document the actual implemented CLI behavior, defaults, checks, reports, secrets handling, and distribution differences, then refresh the project pages and publish them.

## TASK-OUTPUT
* Report the created How-To guides, index and site updates, verification results, and modified files.
* End with the `VERIFICATION:` line.

## TASK-CONTEXT
<constraint>
Use the writing guidance for human-facing prose, including one sentence per line, US spelling, and no secret values.
Document actual implemented behavior and limitations; do not describe unimplemented commands or options.
Avoid absolute home paths, usernames, private addresses, and raw host observations in repository files.
Run the leak gate and publish through the homelab deployment after verification.
</constraint>
<note>
Supported targets are `ubuntu`, `fedora`, `arch`, `omarchy`, and `opensuse`; `auto` detects them from `/etc/os-release`.
Discovery currently parses dpkg status for package evidence; package-installed checks use `dpkg-query` or `rpm`.
The shipped provider catalog maps `build-c-cpp`, `edit-code`, `parametric-cad`, and `slicing` to native packages.
</note>

## TASK-FILES

| Operation | Path |
|---|---|
| create | `prompts/tasks/20-intent-tool-howto-docs.md` |
| modify | `prompts/tasks/00-tasks.md` |
| create | `documents/13-intent-tool-howto.md` |
| create | `documents/14-capture-howto-by-distribution.md` |
| create | `documents/15-apply-howto-by-distribution.md` |
| modify | `documents/README.md` |
| modify | `README.md` |
| modify | `site.in/index.txt` |
| modify | `TODO.md` |
| host | `labs.bannister.us` |

## TASK-VERIFY
- Run: `make test`, `make site && make check`, then `make deploy` from the homelab project with system Python first on `PATH`, and fetch the published project page.
- Expected: repository tests pass, the leak gate reports clean, deployment succeeds, and the published page returns HTTP 200 with links to the three new How-To pages.

OUTPUT: the summary of the created How-To guides, index and site updates, verification results, and modified files, ending with the `VERIFICATION:` line.
