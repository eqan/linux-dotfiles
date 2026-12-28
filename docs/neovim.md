# Neovim and coding tools

## Language support and agents

Neovim uses its built-in terminal, native LSP client and completion menu, the
existing `lf` sidebar, and the Vimagit plugin for Git review. Coding agents
run in a plain terminal from the project directory; no agent-specific Neovim
plugin is required.

The configured language servers are:

| File types | Server | Diagnostics and completion |
| --- | --- | --- |
| TypeScript and JavaScript | TypeScript Language Server | Native LSP completion and diagnostics |
| C and C++ | `clangd` | Native LSP completion and diagnostics |
| Rust | `rust-analyzer` | Native LSP completion and diagnostics |
| Python | `pylsp` | Jedi completion, Pyflakes and pycodestyle |

Only the server for the current buffer's filetype starts. An idle server stops
after its last attached buffer closes. Server commands, filetypes, and project
root markers are configured in `~/.config/nvim/lua/larbs/lsp.lua`; add a new
server there.

Completion suggestions appear while typing. Use `Ctrl-j` / `Ctrl-k` to move
through them, `Ctrl-y` to accept one, or `Ctrl-x Ctrl-o` to request
completion. Function signatures appear when entering a call or moving to its
next argument; `Alt+l`, then `h` opens the parameter help manually. LSP
diagnostics appear inline and underlined.

Bootstrap enables native Vim input mode for Claude Code, Codex CLI, Cursor
Agent, Grok Build, Gemini CLI, and Aider. Restart an agent session that was
already running when its settings changed.

Run `stopai` to stop recognized detached coding agents and Node.js processes
using at least 512 MiB of resident memory. It leaves terminal-attached
processes, Torlink/WebTorrent downloads, active package installs, and OpenRC
system services alone.
Use `stopai --dry-run` to inspect the matches. Set
`STOPAI_NODE_RSS_MIB=256 stopai` to lower the Node.js memory threshold.

## File previews and document tools

Press `Alt+p` in a file to preview it. Preview launches switch dwm to its
vertical tile layout so the editor and preview appear side by side.

| File type | Preview |
| --- | --- |
| Markdown | Convert to PDF with the lightweight text renderer and open in Zathura |
| HTML | Start a local server and open it in a new Glide window |
| LaTeX | Compile with Tectonic and open the PDF in Zathura |
| Other supported documents | Use the configured preview command |

Markdown headings remain ordinary headings, not slide breaks. Saves rebuild
the PDF and Zathura reloads it. Run `:MarkdownPreviewStop` to stop rebuilding.
Conversion runs at low priority, stops after 45 seconds for ordinary files or
120 seconds when Mermaid diagrams need rendering, and replaces the PDF only
after a successful build.

Mermaid fences become vector diagrams sized proportionally within a 7-by-8-inch
printable area. Mermaid runs only for documents containing those fences and
processes diagrams one at a time. On first use, npm may download its CLI into
the cache; it reuses system Chromium instead of downloading another browser.

For LaTeX, `Alt+p` keeps rebuilding while that buffer is open, and Zathura
reloads the PDF after each save. `Ctrl-S` saves from Normal or Insert mode.
Press `Alt+p` again on the same HTML file to stop its server. The server
listens only on `127.0.0.1` and stops when Neovim exits.

From any shell, `topdf document.md` converts Markdown, LaTeX, or groff files
to a sibling PDF. Add `--open` to open the result in Zathura beside the
terminal, for example `topdf --open report.tex`.

## Right-to-left text

Press `Alt+u` to toggle Neovim's built-in right-to-left shaping, including
from Insert mode. NeoMutt message bodies use the `mail` filetype, which turns
on shaping automatically when Urdu characters are present while retaining
the system keyboard layout. The `st` terminal falls back to Noto Nastaliq Urdu
for Arabic-script glyphs.

## Everyday shortcuts

### Files and editing

| Key | Action |
| --- | --- |
| `Alt+b` | Toggle the LF sidebar in the current file's directory; choose a file to open it |
| `Ctrl-p` | Fuzzy-find from Neovim's launch directory; `Ctrl-j/k` navigate and Enter opens |
| `Ctrl-S` | Save from Normal or Insert mode |
| `Alt+c` | Compile the current file; `.tex` uses Tectonic |
| `Alt+p` | Preview the current file |
| `Alt+u` | Toggle Urdu/Arabic right-to-left shaping |
| `Alt+Shift+r` | Reload `init.vim` and LSP mappings without restarting Neovim |

