# Record: Intent tool plan, ratification, and guidance pin

## Outcome

The intent-configuration tool design, C++17 implementation plan, feature `04` requirements `R001`-`R041`, and the proposed defaults for OQ-01 through OQ-23 and HQ-01 through HQ-06 are ratified.
The project now pins `00-guidance-writing` v2026-12-23.2 in `guidance.lock`, imports it into `guidance.in/`, and directs human-facing prose to the imported checklist and guidance files.
Conforming task files were drafted for M0, M1, and M1.5 and await human ratification before implementation begins.
The repository was published to GitHub and its pages were published through the homelab project.

## Decisions

- Feature `04`, the open-question defaults, and the C++17 plan are accepted as the implementation baseline.
- Writing guidance is pinned and used as shared human-facing prose guidance; M0, M1, and M1.5 task files are drafted for review.
- The encrypted backup and restore gate remains the first live-host action before M0 or destructive cleanup.
- M1 was drafted alongside M0 and M1.5 because the vertical slice consumes the M1 manifest fixture and core.

## Verification

- 2026-12-23: `make test` passed all 14 tests.
- 2026-12-23: `guidance-check: ok (v2026-12-23.2, 10 files)`.
- 2026-12-23: `make site` and `make check` passed; `https://github.com/pbannister/grok-linux` and `https://labs.bannister.us/projects/grok-linux/` returned HTTP 200 after publication.

## Commits

- `120023d` chore: pin shared writing guidance and wire checks
- `47fcb21` docs: define plan digest catalog checksum and report modes
- `bb031e2` docs: name provenance fields and clarify report parents
- `ba422c1` docs: remove a private project reference
- `6f44b63` docs: record ratification and draft implementation tasks
- Homelab registry commit `e328a0a` feat: register grok-linux project pages

## Corrections

- 2026-12-24: The GitHub repository was renamed from `pbannister/grok-linux` to `pbannister/linux-engram`; the local `origin` remote uses the new URL.
