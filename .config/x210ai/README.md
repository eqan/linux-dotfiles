# X210Ai power configuration

The user service selects `power-saver` on battery and `balanced` on AC through
`power-profiles-daemon`. On the X210Ai's 2560x1600 eDP panel it selects 60 Hz on
battery and 165 Hz on AC, and only calls `xrandr` when the active rate needs to
change. It selects 60% brightness on battery and 90% on AC when the power
source changes. Brightness keys remain usable until the next power-source
change. NetworkManager enables Wi-Fi power saving by default. ACPI wake sources
and kernel power controls remain unchanged.

Bootstrap enables the system daemon and the user service. Check the service
with:

```sh
systemctl --user status x210ai-power.service
```
