# Linux Dotfiles

An Arch Linux and Artix Linux desktop configuration for the X210Ai, built
around X11, dwm, st, dmenu, and dwmblocks. It includes a keyboard-driven Glide
browser, a Neovim development setup, native desktop helpers, and bootstrap and
recovery tools.

## Desktop view

<img src="docs/screenshots/desktop-view.png" alt="X210Ai desktop with dwm status bar and wallpaper" width="100%">

## Screenshots

<p align="center">
  <a href="https://github.com/user-attachments/assets/1c595afd-ae9b-4057-8c69-4203d0d2326a"><img src="https://github.com/user-attachments/assets/1c595afd-ae9b-4057-8c69-4203d0d2326a" alt="Previously uploaded desktop screenshot" width="24%"></a>
  <img src="docs/screenshots/glide-browser.png" alt="Glide displaying a local demo page" width="24%">
  <img src="docs/screenshots/neovim-fzf.png" alt="Neovim with the fzf file picker open" width="24%">
  <img src="docs/screenshots/dmenu.png" alt="dmenu launcher with generic demo entries" width="24%">
</p>

The desktop view is the user-provided capture; the application examples use
synthetic demo content. See the [screenshot notes](docs/screenshots/README.md).

## Highlights

- **Minimal X11 desktop:** dwm, st, dmenu, dwmblocks, keyboard-driven workspaces, and a theme-matched status bar.
- **Glide Browser:** Firefox-based, vim-native navigation with theme-aware tabs, native downloads, extension controls, and lightweight custom workflows.
- **Neovim development:** file navigation, fuzzy finding, on-demand language servers, agent terminals, Git review, and document previews.
- **Torrent search:** Torlink in the terminal, patched to add TorrentGalaxy and a Books tab with Library Genesis, and to leave seeding off.
- **Native utilities:** clipboard history, `lf` file management and previews, terminal email, and system helpers.
- **Arch and Artix support:** bootstrap for the X210Ai with systemd or OpenRC, plus update and recovery tools.

## Programs and tools

The bootstrap installs and configures the following main programs. Some are
started only when requested, so the desktop stays lightweight.

| Area | Programs and tools |
| --- | --- |
| Desktop | `dwm`, `st`, `dmenu`, `dwmblocks`, `ly`, `dunst`, `slock`, `screenkey`, `fastfetch` |
| Browsing | [Glide Browser](docs/glide-browser.md), Chromium, `xdg-desktop-portal-termfilechooser` |
| Files and documents | `lf`, `bat`, `chafa`, `highlight`, `poppler`, `zathura`/MuPDF, Docxy, `qpdf`, Ghostscript |
| Development | Neovim, `fzf`, `clangd`, `rust-analyzer`, TypeScript Language Server, Python LSP, ShellCheck, Tectonic, `git`, GitHub CLI |
| Media | MPV, `yt-dlp`, `ytfzf`, FFmpeg, `ffmpegthumbnailer`, `nsxiv`, `maim`, `tesseract` |
| Audio | PipeWire, WirePlumber, `pulsemixer`, MPD/MPC/Ncmpcpp, Asak recorder, `audiorec` |
| Mail and news | NeoMutt, Mutt Wizard, `isync`, `msmtp`, `pass`, GnuPG, `abook`, Newsboat |
| Network and devices | NetworkManager, Bluetooth, `wlctl`, `simple-mtpfs`, `udisks2`, `ntfs-3g`, `cryptsetup` |
| Productivity | Glues notes, patched Torlink, clipboard history, `calcurse`, `translate-shell`, `oxipng`, `pngquant`, `jpegoptim` |
| Containers and remote support | Podman, Distrobox, the on-demand ROS 2 container, AnyDesk |

The desktop also includes native helpers for clipboard storage and previews,
power actions, brightness, weather, radar, Bluetooth, recording, and system
updates. See the [desktop guide](docs/desktop.md) for workflows and shortcuts,
the [Neovim guide](docs/neovim.md) for coding tools, and the
[mail](docs/mail.md) and [file-management](docs/file-management.md) guides for
those application groups.

## Quick start

The installer targets the X210Ai, an account named `e`, an ext4 root filesystem,
and the EFI System Partition mounted at `/boot/efi`. Read the
[installation guide](docs/installation.md) before running it.

```sh
git clone https://github.com/eqan/linux-dotfiles.git
cd linux-dotfiles
./bootstrap.sh
```

## Guides

The [documentation index](docs/README.md) groups these guides by topic.

| Guide | Contents |
| --- | --- |
| [Installation and bootstrap](docs/installation.md) | Supported systems, setup, browser installation, and boot configuration |
| [Desktop features](docs/desktop.md) | dwm, status bar, power, network, weather, and desktop applications |
| [Glide Browser](docs/glide-browser.md) | Browser workflow, keybindings, downloads, and configuration |
| [Keyboard shortcuts](docs/shortcuts.md) | dwm and desktop-wide shortcut reference |
| [Neovim and coding tools](docs/neovim.md) | LSP, coding agents, previews, terminal sessions, and mappings |
| [Password prompts and terminal email](docs/mail.md) | dmenu/GPG prompts, NeoMutt, setup, and mail workflows |
| [Clipboard history](docs/clipboard-history.md) | Search, navigation, image previews, and restore behavior |
| [File management](docs/file-management.md) | `lf`, previews, terminal file chooser, and compression |
| [System maintenance and recovery](docs/system-maintenance.md) | Updates, Timeshift, recovery, and rebuild commands |
| [Application screenshots](docs/screenshots/README.md) | Anonymous sample screenshots and captions |

For hardware assumptions and troubleshooting, see the
[X210Ai runbook](.config/larbs/X210AI-LARBS-RUNBOOK.md).
