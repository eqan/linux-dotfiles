# X210Ai desktop installation runbook

This runbook describes the machine-specific setup for
`eqan/linux-dotfiles`. The repository owns its bootstrap, dotfiles, desktop
scripts, and suckless source trees. It does not fetch or execute Luke Smith's
LARBS installer; LARBS is the configuration lineage only.

The fresh-install bootstrap supports Arch Linux with systemd or Artix Linux
with OpenRC on the X210Ai, desktop account `e`, an ext4 root filesystem, and an
EFI System Partition mounted at `/boot/efi`. It does not convert an existing
installation; migration tools below remain separate utilities.

## Fresh installation

Run the bootstrap as the desktop user:

```sh
git clone https://github.com/eqan/linux-dotfiles.git
cd linux-dotfiles
./bootstrap.sh
```

It installs the full desktop package set and selected AUR applications, copies
the repository's configuration and helpers, and builds dwm, dmenu, st,
dwmblocks, and the native C clipboard. It also installs Glide from its
checksum-pinned upstream release as the default browser, document preview
support, and the local Glues binary. AnyDesk and MPD remain installed for
on-demand use and are disabled at startup.

The installer configures system services and the X210Ai recovery path. The
root-owned login and boot changes remain a separate step. After confirming
that `/boot/efi` is mounted, run:

```sh
sudo ~/.config/larbs/install-system-boot
~/.config/larbs/preflight-x210ai
```

The preflight is read-only. Resolve any warnings before rebooting.

## Graphics and high DPI

Use the kernel `modesetting` Xorg driver on this X210Ai. The legacy
`xf86-video-intel` driver caused rendering allocation failures and gray or
blank X sessions on this installation. The bootstrap does not install that
driver.

The panel is native `2560x1600` at 165 Hz. Keep the native mode and use
`Xft.dpi: 186` in `~/.config/x11/xresources`. Rebuild the local copies of
dwm, dmenu, st, and dwmblocks after changing their source `config.h` files:

```sh
~/.config/larbs/build-suckless
```

The desktop remains uncomposited because compositing previously caused Intel
Xorg rendering failures on this machine.

## Boot and login

Bootstrap applies the stock 16×32 Terminus console font and a Ly palette that
preserves the Gruvbox-blue UI colors while quantizing the black-hole animation
to a restrained blue-black, plum, copper, amber, cream, and ivory range. The
login panel has wider padding, concise uppercase labels, and is centered. Ly's
clock, brightness, and battery share the top-right line. Power, password, and
brightness shortcuts share one compact row at the bottom. The oversized
stippled clock is disabled. Ly
uses indexed colors, and a 16-color animation sits at the lower right with a
four-cell right inset. The status rail shows battery and brightness, and the
corner menu shows power, reboot, and password shortcuts. The root-owned
installer uses upstream Ly 1.5.0 for its corner layout, preferring the pinned
binary from this repository's `ly-v1.5.0` release and falling back to a local
source build if that asset is unavailable. It configures Ly on tty1,
installs the dwm X session, sets the Terminus console font, enables
Windows detection, and regenerates GRUB:

```sh
sudo ~/.config/larbs/install-system-boot
```

To repair only the missing GRUB menu without reinstalling the EFI loader or
reconfiguring Ly, run:

```sh
sudo ~/.config/larbs/configure-grub-menu
```

This backs up `/etc/default/grub` and the generated config, keeps the selected
default entry, and validates the new file before installing it. It uses a
3-second menu timeout under OpenRC and 10 seconds under systemd. Run the
preflight after it to confirm the timeout settings.

## Optional legacy migration utility: Arch/OpenRC to Artix/OpenRC

This conversion is for an existing Arch/OpenRC installation only. The fresh
installer never runs it. To use the utility manually, connect AC power, switch
to a local text console with `Ctrl+Alt+F3`, and run:

```sh
sudo /home/e/linux-dotfiles/.config/larbs/migrate-arch-to-artix
```

The script snapshots the system, backs up package/configuration state, verifies
the Artix signing key, downloads the replacement packages, and converts the
installed base to Artix packages where available. It removes systemd packages,
32-bit systemd libraries when present, systemd-only D-Bus unit packages, the
Arch mirrorlist package, and the legacy Arch OpenRC service bundle. Artix owns
`/etc/rc.conf`, `/etc/init.d`, and `/etc/runlevels`. Artix package variants
provide the services for D-Bus, NetworkManager, BlueZ, Cronie, elogind, and Ly.

