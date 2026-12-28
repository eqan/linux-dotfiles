#!/bin/sh
# Fresh-install bootstrap: Arch Linux with systemd or Artix Linux with OpenRC.
# This is self-contained; it does not download or execute Luke Smith's LARBS.

set -eu

repo_dir=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
home_dir=${HOME:?HOME is not set}

[ "$(uname -s)" = Linux ] || { echo 'This installer targets Linux.' >&2; exit 1; }
command -v pacman >/dev/null 2>&1 || { echo 'Arch pacman is required.' >&2; exit 1; }
[ "$(id -u)" -ne 0 ] || { echo 'Run bootstrap.sh as your desktop user, not as root.' >&2; exit 1; }
distro_id=$(awk -F= '$1=="ID" {gsub(/"/,"",$2); print $2}' /etc/os-release)
pid1=$(ps -p 1 -o comm= | tr -d '[:space:]')
case "$distro_id:$pid1" in
	arch:systemd) ;;
	artix:openrc-init)
		if ! grep -Eq '^[[:space:]]*\[universe\][[:space:]]*$' /etc/pacman.conf; then
			if grep -Eq '^[[:space:]]*\[extra\][[:space:]]*$' /etc/pacman.conf; then
				sudo sed -i '/^[[:space:]]*\[extra\][[:space:]]*$/i\
[universe]\
Server = https://universe.artixlinux.org/$arch\
' /etc/pacman.conf
			else
				printf '\n[universe]\nServer = https://universe.artixlinux.org/$arch\n' |
					sudo tee -a /etc/pacman.conf >/dev/null
			fi
		fi
		sudo pacman -Syu --needed artix-keyring artix-mirrorlist \
			archlinux-keyring archlinux-mirrorlist artix-archlinux-support
		if ! grep -Eq '^[[:space:]]*\[extra\][[:space:]]*$' /etc/pacman.conf; then
			printf '\n[extra]\nInclude = /etc/pacman.d/mirrorlist-arch\n' |
				sudo tee -a /etc/pacman.conf >/dev/null
		fi
		sudo pacman-key --populate archlinux
		# The next package transaction performs a full upgrade and refreshes
		# these newly enabled repositories without a partial database sync.
		if pacman -Qq | grep -q '^lib32-'; then
			if ! grep -Eq '^[[:space:]]*\[lib32\][[:space:]]*$' /etc/pacman.conf; then
				if grep -Eq '^[[:space:]]*\[extra\][[:space:]]*$' /etc/pacman.conf; then
					sudo sed -i '/^[[:space:]]*\[extra\][[:space:]]*$/i\
[lib32]\
Include = /etc/pacman.d/mirrorlist-artix\
' /etc/pacman.conf
				else
					printf '\n[lib32]\nInclude = /etc/pacman.d/mirrorlist-artix\n' |
						sudo tee -a /etc/pacman.conf >/dev/null
				fi
			fi
			if ! grep -Eq '^[[:space:]]*\[multilib\][[:space:]]*$' /etc/pacman.conf; then
				printf '\n[multilib]\nInclude = /etc/pacman.d/mirrorlist-arch\n' |
					sudo tee -a /etc/pacman.conf >/dev/null
			fi
			sudo pacman -Syu --needed lib32-artix-archlinux-support
		fi
		;;
	*) echo "Fresh installs require Arch/systemd or Artix/OpenRC; this bootstrap does not migrate an existing installation." >&2; exit 1 ;;
esac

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

# Record this clone's GitHub slug so Torlink can fetch the package built by CI.
origin_url=$(git -C "$repo_dir" remote get-url origin 2>/dev/null || true)
release_repo=
case "$origin_url" in
	https://github.com/*|http://github.com/*)
		release_repo=${origin_url#*github.com/}
		;;
	git@github.com:*)
		release_repo=${origin_url#git@github.com:}
		;;
	ssh://git@github.com/*)
		release_repo=${origin_url#ssh://git@github.com/}
		;;
esac
release_repo=${release_repo%.git}
case "$release_repo" in
	*/*) printf '%s\n' "$release_repo" > "$home_dir/.config/larbs/torlink/release-repo" ;;
esac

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
