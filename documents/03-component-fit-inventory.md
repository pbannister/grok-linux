# Component Fit Inventory

This document rates how well the installed components serve the intents in `documents/02-deducing-intent.md`, then lists cleanup candidates and alternatives.
Ratings are judgments about fit, not security audits or usage telemetry.

## Fit by Intent

| Intent | Main installed components | Fit | Main weakness or gap |
|---|---|---|---|
| INTENT-01 Development | VS Code, Emacs, Neovim, Vim, Bluefish, DataGrip, GCC/G++, CMake, Meson, Ninja, Python, NVM/Node, Go, Zig, Git, Jupyter | Strong | Toolchain sprawl and 12 Node versions; no Rust/Java/.NET runtime; no JetBrains updater consistency |
| INTENT-02 Local AI | llama.cpp service, Vulkan/ROCm, Hugging Face cache, Unsloth, OpenCode, Aider, Copilot config, Jupyter, image-model caches | Strong | 16 GiB installed memory (about 14 GiB usable, shared with the iGPU) limits model size; ROCm install is large; stale Ollama/PyTorch Docker images |
| INTENT-03 Desktop integration | AppImage tools, filetype handler, desktop-inspect, GNOME extensions, XDG MIME overrides, GTK4 dev | Strong | Duplicate packages obscure testing; AppImage and snap experiments accumulate |
| INTENT-04 3D/CAD/printing | FreeCAD (snap+AppImage), OpenSCAD, Blender, OrcaSlicer (multiple AppImages), appimagetool | Strong | Duplicate FreeCAD and three OrcaSlicer versions; no single managed update path |
| INTENT-05 Scientific/engineering | Octave, Python/matplotlib, Jupyter, csvkit, miller, sqlite3, sox, portaudio, ffmpeg, Vulkan tools | Good | No R/Julia; no EDA or firmware toolchain; analysis environment is ad hoc per project |
| INTENT-06 Visual media | GIMP, Krita, Blender, ffmpeg, sox, VLC, fonts | Partial | No video editor, DAW, RAW processor, or photo manager; little storage separate from models |
| INTENT-07 Reading/notes/writing | QOwnNotes, CherryTree, Calibre, Foliate, Papers, MuPDF, editors, IBus input tables, multilingual fonts | Good | Input methods not active; no office suite, OCR, or bibliography tool; note apps overlap |
| INTENT-08 Gaming/emulation | Steam, Wine, 0 A.D., Endless Sky, DevilutionX, Eden, Virtual Jaguar, Mahjongg, Minesweeper 3D | Strong | Many install channels and old AppImage/backup copies; GPU shared with AI/CAD |
| INTENT-09 Virtualization/network | Docker + compose/buildx, Incus, LXC, libvirt/QEMU/KVM, VMM, OVS, dnsmasq, OpenVPN, sshd, sshfs, ansible | Strong but dormant | Four container/VM stacks; most workloads stopped; duplicate CUPS and network helpers |
| INTENT-10 Sysadmin/security | Ubuntu Pro ESM, livepatch, unattended-upgrades, AppArmor, UFW, firmware updater, Sysprof, Resources, Logs, dnf/rpm, Nix | Mixed | No disk encryption or snapshots; Secure Boot off; stale packages and old kernel configs; Nix unused |
| INTENT-11 Communication/TV | Chrome, Firefox, Discord, Bluetooth, Network Displays, Rygel, VLC | Partial | Calls daemon failed; no email client; ImapSync client unused without mail workflow |
| INTENT-12 Printing/scanning | CUPS (apt + snap), Brother color laser queue, Simple Scan, Document Scanner | Partial | Duplicate CUPS services; no physical scanner detected, only webcam |
| INTENT-13 Maintenance | Updates, ESM, livepatch, snapd, AppImage updater | Weak | Accumulated old revisions, `rc` packages, stale Docker images, old kernels/AppImages, no backup |
| INTENT-14 Data protection | Ubuntu Pro, AppArmor, UFW, GPG/SSH agents | Missing | No encrypted backup, no tested restore, no LUKS, no snapshot scheme |

## Components That Meet Intent Well

- Local AI stack is coherent for the hardware: Vulkan llama.cpp on the integrated Radeon 780M, loopback-only server, model aliases, and a 28 GiB model cache.
- Developer stack is broad and current: GCC 15, CMake 4, Meson, Ninja, GTK4 headers, Python 3.14 project environment, Go 1.26, Node 22-26, Zig 0.17.
- Desktop integration work is backed by real tools and local artifacts: AppImage activator, filetype chooser, desktop inspector, custom desktop entries, XDG MIME configuration.
- 3D/CAD workflow is complete end to end for design-to-print: FreeCAD, OpenSCAD, Blender, OrcaSlicer, and supporting image tools.
- Documentation/reading workflow covers PDF, e-books, Markdown notes, and static web writing.
- System observability and updates are present, and security controls are installed and partly active.

## Components That Only Partly Meet Intent

- Multilingual support: fonts and IBus tables are installed, but input sources contain only a US keyboard layout and only English language packs are present.
- Telephony: GNOME Calls is installed but its user daemon is failed; ModemManager has no confirmed WWAN modem.
- Scanning: Simple Scan and SANE exist, but only a webcam is detected as a capture device.
- Nix: installed with a store and daemon unit, but daemon inactive, no profile packages, and no channels; it serves curiosity, not workflow.
- Visual media: image and 3D tools are strong, but video editing, audio production, and RAW photography are absent.
- Printing: system and snap CUPS both run, creating ambiguity about which server owns queues and configuration.

