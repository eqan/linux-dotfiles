# X210Ai power configuration

The watcher selects `power-saver` on battery and `balanced` on AC. On the
X210Ai's 2560x1600 eDP panel it selects 60 Hz and 60% brightness for power saver,
and 165 Hz and 90% brightness for balanced. It changes the refresh rate only
when needed; brightness keys remain usable until the selected profile changes.

Press **Super+Shift+F10** to cycle through automatic, power-saver, and balanced
modes. The power icon in dwm's bar shows `SAVE` or `BAL`; an asterisk marks a
manual choice. Left-click cycles modes, and right-click opens the direct picker.
Manual choices persist across logins. Choose Auto to resume switching with the
AC/battery state. Automatic mode still selects power saver on battery and
balanced on AC. NetworkManager enables Wi-Fi power saving by default. ACPI wake
sources and kernel power controls remain unchanged.

The watcher starts from the X session on OpenRC and runs as a user service on
systemd. On systemd, check it with:

```sh
systemctl --user status x210ai-power.service
```
