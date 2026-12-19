# System maintenance and recovery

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
