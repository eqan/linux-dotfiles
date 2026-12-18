# Linux Dotfiles

An Arch Linux and Artix Linux desktop configuration for the X210Ai, built
around X11, dwm, st, dmenu, and dwmblocks. Fresh installs support Arch with
systemd or Artix with OpenRC; migration tools remain standalone utilities. The
repository includes the window manager sources, desktop scripts, browser and
file-picker settings, a custom clipboard history, and machine-specific login
and boot setup.

<img width="2560" height="1600" alt="image" src="https://github.com/user-attachments/assets/1c595afd-ae9b-4057-8c69-4203d0d2326a" />

See the [representative application screenshots](docs/screenshots/README.md). They use anonymous, synthetic demo content.

## Desktop features

- **dwm workspace and layout control:** nine workspaces, several tiling
  layouts, adjustable gaps, floating windows, fullscreen support, and
  keyboard-driven window movement.
- **Suckless tools:** locally built dwm, dmenu, st, and dwmblocks. Their source
  and configuration live under `.local/src/`. st keeps 2,000 lines of
  scrollback; `Alt+Up` and `Alt+Down` move through it one line at a time,
  `Alt+PageUp` and `Alt+PageDown` move a screenful, and the mouse wheel also
  scrolls through history. `Ctrl+Alt+j` and `Ctrl+Alt+k` also scroll one line;
  `Alt+Shift+l` opens URLs from the terminal; `Alt+l`
  remains available for Neovim's LF sidebar resizing. Zsh provides Tab completion with an interactive
  selection menu and inline history suggestions while typing. Codex CLI is
  configured to retain terminal history.
- **Glues notes sync:** Glues opens the private `eqan/notes` Git notebook by
  default. Setup uses GitHub CLI credentials, clones the notebook to `~/notes`
  when needed, installs the prebuilt personal `glues-minimal-terminal-note-taker` binary,
  removes the upstream system package, and saves Git settings in
  `~/.glues/config`. Existing CSV settings are migrated on first launch.
- **Glide Browser:** the checksum-pinned official release is installed under
  `~/.local/opt/glide-browser/` and is the default for web links and HTML files.
  Glide's config carries over the curated Zen fonts, XDG file picker, hardware
  rendering, Firefox process settings, privacy preferences, and disabled
  telemetry/recommendations. Glide keeps its system-aware browser theme; the
  custom stylesheet ports Zen's compact tab numbers and dimmed unloaded tabs,
  shows the active Glide mode as a readable theme-matched label with a mode-color
  accent beside the menu button, places one unified Extensions button beside
  the mode indicator for native extension popups, and hides individual extension and bookmark
  toolbar icons, window controls, and the new-tab pencil, brightens
  browser-control icons in dark mode, and lets the address/search bar take the
  remaining toolbar width. Click an extension action in the unified Extensions
  menu to open its native popup over the current page. `Alt+e` opens a text-based
  fuzzy picker for extension settings; use `Ctrl+j` / `Ctrl+k` to move and Enter
  to select. `Alt+Shift+e` opens this
  attached Extensions menu and focuses its first row. Use `j` / `k` or Up/Down
  to move between extensions, Enter to open the selected action, and Tab to
  reach its three-dot menu. `Alt+Ctrl+e` opens the full Add-ons Manager.
  Glide starts on its default `about:newtab` page; restored pinned tabs
  stay unloaded until selected. `Alt+j` / `Alt+k` switch
  tabs, `Alt+1`–`Alt+8` select tabs by position, `Alt+9` selects the last tab,
  and `Ctrl+Tab` cycles through tabs in most-recently-used order. `Alt+p`
  pins or unpins the current tab.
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
  new-tab link hints.
  `Alt+s` opens settings, `Alt+e` opens the extension picker,
  `Alt+Shift+e` opens the attached Extensions menu,
  `Alt+Ctrl+e` opens the Add-ons Manager,
  `Alt+h` toggles History, `Alt+Shift+h` opens the History Library,
  `Alt+b` toggles Bookmarks, `Alt+Shift+d` opens Downloads, and `Alt+c` edits
  the Glide config. In normal mode, `x` or `Ctrl+w` closes an unpinned tab
  or unloads and dims a pinned tab. `Ctrl+w` also works in insert and visual
  modes. The active tab switches to an unpinned tab if available or
  Glide's new-tab page otherwise. `X` reopens the last closed tab, `J` / `K` switch tabs,
  `H` / `L` navigate back and forward, and `r` / `R` reload. Pressing
  Alt alone no longer reveals Firefox's menu bar. In the command panel, `Ctrl+j`
  / `Ctrl+k` move through suggestions. Glide's project documents it as alpha.
  Bootstrap removes the Zen package but preserves its profile data as a rollback
  copy; Glide replaces Zen as the active browser.
