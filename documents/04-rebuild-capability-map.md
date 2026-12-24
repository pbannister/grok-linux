# Rebuild Capability Map

This document turns the intent model into a distribution-portable build recipe.
It describes abilities rather than package names, names representative equivalents, and lists checks that show the new host can do the same work.

## Design Rules for the Rebuild

- Treat the current host as an inexact match: carry forward abilities, not every package.
- Make the default installation clean: no old kernels, duplicate CUPS, stale snap revisions, or abandoned container images.
- Choose one primary packaging model per layer:
    - system: distro package manager (apt, dnf, pacman, or Nix);
    - desktop apps: distro packages first, Flatpak/AppImage for version gaps;
    - language tools: `uv` for Python, `mise`/`fnm`/`volta` for Node, native toolchains per language;
    - containers/VMs: one OCI runtime plus Incus or libvirt/KVM, not all four by default.
- Encrypt the root disk and enable snapshots or backups; the current host has neither.
- Keep a documented recovery path: live USB, LUKS recovery key, bootable snapshot or backup, and tested restore.
- Separate "active" from "archive": models, game libraries, and old experiments can live on a secondary volume or archived directory instead of the base system.

## Rebuild Sequence and Gates

The rebuild proceeds in order, and each gate must pass before the next phase starts.

1. **Protect and recover the existing host.**
    - Create an encrypted backup (for example restic or borg with an encrypted target), restore a sample file, and record the recovery drill.
    - Decide disk encryption, snapshot, and backup strategy before any cleanup, experiment, or system mutation.
    - Confirm the `intent-secrets.json` transport plan and permissions outside Git.
    - Gate: a documented backup exists and a restore was tested.
2. **Ratify intent and policy.**
    - Confirm the intent model, open questions, feature requirements, package policy, and container policy.
    - Review low- and medium-confidence intents with the owner using the confirmation questions and optional privacy-preserving usage evidence in `documents/02-deducing-intent.md`.
    - Record ratified decisions after human review as an outcome record under `records/` per `common.in/records/README.md`.
    - Gate: the owner accepts the intent baseline and the rebuild scope.
3. **Run target experiments.**
    - Run the Home Manager/NixOS VM and Bluefin/bootc VM experiments against the same acceptance checks.
    - Gate: one target distribution and packaging model is chosen with recorded evidence.
4. **Rehearse the migration.**
    - Build the target in a VM or on a spare disk, restore the backup, and run the acceptance checklist.
    - Gate: the rehearsal passes or every remaining gap has a recorded manual step.
5. **Install the target system.**
    - Use an installer with root encryption, snapshots or backup, and a tested recovery path.
    - Gate: the new host boots encrypted and its recovery environment works.
6. **Restore and apply.**
    - Copy the verified binary and manifest, check and apply secrets, run the plan and dry-run, apply, then restore data.
    - Gate: `linux-engram check` passes every required ability and the restore is verified.
7. **Accept and cut over.**
    - Complete the acceptance checklist, keep the old host as a read-only rollback until acceptance is accepted, then decommission and sanitize it.
    - Gate: the owner accepts the result and the rollback window closes.

## Data Inventory and Backup Matrix

Classify host data before cleanup or migration; never copy secret values into this repository.

| Data | Examples | Backup need | Rebuild path |
|---|---|---|---|
| Source and projects | repositories, workspace, local tools, notes | Must back up | Restore from encrypted backup |
| Personal documents | Desktop notes, Documents, e-books, Calibre library | Must back up | Restore from encrypted backup |
| Keys and credentials | SSH/GPG keys, tokens, certificates | Must back up | Separate plaintext `intent-secrets.json` outside Git per `documents/10-secret-preservation-plan.md` |
| Desktop and user configuration | dotfiles, GNOME dconf, custom user units, input methods, printer settings | Selectively back up | Manifest, dotfiles owner, or manual steps |
| Application data | browser profiles, note stores, Steam library and saves | Select based on value | Restore from backup, re-login, or re-download where practical |
| Re-downloadable artifacts | model caches, Docker/Incus images, package caches, old kernels, snap revisions | Do not back up unless cheap | Re-download or rebuild from declared intent |
| Host state | `/etc` customizations, package lists, systemd units, firewall rules | Audit before backup | Recreate from manifest and typed actions |

## Layer 0 — Firmware, Boot, Disk, and Recovery

| Capability | Ubuntu 26.04 / Debian | Fedora | Arch | NixOS |
|---|---|---|---|---|
| UEFI boot | GRUB or systemd-boot | GRUB or systemd-boot | GRUB or systemd-boot | systemd-boot/GRUB |
| Full-disk encryption | LUKS via installer | LUKS via Anaconda | LUKS via archinstall | LUKS via disko/installer |
| Snapshots/rollback | LVM snapshots or btrfs/Timeshift | btrfs/snapper | btrfs/snapper or LVM | btrfs/snapper or generation rollback |
| Firmware updates | fwupd | fwupd | fwupd | fwupd |
| Secure Boot | shim + MOK | shim + MOK | sbctl | lanzaboote/sbctl |
| Backup | restic/borg + external target | restic/borg | restic/borg | restic/borg |