### Terminal panels

| Key | Action |
| --- | --- |
| `Alt+grave` | Toggle the selected terminal panel; start a shell if none exists |
| `Alt+Shift+t` | Open a single-pane terminal session |
| `Alt+Shift+s` | Split the terminal panel into two side-by-side shells |
| `Alt+1`–`Alt+9`, `Alt+0` | Switch to session 1–10 and restore its view |
| `Ctrl-\`, then `Ctrl-N` | Leave terminal input mode |
| `Alt+j` / `Alt+k` | Leave terminal input and scroll one line; press `i` to resume |

### Git, LSP, and output

| Key | Action |
| --- | --- |
| `Alt+g` | Toggle Vimagit Git review |
| `Alt+Shift+m` | Open Vimagit directly |
| `Alt+l`, then `r` / `a` / `d` | Rename / code actions / diagnostic under cursor |
| `Alt+l`, then `h` | Show the current function's parameters |
| `Ctrl-j` / `Ctrl-k` in Insert mode | Move through completion suggestions |
| `Ctrl-y` in Insert mode | Accept the selected completion |
| `Ctrl-x Ctrl-o` in Insert mode | Request LSP completion |
| `Alt+y` or `Ctrl+Shift+c` in a terminal | Copy the selected terminal buffer |
| `Alt+o` in a terminal | Choose terminal output with dmenu and copy it |
| `Ctrl+o` in Claude Code | Run `/copy` to copy its latest response |

`Alt+Shift+v` is reserved by st for clipboard paste; use `Alt+Shift+s` to
split Neovim's terminal panel instead.

`Alt+Shift+r` or `:ConfigReload` reloads `init.vim` and the LSP module, then
reapplies LSP mappings to buffers that are already open. It preserves live
terminal sessions. Changes to the stateful terminal manager in `larbs.lua`
still need a Neovim restart.

## Terminal sessions

The built-in terminal session manager keeps jobs alive while their panel is
hidden. `Alt+Shift+t` or `:TermSplit` opens a single-pane session. If the
panel is split, it shows the focused pane and keeps the other shell running.
If the panel is hidden, it opens at the bottom.

`Alt+Shift+s` or `:TermVSplit` creates two side-by-side shell panes and
starts a shell first if needed. At most two panes are visible. The pair stays
associated while hidden or when another single session is opened. Selecting
either paired session restores both panes; selecting a single session restores
one.

The winbar labels the layout `Single view` or `Split view` and shows each
session's index and total, such as `Terminal 2/3 | Split view | Alt+2`.
`Alt+grave` hides the panel or reopens the selected view. Direct `:terminal`
commands create ordinary Neovim terminals outside this session switcher.

In terminal input mode, `Ctrl+h` / `Ctrl+l` moves between panes, and
`Ctrl+j` / `Ctrl+k` cycles through running terminal sessions in creation
order. Moving between panes leaves terminal input mode; press `i` to resume.
`Ctrl-\` then `Ctrl-N` leaves terminal input when you need a Neovim command.
Quitting Neovim stops managed terminal jobs and releases their processes'
memory.

LF uses its built-in selection output. Selected files, including multiple
selections, are added to Neovim's argument list. Closing the last regular
editor window also stops the LF and shell panel jobs and exits Neovim. Neovim
still prompts before discarding unsaved buffers.

## Reviewing agent changes with Vimagit

After an agent edits files, press `Alt+g`. Vimagit shows staged, unstaged, and
untracked changes together. Select a filename and press Enter to expand its
diff; `Ctrl-N` / `Ctrl-P` move between changed hunks. Press `S` on a hunk
to stage or unstage it, then `q` to close the review.

Neovim checks for external changes when you return to a buffer, so edits to an
open, unmodified file refresh automatically.

The bootstrap installs Neovim, ShellCheck, `clangd`, TypeScript Language
Server, Python LSP Server with its lint plugins, `rust-analyzer`, Lowdown,
groff, Tectonic, Zathura, and VimTeX on fresh systems.

## Complete shortcut reference

Custom Neovim actions use direct Alt chords such as `Alt+grave`; there is no
Space prefix. Vimwiki uses Vim's default backslash leader. Entries beginning
with `;` are command-line abbreviations used after `:`, for example
`:vsplit ;cfv`.

### LARBS mappings: navigation and editing

| Mode | Key | Action |
| --- | --- | --- |
| Normal | `Alt+,` | Jump to the next `<++>` placeholder |
| Insert | `Alt+,` | Leave Insert mode and jump to the next placeholder |
| Normal | `Alt+f` | Toggle Goyo writing mode |
| Normal | `Alt+o` | Toggle English spell checking |
| Normal | `Alt+h` | Toggle status line, ruler, and command display |
| Normal | `Alt+s` | Run `shellcheck -x` on the current file |
| Normal | `Alt+Shift+b` | Open `$BIB` in a vertical split |
| Normal | `Alt+r` | Open `$REFER` in a vertical split |
| Normal | `Alt+c` | Save and run `compiler` |
| Normal | `Alt+v` | Open the Vimwiki index |
| Normal and Insert | `Ctrl-S` | Save the current buffer |
| Normal | `Alt+Shift+r` | Reload the Neovim config and reapply LSP mappings |
| Normal | `K` | Show documentation for the symbol under the cursor |
| Normal | `gd` / `gr` | Go to definition / find references through LSP |
| Normal | `Q` | Format the current paragraph with `gq` |
| Normal | `S` | Start search and replace with the current pattern |
| Normal | `c` | Change text without overwriting a register |
| Command-line | `w!!` | Write the current file through sudo |

### LARBS mappings: windows and terminal

| Mode | Key | Action |
| --- | --- | --- |
| Normal and Terminal | `Alt+grave` | Toggle the selected terminal panel |
| Normal and Terminal | `Alt+Shift+t` | Open a single-pane terminal session |
| Normal and Terminal | `Alt+Shift+s` | Split the terminal panel into two shells |
| Normal and Terminal | `Alt+1`–`Alt+9` | Switch to that session and restore its view |
| Normal and Terminal | `Alt+0` | Switch to session 10 |
| Normal | `Alt+b` | Toggle the LF sidebar in the current file's directory |
| Terminal | `Alt+b` | Close the LF sidebar |
| Normal and Terminal | `Alt+g` | Toggle Vimagit Git review |
| Normal | `Alt+Shift+m` | Open Vimagit directly |
| Normal | `Ctrl-h/j/k/l` | Move to an adjacent Neovim split |
| Terminal | `Ctrl+h/l` | Move between terminal panes |
| Terminal | `Ctrl+j/k` | Cycle running terminal sessions |
| Terminal with LF sidebar | `Alt+h` / `Alt+l` | Shrink / expand the sidebar by four columns |
| Terminal | `Alt+j` / `Alt+k` | Leave terminal input and scroll; press `i` to resume |
| Terminal | `Ctrl-\`, then `Ctrl-N` | Leave terminal input mode |

### LARBS mappings: LSP and clipboard

| Mode | Key | Action |
| --- | --- | --- |
| Normal | `Alt+l`, then `r` | Rename the symbol under the cursor |
| Normal | `Alt+l`, then `a` | Show available code actions |
| Normal | `Alt+l`, then `d` | Show the diagnostic under the cursor |
| Normal and Insert | `Alt+l`, then `h` | Show function signature help |
| Insert | `Ctrl-j` / `Ctrl-k` | Move through completion suggestions |
| Insert | `Ctrl-y` | Accept the selected completion |
| Insert | `Ctrl-x Ctrl-o` | Request LSP completion |
| Terminal | `Alt+y` | Copy the terminal buffer to the system clipboard |
| Terminal | `Ctrl+Shift+c` | Copy the selected terminal buffer |
| Terminal | `Alt+o` | Choose terminal output with dmenu and copy it |
| Terminal | `Ctrl+o` | Copy Claude Code's latest response using `/copy` |

### Vimagit mappings

These work inside Git review opened with `Alt+g`.

| Key | Action |
| --- | --- |
| `Enter` | Expand or collapse a file diff |
| `Ctrl-N` / `Ctrl-P` | Next or previous changed hunk |
| `S` | Stage or unstage the current hunk |
| `F` | Stage or unstage the entire file |
| `L` | Stage or unstage the current line |
| `M` | Mark a line for staging |
| `R` | Refresh Git status and diff |
| `-` / `+` / `0` | Reduce, increase, or reset diff context |
| `DDD` | Discard the current hunk |
| `I` | Ignore the current file |
| `q` | Close Vimagit |
| `?` | Toggle Vimagit help |
| `CC` | Commit staged changes |
| `CA` | Amend the previous commit |
| `CF` | Fix up the previous commit |
| `CU` | Leave commit mode |

### Plugin mappings

| Plugin | Key or command | Action |
| --- | --- | --- |
| vim-surround | `ys{motion}{char}` | Surround a motion, such as `ysiw]` |
| vim-surround | `yss{char}` | Surround the current line |
| vim-surround | `ds{char}` | Delete a surrounding pair |
| vim-surround | `cs{old}{new}` | Change one surrounding pair to another |
| vim-surround | Visual `S{char}` | Surround the visual selection |
| vim-commentary | `gcc` | Toggle the current line comment |
| vim-commentary | `gc{motion}` | Comment the target of a motion |
| vim-commentary | Visual `gc` | Toggle comments on the selection |
| Goyo | `:Goyo` / `:Goyo!` | Toggle or exit writing mode |
| Vimwiki | `Enter` | Follow or create a wiki link |
| Vimwiki | `Shift-Enter` | Follow a wiki link in a split |
| Vimwiki | `Backspace` | Return to the previous wiki page |
| Vimwiki | `Tab` / `Shift-Tab` | Next or previous wiki link |

Vimwiki also provides `\ww` for the index, `\wt` for the index in a tab,
`\wi` for the diary index, `\w\w` for today's diary entry, `\wh` to
convert a page to HTML, and `\whh` to convert and open the HTML page.
The LARBS config also maps `Alt+v` to `:VimwikiIndex`.

### Command-line path abbreviations

| Abbreviation | Path |
| --- | --- |
| `;h` | `/home/e` |
| `;cf` | `/home/e/.config` |
| `;cac` | `/home/e/.cache` |
| `;D` / `;d` | `/home/e/Downloads` / `/home/e/Documents` |
| `;dt` | `/home/e/.local/share` |
| `;rr` / `;src` | `/home/e/.local/src` |
| `;sc` | `/home/e/.local/bin` |
| `;mn` | `/mnt` |
| `;m` | `/home/e/Music` |
| `;pp` | `/home/e/Pictures` |
| `;vv` | `/home/e/Videos` |
| `;bf` / `;bd` | Shell bookmark files / directories |
| `;cfx` | `/home/e/.config/x11/xresources` |
| `;cfb` | `~/.local/src/dwmblocks/config.h` |
| `;cfv` | `/home/e/.config/nvim/init.vim` |
| `;cfz` | `/home/e/.config/zsh/.zshrc` |
| `;cfa` / `;cfp` | Shell aliases / shell profile |
| `;cfm` | `/home/e/.config/mutt/muttrc` |
| `;cfn` / `;cfu` | Newsboat config / URLs |
| `;cfmb` / `;cfmc` | ncmpcpp bindings / config |
| `;cfl` / `;cfL` | LF config / LF scope script |
| `;cfX` | nsxiv key handler |

### Automatic behavior

The config enables relative line numbers, syntax and filetype support, mouse
support, the system clipboard, split-below and split-right behavior, UTF-8,
and full command completion. It removes automatic comment insertion on new
lines. Before saving, it removes trailing whitespace and extra final blank
lines; C files receive a final newline, and NeoMutt signatures are preserved.

NeoMutt edits its message body in one normal, editable Neovim buffer. Goyo is
not started automatically, so pasted text stays in the draft. `ZZ` saves the
body and returns to NeoMutt, where `y` sends it; `ZQ` abandons editor changes.
Xresources files are detected and reloaded after saving. Saving dwmblocks
configuration rebuilds and restarts dwmblocks. Saving `bm-files` or
`bm-dirs` regenerates the related shortcut files.
