# bzPuTTY

[한국어](README.md) · **English**

> The product name is **bzPuTTY**; the executable, paths and commands use the lowercase `bzputty`.

A multi-tab GUI front end for **PuTTY** with a built-in **PSCP** file-transfer tab, built on GTK3 and X11 (`GtkSocket` / `GtkPlug`).

## Features

- **Multi-tab terminals**: `ssh`, `telnet` and `serial`, with per-environment tab colors (`dev`, `staging`, `prod`, `default`)
- **Built-in PSCP transfer tab**: choosing `pscp` in the protocol selector opens it immediately. Upload/download, separate `Host / Target`, `User (-l)` and `Port (-P)` fields (`user@host` is split automatically), Auto/SFTP/SCP mode, `.ppk` key, `-r` / `-p` / `-C` / `-batch`, and a reply bar for interactive password and host-key prompts
- **Session overlay (`F9`)**: floating session list on the left, search and bookmark management, closes with `Esc`
- **Settings menu**: `Settings ▾` in the toolbar groups `Paths...` (putty/pscp locations) and `PuTTY Settings...` (add/edit sessions)
- **Help (`F1` or the `?` button)**: an overlay shown the same way as the F9 session list, with usage notes and every shortcut; `Esc` closes it
- **Conveniences**: `Broadcast` (send a command to all connected tabs; needs `xdotool`), live `한` / `EN` language switch
- **Start screen**: usage hints and shortcuts when no tab is open
- **Tab management**: every tab is numbered (1, 2, …) and only the current tab is highlighted. Up to 30 tabs can be open (adjust with `BZPUTTY_MAX_TABS`, 1–99); with many tabs use `Alt+<digit>` or `Ctrl+Shift+G` to jump
- **Hideable toolbar**: `Ctrl+Shift+H` collapses the top toolbar and leaves only the tab strip for more terminal space. While hidden, `Ctrl+Shift+T` shows the address bar temporarily; it hides again after you connect or press `Esc`. The toolbar is always shown when no tab is open
- **Terminal size badge**: `cols×rows | W×H` at the bottom right; closed tabs are marked (`[Closed]` / `[종료]`)

## Keyboard shortcuts

They work while the terminal (PuTTY) has focus and with a Korean (Hangul) input state.

| Key | Action |
| :--- | :--- |
| `F9` | Toggle the session list |
| `F1` | Toggle this help |
| `Ctrl+Shift+T` | Focus the address bar |
| `Ctrl+Shift+W` | Close the current tab |
| `Ctrl+Shift+D` | Duplicate the current tab |
| `Ctrl+Shift+R` | Reconnect (terminal tab) |
| `Ctrl+Shift+P` | Open a transfer tab for the current session |
| `Ctrl+Shift+B` | Show/hide the Broadcast bar |
| `Ctrl+PgUp` / `Ctrl+PgDn` | Previous / next tab |
| `Alt+1` … `Alt+9`, `Alt+0` | Jump to tab 1–9, tab 10 |
| `Ctrl+Shift+G` | Go to tab: type a number (e.g. `15`) or part of a name, then Enter (use it for tabs 11 and up) |
| `Ctrl+Shift+H` | Hide/show the toolbar (address bar and buttons) |

## Security behavior

- Host and device names that start with `-` or contain whitespace/control characters are rejected (prevents option injection into `putty`/`pscp`).
- `-pw` in the PSCP extra options is blocked because it exposes the password in the process list. Use the reply bar during the transfer, a `.ppk` key, or an agent instead.
- Settings in `~/.config/bzputty/` are saved with mode `0600`. Passwords are never stored.
- Broadcasting to a set of tabs that includes a `prod` tab asks for confirmation first.

## Requirements

- A Linux X11 desktop (`GtkSocket`/`GtkPlug` work on the X11 backend only; on Wayland, XWayland is required)
- `gcc`, `make`, `pkg-config`, `patch`, `cmake`, GTK3 development headers (`libgtk-3-dev` / `gtk3-devel`)
- The official `putty-0.85` source (`putty-0.85.tar.gz`)
- (Optional) `xdotool` for Broadcast

## Patching and building PuTTY 0.85

