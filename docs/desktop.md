# Desktop features

## Window management and input

### dwm and terminal tools

dwm provides nine workspaces, several tiling layouts, adjustable gaps,
floating windows, fullscreen support, and keyboard-driven window movement.
The locally built dwm, dmenu, st, and dwmblocks sources and configuration
live under `.local/src/`.

st keeps 2,000 lines of scrollback. `Alt+Up` / `Alt+Down` scroll one line;
`Alt+PageUp` / `Alt+PageDown` scroll a screenful. The mouse wheel also scrolls
through history. `Ctrl+Alt+j` / `Ctrl+Alt+k` scroll one line, and
`Alt+Shift+l` opens terminal URLs. `Alt+l` remains available for Neovim's LF
sidebar resizing.

Zsh provides Tab completion with an interactive selection menu and inline
history suggestions. Codex CLI is configured to retain terminal history.

### Shortcut catalog and snippets

`Super+F1` opens the searchable dwm shortcut catalog; `Super+Shift+F1` opens
it in Neovim. `Super+grave` opens the emoji picker, and `Super+Insert` types a
saved snippet. Edit `.local/share/larbs/snippets` with one
`label<TAB>text` entry per line.

## Applications and workflows

### Terminal file selection

Browser upload and download dialogs use `xdg-desktop-portal-termfilechooser`,
which opens `lf` in a floating `st` window. The default `inode/directory`
application also opens `lf` in `st`.

### Glues notes

Glues opens the private `eqan/notes` Git notebook by default. Setup uses
GitHub CLI credentials, clones the notebook to `~/notes` when needed, installs
the prebuilt personal `glues-minimal-terminal-note-taker` binary, removes the
upstream system package, and saves Git settings in `~/.glues/config`.
Existing CSV settings are migrated on first launch. `Super+g` opens the
notebook in `st`; run `glues-menu` to choose another storage backend.

### News and clipboard

`Super+Shift+N` opens Newsboat. The hardware sleep key suspends through the
init-aware `power-action` helper. Bootstrap installs Newsboat for the shortcut.

The clipboard daemon uses XFixes and SQLite to record UTF-8 text and PNG
images. The searchable overlay keeps up to 300 recent, deduplicated entries,
rejects whitespace-only text, and preserves copied newlines and text bytes.
The daemon and picker use the same cache path.

When a copying application releases clipboard ownership, the daemon takes over
the latest saved selection so `Ctrl+V` continues to work. If the selection is
empty at daemon startup, it restores the latest saved item. Image data stays
full-size in history; previews are generated in the background and entries
load in pages of 50.

The picker opens with its search field focused and stays visible across dwm
workspaces. It uses alternating gray rows without entry numbering. The picker
and paste helper are native C binaries using GTK, GdkPixbuf, and SQLite; the
image gallery is native C++ using SQLite. Python and ffmpeg are not started
for clipboard search or image previews. See the [clipboard history guide](clipboard-history.md).

### On-demand applications

AnyDesk remains installed, but its root service is disabled at startup. Run
`anydesk-start` to start the service and open the client; `anydesk-stop` stops
the service.

The `sentinel-ros2-jazzy` Distrobox container stays stopped after use. Run
`ros2box` to enter its shell or `ros2box ros2 topic list` to run a command
directly; entering the container starts it on demand. Run `ros2box stop` when
finished.

## Status bar and connectivity

### Status bar

The status bar uses a dark Gruvbox palette, Roboto Mono, and Font Awesome 7
solid and brand icons. Its groups are evenly spaced, with values for volume
(including while muted), brightness, network, Bluetooth, CPU, memory, battery,
and local time with a CET/CEST label.

Brightness comes from the kernel backlight device. `Fn+Home` / `Fn+End` adjust
it through systemd-logind on systemd or the validated root backlight helper on
OpenRC. Volume controls cap the sink at 100%. Left-click the internet/Wi-Fi
block to open `wlctl`; use `j` / `k` to navigate. Other blocks also have click
actions.

The timezone detector runs once when NetworkManager reports full internet
access. It uses the public IP timezone from ipapi.co, with ipwho.is as a
rate-limit fallback. Bootstrap uses Europe/Paris if detection is unavailable.
A VPN may report its exit location instead of the laptop's physical location.

### Weather and radar

