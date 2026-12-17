/// <reference path="./glide.d.ts" />

// Migrated from the Zen profile's curated LARBS user.js and Vimium C maps.
// Glide already ships Betterfox and disables its AI features by default; these
// preferences preserve the explicit privacy, performance, and desktop choices.
const zenPrefs = {
  "font.name.sans-serif.x-western": "Roboto",
  "font.name.serif.x-western": "Roboto",
  "font.name.monospace.x-western": "Roboto Mono",
  "font.name.sans-serif.ar": "Noto Nastaliq Urdu",
  "font.name.serif.ar": "Noto Nastaliq Urdu",
  "font.size.variable.x-western": 16,
  "font.size.fixed.x-western": 14,
  "browser.startup.page": 1,
  "browser.startup.homepage": "about:newtab",
  "browser.sessionstore.restore_pinned_tabs_on_demand": true,
  "browser.theme.toolbar-theme": 0,
  "browser.toolbars.bookmarks.visibility": "never",
  "ui.key.menuAccessKey": 0,
  "ui.key.menuAccessKeyFocuses": false,
  "toolkit.legacyUserProfileCustomizations.stylesheets": true,
  "media.play-stand-alone": false,
  "layers.acceleration.disabled": false,
  "gfx.webrender.enabled": true,
  "gfx.webrender.all": true,
  "gfx.canvas.accelerated": true,
  "media.hardware-video-decoding.enabled": true,
  "media.hardware-video-decoding.force-enabled": true,
  "widget.dmabuf.force-enabled": false,
  "widget.use-xdg-desktop-portal.file-picker": 1,
  "dom.ipc.processCount": 4,
  "browser.sessionhistory.max_total_viewers": 2,
  "browser.sessionstore.interval": 60000,
  "browser.tabs.unloadOnLowMemory": true,
  "browser.cache.disk.enable": true,
  "browser.cache.disk.capacity": 524288,
  // Bound the in-memory HTTP cache while retaining the disk cache for repeat visits.
  "browser.cache.memory.capacity": 32768,
  "toolkit.telemetry.enabled": false,
  "datareporting.healthreport.uploadEnabled": false,
  "browser.ping-centre.telemetry": false,
  "browser.newtabpage.activity-stream.feeds.telemetry": false,
  "browser.newtabpage.activity-stream.telemetry": false,
  "privacy.globalprivacycontrol.enabled": true,
  "network.IDN_show_punycode": true,
  "permissions.default.desktop-notification": 2,
  "datareporting.policy.dataSubmissionEnabled": false,
  "datareporting.usage.uploadEnabled": false,
  "toolkit.telemetry.unified": false,
  "toolkit.telemetry.server": "data:,",
  "toolkit.telemetry.archive.enabled": false,
  "toolkit.telemetry.newProfilePing.enabled": false,
  "toolkit.telemetry.shutdownPingSender.enabled": false,
  "toolkit.telemetry.updatePing.enabled": false,
  "toolkit.telemetry.bhrPing.enabled": false,
  "toolkit.telemetry.firstShutdownPing.enabled": false,
  "toolkit.telemetry.coverage.opt-out": true,
  "toolkit.coverage.opt-out": true,
  "toolkit.coverage.endpoint.base": "",
  "app.shield.optoutstudies.enabled": false,
  "app.normandy.enabled": false,
  "app.normandy.api_url": "",
  "breakpad.reportURL": "",
  "browser.tabs.crashReporting.sendReport": false,
  "extensions.getAddons.showPane": false,
  "extensions.htmlaboutaddons.recommendations.enabled": false,
  "browser.discovery.enabled": false,
  "browser.newtabpage.activity-stream.asrouter.userprefs.cfr.addons": false,
  "browser.newtabpage.activity-stream.asrouter.userprefs.cfr.features": false,
  "browser.preferences.moreFromMozilla": false,
  "browser.ml.enable": false,
  "browser.ml.chat.enabled": false,
  "browser.ml.chat.menu": false,
  "browser.ml.linkPreview.enabled": false,
  "browser.tabs.groups.smart.enabled": false,
  "browser.newtabpage.activity-stream.showSponsoredTopSites": false,
  "browser.newtabpage.activity-stream.feeds.section.topstories": false,
  "browser.newtabpage.activity-stream.showSponsored": false,
  "browser.newtabpage.activity-stream.showSponsoredCheckboxes": false,
  "browser.download.manager.addToRecentDocs": false,
  "browser.nova.enabled": false,
  "sidebar.revamp": true,
  "sidebar.verticalTabs": true,
  "sidebar.visibility": "always-show",
  "sidebar.backupState": JSON.stringify({
    command: "",
    panelOpen: false,
    launcherWidth: 42,
    launcherExpanded: false,
    launcherVisible: true,
  }),
};

