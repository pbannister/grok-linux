# Adjacent Intents and Useful Additions

This document lists components that would strengthen existing intents, then names adjacent intents the present setup is one step away from serving.
Suggestions are options, not requirements; the human decides which belong in the rebuild.

## Useful Additions for Present Intents

### Development and shell work

- `ripgrep`, `fd-find`, `fzf`, `bat`, `eza`, `tree`, `btop`, and `tmux` or `zellij`: fast search, navigation, monitoring, and terminal multiplexing; the host has only `screen` from this group.
- `clang`, `clangd`, `lldb`, and `shellcheck`: C/C++ diagnostics and script linting; GCC is strong but clang tooling is missing.
- `direnv`, `just` or `task`, and `pre-commit`: reproducible per-project environments and task entry points.
- `git-lfs` if large assets enter repositories; `gh` is already present.
- `pandoc`: the project site condenser prefers it when available; it also helps Markdown-to-PDF/HTML authoring.
- `latex` or `typst`: only if formal document typesetting is wanted; the host currently writes Markdown/HTML.

### Local AI and GPU work

- `lm-sensors` and a GPU monitor (`radeontop` or `amdgpu_top`): the host has no working temperature sensor command, yet runs local models and 3D renders on a shared-memory iGPU.
- `btop` or a GPU-aware TUI for memory pressure; `nvtop` is already present.
- A declared model policy: keep a manifest of active GGUF models and prune Hugging Face/Unsloth caches that no preset or project uses.
- `whisper.cpp`/`piper` tooling is partly present under Unsloth; make voice input/output reproducible through `uv` or a dedicated tool directory instead of ad hoc binaries.
- The existing llama.cpp preset router is sufficient; do not add a second inference stack unless a model requires it.

### Desktop, integration, and input

- `gnome-tweaks`, `Extension Manager`, and `dconf-editor`: easier management of extensions and desktop settings than raw `gsettings`.
- Enable an East Asian input source if CJK input is intended; the tables and fonts are already installed.
- `flatseal` only if Flatpak becomes a primary channel.
- `fontconfig` CJK coverage check: adding `fonts-noto-cjk` may improve rendering over the current WenQuanYi/IPA mix.

### Reading, writing, and documents

- `tesseract-ocr` and `ocrmypdf`: searchable PDFs and OCR, absent today.
- `pandoc`, `typst` or LaTeX, and a reference manager (`Zotero`, `JabRef`) if authoring becomes formal.
- `LibreOffice` or `OnlyOffice` if spreadsheets/slides/office documents are needed; the host has none.
- `Thunderbird`, `Evolution`, or `Geary` if email moves onto the desktop; ImapSync suggests mail migration already happened elsewhere.
- `sane-airscan` and vendor neutral scanner support if a network scanner is added.

### 3D, CAD, printing, and visual media

- `Inkscape`: SVG/vector editing is missing and complements Krita/GIMP/OpenSCAD.
- `PrusaSlicer` or `Bambu Studio` only if OrcaSlicer lacks printer support; avoid carrying multiple slicers by default.
- `meshlab` or `Open3D` for mesh inspection/repair if STL workflows grow.
- `OBS Studio`: screen recording/demonstration, useful for documenting GUI or CAD work.
- `Kdenlive`/`Shotcut` and `HandBrake`: video editing/transcoding if tutorials or media projects appear.
- `Audacity` or `Ardour`: audio editing/recording if voice or music work grows beyond `sox`/`ffmpeg`.
- `Darktable`/`RawTherapee` and `digiKam`: RAW photo workflow; absent today.

### Gaming and emulation

- `Lutris`, `Heroic Games Launcher`, or `Bottles`: managed Wine/Proton prefixes and non-Steam launchers.
- `MangoHud`, `GameMode`, and `gamescope`: frame monitoring and gaming performance modes on the Radeon 780M.
- `RetroArch`, `MAME`, `DOSBox`, and `ScummVM`: broader retro/emulation coverage alongside Eden and Virtual Jaguar.
- `ProtonUp-Qt` if custom Proton versions are needed.

### System, security, backup, and network

- `restic` or `borgbackup` plus an external/offsite target: backup is the largest missing safety capability.
- LUKS encryption, `Timeshift`/`snapper` or LVM snapshots, and a tested restore procedure.
- `fail2ban` if SSH is exposed beyond a trusted network; verify UFW default deny and key-only SSH.
- `nmap`, `mtr-tiny`, `traceroute`, `socat`, `iperf3`, and `wireshark`: network diagnosis complements installed `tcpdump` membership, `ethtool`, and `iw`.
- `tailscale` or `wireguard-tools`: simpler private remote access than the enabled-but-unverified OpenVPN service.
- `distrobox` or `toolbox`: safer per-project development environments than installing language stacks globally.
- `keepassxc`/`pass` and `age`/`sops`: credential and secret management if GPG/SSH agents are not enough.

### Virtualization and homelab

- Choose one OCI runtime (Docker or rootless Podman) plus Incus for system containers/VMs; use libvirt only for the Windows guest.
- `virtio-win` drivers and SPICE guest tools if the Windows VM becomes active.
- `cockpit` or a lightweight dashboard only if this laptop becomes a small lab host.
- `kubectl`, `helm`, or `podman-compose` only if container orchestration intent appears.

## Adjacent Intents

### ADJACENT-01 — Electronics, embedded systems, and hardware prototyping

- Why adjacent: the host already has 3D printing/CAD, phased-array/telescope projects, C/C++/Go/Zig, logic-level networking, and an instrumentation mindset.
- Useful components: KiCad, Sigrok/PulseView, OpenOCD, Arduino CLI or PlatformIO, ESP-IDF, STM32Cube, `minicom`/`picocom`, udev rules, logic analyzer and programmer support.
- First experiment: blink and debug one microcontroller from VS Code, and design a simple board in KiCad.