A cached Open-Meteo block shows the temperature for the city detected from
the public IP and refreshes every ten minutes. The NetworkManager internet
detector stores approximate city coordinates; a user-level IP lookup is the
fallback and refreshes its location cache hourly.

Left-click the block or press `Super+Shift+F2` to show the cached RainViewer
loop while fresh radar tiles rebuild in the background. Cold downloads run
concurrently, and the rendered OpenStreetMap backdrop is cached for seven
days. MPV loops the map animation in a small floating window without its user
config, on-screen controls, or OSD.

Radar echoes use green, yellow, orange, and red intensity bands, with a compact
legend and source credit at the map edge. Right-click shows current conditions
and the day's high/low; middle-click refreshes location and weather data.
Paris is the offline fallback, and a VPN may resolve to its exit location.
Radar playback is on demand.

### Bluetooth and audio

A dmenu Bluetooth controller powers the adapter, scans, pairs, trusts, and
connects devices. A user service retries trusted devices periodically.

PipeWire provides audio. Hardware media keys and dwm shortcuts control volume
and MPD playback. MPD no longer starts with dwm; run `mpd-start` and
`mpd-stop` when you want the music daemon.

## Power, cameras, and recording

### Power controls

On systemd, power-profiles-daemon selects `power-saver` on battery and
`balanced` on AC through a user service. On OpenRC, the session watcher writes
Intel EPP through a narrow validated helper because Arch's PPD D-Bus
activation expects systemd.

Both paths switch the 2560×1600 panel to 60 Hz on battery and 165 Hz on AC.
When the power source changes, brightness switches to 60% on battery and 90%
on AC. Status-bar polling is reduced for slowly changing values, and brightness
refreshes on its status signal. NetworkManager enables Wi-Fi power saving by
default. Glide uses Intel's `iHD` VA-API driver for hardware video decoding
when `intel-media-driver` is installed.

Gammastep is off by default and controlled manually. Press `Super+Shift+F11`
to toggle the warm filter or click the moon status block to choose Night or
Off. In a terminal, use `nightlight night`, `nightlight off`, or
`nightlight toggle`. The package needs no tray or GTK indicator.

The `reboot`, `poweroff`, and `suspend` commands in `~/.local/bin` call the
init-aware power helper. dmenu command search does not expand interactive
shell aliases.

### Cameras and video

`Super+F11` opens a low-latency 3840×2160, 30 fps MPV camera view.
`Super+Shift+C` toggles a floating 640×360 bottom-right preview that stays
visible across workspaces. Both prefer the Insta360 Link 2C, then select any
external UVC camera, with a `/dev/video*` fallback.
`Super+Ctrl+F11` toggles the Link 2C's horizontal mirror in the camera itself,
so the changed orientation is sent to Teams and other camera apps. The command
`cam-mirror toggle|on|off|status` is also available. It uses Insta360's UVC SDK only
when called and does not run a virtual-camera or video-filter process.

MPV is the default handler for the video MIME types in its desktop entry. Its
FFmpeg decoder covers common local formats. DRM-protected streams and unusual
codecs may need other support.

### Screen and audio recording

`Super+Print` opens the recording menu. It offers full-screen video with the
default microphone, silent full-screen or selected-area video, microphone-only
audio, and webcam capture. Recordings go in `~/recordings`. A compact
status-bar indicator shows startup, elapsed time, and finalization. Press
`Super+Shift+Print` or `Super+Delete` to stop and finalize. There is no
configured live-stream command; `Super+F11` is a local camera preview.

Microphone capture stays raw while recording: PipeWire does not run a
noise-suppression or automatic-gain filter by default. After Asak or a
microphone `dmenurecord` capture finishes, `audio-postprocess` writes a
separate `-processed` copy and leaves the raw take intact. It applies a
75 Hz rumble cut, light adaptive denoising, a fixed 3 dB level lift, and a
peak limiter. Silent video and webcam-only recordings are not audio-processed.
For an existing audio or video file, run `audio-postprocess FILE` manually.

For audio-only terminal recordings, run `audiorec` in a terminal. It opens
Asak's recording interface, where you can choose the input device, sample
rate, and bit depth before recording:

```sh
audiorec
```

