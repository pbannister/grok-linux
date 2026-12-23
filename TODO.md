# TODO

## Next

* [ ] Review `documents/02-deducing-intent.md` with the owner and confirm or correct the intent confidence ratings.
* [ ] Choose the target distribution and the primary packaging/container policy for the rebuild.
* [ ] Protect the laptop and data first: add encrypted backup/restore, then decide disk encryption and snapshot strategy.
* [ ] Execute the low-risk cleanup list after review: disabled snap revisions, stale Docker images, old AppImages, duplicate CUPS, unused PulseAudio, and residual-config packages.
* [ ] Pick one or two adjacent intents from `documents/05-adjacent-intents-and-additions.md` and run one small experiment each before expanding the stack.
* [ ] Run the two candidate configuration experiments from `documents/06-intent-configuration-practices.md`: Home Manager/NixOS VM and Bluefin DX/bootc VM, against the same acceptance checks.
* [ ] Define the `intent/v0` manifest schema and convert the approved intent model into one portable manifest plus executable acceptance checks (see `documents/07-distribution-agnostic-intent-tool.md`).
* [ ] Prototype the read-only discovery command on the current host and review candidate intents versus residue.

## Open Questions

* [ ] Is GNOME Calls and telephony a real intent or residual configuration? The Calls daemon is currently failed.
* [ ] Is Nix intended as a future workflow or an experiment to remove?
* [ ] Is the host ROCm stack required beyond Vulkan llama.cpp, or can `/opt/rocm` be dropped?
* [ ] Is multilingual text input intended? IBus tables and CJK fonts are installed, but only a US keyboard layout is active.
* [ ] Is Wine needed beyond Steam Proton for any standalone Windows application?
* [ ] Is Open vSwitch and standalone LXC still used, or do Incus and libvirt cover the lab?

## Recently Completed

* [x] Start `grok-linux` from `00-project-skeleton` and replace skeleton placeholders (2026-12-23).
* [x] Capture the host configuration inventory in `documents/01-host-configuration-inventory.md` (verified 2026-12-23).
* [x] Deduce and document the intent model in `documents/02-deducing-intent.md` (2026-12-23).
* [x] Inventory component fit, cleanup candidates, and alternatives in `documents/03-component-fit-inventory.md` (2026-12-23).
* [x] Write the distribution-portable rebuild capability map in `documents/04-rebuild-capability-map.md` (2026-12-23).
* [x] Document useful additions and adjacent intents in `documents/05-adjacent-intents-and-additions.md` (2026-12-23).
* [x] Replace project pages and extend live-state dashboard for the host summary (2026-12-23).