for (const [name, value] of Object.entries(zenPrefs)) {
  glide.prefs.set(name, value);
}

const newTabStylesPath = `${glide.path.profile_dir}/chrome/userContent.css`;
const newTabStylesStart = "/* BEGIN LARBS new-tab cleanup */";
const newTabStylesEnd = "/* END LARBS new-tab cleanup */";
const newTabStyles = `${newTabStylesStart}\n@-moz-document url("about:newtab"), url("about:home") {\n  .personalize-button,\n  .personalizeButtonWrapper {\n    display: none !important;\n  }\n}\n${newTabStylesEnd}`;
void (async () => {
  const current = await glide.fs.exists(newTabStylesPath)
    ? await glide.fs.read(newTabStylesPath, "utf8")
    : "";
  const start = current.indexOf(newTabStylesStart);
  const end = current.indexOf(newTabStylesEnd);
  const updated = start >= 0 && end >= start
    ? `${current.slice(0, start)}${newTabStyles}${current.slice(end + newTabStylesEnd.length)}`
    : `${current.trimEnd()}${current ? "\n\n" : ""}${newTabStyles}\n`;
  await glide.fs.write(newTabStylesPath, updated);
})().catch((error) => console.error("Could not hide the new-tab customize button", error));

// Keep the vertical tab rail visible in its narrow, collapsed state. The
// expanded state remains available from Firefox's sidebar toggle.
glide.o.native_tabs = "show";
glide.o.newtab_url = "about:newtab";
glide.g.mapleader = "<Space>";

const switchModes = ["normal", "insert", "visual", "command"];
glide.keymaps.set(switchModes, "<A-j>", "tab_next", {
  description: "Next tab",
});
glide.keymaps.set(switchModes, "<A-k>", "tab_prev", {
  description: "Previous tab",
});

for (let index = 1; index <= 8; index++) {
  glide.keymaps.set(["normal", "insert"], `<A-${index}>`, async () => {
    const tabs = await browser.tabs.query({ currentWindow: true });
    const tab = tabs[index - 1];
    if (tab?.id !== undefined) {
      await browser.tabs.update(tab.id, { active: true });
    }
  }, { description: `Switch to tab ${index}` });
}

glide.keymaps.set(["normal", "insert"], "<A-9>", async () => {
  const tabs = await browser.tabs.query({ currentWindow: true });
  const lastTab = tabs[tabs.length - 1];
  if (lastTab?.id !== undefined) {
    await browser.tabs.update(lastTab.id, { active: true });
  }
}, { description: "Switch to last tab" });

glide.keymaps.set("normal", "o", async () => {
  await glide.keys.send("<C-l>", { skip_mappings: true });
}, { description: "Open address/search bar in this tab" });

glide.keymaps.set("normal", "/", async () => {
  await glide.findbar.open();
}, { description: "Find text in the current page" });
glide.keymaps.set("normal", "n", async () => {
  await glide.findbar.next_match();
}, { description: "Find the next page match" });
glide.keymaps.set("normal", "N", async () => {
  await glide.findbar.previous_match();
}, { description: "Find the previous page match" });

// Popup-only extensions have no optionsUrl, so route their picker entry to
// the popup page shipped inside that extension.
const extensionPopupPaths: Record<string, string> = {
  "{26b4f076-089c-4c69-8497-44b7e5c9faef}": "popup.html", // SocialFocus
  "{9ff7f7f9-a625-4cbe-ee6b-8f5c13c1cd7f}": "src/popup.html", // No Login
  "addon@darkreader.org": "ui/popup/index.html", // Dark Reader
  "damian@outlook.com": "runtime/popup/popup.html", // Hide n' Seek
  "{88f0c183-636c-43b2-a5eb-f73c26bbc36e}": "popup.html", // Selectext
  "87677a2c52b84ad3a151a4a72f5bd3c4@jetpack": "src/popup.html", // Grammarly
};

