# Desktop features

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
- **Screen and audio recording:** `Super+Print` opens the recording menu for the
  full screen with audio, silent full-screen or selected-area video, audio-only,
  and webcam capture. A compact status-bar indicator shows startup, elapsed
  recording time, and file finalization; `Super+Shift+Print` or `Super+Delete`
  stops and finalizes the current recording. There is no configured live-stream
  command; `Super+F11` is a local camera preview.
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
