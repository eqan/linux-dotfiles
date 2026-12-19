# Neovim and coding tools

Neovim uses its built-in terminal, native LSP client and completion menu, the
already-installed `lf` sidebar, and the existing Vimagit plugin for Git change review. The
terminal is a plain shell, so run Codex, Claude Code, Aider, or another agent
from the project directory without adding an agent-specific Neovim plugin.
Bootstrap enables each tool's native Vim input mode globally for Claude Code,
Codex CLI, Cursor Agent, Grok Build, Gemini CLI, and Aider. Restart any agent
session that was already running when its settings changed.
TypeScript and JavaScript use TypeScript Language Server, C and C++ use
`clangd`, Rust uses `rust-analyzer`, and Python uses one `pylsp` server for
Jedi completion and Pyflakes/pycodestyle diagnostics. Completion suggestions appear
while typing; use `Ctrl-j` / `Ctrl-k` to move through them and `Ctrl-y` to
accept one. `Ctrl-x Ctrl-o` requests completion explicitly. LSP diagnostics
appear inline and underlined. These servers are registered in
`~/.config/nvim/lua/larbs/lsp.lua`; only a server matching the current buffer's
filetype starts, and an idle server stops after its last attached buffer closes.
Add another server there with its command, filetypes, and project root markers.

Run `stopai` to stop recognized detached coding agents owned by your user.
It leaves agents attached to a terminal alone, so an active terminal session
is preserved. Use `stopai --dry-run` to inspect the processes it would stop.

Use `Alt+p` in each file. Preview launches switch dwm to its
vertical tile layout so the editor and preview appear side by side. Markdown
converts Markdown to a straightforward PDF with the lightweight text renderer
and opens it in Zathura; headings are treated as ordinary Markdown, not as slide
breaks. While the preview is active, each save rebuilds the PDF and Zathura
reloads it. Run
`:MarkdownPreviewStop` to stop rebuilding. Conversion runs at low priority,
stops after 45 seconds for ordinary files and 120 seconds when Mermaid diagrams
need rendering, and replaces the PDF only after a successful build. Mermaid fences
become vector diagrams, proportionally constrained to 7 by 8 inches so tall or
wide diagrams fit within the printable page area. Mermaid runs only for documents
containing those fences and processes diagrams one at a time. On first use, npm
may download the CLI into its cache, then reuses system Chromium without
downloading a second browser. HTML starts a local server in a new Glide window;
LaTeX compiles with Tectonic and opens the PDF in Zathura. For LaTeX, the same shortcut
enables rebuilding after each save while that buffer is open. Zathura reloads the
updated PDF automatically. `Ctrl-S` saves from Normal or Insert mode. Press
`Alt+p` again on the same HTML file to stop its server. The HTML server listens
only on `127.0.0.1` and stops when Neovim exits.

For Urdu or Arabic text, `Alt+u` toggles Neovim's built-in right-to-left
shaping, including from Insert mode. NeoMutt opens message bodies with the
`mail` filetype, which turns on right-to-left shaping automatically when Urdu
characters are present, while retaining the system keyboard layout. The `st`
terminal explicitly falls back to Noto Nastaliq Urdu for Arabic-script glyphs.

From any shell, `topdf document.md` converts Markdown, LaTeX, or groff
files to a sibling PDF. Add `--open` to launch the result in
Zathura beside the terminal, for example `topdf --open report.tex`.

