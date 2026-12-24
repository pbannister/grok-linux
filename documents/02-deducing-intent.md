# Deducing Intent

Installed components are evidence of intent, not intent itself.
This document names the intents the host appears to serve, their evidence, and confidence.
It also records what the host is probably not trying to be, so a rebuild does not copy accident or residue.

## Reading the Evidence

- Strong signals: repeated specialized tools, active services, hardware-dependent software, configured preferences, and recent working projects.
- Weak signals: a single tool that could be a dependency, a default Ubuntu package, or an abandoned experiment.
- Negative signals: disabled services, residual configuration, stale caches, duplicate package families, and packages installed only by an IDE extension or game runtime.
- The host has upgraded across Ubuntu releases; some installed state records history rather than present purpose.
- Work spans several projects; an intent is real even when episodic rather than daily.

## Intent Model

Each intent has an identifier used by the later inventory and rebuild documents.

### INTENT-01 — Primary personal development workstation (confidence: high)

- Ability statement: provide a high-resolution Linux laptop for writing, building, testing, and running software across several languages and toolchains.
- Evidence: VS Code with 56 extensions, Emacs, Neovim, Vim, Bluefish, DataGrip, Ghostty, GNOME Terminal, Ptyxis, Git/GitHub CLI.
- Evidence: GCC/G++ 15, CMake, Meson, Ninja, GTK4 development files, Python, Node via NVM, Go, Zig, Go tooling, CMake Tools, language servers, debuggers, Jupyter, notebooks.
- Evidence: local workspace with many repositories and cloned sources for llama.cpp, ghostty, incus, and a harness; build and test scripts throughout.
- Evidence: Chrome/Firefox, PDF/e-book tools, note editors, clipboard and typing automation.
- Fit: very strong; this is the host's main identity.

### INTENT-02 — Local AI and LLM experimentation with a coding assistant workflow (confidence: high)

- Ability statement: run local language and image models on the laptop's integrated GPU, serve them on loopback, and use them from coding tools and experiments.
- Evidence: enabled `llama.service` running llama.cpp with a model preset on loopback; Vulkan backend linked; ROCm runtime and tools installed.
- Evidence: Hugging Face cache (about 28 GiB) with Qwen2.5-Coder, Qwen3.5, Gemma 4 and image-model caches; Unsloth workspace (about 27 GiB).
- Evidence: OpenCode, Aider via pipx, Copilot configuration, VS Code extensions for OpenCode, ChatGPT, Claude-style agents, llama.cpp, Jupyter.
- Evidence: `.hermes` agent gateway service, Hex background dictation service and autostart.
- Evidence: old Docker images for Ollama and ROCm PyTorch were removed in the 2026-12-23 cleanup; they showed an earlier version of the same intent.
- Fit: strong; constrained by 16 GiB installed memory (about 14 GiB usable, shared with the iGPU) and no discrete GPU, but deliberately tuned for small models.

### INTENT-03 — Linux desktop integration and application packaging (confidence: high)

- Ability statement: inspect, extend, package, and integrate Linux desktop applications, file types, AppImages, and GNOME behavior.
- Evidence: custom local tools in `~/.local/bin`: AppImage integration (`appimage-*`), file-type integration (`filetype`), desktop inspection; matching local share manifests and desktop entries.
- Evidence: GNOME Shell extensions, Desktop Icons NG, AppIndicators, Ubuntu Dock, Tiling Assistant configured.
- Evidence: AppImage tooling (`appimagetool`, integration activator), multiple AppImages, snap packaging alongside apt, MIME/desktop-entry overrides, custom XDG handlers.
- Evidence: local workspace projects for GNOME AppImage integration, file-type integration (Python and C++), desktop observer/aide, PKPass, vCard.
- Fit: strong; this is both a user need and a development subject.

### INTENT-04 — 3D CAD, modeling, and additive manufacturing (confidence: high)

- Ability statement: design, inspect, slice, and print 3D models, with both scripted and interactive CAD.
- Evidence: FreeCAD (snap plus AppImage), OpenSCAD, Blender, OrcaSlicer AppImages, appimagetool; desktop favorites include FreeCAD and OrcaSlicer.
- Evidence: local projects for elevation/globe rendering and printable globe boxes; STL pipeline work and printer usage implied by slice/print workflow.
- Evidence: Blender for modeling/rendering; GIMP/Krita for supporting visual assets.
- Fit: strong; multiple install mechanisms indicate active use and packaging churn, not one-off curiosity.

### INTENT-05 — Scientific, signal, and engineering computation (confidence: medium-high)

- Ability statement: analyze numerical data, simulate or visualize physical systems, and process audio/sensor/video streams.
- Evidence: Octave, Python, matplotlib, Jupyter, NumPy-family packages (via apt/Python), csvkit, miller, sqlite3.
- Evidence: local projects for phased-array visualization, telescope imaging, and elevation/terrain models.
- Evidence: portaudio development, sox, ffmpeg, OpenCV/audio adjacent libraries, Vulkan/GLSL compilation.
- Evidence: Go and Zig for small tools; no Rust, Julia, or R runtime installed.
- Fit: medium-high; broad and exploratory, not a single domain pipeline.

