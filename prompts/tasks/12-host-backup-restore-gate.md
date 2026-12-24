# Task: Run host backup and restore gate

## TASK-DESCRIPTION
- Inspect: `documents/12-backup-encryption-plan.md`
- Host: `external-backup-drive`
- Host: `host-packages`
- Host: `host-files`
- Modify: `TODO.md`
Run the first rebuild gate on the current host according to `documents/12-backup-encryption-plan.md`: install `restic` if missing, initialize an encrypted repository on the dedicated external drive, back up the agreed scope, run `restic check`, and restore a sample into a separate directory to compare checksums.
Do not format a device without explicit owner confirmation, and do not run cleanup, system experiments, or disk encryption or snapshot changes on the live host.
After the restore comparison passes, mark the backup and restore gate item complete in `TODO.md`.

## TASK-OUTPUT
* Report the backup scope, repository location without secrets, snapshot identifier, check result, restore drill result, and modified files.
* End with the `VERIFICATION:` line.

## TASK-CONTEXT
<constraint>
Follow `documents/12-backup-encryption-plan.md` and `documents/10-secret-preservation-plan.md`.
Keep the repository password and all secret values out of Git, command arguments, logs, and reports.
Confirm the external drive identity and owner approval before formatting or writing to a device.
Stop and report if the drive is missing, the repository does not unlock, `restic check` fails, or the restored sample differs from the source.
Use no live secret copy in the restore test unless the owner approves it explicitly.
</constraint>
<note>
The backup scope and safety steps are defined in `documents/12-backup-encryption-plan.md`.
The external drive must be dedicated to the backup repository and mounted by the owner.
The existing host uses LVM with ext4, so use a restic snapshot as the rollback point and do not rely on LVM snapshots.
</note>

## TASK-FILES

| Operation | Path |
|---|---|
| inspect | `documents/12-backup-encryption-plan.md` |
| host | `external-backup-drive` |
| host | `host-packages` |
| host | `host-files` |
| modify | `TODO.md` |

## TASK-VERIFY
- Run: `restic check` and the restore drill in `documents/12-backup-encryption-plan.md` from the host with the external drive mounted.
- Expected: `restic check` exits 0, and the restored sample checksums match the source files.

OUTPUT: the summary of backup scope, repository location without secrets, snapshot identifier, check result, restore drill result, and modified files, ending with the `VERIFICATION:` line.
