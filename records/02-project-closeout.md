# Record: Project implementation, rebuild gates, and experiments

## Outcome

The C++17 intent configuration tool is implemented through M8 and all repository tests pass.
The first rebuild gate is complete: an encrypted external `restic` backup exists, a restore drill passed, and the external drive is unmounted.
The reviewed low-risk host cleanup removed residual configurations, disabled snap revisions, old AppImage copies, stale Docker storage, unused PulseAudio packages, and the duplicate snap CUPS proxy.
The owner confirmed all 14 intent confidence ratings and kept the proposed HQ-01 through HQ-06 defaults.
The rebuild policy selects Ubuntu 26.04 LTS with native packages first, optional Flatpak, no `snapd`, Docker CE plus Incus plus libvirt/KVM for the Windows guest, `uv` plus `mise`, LUKS2 encryption, and btrfs or LVM snapshots.
Electronics, local-AI evaluation, NixOS/Home Manager, and Bluefin DX headless experiments were recorded with their limitations.
Project pages were refreshed and published through the homelab deployment.
The next step is to rehearse the Ubuntu 26.04 LTS rebuild on a spare disk or VM, restore the backup, and run the full desktop and hardware acceptance checklist.

## Decisions

- Keep Ubuntu 26.04 LTS as the rebuild baseline; revisit only after a full NixOS or Bluefin VM trial on suitable hardware.
- Keep Nix as an experiment only and do not adopt it as the system package manager.
- Continue to defer full desktop VM checks for NixOS and Bluefin until a quieter or higher-memory host is available.
- Keep the encrypted backup as the rollback point; snapshots complement but do not replace external `restic` backups.
- Keep the plaintext `intent-secrets.json` transport outside Git and on encrypted media when the rebuild begins.

## Verification

- 2026-12-23: `make test` passed all repository tests, including the M0-M8 tool suites and secret-hygiene checks.
- 2026-12-23: `restic check` reported no errors; restore of the sample directory and file matched source checksums.
- 2026-12-23: host cleanup verification reported zero residual configs, zero disabled snaps, zero Docker containers/images/volumes, and system CUPS active.
- 2026-12-24: NixOS 25.11 plus Home Manager VM booted; `nixos-rebuild switch` and generation rollback passed between custom generations.
- 2026-12-24: shared acceptance smoke checks ran on the Ubuntu host baseline, NixOS VM, and Bluefin DX container.
- 2026-12-24: `make site` and `make check` passed the leak gate; the refreshed project page returned HTTP 200 after deployment.

## Commits

- `e3f6365` feat: implement M0 build skeleton and utilities
- `d5f59fd` feat: implement M1 manifest core and validation
- `89c4b08` feat: implement M1.5 manifest-to-check vertical slice
- `dfa04c5` fix: deep-copy JSON values
- `2d61586` feat: validate provider catalog pins
- `78a4062` fix: honor required flag in check status
- `ef0222d` feat: implement M2 read-only discovery
- `9a283cf` fix: match MemTotal prefix in host probe
- `10ee865` feat: implement M3 provider catalog and planner
- `c28aa9b` feat: implement M4 apply and check MVP
- `1b72287` feat: implement M5 approval and export workflow
- `16f8c14` feat: implement M6 minimal-dependency bootstrap
- `3e1a611` feat: implement M7 distribution breadth
- `474e753` feat: implement M8 drift checks and stabilization
- `0c4edae` docs: plan backup and restore gate
- `ae879a4` docs: complete backup and restore gate
- `ce72c8b` docs: complete reviewed low-risk host cleanup
- `29eb599` docs: record owner intent confidence review
- `543e407` docs: record rebuild target and packaging policy
- `2f85a23` docs: record adjacent-intent experiment results
- `94db2ee` docs: record configuration experiment results
- `dc4c2d5` docs: refresh project status and close out episode