### INTENT-06 — Visual arts and media processing (confidence: medium)

- Ability statement: edit images, create digital art, and process audio/video without a full production studio.
- Evidence: GIMP (snap), Krita (AppImage), Blender, ImageMagick configuration residue, ffmpeg snap, sox, VLC, portaudio.
- Evidence: multiple display/ICC/font assets, Wacom/tablet support not confirmed; Krita AppImage suggests drawing use.
- Missing: no OBS, Kdenlive, Shotcut, Audacity, Ardour, Darktable, RawTherapee, or photo library.
- Fit: medium; likely occasional asset preparation for 3D/printing/websites rather than continuous media production.

### INTENT-07 — Reading, notes, writing, and knowledge management (confidence: medium-high)

- Ability statement: read books and PDFs, maintain notes, write Markdown and web content, and handle multilingual text.
- Evidence: QOwnNotes, CherryTree, Calibre, Foliate, GNOME Papers, MuPDF tools, Vim/Emacs/VS Code/Bluefish, Markdown notes directory.
- Evidence: local website project directories; static site generation scripts in workspace.
- Evidence: fonts for CJK, Thai, Cyrillic, emoji; IBus input tables for Cangjie/Pinyin/Chewing and OpenCC; only English language pack currently enabled and only US input configured.
- Missing: no office suite, no dedicated email client, no bibliography manager, no OCR package found.
- Fit: strong for Markdown/notes/e-books; partial for multilingual use because input methods are installed but not actively configured.

### INTENT-08 — Gaming and emulation (confidence: medium-high)

- Ability statement: play native Linux and Windows games, use Steam, and emulate older/console systems.
- Evidence: Steam with library data (about 6.7 GiB), Wine 10, 0 A.D., Endless Sky, DevilutionX, Rebased, GNOME Mahjongg, Minesweeper 3D.
- Evidence: Eden (Switch emulator) AppImages, Virtual Jaguar snap.
- Fit: strong as an entertainment intent; independent of the professional/development intent, sharing the same GPU and disk.

### INTENT-09 — Virtualization, containers, and network/homelab experimentation (confidence: high)

- Ability statement: run isolated Linux and Windows environments, test multiple distributions, and operate small network services and remote access.
- Evidence: Docker CE with compose/buildx; Incus with Rocky and Alma containers (stopped); libvirt/QEMU with a shut-off Windows 11 domain; Virtual Machine Manager; LXC tools.
- Evidence: Open vSwitch, dnsmasq, virtiofsd, bridged virtual networks, OpenVPN service enabled, SSH server enabled, sshfs, ansible, dnf/rpm.
- Evidence: cloned `incus` source; homelab project context.
- Fit: strong as experimentation; most workloads are stopped at capture, so it is episodic rather than a continuously running lab.

### INTENT-10 — Linux system administration, security, and cross-distro packaging curiosity (confidence: medium-high)

- Ability statement: keep the system patched and observable, manage packages from several ecosystems, and experiment with other distributions and deployment models.
- Evidence: Ubuntu Pro ESM, livepatch, unattended upgrades, AppArmor, UFW, firmware updater, systemd journal, Sysprof, Resources, Logs.
- Evidence: apt, snap, AppImage, pipx, uv, NVM, npm, Nix, Docker, Incus, Wine; `dnf` and `rpm` installed on an Ubuntu host; `/nix` store present despite inactive daemon.
- Evidence: old disabled PPAs for AMDGPU/Docker/ROCm/Steam and residual packages from multiple Ubuntu releases.
- Contradiction: security tooling coexists with Secure Boot disabled, no disk encryption, and no snapshot scheme; the encrypted backup gate and low-risk cleanup completed on 2026-12-23, but lifecycle hardening remains incomplete.
- Fit: strong intent, incomplete execution; this is the clearest area where a rebuild should improve rather than copy.

### INTENT-11 — Communication, collaboration, and living-room media (confidence: medium)

- Ability statement: stay in touch, transfer media, and present/screen-share to phone and TV.
- Evidence: Discord, Chrome/Firefox, Bluetooth pairing with a phone and LG OLED TV, GNOME Network Displays, Rygel DLNA service running, VLC.
- Evidence: GNOME Calls installed but daemon failed; ModemManager present without evidence of WWAN hardware; ImapSync client present without a mail client.
- Fit: medium; chat/browser/TV sharing are real, telephony and email migration are weak or residual.

### INTENT-12 — Printing and document capture (confidence: medium)

- Ability statement: print documents and images to a color laser printer and capture documents.
- Evidence: system CUPS and printer queue for a Brother color laser; Simple Scan and Document Scanner; libcups; print notifications daemon.
- Evidence: the snap CUPS proxy was removed in the 2026-12-23 cleanup; system CUPS owns the Brother queue.
- Evidence: only a webcam is exposed by SANE; no flatbed scanner detected.
- Fit: solid for printing, weak for scanning; duplicate CUPS is accidental.

### INTENT-13 — A maintained, modern personal system (confidence: medium; aspiration)