- **Terminal file selection:** browser upload and download dialogs use
  `xdg-desktop-portal-termfilechooser`, which opens `lf` in a floating `st`
  window. The default `inode/directory` application also opens `lf` in `st`.
- **Shortcut catalog and text snippets:** `Super+F1` opens the searchable dwm shortcut list;
  `Super+Shift+F1` opens it in Neovim. `Super+grave` opens the emoji picker, and
  `Super+Insert` types a saved snippet. Edit `.local/share/larbs/snippets` with
  one `label<TAB>text` entry per line.
- **Glues notes:** `Super+g` opens the configured Git notebook in `st`.
- **News and suspend keys:** `Super+Shift+N` opens Newsboat, and the
  hardware sleep key suspends through the init-aware `power-action` helper.
  Bootstrap
  installs Newsboat for the shortcut.
- **Clipboard history:** an XFixes event listener and SQLite database record
  UTF-8 text and PNG images. The searchable overlay keeps up to 300 recent,
  deduplicated entries, rejects whitespace-only text, and preserves copied
  newlines and text bytes, including while the picker is closed or another
  application is focused. The daemon and picker share the same cache path.
  The daemon also takes over the latest clipboard selection after saving it,
  so Ctrl+V continues to work when the copying application releases ownership;
  if the selection is empty at daemon startup, it restores the latest saved item.
  Image data stays full-size in history; the overlay
  generates previews in the background and loads entries in pages of 50. The
  search field is focused when opened, and the overlay is sticky across dwm
  workspaces with alternating gray rows and no entry numbering. The picker and
  paste helper are native C binaries using GTK, GdkPixbuf, and SQLite; the
  image gallery is native C++ using SQLite. Python and ffmpeg are not started
  for clipboard search or image previews.
- **Status bar:** a dark Gruvbox bar uses Roboto Mono with matching Font
  Awesome 7 solid and brand icons, evenly spaced status groups, and readable
  values for volume (including while muted), screen brightness, network,
  Bluetooth, CPU, memory, battery, and local time with a CET/CEST label.
  Brightness is read from the
  kernel backlight device. Fn+Home and Fn+End adjust brightness through
  systemd-logind on systemd, or the validated root backlight helper on OpenRC.
  Volume controls cap the sink at 100%. Left-click the internet/Wi-Fi status
  block to open `wlctl` (`j`/`k` navigate); other blocks also have click
  actions. The timezone detector runs once when NetworkManager reports
  full internet access, using the public IP's timezone from ipapi.co, with
  ipwho.is as a rate-limit fallback. Bootstrap uses Europe/Paris as a fallback;
  a VPN may resolve to its exit location instead of the laptop's physical
  location.
- **Weather and radar:** a cached Open-Meteo current-weather block shows the
  temperature for the city detected from the public IP and refreshes in the
  background every ten minutes. The existing NetworkManager internet detector
  stores approximate city coordinates; a user-level IP lookup is the fallback
  and refreshes its location cache hourly. Left-click the block or press
  `Super+Shift+F2` to show the cached RainViewer loop immediately while fresh
  radar tiles rebuild in the background. Cold downloads run concurrently, and
  the rendered OpenStreetMap backdrop is cached for seven days. `mpv` runs
  without its user config, on-screen controls, or OSD; it loops the map animation
  in the small floating window. Radar echoes are recolored into green, yellow,
  orange, and red intensity bands, with a compact legend and minimal source
  credit at the map edge. Right-click shows
  current conditions and the day's high/low, and middle-click refreshes the
  location and weather data. Paris is the offline fallback; a VPN may resolve
  to its exit location. Radar playback is on demand.
- **Night light:** Gammastep is off by default and controlled manually. Press
  Super+Shift+F11 to toggle the warm filter on or off, or click the moon status
  block to choose Night or Off. You can also run `nightlight night`,
  `nightlight off`, or `nightlight toggle` in a terminal. The command-line
  package needs no tray or GTK indicator.
- **Bluetooth:** a dmenu controller powers the adapter, scans, pairs, trusts,
  and connects devices. A user service retries trusted devices periodically.
- **Audio:** PipeWire provides audio; hardware media keys and dwm shortcuts
  control volume and MPD playback. MPD no longer starts with dwm; use
  `mpd-start` and `mpd-stop` when you want the music daemon.
- **AnyDesk:** its root service is disabled at startup. Run `anydesk-start` to
  start the service and open its client; `anydesk-stop` stops the service.
- **ROS 2 Jazzy:** the `sentinel-ros2-jazzy` Distrobox container stays stopped
  after use. Run `ros2box` to enter its shell, or `ros2box ros2 topic list` to
  run a ROS 2 command directly; entering it starts the container on demand.
  Run `ros2box stop` when finished to stop the container.
