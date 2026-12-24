# Linux Engram desktop design

The proposed desktop tool lets users assemble a portable engram from existing documents without changing the machine.
The [desktop requirements](../prompts/features/05-desktop-tool.md) define the behavior for review.

## Architecture

Build `linux-engram-desktop` as an optional C++17 application with GTK 4, libadwaita, and CMake.
The [interface](18-desktop-interface-design.md) owns navigation, selections, drafts, and undo history.
An asynchronous [command adapter](19-desktop-command-integration.md) delegates configuration decisions to the installed `linux-engram` executable.
Keep desktop dependencies out of the static CLI build.

## XDG storage

Resolve each base directory independently using the [XDG Base Directory Specification](https://specifications.freedesktop.org/basedir-spec/latest/).
For the first four rows, use the default if the variable is unset, empty, or relative.
Append `linux-engram/` to each resolved base for desktop-owned files.

| Base variable | Default base | Desktop contents |
|---|---|---|
| `XDG_CONFIG_HOME` | `$HOME/.config` | Preferences and selected library locations |
| `XDG_DATA_HOME` | `$HOME/.local/share` | Collections, favorites, saved drafts, and the optional managed library |
| `XDG_STATE_HOME` | `$HOME/.local/state` | Recent files, window state, and recovery copies |
| `XDG_CACHE_HOME` | `$HOME/.cache` | Rebuildable document summaries |
| `XDG_RUNTIME_DIR` | No persistent default | Temporary snapshots for CLI operations |

Use a runtime directory owned by the current user with mode `0700`.
If unavailable, warn and use a private, session-scoped directory with equivalent protections or disable operations requiring temporary files.
Remove snapshots when commands finish, including after cancellation.
Create private application directories with mode `0700` and private files with mode `0600`.
Leave existing parent permissions unchanged.

For system defaults, search `XDG_CONFIG_DIRS` (default `/etc/xdg`).
For packaged examples, search `XDG_DATA_DIRS` (default `/usr/local/share:/usr/share`).
Read only application resources under `linux-engram/`, ignore relative entries, and prefer user files followed by the first matching system entry.
Never write user changes into those system directories.

## Document ownership

Keep documents opened from Git or removable media in place.
Offer the managed library as a Save As destination, alongside a user-selected path.
Use an explicit file list or designated engram filenames for folder browsing to avoid indexing unrelated JSON.
Keep private files, raw command output, and document contents out of recent-file entries and logs.

The CLI retains its existing `intent/intent.json` configuration path and `intent/reports/` state directory under the corresponding XDG bases.
Pass explicit document paths and inherit the user's XDG environment.
Never copy CLI defaults into the desktop library automatically.

## Desktop integration

Use one application ID for the GTK application, launcher, and icon name.
Install the [desktop entry](https://specifications.freedesktop.org/desktop-entry-spec/latest/) under `applications/` and the [icon](https://specifications.freedesktop.org/icon-theme-spec/latest/) under `icons/hicolor/` in the installation data directory.
For a per-user installation, use the resolved `XDG_DATA_HOME` directly for these standard subdirectories.
Support opening a selected local file with `%f` and the desktop file chooser.
Defer a dedicated MIME association until engrams can be distinguished reliably from other JSON files.
Leave the user's default JSON application unchanged.