| Key | Action |
| --- | --- |
| `Alt+b` | Toggle the LF sidebar in the current file's directory; choose a file to open it in Neovim |
| `Ctrl-p` | Fuzzy-find from Neovim's launch directory with fzf; `Ctrl+j/k` move down/up; `Enter` opens it |
| `Alt+grave` | Toggle the selected terminal panel; start a bottom shell if none exists |
| `Alt+Shift+t` | Open a single-pane terminal session; collapse split view |
| `Alt+Shift+s` | Split the terminal panel into two side-by-side shells |
| `Alt+1`–`Alt+9`, `Alt+0` | Switch to session 1–10 and restore its view |
| `Alt+g` | Toggle Vimagit Git review |
| `Alt+Shift+m` | Open Vimagit directly |
| `Ctrl-S` | Save the current buffer from Normal or Insert mode |
| `Alt+u` | Toggle Urdu/Arabic right-to-left shaping |
| `Alt+p` | Preview Markdown/LaTeX in Zathura; Markdown and LaTeX rebuild on save; launch HTML preview |
| `Alt+c` | Compile the current file; `.tex` uses Tectonic |
| `Ctrl-\`, then `Ctrl-N` | Leave terminal input mode; use `Alt+grave` to hide the panel |
| `Alt+j` / `Alt+k` | Leave terminal input and scroll down/up one line; press `i` to resume input |
| `Alt+y` | Copy the selected Neovim terminal buffer to the system clipboard |
| `Ctrl+Shift+c` | Copy the selected Neovim terminal buffer to the system clipboard |
| `Alt+o` | Choose terminal output from the selected Neovim terminal with dmenu and copy it |
| `Ctrl+o` | In Claude Code, invoke `/copy` to copy its latest response |
| `Alt+l`, then `r` | Rename the symbol under the cursor through LSP |
| `Alt+l`, then `a` | Show available LSP code actions |
| `Alt+l`, then `d` | Show the diagnostic under the cursor |
| `Ctrl-j` / `Ctrl-k` in Insert mode | Move down/up through completion suggestions when the menu is open |
| `Ctrl-y` in Insert mode | Accept the selected completion suggestion |
| `Ctrl-x Ctrl-o` in Insert mode | Request LSP completion explicitly |

`Alt+Shift+v` is reserved by the `st` terminal for clipboard paste; use
`Alt+Shift+s` to split the terminal panel instead.

After an agent edits files, press `Alt+g`. Vimagit shows staged, unstaged, and
untracked changes together. Move to a filename and press `Enter` to expand
its diff; `Ctrl-N` and `Ctrl-P` move between changed hunks. Press `S` on a
hunk to stage or unstage it, and `q` to close the review. Neovim checks for
external file changes when you return to a buffer, so agent edits to an open,
unmodified file refresh automatically.

The terminal job stays alive while its panel is hidden. LF uses its built-in
selection output, and multi-selected files are added to Neovim's argument
The bootstrap installs Neovim, ShellCheck, `clangd`, TypeScript Language Server,
Python LSP Server with its small lint plugins, `rust-analyzer`, Lowdown, groff,
Tectonic, Zathura, and VimTeX on fresh systems.
Closing the last regular editor window also stops the LF and shell panel jobs
and exits Neovim, so Git review or a utility panel cannot remain open by itself.
Neovim still prompts before discarding any other unsaved buffers.

## Complete Neovim shortcut reference

Custom Neovim actions use direct Alt chords such as `Alt+grave`; there is no Space
prefix. Alt is a modifier, so terminal Neovim receives it together with a key.
Vimwiki's built-in mappings use Vim's default backslash leader. The `;`
entries below are command-line abbreviations used after `:` in commands such
as `:edit`, `:split`, and `:vsplit`.

### LARBS mappings

| Mode | Key | Action |
| --- | --- | --- |
| Normal | `Alt+,` | Jump to the next `<++>` placeholder |
| Insert | `Alt+,` | Leave Insert mode and jump to the next `<++>` placeholder |
| Normal | `Alt+f` | Toggle Goyo writing mode |
| Normal | `Alt+o` | Toggle English spell checking |
| Normal | `Alt+g` | Toggle Vimagit Git review |
| Normal and Terminal | `Alt+grave` | Toggle the selected terminal panel |
| Normal and Terminal | `Alt+Shift+t` | Open a single-pane terminal session; collapse split view |
| Normal and Terminal | `Alt+Shift+s` | Split the terminal panel into two side-by-side shells |
| Normal and Terminal | `Alt+1`–`Alt+9` | Switch to the matching session and restore its view |
| Normal and Terminal | `Alt+0` | Switch to session 10 and restore its view |
| Normal | `Alt+b` | Toggle the LF file sidebar in the current file's directory |
| Normal | `Ctrl-p` | Fuzzy-find from Neovim's launch directory with fzf; `Ctrl+j/k` move down/up; `Enter` opens it |
| Terminal | `Alt+b` | Close the LF file sidebar |
| Normal | `Alt+h` | Toggle the status line, ruler, and command display |
| Normal | `Alt+Shift+m` | Open Vimagit directly |
| Normal | `Alt+s` | Run `shellcheck -x` on the current file |
| Normal | `Alt+Shift+b` | Open `$BIB` in a vertical split |
| Normal | `Alt+r` | Open `$REFER` in a vertical split |
| Normal | `Alt+c` | Save and run `compiler` |
| Normal and Insert | `Ctrl-S` | Save the current buffer |
| Normal | `Alt+p` | Preview by filetype; Markdown and LaTeX rebuild after each save |
| Normal | `Alt+v` | Open the Vimwiki index |
| Normal | `Alt+l`, then `r` | Rename the symbol under the cursor through LSP |
| Normal | `Alt+l`, then `a` | Show available LSP code actions |
| Normal | `Alt+l`, then `d` | Show the diagnostic under the cursor |
| Normal | `K` | Show documentation for the symbol under the cursor |
| Normal | `gd` / `gr` | Go to definition / find references through LSP |
| Insert | `Ctrl-j` / `Ctrl-k` | Move down/up through completion suggestions when the menu is open |
| Insert | `Ctrl-y` | Accept the selected completion suggestion |
| Insert | `Ctrl-x Ctrl-o` | Request LSP completion explicitly |
| Normal | `Ctrl-h/j/k/l` | Move to an adjacent Neovim split |
| Terminal | `Ctrl+h/l` | Move left/right between Neovim panes |
| Terminal | `Ctrl+j` / `Ctrl+k` | Cycle to the next / previous terminal session |
| Terminal (LF sidebar) | `Alt+h` / `Alt+l` | Shrink/expand the LF sidebar by four columns |
| Terminal | `Alt+j` / `Alt+k` | Leave terminal input and scroll down/up one line; press `i` to resume input |
| Terminal | `Alt+y` | Copy the terminal buffer to the system clipboard |
| Terminal | `Ctrl+Shift+c` | Copy the terminal buffer to the system clipboard |
| Terminal | `Alt+o` | Choose terminal output with dmenu and copy it |
| Terminal | `Ctrl+o` | Copy Claude Code's latest response using `/copy` |
| Normal | `Q` | Format the current paragraph with `gq` |
| Normal | `S` | Start search and replace using the current search pattern |
| Normal | `c` | Change text without overwriting a register |
| Command-line | `w!!` | Write the current file through `sudo` |

Press `Alt+grave`, run any coding agent, then press `Ctrl-\` followed by `Ctrl-N`
to return to Neovim. Press `Alt+g` to review the agent's edits. The terminal job
stays alive while its panel is hidden, and LF returns selected files to
Neovim's argument list.

Neovim's built-in terminal supports independent sessions without plugins.
`Alt+Shift+t` / `:TermSplit` opens a new single-pane terminal session. If the
panel is split, it collapses to the focused pane and keeps the other shell
running in the background; if hidden, it opens at the bottom. `Alt+Shift+s` /
`:TermVSplit` splits the terminal panel into two side-by-side shell panes. It
starts a shell first if needed, and the panel keeps at most two panes visible.
The pair remains associated when hidden or when a single session is opened.
Selecting either member of the pair restores both panes; selecting a single
session restores one pane. Sessions keep running while hidden. The winbar labels
the layout as `Single view` or `Split view` and shows each session's index and
total, such as `Terminal 2/3 | Split view | Alt+2`. `Alt+grave` hides the
terminal panel or reopens the selected session's view. Direct `:terminal`
commands create
ordinary Neovim terminals outside this session switcher. Quitting Neovim stops
the managed terminal jobs and releases their processes' memory. In terminal
input,
`Ctrl+h/l` moves left or right between panes, and `Ctrl+j/k` cycles through
running terminal sessions in creation order, wrapping at either end. Moving
between panes leaves terminal input mode; press `i` to resume. `Ctrl-\` then
`Ctrl-N` still exits terminal input mode when you need a Neovim command.

### Vimagit mappings

These work inside the Git review opened with `Alt+g`:

| Key | Action |
| --- | --- |
| `Enter` | Expand or collapse a file diff |
| `Ctrl-N` / `Ctrl-P` | Next or previous changed hunk |
| `S` | Stage or unstage the current hunk |
| `F` | Stage or unstage the entire file |
| `L` | Stage or unstage the current line |
| `M` | Mark a line for staging |
| `R` | Refresh the Git status and diff |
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
convert a page to HTML, and `\whh` to convert and open the HTML page. The LARBS
config also maps `Alt+v` directly to `:VimwikiIndex`.

### Command-line path abbreviations

For example, `:vsplit ;cfv` opens the Neovim configuration.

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
lines; C files receive a final newline and NeoMutt signatures are preserved.

NeoMutt edits its message body in one normal, editable Neovim buffer; Goyo is
not started automatically, so paste stays in the draft instead of a margin
buffer. `ZZ` saves the body and returns to NeoMutt, where `y` sends the message;
`ZQ` abandons the editor changes. Xresources files are detected and reloaded
after saving.
Saving dwmblocks configuration rebuilds and restarts dwmblocks. Saving
`bm-files` or `bm-dirs` regenerates the related shortcut files. `Alt+l`, then
`r`/`a`/`d` provide LSP rename, code actions, and diagnostics for supported
languages when their language servers are installed.