- **Power profile:** On systemd, power-profiles-daemon uses `power-saver` on
  battery and `balanced` on AC through a user service. On OpenRC, the session
  watcher writes Intel EPP directly through a narrow validated helper, since
  Arch's PPD D-Bus activation expects systemd. Both paths switch the
  2560x1600 panel to 60 Hz on battery and 165 Hz on AC. Status-bar polling is
  reduced for slowly changing values, and brightness switches to 60% on battery
  and 90% on AC when the power source changes. NetworkManager enables Wi-Fi
  power saving by default. Brightness refreshes on its status signal.
  Glide uses Intel's `iHD` VA-API driver for hardware video decoding when
  `intel-media-driver` is installed.
- **dmenu power commands:** `reboot`, `poweroff`, and `suspend` are executables
  in `~/.local/bin` that call the init-aware power helper. dmenu command search
  does not expand interactive shell aliases.
- **External 4K camera:** `Super+F11` opens a low-latency 3840×2160, 30 fps MPV
  view. `Super+Shift+C` toggles a floating 640×360 bottom-right preview that
  stays visible across workspaces. Both prefer the Insta360 Link 2C if present,
  then select any external UVC camera, with a `/dev/video*` fallback.
- **Video playback:** MPV is the default handler for the video MIME types
  declared by its desktop entry. Its FFmpeg-based decoder covers common local
  video formats; DRM protected streams and unusual codecs may need other support.
- **High-DPI X11 setup:** uses the native 2560×1600 panel mode, 186 DPI,
  Roboto fonts, and the modesetting driver. The X session stays uncomposited.
- **Urdu and Arabic fonts:** `noto-fonts` provides Noto Nastaliq Urdu, Noto Sans
  Arabic, and Noto Naskh Arabic. Fontconfig uses Roboto for Latin text and adds
  Nastaliq/Naskh as generic Arabic-script fallbacks, including when an app does
  not tag text as Urdu. Explicit font-family requests remain selectable. Both
  bootstrap scripts install the package and copy the fontconfig preference.
- **Login and boot:** The bootstrap uses upstream Ly 1.5.0 because the
  packaged Ly 1.4.1 does not implement the corner layout used by this theme. It
  prefers a SHA-256-pinned x86_64 binary from this repo's `ly-v1.5.0` release;
  if that asset is unavailable, it builds the pinned source release instead.
  It installs the binary under `/usr/local/lib/larbs/ly/` and selects it with
  a systemd drop-in or an OpenRC tty1 service, leaving pacman's binary intact.
  OpenRC keeps Ly on tty1; its normal startup messages remain visible, and
  `rc_logger` also records them in `/var/log/rc.log`. Run
  `sudo ~/.config/larbs/install-ly-upstream --restart` to reapply the theme
  and return to Ly immediately; this ends the graphical session. Ly uses a
  stock 16×32 Terminus console font, an inset bottom status rail, a separate
  top-right clock, and no enlarged stippled clock. The login panel has wider
  padding, short uppercase labels, and is centered. The clock, brightness, and
  battery share the top-right status line; power, password, and brightness
  shortcuts sit along the bottom. Ly uses indexed colors
  because the Linux console does not render its true-color animation reliably.
  The UI keeps its Gruvbox-blue background, border, error, and text colors;
  the artwork is quantized to a restrained blue-black, plum, copper, amber,
  cream, and ivory palette so its shadows blend into the background. The
  converter maps its unsupported dark-shade glyph to the font's medium-shade glyph. The
  setup keeps the compact X210Ai title. Its top line shows the clock, brightness,
  and battery; `F1`, `F2`, `F7`, `F5`, and `F6` actions appear in one compact
  row along the bottom.
  A small black-hole animation sits at bottom right with a four-cell right
  inset. Ly's pre-UI hook detects `/dev/ttyN` directly when setting the
  console palette, since `TERM` may be unset. Bootstrap backs up and
  applies its settings; rerun
  `sudo ~/.config/larbs/install-ly-upstream` to reapply them. Run
  `sudo ~/.config/larbs/set-console-font` to apply the stock console font
  without changing GRUB. On OpenRC, boot service messages are logged to
  `/var/log/rc.log` and remain visible on the console. Independent services
  start in parallel. The unused network-mount service is skipped when `/etc/fstab` has
  no network shares. The OpenRC GRUB setup defaults to the regular kernel with a 3-second
  visible menu; both regular and LTS entries start OpenRC. Generated systemd
  Linux menu entries are disabled, while Windows detection stays enabled.
  `sudo ~/.config/larbs/configure-openrc-default-boot` saves a full rollback
  snapshot and prints its restore command. Artix uses its native OpenRC service
  packages and Artix GRUB titles. `sudo ~/.config/larbs/cleanup-artix-openrc-leftovers`
  removes the unused systemd-only zram generator and confirmed orphan packages,
  then moves stale `/etc/systemd` unit configuration into a dated backup. It
  keeps `artix-archlinux-support`, which Chromium needs for Arch-package
  compatibility, retains `cryptsetup` and Meson, and leaves
  `/etc/containers/systemd` untouched.

