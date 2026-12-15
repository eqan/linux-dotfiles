#!/bin/sh
# Install this repository's Arch/X210Ai desktop and dotfiles.
# This is self-contained; it does not download or execute Luke Smith's LARBS.

set -eu

repo_dir=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
home_dir=${HOME:?HOME is not set}

[ "$(uname -s)" = Linux ] || { echo 'This installer targets Linux.' >&2; exit 1; }
command -v pacman >/dev/null 2>&1 || { echo 'Arch pacman is required.' >&2; exit 1; }
[ "$(id -u)" -ne 0 ] || { echo 'Run bootstrap.sh as your desktop user, not as root.' >&2; exit 1; }

# Minimal prerequisites for yay and the repository-owned setup scripts.
sudo pacman -Syu --needed --noconfirm base-devel git github-cli rsync curl neovim python reflector

# Set nearby official repository mirrors before installing the larger desktop
# stack. AUR Git clones continue to use aur.archlinux.org.
sudo "$repo_dir/.config/larbs/configure-mirrors"

if ! command -v yay >/dev/null 2>&1; then
	tmp_dir=$(mktemp -d)
	trap 'rm -rf "$tmp_dir"' EXIT HUP INT TERM
	git clone https://aur.archlinux.org/yay.git "$tmp_dir/yay"
	makepkg --dir "$tmp_dir/yay" -si --noconfirm
	trap - EXIT HUP INT TERM
fi

# Copy the repository's own files. Generated Python bytecode is never deployed.
mkdir -p "$home_dir/.config" "$home_dir/.local"
rsync -a --exclude='__pycache__/' "$repo_dir/.config/" "$home_dir/.config/"
rsync -a --exclude='__pycache__/' "$repo_dir/.local/" "$home_dir/.local/"
cp -a "$repo_dir/.xprofile" "$repo_dir/.zprofile" "$repo_dir/.zshenv" "$home_dir/"

# Keep executable helpers runnable after a fresh clone, even if archive tools
# discarded executable bits.
find "$home_dir/.config/larbs" "$home_dir/.local/bin" -type f ! -path '*/__pycache__/*' -exec chmod 755 {} +
chmod 755 "$home_dir/.config/x210ai/x210ai-power"

# Run the complete repository-owned GUI and userland setup in one pass.
"$home_dir/.config/larbs/bootstrap-x210ai"

# Mutt Wizard and isync use different default names for the same config.
mkdir -p "$home_dir/.config/mbsync"
if [ ! -e "$home_dir/.config/isyncrc" ] && [ ! -L "$home_dir/.config/isyncrc" ]; then
	ln -s mbsync/config "$home_dir/.config/isyncrc"
fi

# Configure the private notes repository only after base GitHub support exists.
"$home_dir/.config/larbs/setup-glues-notes"

echo 'Linux dotfiles and X210Ai desktop installed from this repository.'
echo 'For terminal email setup, run: setup-mutt-wizard'
echo 'For initial mail sync, run: mail-sync'
echo 'After confirming /boot/efi is mounted, configure LY and GRUB with:'
echo "  sudo $home_dir/.config/larbs/install-system-boot"