bzPuTTY needs a patched `putty` for `PUTTY_PLUG_XID` embedding, `PUTTY_EMIT_TITLE` title sync and `PUTTY_NO_FATAL_POPUP` error reporting. The patched `putty` behaves exactly like the original when those environment variables are not set. An unpatched `putty` cannot be embedded in tabs.

### Option 1: standard patch file (recommended)

```bash
tar -xzf putty-0.85.tar.gz
cd putty-0.85
patch --dry-run -p1 < <path-to-bzputty>/patches/putty-0.85-bzputty.patch
patch -p1 < <path-to-bzputty>/patches/putty-0.85-bzputty.patch
cmake -S . -B build
cmake --build build -j"$(nproc)" --target putty pscp
```

Files changed by the patch:

- `unix/bzputty_plug.h` (new)
- `unix/main-gtk-application.c` (modified)
- `unix/main-gtk-simple.c` (modified)
- `unix/window.c` (modified: title sync and connection-error popup suppression)

### Option 2: patch script (alternative)

```bash
python3 scripts/patch_putty_gtkplug.py <putty-0.85 source dir> --dry-run
python3 scripts/patch_putty_gtkplug.py <putty-0.85 source dir>
python3 scripts/patch_putty_gtkplug.py <putty-0.85 source dir> --revert   # undo
```

After building, set `build/putty` and `build/pscp` in **Settings ▾ → Paths...** of bzPuTTY.

## Building and installing bzPuTTY

```bash
make clean && make && make install
```

Run it from a terminal or a launcher (do not double-click the binary in a file manager):

```bash
~/.local/bin/bzputty [--putty PATH] [--pscp PATH] [--lang ko|en] [--debug]
```

`make install` also removes the pre-rename `~/.local/bin/bzputty_tabs`. If you have your own `.desktop` launcher, set `Exec=bzputty` and `StartupWMClass=bzputty`.

## Environment variables

| Variable | Purpose |
| :--- | :--- |
| `PUTTY_BIN` / `PSCP_BIN` | Path to `putty` / `pscp` (after `--putty`/`--pscp`, before the Paths setting) |
| `BZPUTTY_LANG` | UI language (`ko` \| `en`) |
| `BZPUTTY_MAX_TABS` | Maximum number of tabs (1–99, default `30`) |
| `BZPUTTY_OVERLAY_W` | Width of the left session overlay in px (default `277`) |
| `BZPUTTY_OVERLAY_DEBUG=1` | Print overlay geometry debug logs to `stderr` |
| `BZPUTTY_FONT` | Font used to compute the initial `80×24` window (e.g. `Monospace 12`) |
| `BZPUTTY_CELL_W`, `BZPUTTY_CELL_H` | Manual character-cell size correction in px |

## Repository layout

```text
.
├── bzputty.c                       # main GTK3 application source
├── Makefile                        # build/install rules
├── patches/
│   └── putty-0.85-bzputty.patch    # standard patch against PuTTY 0.85 (-p1)
├── scripts/
│   └── patch_putty_gtkplug.py      # alternative script applying the same changes
├── .gitignore
├── LICENSE
├── README.md                       # Korean
└── README.en.md                    # English
```

## Notes

- Connection-fatal popups (for example "Connection refused") are suppressed only for terminals started by bzPuTTY (`PUTTY_NO_FATAL_POPUP=1`). The tab shows a `Session closed: <reason>` banner with Reconnect / Close Tab buttons instead. A standalone `putty` still shows the popup, like the original.
- If you patched a source tree with an earlier version of the script, run `python3 scripts/patch_putty_gtkplug.py <source dir>` again to add only the popup suppression.

## Homepage

[bzlab.dev](https://bzlab.dev)

## Verifying a release download

Each release carries `bzputty-<version>.tar.gz` and its hash file `bzputty-<version>.tar.gz.sha256`.

```bash
sha256sum -c bzputty-0.1.0.tar.gz.sha256        # verify the downloaded tarball
tar -xzf bzputty-0.1.0.tar.gz && cd bzputty-0.1.0
sha256sum -c SHA256SUMS                          # verify every source file inside
cat COMMIT                                       # the commit it was built from
```

`SHA256SUMS` lists the hash of every file in the tarball and `COMMIT` is the commit it was built from. Release files are produced by `scripts/make-release.sh <version>`.

## License

[MIT License](LICENSE)
