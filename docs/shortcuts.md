# Keyboard shortcuts

`Super` means the Windows key. The full shortcut catalog is available with
`Super+F1`; start typing to filter every entry, or use the arrow keys to browse.
`Super+Shift+F1` edits the catalog in Neovim. It is adapted from
[Luke Smith's LARBS key guide](https://marbs.kuchta.dev/larbs-dwm.pdf#page=4)
and covers the current dwm, hardware-key, shell, lf, clipboard, Neovim, and
Zathura shortcuts. Letter case matters: the catalog writes `Shift` explicitly
when a shortcut requires it. Escape and Caps Lock are swapped in X and the text
console; the Menu key is another Super key.

| Shortcut | Action |
| --- | --- |
| `Super+Return` | Open `st` |
| `Super+g` | Open the Glues notes notebook in `st` |
| `Super+d` or `Super+s` | Search and launch applications with dmenu |
| `Super+b` | Launch Glide Browser |
| `Super+w` | Open `wlctl`, the Vim-keyed NetworkManager TUI (`j`/`k` to move) |
| `Super+r` | Open `lf` in the terminal |
| `Super+1` … `Super+9` | View a workspace |
| `Super+Shift+1` … `Super+Shift+9` | Send the focused window to a workspace |
| `Super+t` / `Super+Shift+t` | Tile regular windows / horizontal bottom-stack layout |
| `Super+Space` | Toggle between vertical and horizontal layouts |
| `Super+y` / `Super+Shift+y` | Spiral / dwindle layout |
| `Super+u` / `Super+Shift+u` | Deck / monocle layout |
| `Super+i` / `Super+Shift+i` | Centered-master / centered-floating-master layout |
| `Super+a` / `Super+Shift+a` | Toggle gaps / restore default gaps |
| `Super+Shift+Space` | Toggle floating for the focused window |
| `Super+f` | Toggle fullscreen |
| `Super+q` | Close the focused window |
| `Super+Shift+q` | Open the system action menu, including shutdown and reboot |
| `Ctrl+Shift+h` | Open or hide clipboard history |
| `Super+Ctrl+b` | Open the Bluetooth menu |
| `Super+Ctrl+Shift+b` | Show Bluetooth connection status |
| `Super+F2` | Search YouTube with dmenu and play the selected result in `mpv` |
| `Super+Shift+F2` | Open recent precipitation radar in `mpv` |
| `Print` | Save a full-screen screenshot in `~/screenshot` |
| `Shift+Print` | Choose screenshot actions; saved images go in `~/screenshot` |
| `Super+Print` | Open the screen, audio, and webcam recording menu |
| `Super+Shift+Print` / `Super+Delete` | Stop and finalize the active recording |
| `Super+F11` | Open the external 4K camera view |
| `Super+Shift+c` | Toggle the floating camera preview |
| `Super+p` | Toggle MPD playback |
| `Super+[` / `Super+]` | Seek MPD playback backward / forward |

`Super+t` also returns ordinary floating windows on the current workspace to
tiling. Sticky overlays, fixed-size dialogs, fullscreen windows, and scratchpads
keep their special behavior. `Super+Shift+Space` still toggles floating for
only the focused window.

Some bindings in Luke's original guide have since been reassigned. For example,
`Super+F1` now opens the searchable catalog, `Super+Insert` inserts a saved
snippet, and `Super+g` opens Glues. The catalog lists active shortcuts and
distinguishes lowercase keys from Shift-modified ones.

Typing `shutdown` in the `Super+D` or `Super+S` command search uses the same
passwordless shutdown action as the system menu.

Number keys also support workspace toggling and moving windows between
workspaces with the additional `Ctrl` modifier. Volume and playback controls
are bound to the keyboard's media keys as well.
