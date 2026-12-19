# Installation and bootstrap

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

## Glide bootstrap and configuration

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

For Glide’s keybindings and day-to-day workflow, see the [Glide browser guide](glide-browser.md).
