# Glide Browser

Glide is installed from the checksum-pinned official release under
`~/.local/opt/glide-browser/`. It is the default browser for web links and
HTML files.

## Appearance and startup

The configuration carries over the curated Zen fonts, XDG file picker,
hardware rendering, Firefox process settings, privacy preferences, and
disabled telemetry and recommendations. On Linux, the launcher enables
accelerated WebRender (`MOZ_ACCELERATED=1`) and uses the Intel `iHD` VA-API
driver. Glide keeps its system-aware browser theme.

The stylesheet ports Zen's compact tab numbers and dimmed unloaded tabs. It
also shows the active Vim mode beside the menu button, keeps the native
download indicator beside the unified Extensions button, hides individual
extension and bookmark toolbar icons, window controls, and the new-tab pencil,
and lets the search bar use the available toolbar width. Dark-mode browser
icons are brighter for visibility.

Glide opens its default `about:newtab` page. Pinned tabs stay unloaded at
startup until selected.

## Tabs and memory

| Shortcut | Action |
| --- | --- |
| `Alt+j` / `Alt+k` | Switch to the next / previous tab |
| `Alt+1`–`Alt+8` | Select a tab by position |
| `Alt+9` | Select the last tab |
| `Ctrl+Tab` | Cycle tabs in most-recently-used order |
| `Alt+p` | Pin or unpin the current tab |
| `x` or `Ctrl+w` | Close an unpinned tab or unload a pinned tab |
| `X` | Reopen the last closed tab |
| `Space`, then `v` | Duplicate the current page and show both copies side by side |
| `Space`, then `Shift+v` | Choose another open tab to show beside the current page |
| `Space`, then `u` | Unsplit the active page, leaving both tabs available |

`Ctrl+w` also works in Insert and Visual modes. Closing the last regular tab
switches to another unpinned tab if available, or to Glide's new-tab page.
Unloading a pinned tab dims it in the tab strip.

Split views use Firefox's experimental feature. Pinned tabs must be unpinned
before splitting. `Space` then `Shift+v` joins the active tab to another
unpinned, unsplit tab; `Space` then `v` duplicates the active page. Unsplit
leaves both tabs open.

Timed unloading uses the remembered `Balanced` preset by default. Press
`Alt+Shift+m` to choose a preset:

| Preset | Inactive time before eligible to unload |
| --- | --- |
| Moderate | 2 hours |
| Balanced | 1 hour |
| Maximum | 30 minutes |
| Off | Disable timed unloading; Firefox low-memory unloading remains enabled |

Presets are remembered. Active, pinned, private, audible, and
Firefox-protected tabs stay loaded. LinkedIn and live-meeting tabs are also
preserved, along with pages containing edited form fields, editor content, or
playing audio or video. If Glide cannot inspect a page, it leaves that tab
loaded.

## Vim navigation and search

| Key | Action |
| --- | --- |
| `j` / `k` | Scroll down / up |
| `gg` / `G` | Go to the top / bottom |
| `Ctrl+d` / `Ctrl+u` | Scroll down / up by half a page |
| `/` | Open find-in-page |
| `n` / `N` | Find the next / previous match |
| `o` | Focus the current address/search bar |
| `O` / `t` | Open a new tab |
| `T` | Search open tabs |
| `H` / `L` | Navigate back / forward |
| `r` / `R` | Reload the page |

Scrolling works in pages and active dialogs. Repeating `j` / `k` quickly
increases the step size while preserving the page's native smooth-scroll
setting. Pages without native smooth scrolling use Glide's smooth movement;
reduced-motion preferences use immediate scrolling.

Glide's hint resolver is locally patched to traverse only the focused visible
dialog when one is open. This keeps `f` and the download hints from walking the
large page behind a compose or application dialog. The installer reapplies the
patch to the checksum-verified Glide release and keeps the original archive.

In a split view, `Ctrl+j` / `Ctrl+k` switches focus to the other pane. Outside
split views, those keys keep their existing behavior: moving through address
bar or command suggestions, or switching tabs, depending on focus.

## Link hints, downloads, and saved positions

In Normal mode, `f` shows page link hints but never auto-selects a single
result. The letter `f` is excluded from hint labels, so pressing it again
accidentally cannot activate a page element. Type another hint label to
activate an element; press `Esc` to dismiss hints. `F` keeps the new-tab link
hints.

| Command | Action |
| --- | --- |
| `;d` | Hint a link and open Save As |
| `;i` | Hint and save an image |
| `;m` | Hint audio or video |
| `;;` | Dismiss command suggestions |
| `;q` | Open a saved quickmark in the current tab |
| `;Q` | Save or replace a quickmark after entering a name |
| `;D` | Delete a quickmark |

Save As uses the configured `lf` file chooser. Streaming video without a
direct media URL may need a site-specific downloader.

Quickmarks save and restore both a page and its scroll position. For example,
`ma` saves mark `a`, and `'a` returns to it. Marks accept upper- or lowercase
letters and persist across browser restarts.

## Browser controls

| Shortcut | Action |
| --- | --- |
| `Alt+s` | Open settings |
| `Alt+e` | Toggle the attached Extensions menu |
| `Alt+Shift+e` | Open the text-based extension settings picker |
| `Alt+Ctrl+e` | Open the full Add-ons Manager |
| `Alt+h` | Toggle History |
| `Alt+Shift+h` | Open the History Library |
| `Alt+b` | Toggle Bookmarks |
| `Alt+d` | Toggle the Downloads popup |
| `Alt+Shift+d` | Open the Downloads page |
| `Alt+y` / `Alt+u` | Increase / decrease YouTube playback speed by one available step |
| `Alt+c` | Edit the Glide config |
| `Esc` | Close the active search, hint, command, or notification popup |

These speed shortcuts act only on `youtube.com`, follow the active player's
available rates, and stop at its minimum and maximum speeds.
Click the YouTube player once to focus it. In that focused player Glide passes
YouTube's `j` / `k` / `m`, `f`, `i`, `t`, `Space`, and `Shift+n` shortcuts
through; `/` goes to YouTube search. Outside the player, Glide keeps its page
scrolling, hints, and normal browser actions.

The Extensions toolbar icon stays hidden; `Alt+e` opens its native panel
directly. Use `j` / `k` or Up/Down to move between
extensions, `Enter` to open the selected action, and Tab to reach its three-dot
menu. The text-based picker uses `Ctrl+j` / `Ctrl+k` and Enter.

The Downloads icon stays hidden while idle, appears during transfers with
Firefox's native progress indicator, and hides after successful completion.
Failed downloads keep it visible with a red accent until the failed item is
removed. `Alt+e` and `Alt+d` close the other toolbar popup before opening
theirs, so only one menu is open at a time. Pressing Alt alone does not reveal
the Firefox menu bar.

Glide is documented by its project as alpha. Bootstrap removes the Zen package
but keeps its profile data as a rollback copy; Glide is the active browser.