Acceptance: machine boots to a recovery environment, root is encrypted, a snapshot or backup restores a deleted file, and firmware updates are available.

## Layer 1 — Hardware Enablement

- AMD Ryzen 7 7840U and Radeon 780M: recent kernel plus Mesa/RADV Vulkan; ROCm only if a workload needs compute beyond Vulkan.
- Wi-Fi 7 Qualcomm WCN785x: test kernel/firmware support on the target distro before committing; Fedora and Arch may ship newer kernels sooner than Debian stable.
- Audio: PipeWire with WirePlumber and ALSA UCM; keep PulseAudio compatibility only for legacy applications.
- Power/thermal: `power-profiles-daemon` or tuned, `amd_pstate`, suspend/resume test, battery charge thresholds if supported.
- Input: libinput, touchpad gestures, fingerprint reader support if the reader is used; webcam via V4L2.
- Display: 3200x2000 eDP at 125% scaling, Wayland session; verify HiDPI scaling, screen sharing, and external display output if needed.

## Layer 2 — Desktop and Everyday Experience

| Capability | Ubuntu/Debian | Fedora | Arch | NixOS |
|---|---|---|---|---|
| GNOME desktop | `ubuntu-desktop-minimal` / `gnome-shell` | `@workstation-product` or GNOME group | `gnome` group | `services.desktopManager.gnome` |
| Tiling + dock extensions | `gnome-shell-extension-ubuntu-dock`, Tiling Assistant | GNOME extensions via Extension Manager | same | Home Manager/GNOME extensions |
| Browser | Chrome (deb) + Firefox (deb/flatpak) | Chrome + Firefox RPM/Flatpak | chrome + firefox | pkgs.google-chrome + firefox |
| Terminals | Ghostty + GNOME Terminal | Ghostty + Ptyxis/GNOME Terminal | ghostty + ptyxis | programs.ghostty |
| Files/archive | Nautilus, 7zip, file-roller | Nautilus, p7zip | nautilus, 7zip | gnome.nautilus, p7zip |
| Notes/books | QOwnNotes/CherryTree, Calibre, Foliate | same or Flatpak | same | home-manager packages |
| PDF/scan/print | Papers, MuPDF, Simple Scan, CUPS | Papers/Evince, Simple Scan, CUPS | same | printing service |
| Chat/TV | Discord, Network Displays, Rygel, VLC | same | same | same |
| Input methods | IBus + tables, fonts | IBus + tables, fonts | ibus + tables, noto fonts | i18n.inputMethod.ibus |

Acceptance: Wayland session, scaling, audio, Bluetooth, printing, scanning/camera, screen sharing, and note/book workflows all work.
For Omarchy, treat GNOME-specific rows as Hyprland/Quickshell equivalents; Wayland, scaling, audio, Bluetooth, printing, and input-method outcomes remain required.

## Layer 3 — Development Toolchain

| Capability | Ubuntu/Debian | Fedora | Arch | NixOS |
|---|---|---|---|---|
| C/C++ | `build-essential`, `clang`, `clang-format`, `cmake`, `meson`, `ninja` | `gcc-c++`, `clang`, `cmake`, `meson`, `ninja-build` | `base-devel`, `clang`, `cmake`, `meson`, `ninja` | `gcc`, `clang`, `cmake`, `meson`, `ninja` |
| GTK4 development | `libgtk-4-dev` | `gtk4-devel` | `gtk4` | `gtk4` |
| Python | system Python + `uv` | python3 + uv | python + uv | python3 + uv |
| Node | NVM or `mise` + Node LTS | nodejs or mise | nodejs or nvm | nodejs/mise |
| Go | `golang-go` | `golang` | `go` | `go` |
| Zig | snap or official tarball | official tarball | `zig` | `zig` |
| Editors | VS Code deb, Neovim, Emacs, Vim | VS Code RPM, Neovim, Emacs | code, neovim, emacs | vscode, neovim, emacs |
| Jupyter | `jupyter` metapackage + uv env | `python3-jupyter`/uv | jupyter | jupyter |
| Local AI | llama.cpp (source or distro), Vulkan/Mesa, uv/Unsloth in venv | llama.cpp + ROCm/Vulkan | llama.cpp + Vulkan | llama.cpp + Vulkan |
| Containers/VMs | Docker or Podman + Incus + libvirt | Podman/Docker + Incus + libvirt | same | virtualisation.incus/libvirt, docker/podman |

Acceptance: rebuild the sample workflow for each active language; `make test`-style projects build; llama.cpp serves an alias on loopback; GTK4 app builds; AppImage handler and filetype chooser still work if kept as projects.

## Layer 4 — 3D, CAD, Printing, and Media

