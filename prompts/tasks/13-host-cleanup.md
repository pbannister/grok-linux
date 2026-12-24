# Task: Execute reviewed low-risk host cleanup

## TASK-DESCRIPTION
- Inspect: `documents/03-component-fit-inventory.md`
- Host: `residual-config-packages`
- Host: `snap-disabled-revisions`
- Host: `old-appimages`
- Host: `docker-stale-storage`
- Host: `pulseaudio-packages`
- Host: `cups-snap`
- Modify: `TODO.md`
Execute the reviewed low-risk cleanup list on the current host now that the encrypted restic backup gate is complete.
Purge all 130 residual-config APT packages from the reviewed list.
Set snap refresh retention to 2 and remove all 22 disabled snap revisions.
Delete the six unreferenced old AppImages: the three `.previous` copies, OrcaSlicer 2.4.2, OrcaSlicer 2.5.3, and Eden `3726c5790d` gcc-standard.
Remove the four exited Docker containers, their four images, and the `ollama` volume.
Remove the PulseAudio packages `pulseaudio`, `pulseaudio-utils`, and `pulseaudio-module-bluetooth`, accepting the `pipewire-audio` and `pipewire-alsa` dependencies if apt installs them.
Remove the snap CUPS proxy while keeping system CUPS, which owns the Brother printer queue.
After verification passes, mark the low-risk cleanup item complete in `TODO.md`.

## TASK-OUTPUT
* Report each cleanup action, reclaimed space where available, verification results, and modified files.
* End with the `VERIFICATION:` line.

## TASK-CONTEXT
<constraint>
Execute only the reviewed cleanup items in TASK-DESCRIPTION.
Do not delete current AppImage versions, current snap revisions, system CUPS, or packages outside the 130 residual-config list and the three PulseAudio packages.
Do not run `apt autoremove`, kernel removal, APT source cleanup, or any other cleanup beyond TASK-DESCRIPTION.
Keep the restic backup drive unmounted and untouched.
Stop and report on any failed command or unexpected package or container change.
</constraint>
<task_context>
Reviewed on 2026-12-23: 130 residual-config packages; 22 disabled snap revisions; old AppImages: Eden-Linux-3726c5790d-amd64-clang-pgo.AppImage.previous, Eden-Linux-3726c5790d-amd64-gcc-standard.AppImage, FreeCAD_1.1.4-Linux-x86_64-py311.AppImage.previous, QOwnNotes-x86_64.AppImage.previous, OrcaSlicer_Linux_AppImage_Ubuntu2404_V2.4.2.AppImage, OrcaSlicer_Linux_AppImage_Ubuntu2404_V2.5.3.AppImage; Docker containers 665e974c37df, 9505a94bc4a7, 16c3c2526b4b, 863126afd659; Docker images rocm/pytorch:latest, ollama/ollama:rocm, mermaid-live-editor-mermaid:latest, ghcr.io/mermaid-js/mermaid-live-editor:latest; Docker volume ollama.
Owner approved full cleanup and removal of the ollama volume on 2026-12-23.
</task_context>

## TASK-FILES

| Operation | Path |
|---|---|
| inspect | `documents/03-component-fit-inventory.md` |
| host | `residual-config-packages` |
| host | `snap-disabled-revisions` |
| host | `old-appimages` |
| host | `docker-stale-storage` |
| host | `pulseaudio-packages` |
| host | `cups-snap` |
| modify | `TODO.md` |

## TASK-VERIFY
- Run: query residual-config packages, disabled snap revisions, Docker containers, images, and volumes, old AppImage paths, PulseAudio packages, snap CUPS, and system CUPS after cleanup.
- Expected: residual-config count is 0, disabled snap revision count is 0, Docker has no containers, images, or volumes, the six old AppImages are absent, the three PulseAudio packages are absent, snap CUPS is absent, and system CUPS is active with the scheduler running.

OUTPUT: the summary of each cleanup action, reclaimed space where available, verification results, and modified files, ending with the `VERIFICATION:` line.