- Ability statement: stay current with kernel, GNOME, graphics, AI runtimes, and packaging, while retaining experiments.
- Evidence: Ubuntu 26.04 with 7.0 kernel, frequent snap refreshes, current VS Code/Chrome, Ubuntu Pro, livepatch.
- Evidence: old kernel packages, residual configurations, 33 disabled snap revisions, old AppImage copies, and stale Docker storage were present; the 2026-12-23 cleanup removed the residual configs, disabled snap revisions, old AppImages, stale Docker storage, and snap CUPS, while 12 Node versions remain.
- Fit: intent is real, but the maintenance mechanism is weak; a rebuild should separate active from archived experiments.

### INTENT-14 — Data protection, backup, and recovery (confidence: high as a prerequisite; backup gate met 2026-12-23)

- Ability statement: protect source code, personal documents, keys, and configuration with encrypted backup, tested restore, disk encryption, and snapshot or rollback capability.
- Evidence: the host stores projects, notes, application data, model caches, and credentials on an unencrypted root filesystem with no snapshot scheme observed.
- Evidence: the encrypted external `restic` backup and restore drill passed on 2026-12-23; `documents/04-rebuild-capability-map.md` makes backup and restore the first rebuild gate, and `documents/10-secret-preservation-plan.md` defines separate secret transport outside Git.
- Remaining: no LUKS root encryption and no snapshot or rollback scheme on the current host; `documents/12-backup-encryption-plan.md` records the plan for the rebuild.
- Fit: high as a required capability; it is a prerequisite for cleanup and rebuild work rather than an optional addition.

## Usage Evidence and Confidence Review

- Current confidence comes from installed state, local project artifacts, and service configuration; it does not measure recent use.
- Before treating a low- or medium-confidence intent as accepted or removing its components, collect privacy-preserving usage evidence or confirm the intent in an owner interview.
- The owner interview records which intents the owner confirms, rejects, or marks latent, and which services, models, presets, printers, input sources, and applications were used recently.
- Optional local usage checks use package install dates, file access or modification times, recent project directories, service or timer activity, printer job history, Steam playtime, and llama preset or model access times.
- Usage checks remain opt-in and never read browser history, shell history, browser profiles, document contents, secret files, private keys, or process argument lists by default; records keep only aggregated or redacted observations.
- Record each confidence change and its evidence date in this document when an intent is confirmed, downgraded, or rejected.

## Owner Confidence Review

Owner review on 2026-12-23 confirmed all 14 intent confidence ratings and kept the proposed defaults for HQ-01 through HQ-06.
- Confirmed: INTENT-01 through INTENT-14 at the ratings above; none was rejected or downgraded.
- Confirmed treatment: GNOME Calls and telephony remain residual, Nix remains an experiment, ROCm remains conditional, multilingual input remains latent, Wine remains conditional, and OVS/LXC remain candidates for removal after dependency confirmation.
- Updated evidence: the encrypted `restic` backup and restore drill completed on 2026-12-23, and the low-risk cleanup removed residual configs, disabled snap revisions, old AppImages, stale Docker storage, PulseAudio packages, and the snap CUPS proxy.

## Intents the Host Does Not Clearly Have

- Office productivity suite or formal document editing workflow: no LibreOffice, only Markdown/PDF/note tools.
- Email client and personal calendar/contacts client: no Thunderbird/Evolution/Geary; GNOME data services run for shell features.
- Music production or DAW workflow: audio tools exist for processing and dictation, not for composing/recording.
- Video editing workflow: ffmpeg/VLC present, no editor or color-grading tools.
- Photography RAW workflow: no Darktable/RawTherapee, no photo manager.
- Server-grade hardened endpoint: Secure Boot disabled and no LUKS or snapshotting yet; UFW/AppArmor are present, but the machine is a personal laptop. Encryption and backup are recorded as INTENT-14 rather than a server-hardening goal.
- Nix-first system management: Nix is installed but unused in profiles and daemon inactive; likely experimentation from packaging curiosity.
- .NET/PHP/Ruby/Java development: `.dotnet` residue and VS Code extensions exist, but runtimes are absent (DataGrip brings its own Java runtime).
- Always-on server or homelab hub: AI endpoints bind loopback, containers/VMs are stopped, and no public services were observed.

## Cross-Intent Observations

- Development and local AI are the load-bearing intents: editors, runtimes, Python, containers, and local models reinforce each other.
- Desktop integration and packaging is a bridge between development and daily use: AppImage/snap/XDG tooling turns internal work into usable desktop workflows.
- 3D/CAD and visual media form a second cluster, borrowing GPU, Python, and packaging skills from the developer cluster.
- Gaming and emulation use the same GPU but contribute the most duplicate installs (Steam/Wine/AppImages/emulators).
- Virtualization and homelab experimentation explain most network services and package-management breadth, but much of it is dormant.
- The host's biggest mismatch is not missing capability; it is accumulated residue and weak lifecycle hygiene around otherwise rich intent.
- Data protection and recovery is a prerequisite across all intents: without a tested encrypted backup, cleanup and rebuild experiments risk the data the other intents depend on.