The live input meter lets you check the selected microphone before recording.
The five-second waveform and per-channel peak meter update during recording.
Press `Space` to pause or resume, `Enter` to save, or `Esc` to discard. Asak
saves a timestamped raw WAV in `~/recordings`; after Asak exits, its launcher
creates a `-processed.wav` beside the raw take. The bootstrap installs the
checksum-pinned x86_64 release binary in `~/.local/bin/asak`.

The ALSA settings in `~/.config/alsa/asoundrc` hide the null device, route
Asak through `PipeWire Sound Server`, and request 48 kHz for PipeWire streams.
Asak's built-in 24-bit WAV setting remains the default. The `asak` and
`audiorec` shell commands use the default PipeWire microphone directly; live
noise suppression and automatic gain control stay off.
With the Jabra connected, WirePlumber's saved HFP profile and PipeWire default
routes send playback and microphone capture through the headset. Bluetooth
HFP microphone bandwidth is lower than a wired or USB mic, so a 48 kHz WAV
does not restore detail the headset's Bluetooth mic does not capture.

## Display, fonts, and login

### Display and script support

X11 uses the native 2560×1600 panel mode, 186 DPI, Roboto fonts, and the
modesetting driver. The session stays uncomposited.

`noto-fonts` provides Noto Nastaliq Urdu, Noto Sans Arabic, and Noto Naskh
Arabic. Fontconfig uses Roboto for Latin text and adds Nastaliq/Naskh as
generic Arabic-script fallbacks, including in apps that do not tag text as
Urdu. Explicit font-family requests remain selectable. Both bootstrap scripts
install the package and copy the fontconfig preference.

### Ly login screen

Bootstrap uses upstream Ly 1.5.0 because the packaged Ly 1.4.1 does not
implement the corner layout used by this theme. It prefers a SHA-256-pinned
x86_64 binary from the repo's `ly-v1.5.0` release; if unavailable, it builds
the pinned source release. The binary lives under `/usr/local/lib/larbs/ly/`
and is selected with a systemd drop-in or an OpenRC tty1 service. The package's
own binary remains intact.

Ly uses a stock 16×32 Terminus console font, an inset bottom status rail, a
separate top-right clock, and no enlarged stippled clock. The centered login
panel has wider padding and short uppercase labels. Clock, brightness, and
battery share the top-right status line; power, password, and brightness
shortcuts sit along the bottom.

The console uses indexed colors because true-color animation is unreliable.
The UI keeps its Gruvbox-blue background, border, error, and text colors. The
artwork uses a restrained blue-black, plum, copper, amber, cream, and ivory
palette so its shadows blend into the background. The converter maps an
unsupported dark-shade glyph to the font's medium-shade glyph.

The compact X210Ai title stays in place. The top line shows the clock,
brightness, and battery; `F1`, `F2`, `F7`, `F5`, and `F6` actions share a
compact bottom row. A small black-hole animation sits at bottom-right with a
four-cell inset. Ly's pre-UI hook detects `/dev/ttyN` directly when setting
the console palette because `TERM` may be unset.

Bootstrap backs up and applies the Ly settings. Rerun
`sudo ~/.config/larbs/install-ly-upstream` to reapply them. Use
`sudo ~/.config/larbs/set-console-font` to apply the stock console font
without changing GRUB. Running
`sudo ~/.config/larbs/install-ly-upstream --restart` returns to Ly immediately
and ends the graphical session.

### OpenRC and Artix boot details

On OpenRC, Ly owns tty1; startup messages remain visible and are also logged
to `/var/log/rc.log`. Independent services start in parallel. The unused
network-mount service is skipped when `/etc/fstab` has no network shares.

The OpenRC GRUB setup defaults to the regular kernel with a visible
three-second menu. Both regular and LTS entries start OpenRC. Generated
systemd Linux entries are disabled, while Windows detection remains enabled.
`sudo ~/.config/larbs/configure-openrc-default-boot` saves a full rollback
snapshot and prints its restore command.

Artix uses its native OpenRC service packages and Artix GRUB titles.
`sudo ~/.config/larbs/cleanup-artix-openrc-leftovers` removes the unused
systemd-only zram generator and confirmed orphan packages, then moves stale
`/etc/systemd` unit configuration into a dated backup. It keeps
`artix-archlinux-support`, which Chromium needs for Arch-package compatibility,
retains `cryptsetup` and Meson, and leaves `/etc/containers/systemd` untouched.