| Capability | Ubuntu/Debian | Fedora | Arch | NixOS |
|---|---|---|---|---|
| Parametric CAD | FreeCAD snap/AppImage or `freecad` | FreeCAD RPM/Flatpak | `freecad` | `freecad` |
| Scripted CAD | OpenSCAD | OpenSCAD | openscad | openscad |
| 3D modeling/render | Blender | Blender | blender | blender |
| Slicing/printing | OrcaSlicer AppImage/Flatpak | OrcaSlicer AppImage/Flatpak | orca-slicer AUR/Flatpak | flatpak/AppImage |
| Raster/vector art | GIMP, Krita (+ Inkscape if added) | GIMP, Krita, Inkscape | gimp, krita, inkscape | same |
| Audio/video | ffmpeg, sox, VLC | ffmpeg, sox, vlc | same | same |
| Games/emulation | Steam, Wine, emulator apps | Steam, Wine, emulator apps | steam, wine, emulators | same |

Acceptance: open an existing CAD project, produce an STL, slice and print a test model, render a Blender scene, edit an image, and play a native Steam game.

## Layer 5 — Network and Homelab Presence

- SSH server enabled only on trusted networks; key-only login, no password authentication.
- Firewall default deny inbound except explicitly needed services (SSH, CUPS, mDNS/DLNA if used).
- Tailscale/WireGuard or OpenVPN chosen deliberately; the current host has OpenVPN enabled without evidence of active use.
- Avahi, Rygel, Network Displays only when TV sharing is wanted.
- Container bridges and Incus networks configured explicitly; remove redundant LXC bridge if Incus manages networking.
- DNS and resolver: systemd-resolved; do not run two dnsmasq instances unless Incus/libvirt need them.

## Layer 6 — Data, Config, and Identity Migration

- Carry forward: SSH/GPG keys, Git configuration, browser profiles, note stores, Calibre library, project checkouts, AppImages, Steam library, Hugging Face/Unsloth models, printer configuration, desktop customizations.
- Migrate deliberately: dotfiles (`~/.bashrc`, `.gitconfig`, `.config/ghostty`, git, GNOME dconf), custom systemd user units (`hermes-gateway`, `hex`), `llama.service` preset, and `/etc/apt` or package source notes.
- Recreate rather than copy: OS-specific package lists, old `rc` configs, stale snap revisions, old kernel configs, and abandoned `.dotnet`/`.gemini` residue.
- Keep private data on an encrypted volume or encrypted backup; never commit personal keys, model caches, or browser profiles to this repository.

## Distribution Selection Guidance

- Ubuntu/Debian: closest match to current host; lowest migration risk; widest hardware/ROCm support; snap/apt duplication must be actively managed.
- Fedora: newer kernel/Mesa for the Ryzen 780M and Wi-Fi 7; strong Flatpak story; SELinux instead of AppArmor; smaller local-AI/ROCm ecosystem.
- Arch: newest packages for CAD/AI/desktop; requires more maintenance discipline; good for a deliberate rebuild with current GPU support.
- Omarchy: Arch-based desktop with Hyprland/Quickshell and `pacman` plus optional AUR; supported as an Arch-based target through the `pacman` provider; its LUKS/btrfs/snapper defaults, Limine bootloader, and `omarchy-update` workflow remain owner or installer responsibilities.
- NixOS: strongest reproducibility and rollback; steeper learning curve; good if the host's Nix curiosity is to become a real workflow; weaker for proprietary/snap-only apps unless using Flatpak/containers.

## Chosen Target and Policy

Owner decision on 2026-12-24:

- Target distribution: Ubuntu 26.04 LTS is the baseline target; revisit only if the NixOS/Home Manager VM or Bluefin/bootc VM experiments show a better fit.
- Desktop applications: use native distribution packages first, Flatpak only for version gaps or missing apps, and AppImages only for integration projects; do not install snapd on the rebuilt host.
- Containers and VMs: use Docker CE for OCI containers, Incus for system containers and VMs, and libvirt/KVM only for the Windows guest; avoid running duplicate OCI runtimes.
- User toolchains: use `uv` for Python tools and projects, and `mise` for per-project Node versions; replace NVM and global pipx installs.
- System protection: use LUKS2 full-disk encryption and btrfs or LVM snapshots per `documents/12-backup-encryption-plan.md`; snapshots complement, not replace, external `restic` backups.
- Nix remains an experiment only and is not adopted as the system package manager.
- Additional supported target: Omarchy is supported as an Arch-based `pacman` target; the baseline remains Ubuntu 26.04 LTS until the owner selects another target.

## Acceptance Checklist for an Equivalent Installation

- Boots encrypted with working suspend/resume and firmware update path.
- GNOME Wayland at 3200x2000/125%, or Hyprland/Quickshell equivalents on Omarchy, with audio through PipeWire, Bluetooth, Wi-Fi, and webcam.
- Printer queue works; scanner/camera path is documented.
- C/C++/GTK4, Python/uv, Node LTS, Go, Zig, Git, editors, and Jupyter work.
- llama.cpp serves configured aliases on loopback and a coding tool can call it.
- CAD-to-print pipeline works with one FreeCAD channel and one OrcaSlicer channel.
- Steam/native game and one emulator work.
- Containers/VMs start and stop cleanly with one chosen stack; no stale images on install.
- Notes/e-book/PDF workflow opens existing files.
- Disk usage baseline is documented, backups restore a sample file, and no residual-config or duplicate package set remains.
