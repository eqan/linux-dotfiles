# Glide Browser

The checksum-pinned official release is installed under
`~/.local/opt/glide-browser/` and is the default for web links and HTML files.
Glide's config carries over the curated Zen fonts, XDG file picker, hardware
rendering, Firefox process settings, privacy preferences, and disabled
telemetry/recommendations. Glide keeps its system-aware browser theme; the
custom stylesheet ports Zen's compact tab numbers and dimmed unloaded tabs,
shows the active Glide mode as a readable theme-matched label with a mode-color
accent beside the menu button, keeps Firefox's native download indicator
beside a unified Extensions button, and hides individual extension and bookmark
toolbar icons, window controls, and the new-tab pencil, brightens
browser-control icons in dark mode, and lets the address/search bar take the
remaining toolbar width. Click an extension action in the unified Extensions
menu to open its native popup over the current page. `Alt+Shift+e` opens a
text-based fuzzy picker for extension settings; use `Ctrl+j` / `Ctrl+k` to
move and Enter to select. `Alt+e` opens the attached Extensions menu and
focuses its first row and highlights the toolbar icon. Use `j` / `k` or Up/Down
to move between extensions, Enter to open the selected action, and Tab to
reach its three-dot menu. `Alt+Ctrl+e` opens the full Add-ons Manager.
Glide starts on its default `about:newtab` page; restored pinned tabs
stay unloaded until selected. `Alt+j` / `Alt+k` switch
tabs, `Alt+1`–`Alt+8` select tabs by position, `Alt+9` selects the last tab,
and `Ctrl+Tab` cycles through tabs in most-recently-used order. `Alt+p`
pins or unpins the current tab.
Timed tab unloading defaults to the remembered `Balanced` preset: inactive
tabs become eligible after 60 minutes. `Alt+Shift+m` opens the preset picker:
`Moderate` waits 2 hours, `Balanced` 1 hour, `Maximum` 30 minutes, and `Off`
disables timed unloading while retaining Firefox's low-memory unloading.
Presets are remembered. Active, pinned, private, audible, Firefox-protected,
and LinkedIn or live-meeting tabs stay loaded; tabs with edited form fields,
editor content, or playing audio/video are also preserved. If Glide cannot
inspect a page, it leaves that tab loaded.
`o` opens the current address/search bar, `/` opens find-in-page,
`n` / `N` move to the next/previous match, `O` and `t` open a new tab, and `T`
searches open tabs. `j` / `k`, `gg` / `G`, and `Ctrl+d` / `Ctrl+u` scroll
the page or active dialog smoothly; holding `j` / `k` builds scroll speed.
Glide defers to a site's native smooth scrolling when the active scroll area
already enables it.
In normal mode, `f` displays page link hints without
auto-selecting a lone hint; `f` is excluded from hint labels, so pressing it
accidentally again cannot activate a page element. Type another hint label
to activate an element, or press `Esc` to dismiss hints. `F` retains
new-tab link hints. `;d` hints a link and opens Save As, `;i` hints and saves
an image, and `;m` hints audio or video. Press `;;` to dismiss the `;`
command suggestions. `;q` fuzzy-opens a saved quickmark in the current tab,
`;Q` saves or replaces one after you enter a name, and `;D` deletes one.
`ma` saves the current page and scroll position as mark `a`; `'a` returns to
that page and position. Marks accept upper- or lowercase letters and persist
across browser restarts. The Save As picker follows the
configured `lf` file chooser; streaming video without a direct media URL may
require a site-specific downloader.
`Alt+s` opens settings, `Alt+e` opens the attached Extensions menu,
`Alt+Shift+e` opens the text-based extension picker,
`Alt+Ctrl+e` opens the Add-ons Manager,
`Alt+Shift+m` chooses the timed tab unloading preset,
`Alt+h` toggles History, `Alt+Shift+h` opens the History Library,
`Alt+b` toggles Bookmarks, `Alt+d` opens and focuses the Downloads popup,
`Alt+Shift+d` opens the Downloads page, and `Alt+c` edits
the Glide config. In normal mode, `x` or `Ctrl+w` closes an unpinned tab
or unloads and dims a pinned tab. `Ctrl+w` also works in insert and visual
modes. The active tab switches to an unpinned tab if available or
Glide's new-tab page otherwise. `X` reopens the last closed tab, `J` / `K` switch tabs,
`H` / `L` navigate back and forward, and `r` / `R` reload. Pressing
`Esc` closes the active command/search popup, find-in-page, hints, or Glide
notices across browser modes. Downloads uses Firefox's native progress, with
blue success and red warning accents from its native download states.
The search field leaves room for the page action and Downloads control. Alt alone no longer reveals
Firefox's menu bar. When the address-bar suggestions are open, `Ctrl+j` /
`Ctrl+k` move down/up through them. The command panel uses the same keys to
move through its suggestions. Glide's project documents it as alpha.
Bootstrap removes the Zen package but preserves its profile data as a rollback
copy; Glide replaces Zen as the active browser.
