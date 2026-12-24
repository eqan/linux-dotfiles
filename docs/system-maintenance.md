# System maintenance and recovery

## Routine updates

Run `arch-update` from your desktop account before routine upgrades. It points
to Arch News and waits for confirmation that you reviewed it. It then saves
the explicit and foreign package lists plus an `/etc` archive, and runs the
full `yay -Syu` upgrade. The five most recent update records are retained.

Do not run partial upgrades such as `pacman -Sy package`. Arch supports full
system upgrades, not a mix of current and stale packages. No unattended
package updater is enabled. Follow Arch's [system maintenance guidance] and
[partial-upgrade policy] when resolving package prompts or upgrade issues.

## Snapshots and recovery

After setup, an ALPM hook creates a Timeshift snapshot before each pacman
transaction. If the snapshot fails, pacman cancels the transaction. A daily
pruning timer removes snapshots older than 14 days while preserving the four
newest overall. It runs at 03:30; preview cleanup with:

```sh
~/.config/larbs/timeshift-prune --dry-run
```

A post-transaction hook keeps package archives. The maintained `linux-lts`
kernel is included in GRUB as a boot fallback. Review `.pacnew` files after
upgrades and reboot after a kernel update.

If a new kernel fails, choose the LTS entry from GRUB. To roll back a package
transaction from a bootable system, inspect the snapshots and start the guided
restore:

```sh
sudo timeshift --list
sudo timeshift --restore
```

Timeshift snapshots stay on the same disk as Arch. They help recover from a
bad update, but do not replace an external backup or Arch recovery USB.
Timeshift backs up system files and settings; `/home` is excluded by default,
so back up personal files and user dotfiles separately.

[system maintenance guidance]: https://wiki.archlinux.org/title/System_maintenance
[partial-upgrade policy]: https://wiki.archlinux.org/title/Partial_upgrade

## Rebuild local components

Edit the tracked source under `.local/src/`, then run the relevant build
script:

| Command | Builds |
| --- | --- |
| `~/.config/larbs/build-suckless` | dwm, dmenu, st, and dwmblocks |
| `~/.config/larbs/build-clipboard` | C clipboard daemon and dwm trigger |
| `~/.config/larbs/build-native-tools` | NeoMutt contact tools and clipboard image gallery |

Restart dwm or log out and back in after changing window-manager bindings or
X session startup.

Portal and browser settings are in `.config/xdg-desktop-portal/`,
`.config/xdg-desktop-portal-termfilechooser/`, and `.config/glide/`.
`.config/zen/` remains as the source of migrated preferences and Vimium C
maps; Glide is the active browser.

Run `glues` in a terminal to open the configured Git notebook. Run
`glues-menu` to choose another storage backend.

For hardware checks, boot assumptions, and troubleshooting, see
`.config/larbs/X210AI-LARBS-RUNBOOK.md`.