The package configuration keeps Arch `[extra]` as a fallback for applications
without an Artix package. Artix repositories take precedence for packages they
share. Artix `[universe]` supplies `artix-archlinux-support`, which provides
dependency compatibility for selected Arch/AUR applications; it does not run
systemd. Reflector ranks the separate Arch compatibility mirrors near France.

The migration keeps the normal and LTS kernels, Windows GRUB detection, and
stable OpenRC entry IDs while changing the displayed titles to Artix. It also
bridges OpenRC runtime paths to Artix's package paths and removes the
unsupported systemd-boot splash option from mkinitcpio presets.

If package conversion completed but a later setup step failed, use the saved
backup with `--finish BACKUP_DIRECTORY`; this skips package transactions. Use
`--resume BACKUP_DIRECTORY` only when the package stage itself failed. Do not
reboot until the script finishes successfully. Then check `rc-status --all` and
run the read-only
`~/.config/larbs/preflight-x210ai` before rebooting.

The fresh bootstrap selects only Arch/systemd or Artix/OpenRC. Under
Artix/OpenRC, Ly owns tty1 and tty2 remains the recovery console. PipeWire and
WirePlumber start with the graphical session and stop when dwm exits.
Brightness and Intel EPP use the native helper. Fastfetch reports Artix and the
`Artix Linux - OpenRC` profile, along with the detected Intel AI Boost NPU when
`/sys/class/accel/accel0` is present. OpenRC startup messages remain visible,
with `rc_logger` retaining a copy in `/var/log/rc.log`.

Bootstrap installs Reflector and ranks recently synced HTTPS Arch mirrors from
France and nearby countries before it builds AUR packages. This speeds pacman
downloads, including AUR build dependencies. yay's AUR RPC and Git URL remain
the official `https://aur.archlinux.org` endpoint; there are no official
geographically selectable AUR mirrors. The script keeps official global CDN
package mirrors as fallbacks.

It backs up files it changes under `/var/backups/larbs-x210ai/`. Mount the
FAT32 EFI System Partition at `/boot/efi`; do not put `/boot` on it because
this machine does not have enough EFI space for Arch kernels and initramfs.
The personal GRUB wallpaper is optional and is skipped when absent from a clean
clone. Without that file the installer leaves GRUB's current background
setting alone.

To apply only the stock 16×32 LY console font without
changing bootloader settings, run:

```sh
sudo ~/.config/larbs/set-console-font
```

After bootstrap, log out and back in so graphical applications inherit the
session D-Bus and runtime directory. Restart dwm or log in again to activate
changed keybindings. `Super+R` opens LF in a dedicated terminal. LF opens PDFs,
images, and media synchronously in Zathura, nsxiv, and MPV. dwm detects LF in
the viewer process ancestry, hides the originating terminal, and restores it
when the viewer closes. Zathura opened elsewhere remains a separate window.

The termfilechooser portal handles browser upload and download dialogs by
opening LF in a floating st window. On OpenRC, bootstrap builds this small
backend against `libelogind` and activates it from the user's D-Bus service
directory, avoiding the AUR binary's `libsystemd.so.0` dependency. On systemd,
the AUR backend is installed. Directory-open requests use the `file.desktop`
handler. Glide is the configured default browser and is installed under
`~/.local/opt/glide-browser/`. Bootstrap removes the Zen package and its stale
launchers while preserving existing Zen profile data in `~/.config/zen/`.
## System updates and recovery

Use `arch-update` from the regular account for routine updates. It pauses for
an Arch News review, records the installed package selections and `/etc`, then
runs `yay -Syu` so official and AUR packages are upgraded together. Always use
a full upgrade; partial upgrades (`pacman -Sy package`) are unsupported. No
unattended package updater is enabled. See the ArchWiki's [maintenance]
instructions and [partial-upgrade policy].

After setup, the pacman pre-transaction hook creates a Timeshift rsync snapshot
and cancels the transaction if the snapshot cannot be made. A daily pruning
timer removes snapshots older than 14 days while preserving the four newest
overall. The timer runs daily at 03:30. Preview cleanup with
`~/.config/larbs/timeshift-prune --dry-run`. A post-transaction hook keeps the
three newest package archives in the cache, and GRUB offers `linux-lts` as a
fallback kernel. After upgrading,
inspect `.pacnew` files and reboot after kernel updates.

