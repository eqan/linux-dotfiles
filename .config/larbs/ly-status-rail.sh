#!/bin/sh
# Compact bottom status rail; shortcut labels sit in the upper-left corner.
set -eu

brightness=?
for current_file in /sys/class/backlight/*/brightness; do
    [ -r "$current_file" ] || continue
    current=$(cat "$current_file" 2>/dev/null || printf 0)
    maximum=$(cat "${current_file%/brightness}/max_brightness" 2>/dev/null || printf 0)
    case $current:$maximum in *[!0-9:]*|:*) continue ;; esac
    if [ "$maximum" -gt 0 ]; then
        brightness=$((current * 100 / maximum))%
        break
    fi
done

battery=/sys/class/power_supply/BAT0
capacity=$(cat "$battery/capacity" 2>/dev/null || printf '?')
status=$(cat "$battery/status" 2>/dev/null || printf 'unknown')
case $status in
    Charging) status_suffix=' CHG' ;;
    Full) status_suffix=' FULL' ;;
    *) status_suffix= ;;
esac
printf 'LIGHT %s  |  BAT %s%%%s  |' "$brightness" "$capacity" "$status_suffix"
