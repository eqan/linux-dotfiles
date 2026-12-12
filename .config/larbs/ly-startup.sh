#!/bin/sh
# Keep Ly's dark Gruvbox-blue background, error red, border blue, and text cream.
# The animation uses a restrained blue-black, plum, copper, amber, and ivory set.
# Ly runs this before taking control of its TTY. systemd does not necessarily
# provide TERM=linux for ly@ttyN, so identify the Linux virtual console by tty.

tty_device=$(tty 2>/dev/null || true)
case $tty_device in
	/dev/tty[0-9]*) ;;
	*) exit 0 ;;
esac

set -- \
	1d2021 cc241d 303649 8c5940 458588 594b63 b47743 ebdbb2 \
	292d35 d75f55 424b60 d6a64f 65a0a1 796682 d09158 fff3d8

index=0
for color do
	printf '\033]P%x%s' "$index" "$color"
	index=$((index + 1))
done

# Clear once after changing the palette to remove stale terminal cells.
clear
