# Installation and bootstrap

This repository includes its own Arch/X210Ai installer, desktop configuration,
helper scripts, and suckless source trees. It does not fetch or run Luke
Smith's LARBS installer or follow changes in his repository.

## Supported setup

The fresh-install bootstrap targets:

- X210Ai hardware running Arch Linux with systemd or Artix Linux with OpenRC.
- A desktop account named `e`.
- An ext4 root filesystem.
- The EFI System Partition mounted at `/boot/efi`.

The bootstrap does not convert an existing Arch installation to Artix. An
optional `.config/larbs/migrate-arch-to-artix` utility is available for
existing systems; read its instructions in the installation runbook first.

## Install the desktop

Clone the repository and run the user-level bootstrap:

```sh
git clone https://github.com/eqan/linux-dotfiles.git
cd linux-dotfiles
./bootstrap.sh
```

Bootstrap installs the packages and applications used by the desktop, copies
the repository's files, installs the document and Glide helpers, and removes
the Zen package while preserving its profile data. It builds dwm, dmenu, st,
dwmblocks, and the native clipboard programs. AnyDesk remains installed but
disabled at startup.

The private Glues notes repository is configured when GitHub CLI is already
authenticated. Otherwise, run `gh auth login`, then rerun
`~/.config/larbs/setup-glues-notes`.

## Glide installation and configuration

Bootstrap runs `~/.config/larbs/install-glide`. The helper installs the
checksum-verified official Glide `0.1.67a` release for x86_64 or aarch64 under
`~/.local/opt/glide-browser/0.1.67a/`. It installs desktop icons and makes
Glide the default for web and HTML links. It removes stale Zen launchers and
associations while retaining Zen profile data.

Rerun the helper to reapply the default-browser associations:

```sh
~/.config/larbs/install-glide
```

Launch Glide with `glide` or `glide-browser-optimized`. The optimized launcher
sets the desktop D-Bus and XDG portal environment and selects Intel's `iHD`
VA-API driver. User settings live in `~/.config/glide/glide.ts`; the stylesheet
is `~/.config/glide/zen-theme.css`. Press `Alt+c` in Glide to edit the config,
then run `:config_reload` or restart the browser to apply changes.

See Glide's [configuration guide](https://glide-browser.app/config) and
[keymap reference](https://glide-browser.app/keys). The in-memory HTTP cache
is capped at 32 MiB. The 512 MiB disk cache, hardware acceleration, and tab
unloading under system memory pressure stay enabled.

## Torlink

Bootstrap runs `~/.config/larbs/install-torlink`, which installs
`webtorrent-cli`, then builds a pinned Torlink release with three local patches:
TorrentGalaxy search in the Games, Movies, TV, and Anime tabs; a Books tab with
Library Genesis, The Pirate Bay, and TorrentGalaxy; and no automatic seeding.
Launch it with `torlnk`. Rerun the helper to reapply the package:

```sh
~/.config/larbs/install-torlink
```

The package version has an epoch, so `yay -Syu` keeps it instead of installing
the unpatched AUR build. Upstream updates are therefore manual; see the
[recipe notes](../.config/larbs/torlink/README.md).

## Boot configuration

After confirming `/boot/efi` is mounted, configure the login session and GRUB.
Then run the read-only preflight and reboot:

```sh
sudo ~/.config/larbs/install-system-boot
~/.config/larbs/preflight-x210ai
sudo reboot
```

The root-owned boot step stays separate because it writes system boot files.
The personal GRUB wallpaper is optional and is not redistributed; without it,
the installer leaves GRUB's existing background setting unchanged.

To repair only the visible GRUB menu, run
`sudo ~/.config/larbs/configure-grub-menu`. It backs up current defaults,
keeps the selected entry, and validates a temporary GRUB config before
replacing the current one. It uses a lower, 16:10-friendly graphics mode and
a three-second timeout under OpenRC or ten seconds under systemd.

On OpenRC, `configure-openrc-default-boot` restores or verifies the
OpenRC-only menu.

## Init systems and services

Artix uses its native `dbus-openrc`, `networkmanager-openrc`, `bluez-openrc`,
`cronie-openrc`, `elogind-openrc`, and `ly-openrc` services. Ly owns tty1 and
tty2 remains a recovery console. PipeWire and the AC/battery watcher run in
the graphical session and stop with dwm.

OpenRC uses native Intel EPP and backlight helpers. `power-profiles-daemon` is
installed only on systemd. AnyDesk remains installed but stopped and disabled
until `anydesk-start` is run.

The bootstrap installs upstream Ly 1.5.0 because the packaged Ly 1.4.1 does
not implement the corner layout used by this theme. It prefers a SHA-256-pinned
release binary and builds from the pinned source if that asset is unavailable.
Its detailed layout and recovery procedure are in the [desktop guide](desktop.md)
and installation runbook.

## Package mirrors and console font

Bootstrap installs Reflector and ranks HTTPS Arch package mirrors from France
and nearby countries before building AUR packages. This affects pacman
downloads used by yay. AUR build metadata and package Git repositories still
use yay's canonical `https://aur.archlinux.org` endpoint; AUR is not a set of
geographically selectable official mirrors. The setup does not redirect
PKGBUILD fetches through an unofficial third party.

See Arch's [mirror status](https://archlinux.org/mirrors/status/) and
[Reflector documentation](https://wiki.archlinux.org/title/Reflector).

Apply only the 16×32 LY console font and matching shade bitmap, without
changing GRUB, with:

```sh
sudo ~/.config/larbs/set-console-font
```

## More documentation

Setup details and recovery notes are in
`.config/larbs/X210AI-LARBS-RUNBOOK.md`. For Glide keybindings and daily use,
see the [Glide Browser guide](glide-browser.md).
