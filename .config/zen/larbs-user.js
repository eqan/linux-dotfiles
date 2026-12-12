// LARBS Zen performance profile.
user_pref("font.name.sans-serif.x-western", "Roboto");
user_pref("font.name.serif.x-western", "Roboto");
user_pref("font.name.monospace.x-western", "Roboto Mono");
// Zen uses per-script font groups; set Arabic-script defaults for Urdu pages.
user_pref("font.name.sans-serif.ar", "Noto Nastaliq Urdu");
user_pref("font.name.serif.ar", "Noto Nastaliq Urdu");
// Route standalone video links through Zen's download/system handler, not its tab player.
user_pref("media.play-stand-alone", false);
user_pref("font.size.variable.x-western", 16);
user_pref("font.size.fixed.x-western", 14);
// Keep WebRender enabled for responsive browser performance.
user_pref("layers.acceleration.disabled", false);
user_pref("gfx.webrender.enabled", true);
user_pref("gfx.webrender.all", true);
user_pref("gfx.canvas.accelerated", true);
user_pref("media.hardware-video-decoding.enabled", true);
user_pref("media.hardware-video-decoding.force-enabled", true);
user_pref("widget.dmabuf.force-enabled", false);
// Use the XDG portal file picker, backed by lf in a floating terminal.
user_pref("widget.use-xdg-desktop-portal.file-picker", 1);
user_pref("dom.ipc.processCount", 4);
user_pref("browser.sessionhistory.max_total_viewers", 2);
user_pref("browser.sessionstore.interval", 60000);
user_pref("browser.tabs.unloadOnLowMemory", true);
user_pref("browser.cache.disk.enable", true);
user_pref("browser.cache.disk.capacity", 524288);
user_pref("browser.cache.memory.capacity", 65536);
user_pref("toolkit.telemetry.enabled", false);
user_pref("datareporting.healthreport.uploadEnabled", false);
user_pref("browser.ping-centre.telemetry", false);
user_pref("browser.newtabpage.activity-stream.feeds.telemetry", false);
user_pref("browser.newtabpage.activity-stream.telemetry", false);

// Performance-safe BetterZen privacy subset, reviewed from yokoffing/Betterfox
// v148: https://github.com/yokoffing/Betterfox/blob/main/zen/user.js
// Leave page blocking, connection mode, cache, rendering, and download behavior
// at their current defaults/configuration.
user_pref("privacy.globalprivacycontrol.enabled", true);
user_pref("network.IDN_show_punycode", true);
user_pref("permissions.default.desktop-notification", 2);

// Disable product analytics, remote studies, and automatic crash submissions.
user_pref("datareporting.policy.dataSubmissionEnabled", false);
user_pref("datareporting.usage.uploadEnabled", false);
user_pref("toolkit.telemetry.unified", false);
user_pref("toolkit.telemetry.server", "data:,");
user_pref("toolkit.telemetry.archive.enabled", false);
user_pref("toolkit.telemetry.newProfilePing.enabled", false);
user_pref("toolkit.telemetry.shutdownPingSender.enabled", false);
user_pref("toolkit.telemetry.updatePing.enabled", false);
user_pref("toolkit.telemetry.bhrPing.enabled", false);
user_pref("toolkit.telemetry.firstShutdownPing.enabled", false);
user_pref("toolkit.telemetry.coverage.opt-out", true);
user_pref("toolkit.coverage.opt-out", true);
user_pref("toolkit.coverage.endpoint.base", "");
user_pref("app.shield.optoutstudies.enabled", false);
user_pref("app.normandy.enabled", false);
user_pref("app.normandy.api_url", "");
user_pref("breakpad.reportURL", "");
user_pref("browser.tabs.crashReporting.sendReport", false);

// Remove sponsored/recommended browser content without affecting Zen mods.
user_pref("extensions.getAddons.showPane", false);
user_pref("extensions.htmlaboutaddons.recommendations.enabled", false);
user_pref("browser.discovery.enabled", false);
user_pref("browser.newtabpage.activity-stream.asrouter.userprefs.cfr.addons", false);
user_pref("browser.newtabpage.activity-stream.asrouter.userprefs.cfr.features", false);
user_pref("browser.preferences.moreFromMozilla", false);
user_pref("browser.ml.enable", false);
user_pref("browser.ml.chat.enabled", false);
user_pref("browser.ml.chat.menu", false);
user_pref("browser.ml.linkPreview.enabled", false);
user_pref("browser.tabs.groups.smart.enabled", false);
user_pref("browser.newtabpage.activity-stream.showSponsoredTopSites", false);
user_pref("browser.newtabpage.activity-stream.feeds.section.topstories", false);
user_pref("browser.newtabpage.activity-stream.showSponsored", false);
user_pref("browser.newtabpage.activity-stream.showSponsoredCheckboxes", false);
user_pref("browser.download.manager.addToRecentDocs", false);
