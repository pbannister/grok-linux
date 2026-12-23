# Host Configuration Inventory

Snapshot of the host examined for this project, verified 2026-12-23.
This is an observation record, not a specification; the analysis lives in the later documents.

## Machine and Platform

- Laptop: Acer Swift SFE16-43, model family Swift SFE16-43.
- CPU: AMD Ryzen 7 7840U, 8 cores / 16 threads, x86-64, AVX-512 capable.
- GPU: integrated AMD Radeon 780M (`gfx1103`), shared system memory, Vulkan via RADV/Mesa and ROCm runtime installed.
- Memory: 16 GiB installed, about 14 GiB usable and shared with the integrated GPU, 31 GiB swap.
- Display: single internal eDP panel, native mode 3200x2000, 125% scaling implied by desktop setup; no external monitor connected at capture.
- Storage: 1 TB SK hynix NVMe, GPT with 1 GiB EFI, 2 GiB `/boot`, remaining space in LVM logical volume `ubuntu-lv` formatted ext4.
- Root filesystem: 935 GiB total, 314 GiB used (36% at capture); no LUKS encryption and no snapshot scheme observed.
- Network: Qualcomm WCN785x Wi-Fi 7 adapter; USB4/Thunderbolt controllers present; Ethernet not present.
- Wireless peripherals observed: Bluetooth phone and LG webOS OLED TV entries; printer and camera attached through USB/network channels.
- Other hardware interfaces: webcam, fingerprint reader candidate, internal audio (Ryzen HD audio), no discrete GPU, no optical drive, no serial device observed.
- Power: battery health about 88% of design capacity, balanced power profile, amd_pstate driver.

## Operating System

- Ubuntu 26.04.1 LTS (`resolute`), kernel 7.0.0-56-generic.
- GNOME Shell 50.1 on Wayland, Yaru-dark theme, Ubuntu Dock fixed left with extended height, Tiling Assistant enabled.
- GNOME favorites: Chrome, Files, Ghostty, GNOME Terminal, App Center, Help, Settings, FreeCAD, OrcaSlicer.
- Input sources: only US XKB layout enabled; IBus and East Asian input-method packages installed but no active non-US source.
- Locale and language:
    - English language packs installed.
    - Extra fonts installed for CJK, Thai, Cyrillic, emoji, and general international text.
    - IBus tables installed for Cangjie, Pinyin/Chewing libraries, and OpenCC conversion.
- Boot and security:
    - Secure Boot disabled.
    - AppArmor loaded.
    - UFW installed, enabled, and active.
    - SSH server enabled and listening on the host.
    - Unattended upgrades, Ubuntu Pro ESM apps/infra, and canonical-livepatch enabled.
    - No SELinux enforcement.
- Package sources: Ubuntu archive (`resolute`), Ubuntu Pro ESM, Google Chrome, Microsoft VS Code, plus disabled third-party lists for AMDGPU, Docker, ROCm, and Steam.

## Resource Footprints Observed

- APT: 3423 installed packages, 201 manually marked packages, 126 residual-configuration (`rc`) packages.
- Snap: 43 active snaps, 33 disabled revisions; `/var/lib/snapd/snaps` about 23 GiB.
- AppImage: 14 active AppImages and 3 `.previous` backups in `~/Applications`; about 3.4 GiB total.
- Containers and virtualization:
    - Docker: 4 images, 4 stopped containers, about 39 GiB under `/var/lib/docker`.
    - Incus: 2 stopped containers (`1rocky`, `2alma`), about 1.9 GiB.
    - libvirt/QEMU: 1 shut-off domain named `win11`, default network active.
    - LXC tools and Open vSwitch installed.
- Local AI model storage:
    - Hugging Face cache about 28 GiB under `~/.cache/huggingface/hub`.
    - Unsloth workspace about 27 GiB under `~/.unsloth`.
    - Host ROCm installation about 16 GiB under `/opt/rocm`.
    - Model list includes Qwen2.5-Coder 1.5B/3B, Qwen3.5 4B, Gemma 4 E2B, FLUX.2 klein and Qwen-Image 2.1 caches.
- Development runtimes and caches:
    - NVM: 12 Node.js versions under `~/.nvm`, about 4.4 GiB.
    - Python: system `/usr/bin/python3` plus a project virtualenv `~/.venv/innovv-dump` (Python 3.14.4).
    - `uv` standalone binary in `~/.local/bin`.
    - Go 1.26, GCC/G++ 15.2, CMake 4.2, Meson 1.10, Ninja 1.13, clang-format 21.
    - Zig 0.17 snap installed.
    - Nix 2.25 installed with about 951 MiB store and daemon inactive.
- Steam library: about 6.7 GiB under `~/.local/share/Steam`.
- Downloads: about 607 MiB; Desktop/Notes/Documents directories present.

## Installed Applications and Component Groups

### Desktop and Everyday Use