### ADJACENT-02 — Game and interactive-media development

- Why adjacent: Blender, Krita, GIMP, Steam, C/C++/Go, Vulkan tools, and emulator interests already overlap with game creation.
- Useful components: Godot, LÖVE, SDL2, shader tools, `aseprite`/LibreSprite, audio tools, packaging for Steam/itch.io.
- First experiment: build and export a small Godot scene using existing Krita/Blender assets.

### ADJACENT-03 — Audio, voice, and transcription production

- Why adjacent: PortAudio, `sox`, `ffmpeg`, PipeWire JACK, Hex dictation, and `whisper.cpp` pieces exist under Unsloth.
- Useful components: Audacity/Ardour, Carla, Piper TTS, Whisper models, a declared model/voice directory, podcast loudness tools.
- First experiment: transcribe a short recording locally and synthesize a response with a small TTS model.

### ADJACENT-04 — Video production, screencasting, and documentation

- Why adjacent: ffmpeg, VLC, Blender, desktop automation, and a writing-heavy project portfolio make demo/tutorial recording plausible.
- Useful components: OBS Studio, Kdenlive or Shotcut, HandBrake, a microphone/audio chain.
- First experiment: record a short desktop/CAD demo with OBS and encode it with ffmpeg.

### ADJACENT-05 — Authoring, publishing, and personal knowledge management

- Why adjacent: QOwnNotes, CherryTree, Calibre, Foliate, Markdown notes, static sites, and multilingual fonts already form a writing stack.
- Useful components: Pandoc, Typst/LaTeX, Zotero/JabRef, OCR tools, Syncthing or Nextcloud, `recoll` full-text search.
- First experiment: turn existing Markdown notes into a PDF/HTML book with one reproducible command.

### ADJACENT-06 — Self-hosting and homelab administration

- Why adjacent: Docker, Incus, libvirt, OVS, Ansible, sshfs, SSH server, and a homelab project context are already present.
- Useful components: Tailscale/WireGuard, Caddy/Traefik, Forgejo/Gitea, Prometheus/Grafana, restic backups, uptime monitoring.
- First experiment: expose one internal service safely over WireGuard/Tailscale with automated backups.

### ADJACENT-07 — Local AI application and evaluation work

- Why adjacent: llama.cpp, ROCm/Vulkan, Unsloth, image-model caches, Jupyter, and coding agents show strong local-AI investment.
- Useful components: an evaluation harness, model registry/manifest, ComfyUI or existing image pipeline cleanup, quantization/benchmark scripts, power/thermal monitoring.
- First experiment: benchmark the current model presets on a fixed prompt set and record tokens/s and memory usage.

### ADJACENT-08 — Security engineering and hardened personal computing

- Why adjacent: AppArmor, UFW, GPG, SSH, Ubuntu Pro, `tcpdump` group, VS Code/Copilot and API-heavy tooling touch security routinely.
- Useful components: disk encryption, backups, SSH hardening, `age`/`sops`, `pass`/KeePassXC, YubiKey support, threat model for local AI agents and browser profiles.
- First experiment: encrypt/backup the laptop and audit SSH/firewall defaults, then document the recovery drill.

### ADJACENT-09 — Language learning and multilingual typography

- Why adjacent: CJK/Thai/Cyrillic fonts, IBus tables, OpenCC, Calibre, and note tools are installed; only the last configuration step is missing.
- Useful components: active IBus sources, dictionaries, Anki, transliteration tools, additional Noto fonts.
- First experiment: enable Chinese input and add a Japanese/Chinese ebook to Calibre/Foliate.

### ADJACENT-10 — Data science and local analytics

- Why adjacent: Python, Jupyter, matplotlib, Octave, csvkit, miller, sqlite3, and scientific projects are already used.
- Useful components: DuckDB, Polars, R or Julia, JupyterLab, reproducible notebook environments via `uv`.
- First experiment: convert one existing analysis from ad hoc scripts into a `uv`-managed notebook with locked dependencies.

### ADJACENT-11 — Retro computing and emulation preservation

- Why adjacent: Steam, Wine, Eden, Virtual Jaguar, DevilutionX, and 0 A.D. show active emulation/gaming interest.
- Useful components: RetroArch, MAME, DOSBox-Staging, ScummVM, disk imaging tools, ROM checksum/organization workflow.
- First experiment: build one clean RetroArch configuration with a small legally owned library.

### ADJACENT-12 — Smart home and automation

- Why adjacent: Node-RED snap is installed, Node.js/Go/Python are present, and network/homelab experimentation is established.
- Useful components: Home Assistant, MQTT broker, ESPHome, Zigbee/Z-Wave gateway, Node-RED flow backups.
- First experiment: run a local MQTT + Node-RED flow for one sensor or notification.

## Suggested Next Actions, in Order

1. Protect the laptop: add encrypted backup/restore and decide on disk encryption/snapshot strategy for the rebuild.
2. Clean the current host: remove disabled snap revisions, stale Docker images, old AppImages, duplicate CUPS, unused PulseAudio, and `rc` packages after confirmation.
3. Declare packaging and container policy: one system package manager, `uv` for Python, one Node manager, one OCI runtime plus Incus/libvirt.
4. Verify network exposure: SSH key-only, UFW default deny, check OpenVPN need, confirm printer/CUPS ownership.
5. Fill small intent gaps: search/CLI tools, `lm-sensors`, `pandoc`, `Inkscape`, backup, OCR, input methods.
6. Pick one or two adjacent intents (electronics and local-AI evaluation are closest to present strengths) and run one small experiment before expanding the stack.