let extensionUUIDsPromise: Promise<Record<string, string>> | undefined;
const getExtensionUUID = async (extensionId: string) => {
  extensionUUIDsPromise ??= glide.fs.read(
    `${glide.path.profile_dir}/prefs.js`,
    "utf8",
  ).then((prefs) => {
    const match = prefs.match(
      /user_pref\("extensions\.webextensions\.uuids",\s*("(?:\\.|[^"\\])*")\);/,
    );
    if (!match) throw new Error("Extension UUID preference not found");
    return JSON.parse(JSON.parse(match[1]) as string) as Record<string, string>;
  }).catch((error) => {
    console.warn("Could not read extension UUIDs", error);
    return {};
  });
  return (await extensionUUIDsPromise)[extensionId];
};

const toggleExtensionPicker = async () => {
  if (glide.commandline.is_active()) {
    await glide.commandline.close();
    return;
  }

  try {
    let extensions: Array<{
      id: string;
      name: string;
      enabled: boolean;
      optionsUrl?: string;
      popupPath?: string;
    }>;
    try {
      extensions = (await browser.management.getAll())
        .filter((addon) => addon.type === "extension")
        .map((addon) => ({
          id: addon.id,
          name: addon.name,
          enabled: addon.enabled,
          optionsUrl: addon.optionsUrl,
          popupPath: extensionPopupPaths[addon.id],
        }));
    } catch (error) {
      console.warn("Management API unavailable; listing extension details", error);
      extensions = (await glide.addons.list("extension"))
        .filter((addon) => addon.type === "extension")
        .map((addon) => ({
          id: addon.id,
          name: addon.name,
          enabled: addon.active,
          popupPath: extensionPopupPaths[addon.id],
        }));
    }
    extensions.sort((left, right) => left.name.localeCompare(right.name));

    if (!extensions.length) {
      await browser.tabs.create({ active: true, url: "about:addons" });
      return;
    }

    await glide.commandline.show({
      title: "Extensions",
      options: extensions.map((addon) => ({
        label: addon.name,
        description: addon.enabled
          ? addon.optionsUrl
            ? "Open settings"
            : addon.popupPath ? "Open extension popup" : "Open extension details"
          : "Disabled · open extension details",
        execute: async () => {
          let url = addon.optionsUrl;
          if (!url && addon.enabled && addon.popupPath) {
            const uuid = await getExtensionUUID(addon.id);
            if (uuid) {
              url = `moz-extension://${uuid}/${addon.popupPath.replace(/^\/+/, "")}`;
            }
          }
          await browser.tabs.create({
            active: true,
            // Firefox's Add-ons Manager route expects the extension ID as-is;
            // encoding the @ in Jetpack IDs can leave Glide on an unresolved URL.
            url: url || `addons://detail/${addon.id}`,
          });
        },
      })),
    });
  } catch (error) {
    console.error("Could not list extensions", error);
    await browser.tabs.create({ active: true, url: "about:addons" });
  }
};

// Keep Firefox's Extensions toolbar button hidden. Extensions remain available
// through the Alt+e picker and Firefox's Add-ons Manager.
type GlideWindowWithExtensionsButtonObserver = Window & {
  __larbsExtensionsButtonObserver?: MutationObserver;
};
const extensionsButtonWindow = window as GlideWindowWithExtensionsButtonObserver;
extensionsButtonWindow.__larbsExtensionsButtonObserver?.disconnect();
delete extensionsButtonWindow.__larbsExtensionsButtonObserver;
document.getElementById("unified-extensions-button")?.setAttribute("hidden", "true");

const openNewTabAddress = async () => {
  await browser.tabs.create({ active: true, url: "about:newtab" });
  await glide.keys.send("<C-l>", { skip_mappings: true });
};

glide.keymaps.set("normal", "O", openNewTabAddress, {
  description: "Open address/search bar in a new tab",
});
glide.keymaps.set("normal", "t", openNewTabAddress, {
  description: "New tab focused on address/search",
});
glide.keymaps.set("normal", "T", async () => {
  await glide.commandline.show({ input: "tab " });
}, { description: "Fuzzy-search open tabs" });