## Install

This repository contains its own Arch/X210Ai installer, desktop configuration,
helper scripts, and suckless source trees. It does not fetch or execute Luke
Smith's LARBS installer or follow changes in his repository.

The installer targets the X210Ai on Arch Linux or Artix Linux, with a desktop
account named `e`, an ext4 root filesystem, and the EFI System Partition
mounted at `/boot/efi`.

```sh
git clone https://github.com/eqan/linux-dotfiles.git
cd linux-dotfiles
./bootstrap.sh
```

That single command installs the packages and applications used by the
configured desktop, including Glide and on-demand AnyDesk. It copies this
repo's files, installs the document and Glide helpers, removes the Zen package
while preserving its profile data, and builds dwm,
dmenu, st, dwmblocks, and the native clipboard programs. AnyDesk stays
installed but disabled at startup. The private Glues notes repo is configured
when GitHub CLI is authenticated; otherwise sign in with `gh auth login` and
rerun `~/.config/larbs/setup-glues-notes`.

### Glide bootstrap and configuration

Bootstrap runs `~/.config/larbs/install-glide`. It installs the pinned official
Glide `0.1.67a` release for x86_64 or aarch64 after checking its SHA-256, places
it in `~/.local/opt/glide-browser/0.1.67a/`, installs the desktop icons, and
sets Glide as the default for web and HTML links. It removes stale Zen
launchers and associations; bootstrap removes the Zen package while keeping its
profile data. Rerun the helper to reapply the default-browser associations:

```sh
~/.config/larbs/install-glide
```

