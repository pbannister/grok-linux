# Backup, Encryption, and Restore Plan

Plan date: 2026-12-23.
Status: planned; the live backup and restore drill is not yet run.
This document defines the first rebuild gate: an encrypted backup on an external drive, a tested restore, and the disk encryption and snapshot strategy.

## Decisions

- Backup tool and target: use `restic` with an encrypted repository on a dedicated external drive. Keep the repository password separately from the drive in a password manager or an offline recovery record. Never put the password in Git, the repository, command arguments, or logs.
- Encryption at rest: `restic` encrypts the backup repository. The external drive must not hold a plaintext copy of `intent-secrets.json`. Put the secrets file inside the encrypted backup or a separate LUKS-encrypted volume.
- Root encryption: the rebuilt host uses LUKS2 full-disk encryption for root storage, a separate `/boot` partition, and an offline recovery key. The current host cannot add root encryption without a reinstall. Until the rebuild, rely on the encrypted backup and treat physical access to the host as access to unencrypted data.
- Snapshots: take a `restic` snapshot before any cleanup or system change. Do not use LVM snapshots as the backup on the current host because the logical volume fills nearly all available space. On the rebuilt host, prefer a LUKS-encrypted btrfs root with snapper or Timeshift for OS rollback. Use LVM snapshots only if the chosen target uses LVM and has free space.
- Backup scope: include source and project directories, personal documents, selected application data, user configuration and dotfiles, and audited `/etc` files. Exclude model caches, container images, package caches, old kernels, disabled snap revisions, and other re-downloadable data. Back up browser profiles only when their saved state is worth more than signing in again.
- Secrets: include `intent-secrets.json` only inside the encrypted backup or an encrypted transport volume. Keep the plaintext file at its `0600` path on the host, and follow `documents/10-secret-preservation-plan.md` for transport and restore.
- Recovery point: keep the old host read-only after cutover until the rebuilt host passes acceptance. Keep the external drive as the backup until a second copy or offsite copy exists.

## Restore Drill

Run these steps before marking the gate complete. Ratify `prompts/tasks/12-host-backup-restore-gate.md` before running the live work.

1. Confirm the dedicated external drive by its filesystem UUID or device serial, and confirm it is mounted at the expected path.
2. Install `restic` if it is missing, then confirm `restic version` exits 0.
3. Initialize the repository on the external drive, or unlock the existing repository with the password from the separate password store.
4. Run the first backup for the agreed scope, then run `restic check`.
5. Restore a selected sample file and directory into a separate empty directory, and compare checksums with the source files.
6. Record the backup date, repository identifier, snapshot identifier, sanitized restored sample paths, and check result in an outcome record under `records/` after human review.
7. Mark the backup and restore gate complete in `TODO.md` only after the restore comparison passes.

## Safeguards

- Confirm the external drive device and filesystem identity before any write or format operation. The owner must explicitly approve formatting a device.
- Never place the repository password, secret values, or private host details in commands, arguments, logs, or repository files.
- Stop and report if the drive is missing, the repository will not unlock, `restic check` fails, or the restored sample differs from the source.
- Do not run the cleanup list, system experiments, or disk changes until the restore drill passes.
- Disconnect the external drive when no backup or restore is running.

## Out of Scope

- Partitioning, bootloader changes, and root encryption on the current host.
- Full offsite or cloud backup replication; add a second copy after the first restore drill passes.
- Application-level backup for content that can be recreated from declared intent, such as container images and model caches.