glide.keymaps.set(switchModes, "<A-s>", async () => {
  await browser.tabs.create({ active: true, url: "about:preferences" });
}, { description: "Open browser settings" });
glide.keymaps.set(switchModes, "<A-e>", async () => {
  await toggleExtensionPicker();
}, { description: "Toggle extension picker" });
glide.keymaps.set(switchModes, "<A-S-e>", async () => {
  await browser.tabs.create({ active: true, url: "about:addons" });
}, { description: "Manage installed extensions" });
// Dark Reader keyboard shortcuts are managed in about:addons. Keep Alt+i
// unmapped here so it remains available for a manually chosen extension key.
glide.keymaps.set(switchModes, "<A-h>", async () => {
  await glide.keys.send("<C-h>", { skip_mappings: true });
}, { description: "Toggle history sidebar" });
glide.keymaps.set(switchModes, "<A-S-h>", async () => {
  await glide.keys.send("<C-S-h>", { skip_mappings: true });
}, { description: "Open history library" });
glide.keymaps.set(switchModes, "<A-b>", async () => {
  await glide.keys.send("<C-b>", { skip_mappings: true });
}, { description: "Toggle bookmarks sidebar" });
glide.keymaps.set(switchModes, "<A-S-d>", async () => {
  await browser.tabs.create({ active: true, url: "about:downloads" });
}, { description: "Open downloads" });
glide.keymaps.set(switchModes, "<A-c>", "config_edit", {
  description: "Edit Glide config",
});

glide.keymaps.set("normal", "x", async () => {
  const tab = await glide.tabs.active();
  if (!tab.pinned) {
    await glide.excmds.execute("tab_close");
    return;
  }

  // Glide cannot unload the active tab. Prefer an unpinned tab, then unload
  // this one; the migrated Zen stylesheet dims tabs marked as pending.
  const tabs = await browser.tabs.query({ currentWindow: true });
  const index = tabs.findIndex((candidate) => candidate.id === tab.id);
  const otherTabs = index >= 0
    ? [...tabs.slice(index + 1), ...tabs.slice(0, index).reverse()]
    : tabs.filter((candidate) => candidate.id !== tab.id);
  const nextTab = otherTabs.find(
    (candidate) => !candidate.pinned && candidate.discarded !== true,
  ) ?? otherTabs.find((candidate) => !candidate.pinned);
  let temporaryTabId: number | undefined;

  if (nextTab?.id !== undefined) {
    await browser.tabs.update(nextTab.id, { active: true });
  } else {
    const temporaryTab = await browser.tabs.create({
      active: true,
      url: glide.o.newtab_url,
    });
    temporaryTabId = temporaryTab.id;
  }

  try {
    await glide.tabs.unload(tab);
  } catch (error) {
    await browser.tabs.update(tab.id, { active: true });
    if (temporaryTabId !== undefined) {
      await browser.tabs.remove(temporaryTabId);
    }
    console.warn("Could not unload the pinned tab", error);
  }
}, { description: "Close tab or unload pinned tab" });
glide.keymaps.set("normal", "X", "tab_reopen", {
  description: "Reopen last closed tab",
});
glide.keymaps.set("normal", "J", "tab_next", {
  description: "Next tab",
});
glide.keymaps.set("normal", "K", "tab_prev", {
  description: "Previous tab",
});
glide.keymaps.set("normal", "H", "back", {
  description: "Go back",
});
glide.keymaps.set("normal", "L", "forward", {
  description: "Go forward",
});
glide.keymaps.set("normal", "r", "reload", {
  description: "Reload page",
});
glide.keymaps.set("normal", "R", "reload_hard", {
  description: "Hard reload page",
});

glide.keymaps.set("command", "<C-j>", "commandline_focus_next");
glide.keymaps.set("command", "<C-k>", "commandline_focus_back");

void glide.fs.read("zen-theme.css", "utf8").then(
  (styles) => glide.styles.add(styles, { id: "larbs-zen-migration", overwrite: true }),
  (error) => console.error("Could not load migrated Zen theme CSS", error),
);
