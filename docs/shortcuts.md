# Keyboard shortcuts

`Super` is the Windows key. The Menu key also acts as Super. `keyd` swaps
Escape and Caps Lock system-wide: tap Caps for Escape, hold it for the dwm
modifier, and press physical Escape for Caps Lock.

Press `Super+F1` to open the searchable shortcut catalog. Start typing to
filter entries or use the arrow keys to browse. Press `Super+Shift+F1` to edit
the catalog in Neovim.

The catalog is adapted from [Luke Smith's LARBS key
guide](https://marbs.kuchta.dev/larbs-dwm.pdf#page=4) and covers the current
dwm, hardware-key, shell, lf, clipboard, Neovim, and Zathura shortcuts. It
uses `Shift` explicitly when a binding requires uppercase input.

## Window management and launching

| Shortcut | Action |
| --- | --- |
| `Super+Return` | Open `st` |
| `Super+d` or `Super+s` | Search and launch applications with dmenu |
| `Super+b` | Launch Glide Browser |
| `Super+r` | Open `lf` in a terminal |
| `Super+1` … `Super+9` | View a workspace |
| `Super+Shift+1` … `Super+Shift+9` | Send the focused window to a workspace |
| `Super+t` / `Super+Shift+t` | Tile regular windows / use horizontal bottom stack |
| `Super+Space` | Toggle between vertical and horizontal layouts |
| `Super+y` / `Super+Shift+y` | Use spiral / dwindle layout |
| `Super+u` / `Super+Shift+u` | Use deck / monocle layout |
| `Super+i` / `Super+Shift+i` | Use centered master / centered floating master |
| `Super+a` / `Super+Shift+a` | Toggle gaps / restore default gaps |
| `Super+Shift+Space` | Toggle floating for the focused window |
| `Super+f` | Toggle fullscreen |
| `Super+q` | Close the focused window |
| `Super+Shift+q` | Open the system action menu, including shutdown and reboot |

`Super+t` also returns ordinary floating windows on the current workspace to
tiling. Sticky overlays, fixed-size dialogs, fullscreen windows, and
scratchpads keep their special behavior. `Super+Shift+Space` affects only the
focused window.

## Desktop and media

| Shortcut | Action |
| --- | --- |
| `Super+g` | Open the Glues notes notebook in `st` |
| `Super+w` | Open `wlctl`, the Vim-keyed NetworkManager TUI |
| `Super+Ctrl+b` | Open the Bluetooth menu |
| `Super+Ctrl+Shift+b` | Show Bluetooth connection status |
| `Super+F2` | Search YouTube with dmenu and play a result in MPV |
| `Super+Shift+F2` | Open recent precipitation radar in MPV |
| `Super+Shift+F11` | Toggle the night-light filter |
| `Super+p` | Toggle MPD playback |
| `Super+[` / `Super+]` | Seek MPD playback backward / forward |

## Screenshots and recording

| Shortcut | Action |
| --- | --- |
| `Print` | Save a full-screen screenshot in `~/screenshot` |
| `Shift+Print` | Choose screenshot actions; saved images go in `~/screenshot` |
| `Super+Print` | Open recording options; files go in `~/recordings` |
| `Super+Shift+Print` / `Super+Delete` | Stop and finalize the active recording |
| `Super+F11` | Open the external 4K camera view |
| `Super+Shift+c` | Toggle the floating camera preview |
| `Super+Ctrl+F11` | Toggle the Insta360 camera's outgoing video mirror |
| `Ctrl+Shift+h` | Open or hide clipboard history |
| `Super+grave` | Open the emoji picker |
| `Super+Insert` | Type a saved snippet |

The snippet file is `.local/share/larbs/snippets`, with one
`label<TAB>text` entry per line.

## Additional behavior

Some bindings from Luke's original guide have been reassigned. `Super+F1`
opens the searchable catalog, `Super+Insert` types a saved snippet, and
`Super+g` opens Glues. The catalog lists active shortcuts and distinguishes
lowercase keys from Shift-modified ones.

Typing `shutdown` in the `Super+d` or `Super+s` dmenu search uses the same
passwordless shutdown action as the system menu. Number keys also support
workspace toggling and moving windows with the additional `Ctrl` modifier.
Volume and playback controls are bound to the keyboard's media keys.