## Unneeded or Cleanup Candidates

### Low-risk housekeeping

- Residual-configuration packages (`rc` state): 126 entries, mostly old kernel and dependency configs from previous Ubuntu releases; purge after review to remove stale maintainer scripts and `/etc` fragments.
- Autoremove candidates: 8 old kernel packages reported by `apt-get --simulate autoremove` (the 7.0.0-44 family); keep the current and immediately previous kernel as fallback.
- Disabled snap revisions: 33 revisions across bases and applications; `snap set system refresh.retain=2` and removing old revisions reclaims space and reduces mount noise.
- Old AppImage copies: three `.previous` files plus duplicate OrcaSlicer 2.4.2/2.5.3 and two Eden variants; keep the current binary and one rollback only if needed.
- Stale APT source residue: `ubuntu.sources.curtin.orig` (a Noble install-time copy), disabled AMDGPU/Docker/ROCm/Steam lists, and transitional `linux-oem-24.04c`/HWE packages; remove after confirming they are not part of a rollback plan.

### Medium-risk, verify usage first

- Docker images with no active containers: `ollama/ollama:rocm` (about 3 GiB), `rocm/pytorch:latest` (about 29.5 GiB), and two Mermaid images (about 2.7 GiB) from old experiments. These are the largest single reclaimable block.
- Duplicate CUPS: apt CUPS and snap CUPS both enabled and running; choose the one that owns the Brother queue and remove the other.
- PulseAudio packages: live audio is PipeWire/PipeWire-Pulse/WirePlumber; PulseAudio service is inactive. Keep only if a legacy application needs it.
- Duplicate terminals: GNOME Terminal, Ghostty, and Ptyxis; keep Ghostty plus one fallback.
- Duplicate note apps: QOwnNotes and CherryTree overlap; keep based on actual notes format and sync needs.
- Nix: about 951 MiB store with inactive daemon and empty profile; either adopt it deliberately or uninstall it.
- LXC/Open vSwitch if Incus and libvirt cover the lab; OVS is useful only for software-defined networking experiments.
- Wine if Steam Proton covers the Windows-game need and no standalone Windows app exists.
- Old Node versions: 12 NVM installations take about 4.4 GiB; keep the active version plus one LTS fallback.
- GNOME Calls and ModemManager if no phone modem or SIP service is intended.
- `.dotnet`, `.gemini`, `.copilot/telemetry`, and other abandoned home-directory residue after confirming no active tool depends on them.

### Keep despite overlap

- Chrome and Firefox: different engines and likely different profiles; keep both unless a privacy/consolidation goal says otherwise.
- VS Code, Neovim, Emacs, Vim, Bluefish, DataGrip: editors serve different languages/workflows; cheap relative to their value.
- FreeCAD snap and AppImage during transition: choose one after confirming the AppImage is current and desktop integration works.
- Hugging Face/Unsloth model caches: intentional for local AI; prune only models not referenced by presets or recent projects.
- AppImage integration tools: although AppImage sprawl is a cleanup target, the integration tooling is itself a development subject in this host's projects.
- Steam library and emulator installs: intentional gaming intent, not accidental clutter.

## Alternatives Worth Considering

| Present component | Alternative or better fit | Trade-off |
|---|---|---|
| Mix of apt, snap, AppImage, pipx, uv, NVM, Nix | Declare one primary system package manager, one user-level reproducible manager (Nix or uv/mise), and one sandboxed desktop format (Flatpak or distro packages) | Requires a migration decision; AppImage remains needed for this host's integration work |
| 12 NVM Node versions | `mise`, `fnm`, or `volta` for per-project Node; remove unused versions | NVM works but hides drift and consumes disk |
| Global pipx tools + apt Python + project venv + `uv` | `uv` for Python tools and projects; keep apt Python for system/GI apps | System Python packages must remain for GTK/GNOME tooling |
| PulseAudio packages | PipeWire-only audio stack | Legacy apps may need PulseAudio compatibility packages |
| Docker + LXC + Incus + libvirt | Podman (rootless) or Docker for OCI; Incus for system containers/VMs; libvirt only for the Windows guest | Consolidation reduces surface and network bridges |
| Standalone LXC/OVS | Incus profiles and bridges, or systemd-networkd/NetworkManager | OVS is only justified by SDN experiments |
| Snap CUPS + apt CUPS | One CUPS, preferably distro package for printer integration | Snap confinement may limit printer discovery |
| FreeCAD snap + AppImage | One channel, or distro package if version is adequate | Newer CAD features may require AppImage/snap |
| OrcaSlicer AppImages | One maintained AppImage with AppImageUpdate, or Flatpak/distro package | Flathub/Flatpak adds a new runtime ecosystem |
| ROCm host stack + Vulkan llama.cpp | Keep Vulkan for llama.cpp; use ROCm only for Unsloth/PyTorch workloads | ROCm install is large; removing it saves about 16 GiB if unused |
| Snap/AppImage e-book tools | Flatpak or distro packages for Calibre/Foliate | Calibre snap/AppImage works but adds duplication |
| Large AppImage collection | `appimaged`/AppImageUpdate or Nix/Flatpak for apps not under integration development | Manual AppImage updates leave `.previous` files and version duplicates |