For a bad kernel, select the LTS kernel in GRUB. To restore a previous system
snapshot, use `sudo timeshift --list` and `sudo timeshift --restore` from a
bootable system. Snapshots are stored on the internal ext4 disk, so they protect
against package regressions but not disk failure; keep an external backup and
an Arch recovery USB. Timeshift excludes `/home` by default, so back up personal
files and user dotfiles separately.

[maintenance]: https://wiki.archlinux.org/title/System_maintenance
[partial-upgrade policy]: https://wiki.archlinux.org/title/Partial_upgrade

If starting X manually during recovery, log in directly at the tty as `e`.
Do not use `su - e` from a root tty: it does not transfer the active console
session to the desktop account.

## Known application policy

Keep the X session uncomposited on this machine. The Intel rendering failure
was aggravated by the compositor. Glide is the active browser and uses a
checksum-pinned upstream tarball to avoid the AUR package's systemd dependency
on Artix/OpenRC.

The final configuration is intended to be committed from the home directory,
including `.config/larbs`, `.config/x11`, `.config/glide`, the retained Zen
profile source in `.config/zen`, `.config/systemd/user`,
the OpenRC service templates, `.local/src/dwm`, `.local/src/dmenu`, `.local/src/st`,
and `.local/src/dwmblocks`.

## Bluetooth

The Bluetooth status block is configured in
`.local/src/dwmblocks/config.h` and runs `.local/bin/statusbar/sb-bluetooth`.
Left-clicking the Bluetooth icon opens the dmenu controller at
`.local/bin/btmenu`; it can power the adapter, scan, and connect or disconnect
known devices. The block remains visible when Bluetooth is powered off so the
menu can be used to turn it on.

The dwm shortcuts are `Mod+Ctrl+B` to open the Bluetooth menu and
`Mod+Ctrl+Shift+B` to show connected-device and audio-output status. Scanned
devices use a submenu so a new device can be paired before it is connected.

## Shortcuts and clipboard

`Mod+F1` opens the searchable shortcut catalog at
`.local/share/larbs/shortcuts`; `Mod+Shift+F1` opens that same plain-text file
in Neovim so the key list can be edited or transferred to another setup.
The former guide/tutorial bindings have been replaced by this catalog.

The custom clipboard uses an event-driven C/XFixes backend with SQLite storage,
modeled after Ditto and clipmenu. Use `Ctrl+Shift+H` for the searchable overlay.
It opens in Vim navigation: use `j`/`k`, `gg`, `G`, and `Ctrl+d`/`Ctrl+u`.
Press `i` to search; `Ctrl+Space` toggles modes. The picker closes when focus
leaves it or a dwm shortcut is used.
Enter restores the selected item to the focused application; Escape closes the
picker. It keeps up to 300 deduplicated entries while preserving MIME types.

On systemd, enable Bluetooth with:

```sh
sudo pacman -S bluez bluez-utils
sudo systemctl enable --now bluetooth.service
```

On OpenRC, bootstrap enables Bluetooth with `rc-update`; inspect it using
`rc-service bluetooth status` or `rc-status --all`.

Trusted paired Bluetooth devices are reconnected by the X-session helper. Pair
and trust a device once from the Bluetooth menu; it retries periodically while
dwm is running.

After restoring the dotfiles, rebuild the suckless programs with
`~/.config/larbs/build-suckless`, then restart dwm or log in again.

## External 4K camera

`Mod+F11` opens `.local/bin/camview`, a low-latency full-size viewer for the
external UVC camera. `Mod+Shift+C` toggles `.local/bin/camview-box`, a 640x360
floating preview at the bottom-right that stays visible across workspaces;
press the shortcut again to close it. The 3840x2160 MJPEG feed is scaled to fit
the compact overlay.

Both launchers prefer an Insta360 Link 2C when detected, then select a UVC
camera, and finally fall back to the first `/dev/video*` node. This supports
external cameras that enumerate at a different node number and does not assume
the X210Ai has a built-in camera. The `` bar icon appears when a UVC camera is
available; clicking it opens the full viewer.

Insta360-specific HDR, AI framing/tracking, gesture control, and Virtual
Camera effects require the Insta360 Link Controller; Insta360 does not provide
an official Linux version of that controller. Basic video and camera controls
remain available through UVC on Linux.