Launch Glide with `glide` or `glide-browser-optimized`. The latter sets the
desktop D-Bus and XDG portal environment and selects Intel's `iHD` VA-API
driver. The user config is `~/.config/glide/glide.ts`; its stylesheet is
`~/.config/glide/zen-theme.css`. Press `Alt+c` in Glide to edit the config, then
run `:config_reload` or restart Glide to apply changes. See Glide's
[configuration guide](https://glide-browser.app/config) and
[keymap reference](https://glide-browser.app/keys).
The in-memory HTTP cache is capped at 32 MiB; the 512 MiB disk cache,
hardware acceleration, and tab unloading under system memory pressure stay
enabled to keep browsing responsive.

After checking that `/boot/efi` is mounted, configure the login session and
GRUB, then run the read-only preflight and reboot:

```sh
sudo ~/.config/larbs/install-system-boot
~/.config/larbs/preflight-x210ai
sudo reboot
```

The root-owned boot step stays separate because it writes system boot files.
The personal GRUB wallpaper is optional and is not redistributed; without it,
the installer leaves GRUB's existing background setting alone.

To repair only the visible GRUB menu, run
`sudo ~/.config/larbs/configure-grub-menu`. It backs up the current defaults,
keeps the selected default entry, uses a 3-second timeout under OpenRC (10
seconds under systemd), and sets a lower, 16:10-friendly graphics mode. It
validates a temporary GRUB config before replacing the current one. On OpenRC,
use `configure-openrc-default-boot` to restore or verify the OpenRC-only menu.

The bootstrap handles fresh Arch Linux installs with systemd and fresh Artix
Linux installs with OpenRC. Artix uses its native `dbus-openrc`,
`networkmanager-openrc`, `bluez-openrc`, `cronie-openrc`, `elogind-openrc`, and
`ly-openrc` services.
Ly owns tty1 and tty2 remains a recovery console. PipeWire and the AC/battery
watcher run inside the graphical session and stop with dwm. OpenRC uses the
native Intel EPP and backlight helper; `power-profiles-daemon` is only installed
on systemd. AnyDesk remains installed but stopped and disabled until
`anydesk-start` is run.

The bootstrap handles new installations only; it does not convert an existing
Arch system to Artix or invoke migration tools. The optional
`.config/larbs/migrate-arch-to-artix` utility remains available for existing
systems, with its instructions in the installation runbook.

The bootstrap installs Reflector and ranks HTTPS Arch package mirrors from
France and nearby countries before building AUR packages; this affects pacman
downloads used by yay. The AUR build metadata and package Git repositories use
the canonical `https://aur.archlinux.org` endpoint configured by yay. AUR is
not a set of geographically selectable official mirrors, so the setup does not
redirect PKGBUILD fetches through an unofficial third party. See the [Arch
mirror status](https://archlinux.org/mirrors/status/) and [Reflector
documentation](https://wiki.archlinux.org/title/Reflector).

To apply only the 16×32 LY console font and matching shade bitmap without
changing GRUB, run:

```sh
sudo ~/.config/larbs/set-console-font
```

The setup details and recovery notes are in
`.config/larbs/X210AI-LARBS-RUNBOOK.md`.

## Password prompts

The shell profile and X session export `SUDO_ASKPASS` to
`.local/bin/dmenupass`, which masks password input in dmenu. Use
`sudo -A command` for an explicit dmenu prompt; ordinary terminal `sudo`
continues to prompt in the terminal. The bootstrap copies this helper with the
rest of `.local/bin`.

## Terminal email

The bootstrap installs Neomutt, Mutt Wizard, isync, msmtp, `pass`, and GnuPG.
After bootstrap, initialize a GPG key and password store if needed:

```sh
gpg --full-generate-key
gpg --list-secret-keys --keyid-format LONG
pass init <your-gpg-id>
```

Then run:

```sh
setup-mutt-wizard
```

For Gmail or Google Workspace accounts, Mutt Wizard cannot use the normal
Google password or browser session. Enable 2-Step Verification and create an
App Password at [Google App Passwords](https://myaccount.google.com/apppasswords).
Paste the 16-character App Password without spaces at both hidden Mutt Wizard
prompts; never place it in a command or commit it to the dotfiles.

The helper uses `mw -f` for Google accounts because Gmail folder discovery can
take longer than Mutt Wizard's built-in five-second probe timeout. The bootstrap
also keeps `~/.config/isyncrc` linked to the Mutt Wizard config, so both the
configured `MBSYNCRC` path and older isync defaults work. Use `neomutt` to read
mail and `mail-sync` to synchronize it locally. Opening NeoMutt returns to the
local mailbox immediately while the initial sync runs in the background. It
pulls new Inbox mail first, then other new mail, and backfills older mail only
after new mail finishes. Pressing `o`/`O` starts the same priority sync. The
Inbox priority pull is not capped at 20 because mbsync's `MaxMessages` limits
local mailbox retention and could discard older cached mail. NeoMutt checks
the local mailbox every 10 seconds so new arrivals appear without restarting
it. The Inbox is sorted newest-first. Gmail’s actual
sent mailbox is `[Gmail]/Sent Mail`; the setup helper maps
Neomutt’s sent-record folder and `gs` shortcut there instead of the generic
`Sent` label. Mail sync is pull-only so an interrupted local import cannot
upload duplicate local messages back to Gmail.

NeoMutt owns the recipient, subject, and attachment prompts; Neovim opens only
for the message body, ready to type or paste. The bootstrap builds a pinned
NeoMutt release with a native live suggestion popup in the To, Cc, Bcc, and From
prompts. After two characters, it shows up to five ranked contacts above the
prompt as you type. `Tab` inserts the highlighted address and keeps the prompt
open; `Enter` inserts it and accepts the field. Suggestions are matched in
memory against NeoMutt's already-loaded contact aliases, so typing does not
start helper processes. `Ctrl-T` remains available to query the contact cache
directly. The cache uses a small local SQLite database.
The cache reads only `From`, `Sender`, `Reply-To`, `To`, `Cc`, and `Bcc` mail
headers; it never reads or indexes message bodies. Spam, trash, drafts, and
common automated senders such as `no-reply` and `donotreply` are excluded.
Matches rank by name/address fit, communication count, and recency. It refreshes
at low priority after mail sync; successful outgoing messages add recipients
immediately. The alias list is regenerated with the cache and loaded when
NeoMutt starts. `Ctrl-T` queries the current cache directly, including contacts
added since NeoMutt was opened. The contact query and low-priority Maildir
indexer are native C++ helpers using SQLite, GMime header parsing, and Unicode
case folding; the query returns at most five ranked matches. Clipboard image
history is exported to its gallery one SQLite BLOB at a time, avoiding a
RAM-sized copy of all stored images.

The Gmail special-folder shortcuts are `gd` (Drafts), `gj` (Spam/Junk), `gt`
(Trash), `gs` (Sent), and `ga` (All Mail/Archive). Gmail’s All Mail contains
messages also labeled Inbox or Sent, so enabling it creates intentional local
duplicates; it is required for a complete Archive view.
Threads are expanded by default, with recently active threads and their newest
replies first. The index uses NeoMutt's author/recipient field to label sent
messages `To:` and incoming messages `From:`, removes repeated reply/forward
prefixes from displayed subjects, and uses a narrow tree so deep threads remain
readable. `Enter` opens the conversation viewer on its newest message; `F4`
opens the selected email in NeoMutt's regular pager. The `%Z` status column
clears the unread marker as soon as you open a message. In the regular pager,
`T` hides deeper quoted text while preserving one quote level; `S` skips to the
next unquoted section. Press `Esc` then `V` to toggle collapse or expansion of
all threads.

Neomutt uses the included Gruvbox Dark palette, matching the terminal and dwm
colors. It colors new, flagged, and tagged messages distinctly and keeps the
sidebar, status line, headers, quotes, and links within the same palette.
The st default background uses dwm's `#1d2021`; its existing opacity remains
unchanged.

In Neomutt, the index and pager headers show the main actions: `r` replies,
`R` replies to all, `m` starts a message, `F6` copies, `F9` translates, `o`
syncs mail, and `Ctrl-B`/`F8` opens Links mode. Use `gs` for Gmail Sent. Press `Ctrl-B` or `F8` in
the index or message view to enter link mode. It displays the message text with
the selected hyperlink highlighted in place, so the company, role, and location
remain visible while you navigate. LinkedIn company and title links are grouped
as one entry per job. The mode starts on the first job and shows its title and
work arrangement separately. Each job title in the displayed message also gets
its own annotation, for example `Senior Engineer [Switzerland (Remote)]` or
`Platform Engineer [Not stated]`. Tab or the arrow keys move between jobs and
other links; `c` copies the selected URL, Enter opens it in Glide Browser, Page
Up/Page Down scroll the message, and `q`/Escape returns. The Neomutt status
lines show `Ctrl-B: Links` as a reminder. HTML-only messages also render in the
pager through Lynx.

Press `F9` in the message index or pager to translate the readable message
body to English. The source language is detected automatically, and the
translation opens in a separate pager; the original message stays unchanged.
The helper sends sections concurrently to Google Translate using a POST body,
and shows a status while it waits. If Google's web endpoint is unavailable, it
falls back to Translate Shell. It uses Google's web translation endpoint, not
the paid Cloud Translation API. Pressing `F9` sends the message body to Google;
use it only for messages you are comfortable translating online.

Press `F6` in the index or message pager to copy the selected email's readable
authored content; quoted reply lines and their attribution are removed. Press
`F7` in the index or open message pager to open the conversation viewer. It
starts on the newest email, shows sent messages as `To:` and received messages
as `From:`, and displays the new response without the old quoted history. Press
`t` to show or hide that history; nested quoted replies are shown as separate
selectable entries with their `>` prefixes removed. HTML blockquotes and
RFC 3676 `format=flowed` text are normalized so quoted replies use the same
navigation in both formats. `j`/`k` or the arrow keys move through emails and
quoted replies, and `F6` copies the selected content without quote prefixes.
Press `q` to return to the index or the same open message where you started.
The viewer reads the thread NeoMutt already loaded and restores your previous
tags. Lowercase `v` continues to open attachments. From the index or pager,
press `Esc` then `F6` to copy the whole response thread, with sender, date, and
subject labels.
In Links mode, `F6` copies the rendered message text, including job
work-arrangement annotations; lowercase `c` still copies only the selected
URL.

On the compose screen, lowercase `a` opens `lf` to attach files. Use Space to
select files, `l` to confirm, and `q` to cancel. Uppercase `A` attaches a
message, and `Esc` then `a` opens NeoMutt's built-in attachment browser.

If Gmail rejects a PDF with a `552 5.7.0` security message, select it in `lf`
and press `P`. This creates a separate `*-no-annotations.pdf` using
Ghostscript; its page links, forms, and annotations are removed, while the
original stays untouched. Review the rebuilt file before attaching it, since
PDF links and digital signatures will no longer work. This can help with a
document-level trigger, but Gmail can also block message text or links, so it
cannot guarantee acceptance. If Gmail still rejects it, simplify the message
or share the PDF through Google Drive.

## System updates and recovery

Run `arch-update` from your regular desktop account before routine upgrades.
It points to Arch News and waits for you to confirm that you reviewed it, saves
the explicit and foreign package lists plus an `/etc` archive, then runs the
full `yay -Syu` upgrade. It keeps the five most recent update records. Do not
run partial upgrades such as `pacman -Sy package`; Arch supports full system
upgrades, not a mix of current and stale packages. No unattended package
updater is enabled. Follow Arch's [system maintenance guidance] and
[partial-upgrade policy] when resolving package prompts or upgrade issues.

After setup, an ALPM hook creates a Timeshift snapshot before each pacman
package transaction. If that snapshot fails, pacman cancels the transaction.
A daily pruning timer removes snapshots older than 14 days while preserving
the four newest overall. The timer runs daily at 03:30; preview cleanup with
`~/.config/larbs/timeshift-prune --dry-run`. A post-transaction hook keeps
archives for each package. The maintained `linux-lts` kernel is included in
GRUB as a boot fallback. Review `.pacnew` files after upgrades and reboot
after a kernel update.

If a new kernel fails, choose the LTS entry from GRUB. To roll back a package
transaction from a bootable system, inspect snapshots and start the guided
restore:

```sh
sudo timeshift --list
sudo timeshift --restore
```

These snapshots live on the same disk as Arch, so they help recover from a bad
update but do not replace an external backup or an Arch recovery USB. Timeshift
backs up system files and settings; it excludes `/home` by default, so personal
files and user dotfiles need their own backup.

[system maintenance guidance]: https://wiki.archlinux.org/title/System_maintenance
[partial-upgrade policy]: https://wiki.archlinux.org/title/Partial_upgrade

## Keyboard shortcuts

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
| `Super+w` or `Super+b` | Launch Glide Browser |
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
| `Super+Shift+w` | Open `wlctl`, the Vim-keyed NetworkManager TUI (`j`/`k` to move) |
| `Ctrl+Shift+h` | Open or hide clipboard history |
| `Super+Ctrl+b` | Open the Bluetooth menu |
| `Super+Ctrl+Shift+b` | Show Bluetooth connection status |
| `Super+F2` | Search YouTube with dmenu and play the selected result in `mpv` |
| `Super+Shift+F2` | Open recent precipitation radar in `mpv` |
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

## Clipboard history

Press `Ctrl+Shift+H` to show the clipboard overlay. It opens in Vim navigation:
`j`/`k`, `gg`, `G`, and `Ctrl+d`/`Ctrl+u` move through history. Press `i`
to enter insert mode and search the full saved history. Arrow keys select results;
`Ctrl+h`/`Ctrl+k` move to the previous result and `Ctrl+j`/`Ctrl+l` move to the
next while keeping the search field focused, so you can continue typing without
reaching for the mouse.
`Ctrl+Space` toggles modes. `Enter` restores the selection to the focused
application and `Esc` closes the overlay. It also closes when focus
moves to another application or a dwm shortcut is used, including a workspace
switch. Text is restored through the UTF-8 clipboard target; images use PNG.
The history database is stored under
`$XDG_CACHE_HOME/clipboard/` (normally `~/.cache/clipboard/`).

The overlay creates 160-pixel-wide image previews without blocking search and
retains the original PNG for restore. It loads entries in pages of 50, starts
loading the next page with about 20 entries left, and preserves the visible row,
its position in the viewport, and the selection while appending results. Capture
is capped at 32 MiB per item. Duplicate content updates its copy count and
recency instead of creating another row; the picker shows that count and lists
the most recently copied entries first when the search field is empty. Search
results put the most frequently copied matching entries first, then rank by exact phrases, token
matches, prefixes, and typo tolerant fuzzy matches. Accents are ignored while
matching. New input cancels stale page requests so results from an earlier
query cannot replace the current search. Search normalizes clipboard text once
per picker-daemon session and caches fuzzy tokens for the active history,
avoiding a full UTF-8 normalization pass on every keystroke. Existing results
stay visible while the next query runs; result rows are added in small batches
so GTK can process typing and navigation between batches.

## File selection and `lf`

The portal configuration sends the `FileChooser` interface to the terminal
chooser while leaving other portal interfaces on GTK. The file chooser opens
`lf` inside a floating `st` window, so uploads and downloads stay in the
current X session. Glide enables the XDG file-picker preference. On
OpenRC, bootstrap builds the small chooser backend against `libelogind` and
installs a user D-Bus activation entry, avoiding the AUR binary's unavailable
`libsystemd.so.0` dependency. On systemd, the packaged AUR backend is used.

`lf` opens sorted by most recently modified, with timestamps shown. Useful
sort shortcuts are `s` then `t` for modification time, `s` then
`b` for file birth time where supported, and `z` then `r` to reverse the sort
order. Filename icons use Font Awesome solid glyphs in one muted color. The
`lfub` launcher uses Ueberzug++ to render images, PDF first pages, and video
thumbnails as pixel overlays in X11, avoiding the soft character-art look.
Chafa remains the fallback outside X11, and text previews use `bat`. The
`file.desktop` entry and the portal file chooser both launch `lfub` so they use
the same preview path.

File actions use uppercase shortcuts: `D` deletes the current or selected
files after confirmation, `M` marks them to move, `C` copies them, and `R`
renames the current file. After `M` or `C`, navigate to the destination and
press `p` to complete the move or copy. Use `Space` to select multiple files.

`Super+R` opens LF in a dedicated terminal. Pressing Enter opens PDFs in
Zathura, images in nsxiv, and audio/video in MPV. When started from LF, dwm
detects LF in the viewer process ancestry, hides the originating terminal, and
restores it when the viewer closes. Zathura launched from Neovim or elsewhere
remains a separate window. Text files open in Neovim inside LF.

Modern Word `.docx` files get a text preview through Docxy's Markdown export.
The converted preview is cached by file metadata, so revisiting a document is
fast. Open a document with `docxy file.docx` to edit it; Vim mode is enabled by
the default launcher. The lf preview shows document text, not Word's page layout.

## File compression

Run `compress path/to/file` and press Tab for supported file completion. The
command writes a sibling copy such as `photo_compressed.jpg` and never changes
the source. It supports PNG, JPEG, and PDF. Without a size target, compression
is lossless: PNG metadata is retained, JPEG image data and markers are
preserved, and qpdf rewrites PDF streams and objects without downsampling
embedded images.

Use `--size` to request a hard maximum output size:

```sh
compress --size 2MB photo.jpg
compress --size 2MiB document.pdf
compress -s 750KB image.png
```

The units are case-insensitive. `KB`/`MB`/`GB` are decimal units, while
`KiB`/`MiB`/`GiB` are binary units; for example, `2Mb` is accepted as 2 MB
(2,000,000 bytes). If lossless compression cannot meet the limit, the command
uses format-specific lossy encoding and searches for the highest quality
setting it finds that stays within the cap. It creates no output if it cannot
meet the requested size. PNG uses pngquant's perceptual palette quantization
at its slowest quality setting, preserves transparency, then runs oxipng;
JPEG uses jpegoptim's target-size mode and quality controls; PDF tries qpdf
image optimization first, then uses Ghostscript's PDF writer to downsample
images if qpdf cannot meet the cap. qpdf recompresses images without changing
their resolution; Ghostscript tests image resolution and JPEG quality settings
to fit the requested size. Animated PNG is supported in lossless mode, but not
with `--size`.

The Ghostscript fallback can alter or drop PDF elements that do not appear on
the page, such as some annotations and hyperlinks. The original remains
untouched; review compressed scans at full size before submitting them. The
[pdfx project](https://github.com/SriPrarabdha/pdfx) uses Ghostscript's standard
`/printer`, `/ebook`, and `/screen` presets. This compress command uses the
same Ghostscript engine directly, alongside qpdf, so it can honor an exact byte
limit without adding a wrapper dependency.

The bootstrap installs `oxipng`, `pngquant`, `jpegoptim`, `qpdf`,
and `ghostscript`. The size and quality controls follow the projects'
[pngquant](https://pngquant.org/), [Oxipng](https://github.com/oxipng/oxipng),
[jpegoptim](https://github.com/tjko/jpegoptim),
[qpdf](https://qpdf.readthedocs.io/en/latest/cli.html), and
[Ghostscript](https://ghostscript.readthedocs.io/en/latest/VectorDevices.html)
documentation.

## Neovim development setup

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

### Complete Neovim shortcut reference

Custom Neovim actions use direct Alt chords such as `Alt+grave`; there is no Space
prefix. Alt is a modifier, so terminal Neovim receives it together with a key.
Vimwiki's built-in mappings use Vim's default backslash leader. The `;`
entries below are command-line abbreviations used after `:` in commands such
as `:edit`, `:split`, and `:vsplit`.

#### LARBS mappings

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

#### Vimagit mappings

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

#### Plugin mappings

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

#### Command-line path abbreviations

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

#### Automatic behavior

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

## Rebuilding after changes

Edit the tracked source under `.local/src/`, then rebuild the relevant
components:

```sh
~/.config/larbs/build-suckless
~/.config/larbs/build-clipboard
~/.config/larbs/build-native-tools
```

The first script rebuilds dwm, dmenu, st, and dwmblocks. The second builds the
C clipboard capture daemon and its dwm trigger. The third builds the NeoMutt
contact query and indexer plus the clipboard image gallery. Restart dwm or log
out and back in after changing window-manager key bindings or X session startup.
Portal and browser settings are in `.config/xdg-desktop-portal/`,
`.config/xdg-desktop-portal-termfilechooser/`, and `.config/glide/`.
`.config/zen/` remains as the source of the migrated preferences and Vimium C
maps; active browser configuration and launching now use Glide.

Run `glues` in a terminal to open the configured Git notebook. Use
`glues-menu` to choose another storage backend.

For hardware checks, boot assumptions, and troubleshooting details, see
`.config/larbs/X210AI-LARBS-RUNBOOK.md`.
