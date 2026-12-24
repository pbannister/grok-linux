# Task: Implement M2 read-only discovery

## TASK-DESCRIPTION
- Create: `prompts/tasks/05-intent-configuration-read-only-discovery.md`
- Modify: `prompts/tasks/00-tasks.md`
- Modify: `documents/07-distribution-agnostic-intent-tool.md`
- Create: `sources/data/intent_rules.json`
- Create: `sources/discover/host_probe.cpp`
- Create: `sources/discover/host_probe.h`
- Create: `sources/discover/package_probe.cpp`
- Create: `sources/discover/package_probe.h`
- Create: `sources/discover/desktop_probe.cpp`
- Create: `sources/discover/desktop_probe.h`
- Create: `sources/discover/service_probe.cpp`
- Create: `sources/discover/service_probe.h`
- Create: `sources/discover/intent_rule_catalog.cpp`
- Create: `sources/discover/intent_rule_catalog.h`
- Create: `sources/discover/discovery_engine.cpp`
- Create: `sources/discover/discovery_engine.h`
- Create: `sources/tests/discovery_tests.cpp`
- Create: `tests/17-discovery.sh`
- Create: `tests/live/50-discovery-live.sh`
- Modify: `sources/CMakeLists.txt`
- Modify: `sources/cli/intent_cli.cpp`
- Modify: `TODO.md`
Implement milestone M2 in `documents/08-cpp-implementation-plan.md`: read-only host, package, desktop, and service probes, an embedded versioned rule catalog, sanitized proposals with evidence, confidence, fired-rule provenance, and separate residue candidates, plus `intent discover` text/JSON/output-file behavior.
Add synthetic fixture tests for Ubuntu, Fedora, and minimal host trees and a separate live-state current-host check outside `make test`.

## TASK-OUTPUT
* Report the created and modified files, verification results, and any discovery gaps found.
* End with the `VERIFICATION:` line.

## TASK-CONTEXT
<constraint>
Follow `documents/08-cpp-implementation-plan.md` M2, Discovery and Review, and Test Strategy, plus `prompts/features/04-intent-configuration-tool.md`.
Probes must be read-only and limited to the documented allowlist; never read browser history, shell history, browser profiles, secret files, document contents, process arguments, or environment values.
Proposal output must be sanitized and must record the rule-catalog version and fired-rule IDs; `make test` uses only synthetic fixtures, and the live-state check stays outside the `tests/*.sh` glob.
</constraint>

## TASK-FILES

| Operation | Path |
|---|---|
| create | `prompts/tasks/05-intent-configuration-read-only-discovery.md` |
| modify | `prompts/tasks/00-tasks.md` |
| modify | `documents/07-distribution-agnostic-intent-tool.md` |
| create | `sources/data/intent_rules.json` |
| create | `sources/discover/host_probe.cpp` |
| create | `sources/discover/host_probe.h` |
| create | `sources/discover/package_probe.cpp` |
| create | `sources/discover/package_probe.h` |
| create | `sources/discover/desktop_probe.cpp` |
| create | `sources/discover/desktop_probe.h` |
| create | `sources/discover/service_probe.cpp` |
| create | `sources/discover/service_probe.h` |
| create | `sources/discover/intent_rule_catalog.cpp` |
| create | `sources/discover/intent_rule_catalog.h` |
| create | `sources/discover/discovery_engine.cpp` |
| create | `sources/discover/discovery_engine.h` |
| create | `sources/tests/discovery_tests.cpp` |
| create | `tests/17-discovery.sh` |
| create | `tests/live/50-discovery-live.sh` |
| modify | `sources/CMakeLists.txt` |
| modify | `sources/cli/intent_cli.cpp` |
| modify | `TODO.md` |

## TASK-VERIFY
- Run: `make program-build` from the repository root.
- Run: `make test` from the repository root.
- Expected: exit status 0; `make test` reports all tests passed including `17-discovery.sh`, and the live-state check is not part of `make test`.

## TASK-FEATURES
- `prompts/features/04-intent-configuration-tool.md`

## TASK-ACCEPTANCE
- `INTENT-CONFIG-R001`
- `INTENT-CONFIG-R003`
- `INTENT-CONFIG-R027`
- `INTENT-CONFIG-R031`

OUTPUT: the summary of created and modified files, verification results, and any discovery gaps, ending with the `VERIFICATION:` line.