- Web: Google Chrome, Firefox.
- Files and terminals: GNOME Files, GNOME Terminal, Ghostty, Ptyxis.
- Communication: Discord, GNOME Calls, Bluetooth manager, GNOME Network Displays.
- Office/productivity: no LibreOffice and no email client package found; QOwnNotes, CherryTree, Calibre, Foliate, GNOME Papers, MuPDF tools, Simple Scan, CUPS.
- Input and accessibility: IBus, Orca/accessibility stack, Hex background dictation (local service), speech-dispatcher.

### Development

- Editors and IDEs: VS Code with 56 extensions, Emacs (snap), Neovim, Vim, Bluefish, DataGrip (snap).
- AI coding tools: OpenCode, Aider (pipx), Copilot CLI/config, local llama.cpp service, VS Code ChatGPT/Claude/OpenCode/llama extensions.
- Languages and toolchains: C/C++, CMake/Meson/Ninja, GTK4 development, Python, Node.js via NVM, Go, Zig, Bash, some PHP/Composer extensions, PowerShell extension.
- Jupyter: Jupyter metapackage, JupyterLab Desktop snap, kernel packages, notebooks in home.
- Data tools: csvkit, miller, jq, sqlite3, matplotlib, Octave.
- Electronic/desktop work: nvtop, Vulkan tools, glslc, spirv headers, Xvfb, wl-clipboard, wtype, xdotool alternatives.
- Desktop integration projects present in home: AppImage integration, filetype integration, desktop observer, stable-diffusion helper; cloned sources for llama.cpp, ghostty, incus, deepseek-harness.

### Visual, 3D, CAD, and Printing

- 3D/CAD: Blender, FreeCAD (snap and AppImage), OpenSCAD, OrcaSlicer (multiple AppImage versions), appimagetool.
- 2D/art: GIMP (snap), Krita (AppImage), Bluefish, ImageMagick config residue.
- Media: VLC, ffmpeg snap, sox, portaudio development libraries, PulseAudio plus PipeWire.
- Documents/e-books: Calibre, Foliate, MuPDF, Papers.

### Games and Emulation

- Steam launcher and libraries; Steam app manifests present.
- Native/game apps: 0 A.D. (snap), Endless Sky (AppImage), DevilutionX, GNOME Mahjongg, Minesweeper 3D, Rebased.
- Emulators: Eden (Nintendo Switch) AppImages, Virtual Jaguar snap.
- Compatibility: Wine 10 packages installed.

### System, Network, and Virtualization

- System: GNOME Settings, Disks, Disk Usage Analyzer, Logs, Resources, Sysprof, Firmware Updater, Security Center, App Center, Software Updater.
- Virtualization/containers: Docker CE with compose/buildx, Incus, LXC, libvirt/QEMU/KVM, Virtual Machine Manager, Open vSwitch, dnsmasq, virtiofsd.
- Networking: NetworkManager, OpenVPN service enabled, sshfs, avahi, rygel, net-tools, ethtool, iw, whois, tcpdump group membership.
- Security: GPG/SSH agents, Seahorse, firewall, Ubuntu Pro livepatch/ESM.
- Custom local services: `llama.service` (system, llama.cpp server on loopback with models preset), `hermes-gateway.service` (user), `hex.service` (user, dictation), autostart Hex.

## Package and Installation Observations

- Multiple installation mechanisms coexist: apt/deb, snap, AppImage, pipx, uv, NVM/npm, Docker images, Incus images, Nix, and GitHub-cloned source trees.
- Several components exist in duplicate or overlapping forms:
    - FreeCAD as both snap and AppImage; OrcaSlicer has three AppImage versions; Eden and QOwnNotes have active plus `.previous` copies.
    - Three terminal applications; at least five editors/IDEs.
    - Two browsers with different packaging and sandboxing.
    - CUPS installed both as system package and snap, both active.
    - PulseAudio packages present while PipeWire/PipeWire-Pulse/WirePlumber carry the live audio path.
    - Docker, Incus, LXC, libvirt/QEMU, Wine, and Steam compatibility layers all coexist.
    - 126 residual-config packages plus old kernel package metadata from multiple Ubuntu releases remain from upgrades.
- APT simulation shows 8 old kernel packages eligible for autoremove; the larger residual set is already in `rc` state and not counted by autoremove.
- Snaps keep 33 disabled revisions and multiple base runtime generations, consuming disk and surface area.
- Local AI stack is substantial: ROCm user-space, Vulkan llama.cpp, Unsloth desktop, Hugging Face cache, multiple models, and old Docker images for Ollama and ROCm PyTorch.
- User configuration directories show prior experiments: `.dotnet` residue, `.gemini`, `.copilot`, `.aitk`, `.agents`, `.dsh`, `.bluefish`, `.emacs.d`, `.vscode`, `.opencode`, `.hermes`, `.unsloth`, `.java`, `.net`, `.nix-defexpr`, `innovv-dump` virtualenv.

## What This Host Is Not

- It is not a minimal or freshly provisioned workstation; it carries years of upgrade residue and experimentation.
- It is not a server; services are local-desktop oriented, with loopback AI endpoints and developer tooling.
- It does not contain an office suite, an email client, a DAW, a video editor, a photo RAW workflow, or a backup/sync tool visible in packages.
- Its encryption and snapshot posture is weak for a laptop holding source code and personal data, despite strong package and service hygiene elsewhere.
