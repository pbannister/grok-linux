# Intent-Based Host Configuration: Practices and Research

Research note verified 2026-12-23 from primary documentation and selected papers.
It asks which established practices for intent-based host configuration fit this project, and which research or experiments are worth running.

## Short Answer

- There is no mature, standardized field called "intent-based host configuration" for desktops.
- The closest established practice is declarative desired-state management: NixOS/Guix, image-based Linux (bootc, Silverblue, MicroOS/Aeon), infrastructure as code, and GitOps.
- The word "intent" is most rigorously defined in Intent-Based Networking (RFC 9315): declarative outcomes without prescribing implementation, plus translation, assurance, drift detection, and corrective loops.
- For this host, the most credible paths are Ansible + chezmoi on Ubuntu, NixOS + Home Manager, or an image-based bootc/Bluefin-style desktop.
- Existing research supports reproducibility and declarative rollback, but LLM-generated infrastructure configuration still has low first-attempt deployability; keep a verification and rollback loop.

## Key Concepts from Intent-Based Networking

RFC 9315 (IRTF, 2022) defines intent as operational goals and outcomes "defined in a declarative manner without specifying how to achieve or implement them" ([RFC 9315](https://datatracker.ietf.org/doc/rfc9315/)).
It separates intent from policy (rules governing behavior) and from low-level device configuration.
Its lifecycle has two loops:

- Fulfillment: ingest intent, translate it, orchestrate configuration.
- Assurance: monitor, assess compliance, detect "intent drift", and take corrective action or report back.

That maps directly onto this project:

| IBN concept | Host-configuration analogue |
|---|---|
| Intent | Ability statements in `documents/02-deducing-intent.md` |
| Translation | Choosing distribution, packages, images, modules, and channels |
| Orchestration | NixOS rebuild, bootc image build, Ansible apply, image deployment |
| Monitoring | Inventory, package counts, service state, hardware and app checks |
| Compliance assessment | Acceptance checks per intent from `documents/04-rebuild-capability-map.md` |
| Corrective action / outer loop | Human review, rollback, or automated reconvergence |

Related research and standards include the survey by Pang et al. (2020) and work on intent-driven closed loops for autonomous networks (Gomes et al., 2021; Ericsson Technology Review).
These are network-management results, not desktop studies, but the control-loop design is directly reusable.
The IBN literature also warns against "intent-washing": calling a low-level configuration API an intent interface does not make it intent-based.

## Established Practices Worth Adopting

### 1. Declarative desired state, versioned in Git

OpenGitOps states four principles: declarative desired state, versioned and immutable, pulled automatically, and continuously reconciled ([OpenGitOps](https://opengitops.dev/)).
The pull/automatic part fits servers and fleets more than a personal laptop, but the first two principles fit this project exactly.

- Put the intent model, policy constraints, and rendered configuration in one versioned repository.
- Keep the rendered machine configuration reproducible from the repository plus explicit inputs.
- Record decisions and rejected options, as this project already does under `documents/` and `records/`.

### 2. Separate intent, policy, configuration, secrets, and data

This is the clearest lesson from RFC 9315 and from practice.

- Intent: desired abilities and outcomes ("local AI runs on loopback", "3D CAD-to-print works").
- Policy: safety, privacy, update, backup, and authorization constraints.
- Configuration: package lists, Nix modules, Ansible roles, container image layers, Flatpak lists.
- Secrets: keys, tokens, recovery material, encrypted with SOPS/age/GPG or a password manager, or kept in a separated plaintext file carried outside Git; never in Git. This project's tool uses the separated plaintext file approach; see `documents/10-secret-preservation-plan.md`.
- Data: projects, models, Steam library, browser profiles, notes; backed up and restored separately from the OS.

A rebuild should never infer intent from every installed package; it should map intent to abilities, abilities to acceptance checks, and only then to configuration.

### 3. Idempotent reconciliation, rollback, and atomic updates

- NixOS builds a new system generation per configuration change and keeps previous generations bootable ([NixOS Manual](https://nixos.org/manual/nixos/stable/)).
- Image-based systems use A/B or image deployments with rollback: bootc builds operating systems as OCI container images for transactional in-place updates ([bootc](https://bootc.dev/)); Fedora Silverblue/Atomic Desktops and openSUSE MicroOS/Aeon use immutable root filesystems with rollback ([MicroOS](https://microos.opensuse.org/)).
- NixOS, Guix, and image-based designs all reject "mutate the live system and hope" as the primary workflow.
- For a personal machine, keep at least one known-good generation or deployment and a tested rollback path before experimenting.

### 4. Immutable/image-based OS plus separated app layers

Image-based desktops separate the OS image from applications and user data:

- Bluefin (GNOME) and Aurora (KDE) are image-based Fedora desktops; Bluefin documents a Flatpak-first app model, Homebrew for CLI apps, image-based automatic updates, and a Developer Mode with containers and AI/developer tooling ([Bluefin](https://docs.projectbluefin.io/)).
- Bluefin's "purposely invisible" distribution model treats the OS image as a stable base and applications/containers as user-controlled layers.
- openSUSE MicroOS and Aeon use Ignition/Combustion for first-boot configuration and Btrfs snapshots for rollback ([MicroOS Ignition](https://en.opensuse.org/Portal:MicroOS/Ignition)).
- Flatcar Container Linux, Fedora CoreOS, and Talos Linux apply the same idea to servers; Talos is API-managed and immutable, aimed at Kubernetes nodes ([Talos](https://www.talos.dev/latest/)).
- Ubuntu Core uses a signed model assertion to seed snaps, with recovery modes and first-boot verification ([Ubuntu Core model](https://documentation.ubuntu.com/core/reference/assertions/model/)).

For this laptop, an image-based GNOME desktop is a serious candidate; Talos/Flatcar/CoreOS are better treated as design references than as the desktop target.

### 5. Provisioning and machine setup as code

- NixOS has `disko` for declarative disk partitioning and `nixos-anywhere` for unattended installation from a configuration over SSH ([nixos-anywhere](https://github.com/nix-community/nixos-anywhere)).
- Nix flakes pin inputs; `nixos-anywhere` plus disko plus a flake gives repeatable bare-metal provisioning and re-imaging.
- Ignition/Butane (Fedora CoreOS, Flatcar) and Ignition/Combustion (MicroOS) provide declarative first-boot configuration ([Butane](https://coreos.github.io/butane/)).
- Ubuntu autoinstall and Ansible are the pragmatic counterparts on Ubuntu/Debian.

### 6. User configuration management and declarative dotfiles

- Nix Home Manager manages user packages and configuration declaratively and can run on NixOS or on another Linux distribution with Nix ([Home Manager](https://nix-community.github.io/home-manager/)).
- chezmoi manages dotfiles with templates, secrets integration, per-machine differences, and declarative package installation; it is portable and does not require root ([chezmoi](https://www.chezmoi.io/)).
- Choose one owner for dotfiles: Nix/Home Manager if adopting Nix, otherwise chezmoi/yadm/Stow. Do not let two tools own the same files.

### 7. Secrets and supply-chain hygiene

- Nix ecosystem: `sops-nix` or `agenix` for encrypted secrets declared with the system.
- Image-based systems: build images in CI, scan them, sign them, and roll back by deploying the previous tag.
- Keep secrets out of the repository, logs, published pages, and model prompts; this project already has a privacy boundary and leak gate.
- Use SBOM and provenance practices (SPDX/CycloneDX, image signing) when the rebuild starts publishing images or releases.

### 8. Continuous verification and drift detection

Intent is not "set and forget" (RFC 9315 calls the failure mode "intent drift").

- NixOS has its own VM test framework and `nixos-rebuild build-vm` for testing configurations before switching.
- Image builds can be booted in a VM or container in CI.
- Host-level checks: `osquery`, Chef `InSpec`, `Goss`, `Testinfra`, and OpenSCAP provide declarative verification/compliance checks ([osquery](https://osquery.io/), [InSpec](https://docs.chef.io/inspec/), [Goss](https://github.com/goss-org/goss), [OpenSCAP](https://www.open-scap.org/)).
- For this project, turn the acceptance checklist in `documents/04-rebuild-capability-map.md` into small executable checks and run them before and after a rebuild.
- Keep verification evidence separate from configuration; a successful apply is not proof that the intent works.

### 9. Avoid over-abstraction and accidental-state capture

- Do not encode every package or residue as intent; this host's stale kernels, duplicate CUPS, old AppImages, and abandoned container images are history, not intent.
- Start with explicit, boring modules per intent; abstract only after repeated duplication.
- Prefer the configuration language native to the chosen system (Nix modules, Ansible roles, Containerfile/bootc layers) over adding a separate configuration language unless policy validation needs it.
- Policy-as-code tools such as Open Policy Agent (Rego), CUE, or Dhall can validate constraints later; they are not a substitute for a reproducible base system.

## Research and Experiments to Consider

### Foundational systems research

- **NixOS: A Purely Functional Linux Distribution** (Dolstra and Löh, ICFP 2008) shows the declarative, functional model, atomic upgrades, and rollback that underpin NixOS.
- **GNU Guix / functional package management** (Courtès and Wurmus, 2015) extends the same paradigm to reproducible, user-controlled environments ([arXiv:1506.02822](https://arxiv.org/pdf/1506.02822)).
- **A Decade of Software Reproducibility in the Nix Package Ecosystem** (2025) reports a large-scale study of 709,816 packages, with 69-91% bitwise reproducibility and over 99% rebuildability ([IP Paris](https://researchportal.ip-paris.fr/en/publications/a-decade-of-software-reproducibility-in-the-nix-package-ecosystem/)).
- **Reproducible Builds** research and practice (Arch Linux verifier, Nix, Debian, Guix) matters if the rebuild should be auditable and independently verifiable ([reproducible-builds.org](https://reproducible-builds.org/)).
- **Image-based OS practice** is less academically codified than Nix/Guix, but bootc, OSTree/rpm-ostree, Flatcar, Fedora CoreOS, MicroOS/Aeon, Talos, and Ubuntu Core provide substantial production evidence and code to study.

### Intent and control-loop research

- **RFC 9315 — Intent-Based Networking: Concepts and Definitions** (IRTF, 2022): best formal vocabulary for intent versus policy versus configuration, intent fulfillment, assurance, and drift.
- **A Survey on Intent-Driven Networks** (Pang et al., IEEE Access 2020): taxonomy of intent translation, assurance, and open problems.
- **Intent-driven Closed Loops for Autonomous Networks** (Gomes et al., 2021): closed-loop monitors, analysis, planning, and actuation; useful as a model for "assurance" even on a single host.
- **A Study on the Intent-based System Design Automation Method** (Kuroda, 2023): an example of deriving concrete system configuration from intent, though it targets fault/system design rather than personal computers.
- Honest gap: I did not find a mature body of peer-reviewed research specifically on "intent-based personal Linux workstation configuration"; most evidence is engineering practice, not controlled studies.

### LLM and agent configuration research

- **Leveraging LLMs for Generating Infrastructure as Code: An Exploratory Empirical Study** (ISEC 2026) examines natural-language intent to configuration generation.
- **Deployability-Centric Infrastructure-as-Code Generation** (arXiv:2506.05623) reports that six state-of-the-art LLMs achieved only 20.8-30.2% deployment success on the first attempt, motivating iterative verification and refinement.
- **A Comparative Study of LLMs for Infrastructure-as-Code Generation and Optimization** (2025) and **LLM-driven Framework for Dynamic IaC Generation** (Middleware 2024 demos) point the same way: useful drafting assistants, unreliable autonomous operators.
- Implication for this project: an LLM can draft Nix/Ansible/bootc configuration from the intent documents, but the draft must be built, tested in a VM/container, diffed for drift, and applied with rollback and human approval.

### Experiments worth running on this project

1. **Ubuntu incremental baseline (lowest risk).**
   - Use Ansible for packages/services/config and chezmoi for dotfiles.
   - Encode 5-8 intents as playbooks and acceptance checks; run against a VM or a clean container first.
   - Measure what remains manual (AppImages, Steam, CAD, browser profiles, printer).

2. **NixOS + Home Manager experiment (best declarative fit).**
   - Nix 2.25 is already installed on the current host, though its daemon is inactive.
   - Try Home Manager on Ubuntu first for user tools/dotfiles; then build a NixOS VM with disko + nixos-anywhere and test GNOME, PipeWire, AMD 780M Vulkan, Wi-Fi, Steam/AppImage constraints, and Home Manager integration.
   - Decide whether Nix should become the system or stay a tool environment cleanly removed from the base.

3. **Image-based desktop experiment (best immutable desktop fit).**
   - Try Bluefin DX (GNOME) or Aurora DX (KDE) in a VM or on spare hardware; also try a minimal custom bootc image with the host's base tools.
   - Test: AMD iGPU acceleration, Wi-Fi 7, suspend/resume, printing, JetBrains/VS Code, AppImage/CAD/AI workflows, Flatpak/Homebrew equivalents, update and rollback.
   - Measure package overlap and friction against the current host.
   - Bazzite is worth a look only if gaming/emulation becomes a primary driver; Bluefin/Aurora better match a developer workstation.

4. **OpenSUSE Aeon/MicroOS experiment (second immutable reference).**
   - Evaluate Ignition/Combustion first-boot configuration, Btrfs snapshot rollback, Flatpak/container app model, and GNOME behavior.
   - Useful comparison point for rollback ergonomics and package availability for CAD/AI.

5. **Intent-to-configuration prototype with verification loop.**
   - Treat `documents/02-deducing-intent.md` as the intent ledger.
   - Generate candidate Ansible/Nix/bootc configuration with an LLM, then require: static validation, build in isolated environment, VM boot/smoke tests, acceptance checks, human approval.
   - Record first-pass failures and fixes; this is a small experiment aligned with the IaC/LLM literature.

6. **Drift and assurance trial.**
   - Convert the acceptance checklist into executable checks (shell/Goss/Testinfra/osquery).
   - Run weekly (or at each update) and compare against the intent ledger; classify findings as residue, regression, or new intent.
   - This directly implements the "assurance" half of intent-based management on one host.

## Configuration Experiment Results

Headless smoke experiments ran on 2026-12-24 with a shared 29-check acceptance script.
The owner limited the scope to headless smoke checks because the host had limited free memory; full GNOME desktop and hardware checks remain unverified.

| Environment | PASS | WARN | FAIL | UNKNOWN | Notes |
|---|---:|---:|---:|---:|---|
| Ubuntu host baseline | 24 | 1 | 1 | 3 | Missing root encryption; one CAD or slicer command not on PATH |
| NixOS 25.11 plus Home Manager VM | 6 | 0 | 21 | 2 | Minimal declarative profile; generation rollback passed |
| Bluefin DX container | 12 | 3 | 8 | 6 | Container lacks user Flatpaks, hardware, and booted image checks |

### NixOS and Home Manager

- Booted the NixOS 25.11 cloud qcow2 image under QEMU/KVM with 2 GiB RAM, cloud-init, and SSH; the VM kernel was 6.12.93 and the root filesystem was unencrypted.
- Applied a local flake using `nixpkgs` `nixos-25.11` and Home Manager `release-25.11`; `nixos-rebuild switch --flake .#experiment` installed GRUB on `/dev/vda` and activated the configuration.
- Home Manager activated the `experiment` user profile and installed `hello`; the system profile also provided `git`.
- Created generation 3 by adding `cowsay`, then ran `nixos-rebuild switch --flake .#experiment --rollback`; the system profile returned to generation 2, `/run/current-system` changed to generation 2, `cowsay` disappeared, and `hello` remained.
- Rolling back to the vendor cloud-image generation 1 failed because that generation's GRUB config targets `/dev/sda` rather than the experiment disk `/dev/vda`; rollback between custom flake generations succeeded.
- Acceptance smoke result: `pass=6 warn=0 fail=21 unknown=2`; only OS, kernel, environment, package manager, rollback, and git passed because the smoke profile did not provision desktop, hardware, CAD, gaming, AI, or container packages.

### Bluefin DX and bootc

- Pulled `ghcr.io/ublue-os/bluefin-dx:stable` (Bluefin version 45.20261222) and ran the shared acceptance script in a non-privileged container; the container used the host kernel 7.0.0-56-generic.
- Image tooling included `bootc` 1.17.1, `ostree`, `rpm-ostree`, Podman 6.2.1, Docker, Flatpak, VS Code, Git, Python 3, GCC/G++, and 2,228 RPM packages.
- Acceptance smoke result: `pass=12 warn=3 fail=8 unknown=6`; passes included OS, bootc package management, image-based rollback tooling, GNOME Shell, PipeWire, Bluetooth and Wi-Fi tools, Git, editors, OCI containers, and system VM tooling.
- Warnings: container environment limits boot and hardware checks; GTK4 development files were missing beside GCC/G++; `uv` was not found beside Python 3.
- Failures: Node, Go, Zig, Jupyter, `llama-server`, FreeCAD, OrcaSlicer, Steam, and notes tools were not present in the base image; desktop apps commonly come from Flatpak or user tools in a full session.
- Limitations: this was not a booted bootc VM, so update, rollback, GNOME session, AMD GPU, Wi-Fi, suspend, printer, Steam, CAD, and local-AI checks remain unverified.

### Recommendation

- Keep Ubuntu 26.04 LTS as the rebuild baseline; neither headless experiment produced enough hardware or desktop evidence to displace it.
- Reuse the NixOS flake and generation approach if declarative rollback becomes a priority; test the full GNOME and hardware acceptance checklist on a spare host or high-memory VM before adopting it.
- Reuse Bluefin DX only after a full bootc VM or spare-hardware trial covers Flatpak apps, Podman/Incus, AMD graphics, networking, printing, CAD, gaming, and local AI.

## Fit Summary for This Host

| Approach | Fit for current host | Main cost | Main risk |
|---|---|---|---|
| Ansible + chezmoi on Ubuntu | High: incremental, preserves hardware/app compatibility | Some imperative playbooks; less atomic | Drift unless checks run regularly |
| NixOS + Home Manager | High: strongest declarative/rollback model; Nix already present | Learning curve; proprietary/Steam/CAD/ROCm packaging friction | Time sink; some apps need containers/Flatpak |
| bootc / Bluefin / Aurora image | High for desktop, atomic updates, clean base | New distro/workflow; Flatpak/Homebrew/container habits | Hardware/AMD/AI/CAD gaps; custom image maintenance |
| openSUSE Aeon/MicroOS | Medium-high: immutable GNOME + snapshots | Smaller ecosystem for some apps | Package availability for niche CAD/AI/emulation |
| Ubuntu Core | Low for this desktop | All-snap model; recovery/assertions | Mismatch with apt/AppImage/Steam/AI/CAD workflows |
| Talos / Flatcar / CoreOS | Low as desktop; high as reference | Server/container focus | Not a personal GUI workstation |
| Guix System | Medium: strong declarative model | Smaller proprietary/hardware ecosystem | Time and app compatibility |

## Recommendation

- Adopt the vocabulary and loops from RFC 9315 and GitOps, not as a mandate for heavy automation, but as a way to keep intent, policy, configuration, verification, and data separate.
- Run two small parallel experiments rather than betting the machine: Home Manager/NixOS VM and Bluefin DX/bootc VM.
- Keep the current Ubuntu host as the control; implement backup/encryption and the acceptance checks first.
- Require any LLM-generated configuration to pass the same build, VM, rollback, and acceptance gates as human-written configuration.
