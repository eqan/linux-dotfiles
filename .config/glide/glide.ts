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
  // Use Firefox's native recent-tab switcher with Ctrl+Tab, as in Zen.
  "browser.ctrlTab.recentlyUsedOrder": true,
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
// Keep native and JS-built date/time segments in insert mode as focus moves
// between their individual fields.
glide.o.switch_mode_on_focus = true;

const scrollCurrentSurface = async (
  direction: "up" | "down" | "top" | "bottom" | "half-up" | "half-down",
  repeatMultiplier = 1,
) => {
  const tab = await glide.tabs.active();
  await glide.content.execute((scrollDirection, multiplier) => {
    const isVisible = (element: HTMLElement) => {
      const style = getComputedStyle(element);
      return style.display !== "none"
        && style.visibility !== "hidden"
        && element.getClientRects().length > 0;
    };
    const isScrollable = (element: HTMLElement) => {
      const overflow = getComputedStyle(element).overflowY;
      return element.scrollHeight > element.clientHeight + 2
        && overflow !== "visible"
        && overflow !== "clip";
    };
    const dialogs = Array.from(document.querySelectorAll<HTMLElement>(
      "[role='dialog'], [aria-modal='true'], dialog[open], .artdeco-modal",
    )).filter(isVisible);
    const dialog = dialogs[dialogs.length - 1];
    const active = document.activeElement instanceof HTMLElement
      ? document.activeElement
      : document.body;

    const nearestScrollable = (start: HTMLElement, boundary?: HTMLElement) => {
      let element: HTMLElement | null = start;
      while (element) {
        if (isScrollable(element)) return element;
        if (element === boundary) break;
        element = element.parentElement;
      }
      return null;
    };

    let target = dialog && dialog.contains(active)
      ? nearestScrollable(active, dialog)
      : null;
    if (dialog && !target) {
      const candidates = [dialog, ...Array.from(dialog.querySelectorAll<HTMLElement>("*"))]
        .filter((element) => isVisible(element) && isScrollable(element));
      target = candidates.sort(
        (left, right) => (right.scrollHeight - right.clientHeight)
          - (left.scrollHeight - left.clientHeight),
      )[0] ?? null;
    }
    target ??= nearestScrollable(active);
    target ??= document.scrollingElement as HTMLElement | null;
    if (!target) return;

    const max = Math.max(0, target.scrollHeight - target.clientHeight);
    const step = Math.max(48, Math.floor(target.clientHeight * 0.12));
    const amount = scrollDirection.startsWith("half-")
      ? Math.max(1, Math.floor(target.clientHeight / 2))
      : step * multiplier;
    const next = scrollDirection === "top"
      ? 0
      : scrollDirection === "bottom"
        ? max
        : scrollDirection === "up" || scrollDirection === "half-up"
          ? Math.max(0, target.scrollTop - amount)
          : Math.min(max, target.scrollTop + amount);
    if (window.matchMedia("(prefers-reduced-motion: reduce)").matches) {
      target.scrollTop = next;
    } else {
      // Let sites that already declare native smooth scrolling control their
      // own animation instead of layering Glide's smooth behavior over it.
      const behavior = getComputedStyle(target).scrollBehavior === "smooth"
        ? "auto"
        : "smooth";
      target.scrollTo({ top: next, behavior });
    }
  }, { tab_id: tab.id, args: [direction, repeatMultiplier] });
};

let lastScrollRepeat: {
  direction: "up" | "down";
  at: number;
  multiplier: number;
} | undefined;
const scrollWithVimKey = async (direction: "up" | "down") => {
  const now = performance.now();
  const multiplier = lastScrollRepeat
    && lastScrollRepeat.direction === direction
    && now - lastScrollRepeat.at <= 180
    ? Math.min(lastScrollRepeat.multiplier + 1, 5)
    : 1;
  lastScrollRepeat = { direction, at: now, multiplier };
  await scrollCurrentSurface(direction, multiplier);
};

const extensionsPanelIsOpen = () => {
  const panel = document.getElementById("unified-extensions-panel");
  return panel !== null && !panel.hasAttribute("hidden");
};

window.addEventListener("keydown", (event) => {
  if (!extensionsPanelIsOpen() || event.altKey || event.ctrlKey || event.metaKey) return;
  if (event.key !== "j" && event.key !== "k") return;

  event.preventDefault();
  event.stopPropagation();
  void glide.keys.send(event.key === "j" ? "<ArrowDown>" : "<ArrowUp>", {
    skip_mappings: true,
  });
}, true);

const moveExtensionsWithVim = async (direction: "up" | "down") => {
  if (!extensionsPanelIsOpen()) return false;
  await glide.keys.send(direction === "down" ? "<ArrowDown>" : "<ArrowUp>", {
    skip_mappings: true,
  });
  return true;
};

glide.keymaps.set("normal", "j", async () => {
  if (await moveExtensionsWithVim("down")) return;
  await scrollWithVimKey("down");
}, {
  description: "Scroll the current page or dialog down",
});
glide.keymaps.set("normal", "k", async () => {
  if (await moveExtensionsWithVim("up")) return;
  await scrollWithVimKey("up");
}, {
  description: "Scroll the current page or dialog up",
});
glide.keymaps.set("normal", "gg", () => scrollCurrentSurface("top"), {
  description: "Scroll the current page or dialog to the top",
});
glide.keymaps.set("normal", "G", () => scrollCurrentSurface("bottom"), {
  description: "Scroll the current page or dialog to the bottom",
});
glide.keymaps.set("normal", "<C-d>", () => scrollCurrentSurface("half-down"), {
  description: "Scroll half a page or dialog down",
});
glide.keymaps.set("normal", "<C-u>", () => scrollCurrentSurface("half-up"), {
  description: "Scroll half a page or dialog up",
});

const temporalFieldIsFocused = async () => {
  const tab = await glide.tabs.active();
  return glide.content.execute(() => {
    if (!document.hasFocus()) return false;
    let field = document.activeElement;
    while (field?.shadowRoot?.activeElement) field = field.shadowRoot.activeElement;
    if (!(field instanceof Element)) return false;

    const control = field.closest(
      "input, select, textarea, [role='spinbutton'], [role='textbox'], [role='combobox'], [contenteditable='true'], [tabindex]",
    );
    if (!control) return false;

    const type = control instanceof HTMLInputElement ? control.type : "";
    const temporalType = ["date", "time", "datetime-local", "month", "week"].includes(type);
    const labelledBy = control.getAttribute("aria-labelledby")
      ?.split(/\s+/).map((id) => document.getElementById(id)?.textContent ?? "").join(" ");
    const labels = control instanceof HTMLInputElement
      ? Array.from(control.labels ?? []).map((label) => label.textContent ?? "").join(" ")
      : "";
    const group = control.closest("fieldset, [role='group']");
    const description = [
      control.getAttribute("aria-label"), labelledBy, labels,
      control.getAttribute("name"), control.id, control.getAttribute("class"),
      control.getAttribute("placeholder"), group?.getAttribute("aria-label"),
      group?.querySelector("legend")?.textContent,
    ].filter(Boolean).join(" ").replace(/([a-z])([A-Z])/g, "$1 $2").replace(/[_-]/g, " ");

    return temporalType || /\b(date|time|dob|birth|birthday|day|month|year|hour|minute|second|am|pm|yyyy|mm|dd)\b/i.test(description);
  }, { tab_id: tab.id });
};

const temporalFocusMessengers = new Map<
  number,
  glide.ParentMessenger<{ temporal_field_focused: null }>
>();

const installTemporalFocusListener = (tabId: number) => {
  let messenger = temporalFocusMessengers.get(tabId);
  if (!messenger) {
    messenger = glide.messengers.create<{ temporal_field_focused: null }>((message) => {
      if (message.name !== "temporal_field_focused") return;
      void browser.tabs.query({ active: true, currentWindow: true }).then(([tab]) => {
        const modeConfig = glide.modes.get(glide.ctx.mode);
        const switchOnFocus = modeConfig?.switch_mode_on_focus ?? glide.o.switch_mode_on_focus;
        if (tab?.id === tabId && switchOnFocus) {
          return glide.excmds.execute("mode_change insert");
        }
      });
    });
    temporalFocusMessengers.set(tabId, messenger);
  }

  messenger.content.execute((contentMessenger) => {
    const page = window as typeof window & Record<string, unknown>;
    const listenerKey = "__larbsTemporalFocusListener";
    for (const oldKey of [listenerKey, "__larbsDateFieldModeListener"]) {
      const oldListener = page[oldKey];
      if (typeof oldListener === "function") {
        document.removeEventListener("focusin", oldListener as EventListener, true);
        delete page[oldKey];
      }
    }

    const onFocus = (event: Event) => {
      const target = event.target instanceof Element ? event.target : document.activeElement;
      if (!(target instanceof Element)) return;
      let field: Element = target;
      let nested = field.shadowRoot?.activeElement;
      while (nested) {
        field = nested;
        nested = field.shadowRoot?.activeElement;
      }

      const control = field.closest(
        "input, select, textarea, [role='spinbutton'], [role='textbox'], [role='combobox'], [contenteditable='true'], [tabindex]",
      );
      if (!control) return;

      const type = control instanceof HTMLInputElement ? control.type : "";
      const temporalType = ["date", "time", "datetime-local", "month", "week"].includes(type);
      const labelledBy = control.getAttribute("aria-labelledby")
        ?.split(/\s+/).map((id) => document.getElementById(id)?.textContent ?? "").join(" ");
      const labels = control instanceof HTMLInputElement
        ? Array.from(control.labels ?? []).map((label) => label.textContent ?? "").join(" ")
        : "";
      const group = control.closest("fieldset, [role='group']");
      const description = [
        control.getAttribute("aria-label"), labelledBy, labels,
        control.getAttribute("name"), control.id, control.getAttribute("class"),
        control.getAttribute("placeholder"), group?.getAttribute("aria-label"),
        group?.querySelector("legend")?.textContent,
      ].filter(Boolean).join(" ").replace(/([a-z])([A-Z])/g, "$1 $2").replace(/[_-]/g, " ");

      if (temporalType || /\b(date|time|dob|birth|birthday|day|month|year|hour|minute|second|am|pm|yyyy|mm|dd)\b/i.test(description)) {
        contentMessenger.send("temporal_field_focused");
      }
    };
    page[listenerKey] = onFocus;
    document.addEventListener("focusin", onFocus, true);
  }, { tab_id: tabId });
};

const installTemporalFocusListeners = async () => {
  const tabs = await browser.tabs.query({ currentWindow: true });
  for (const tab of tabs) {
    if (tab.id !== undefined && /^https?:/.test(tab.url ?? "")) {
      installTemporalFocusListener(tab.id);
    }
  }
};

glide.autocmds.create("UrlEnter", /.*/, ({ tab_id, url }) => {
  if (/^https?:/.test(url)) installTemporalFocusListener(tab_id);
});
void installTemporalFocusListeners();
browser.tabs.onRemoved.addListener((tabId) => temporalFocusMessengers.delete(tabId));

glide.autocmds.create("ModeChanged", "insert:normal", () => {
  void temporalFieldIsFocused().then((focused) => {
    if (focused) return glide.excmds.execute("mode_change insert");
  });
});

// Glide's default `i` mapping moves left, which jumps to the previous segment
// in native date/time controls. Preserve the segment there; keep Vim behavior
// for other editable fields.
glide.keymaps.set("normal", "i", async () => {
  const command = await temporalFieldIsFocused()
    ? "mode_change insert"
    : "mode_change insert --automove=left";
  await glide.excmds.execute(command);
}, { description: "Enter insert mode" });

glide.keymaps.set(switchModes, "<A-j>", "tab_next", {
  description: "Next tab",
});
glide.keymaps.set(switchModes, "<A-k>", "tab_prev", {
  description: "Previous tab",
});
glide.keymaps.set(switchModes, "<A-p>", "tab_pin_toggle", {
  description: "Pin or unpin the current tab",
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

// Keep `f` as the hint opener, but never treat an accidental second `f` as a
// hint label. Require a typed label to choose a page element.
glide.o.hint_chars = "hjklasdgyuiopqwertnmzxcvb";
glide.o.hint_size = "13px";
glide.keymaps.set("normal", "f", () => {
  glide.hints.show({ auto_activate: false });
}, { description: "Show page hints without auto-selecting" });

glide.keymaps.set("normal", "/", async () => {
  await glide.findbar.open();
}, { description: "Find text in the current page" });
glide.keymaps.set("normal", "n", async () => {
  await glide.findbar.next_match();
}, { description: "Find the next page match" });
glide.keymaps.set("normal", "N", async () => {
  await glide.findbar.previous_match();
}, { description: "Find the previous page match" });

// Keep the unified Extensions button available for native action popups.
const unifiedExtensionsButton = document.getElementById("unified-extensions-button");
unifiedExtensionsButton?.removeAttribute("hidden");
unifiedExtensionsButton?.setAttribute("tooltiptext", "Extensions");

const toggleExtensionPicker = async () => {
  if (glide.commandline.is_active()) {
    await glide.commandline.close();
    return;
  }

  let extensions: Array<{
    name: string;
    enabled: boolean;
    optionsUrl?: string;
  }>;
  try {
    extensions = (await browser.management.getAll())
      .filter((addon) => addon.type === "extension")
      .map((addon) => ({
        name: addon.name,
        enabled: addon.enabled,
        optionsUrl: addon.optionsUrl,
      }));
  } catch (error) {
    console.warn("Management API unavailable; listing installed extensions", error);
    extensions = (await glide.addons.list("extension")).map((addon) => ({
      name: addon.name,
      enabled: addon.active,
    }));
  }

  extensions.sort((left, right) => left.name.localeCompare(right.name));
  if (!extensions.length) {
    await browser.tabs.create({ active: true, url: "about:addons" });
    return;
  }

  await glide.commandline.show({
    title: "Extensions",
    options: extensions.map((addon) => {
      const optionsUrl = addon.optionsUrl?.startsWith("addons://")
        ? undefined
        : addon.optionsUrl;
      return {
        label: addon.name,
        description: !addon.enabled
          ? "Disabled · open Add-ons Manager"
          : optionsUrl
            ? "Open settings"
            : "Open Add-ons Manager",
        execute: async () => {
          await browser.tabs.create({
            active: true,
            url: optionsUrl || "about:addons",
          });
        },
      };
    }),
  });
};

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
glide.keymaps.set(switchModes, "<A-e>", toggleExtensionPicker, {
  description: "Toggle the text-based extension picker",
});
glide.keymaps.set(switchModes, "<A-S-e>", async () => {
  glide.hints.show({
    location: "browser-ui",
    selector: "#unified-extensions-button",
    auto_activate: true,
  });
  // Firefox deliberately opens this popup without autofocus. Move keyboard
  // focus from the toolbar into its first extension row after it has opened.
  await new Promise<void>((resolve) => setTimeout(resolve, 200));
  await glide.keys.send("<Tab>", { skip_mappings: true });
}, { description: "Open attached Extensions panel" });
glide.keymaps.set(switchModes, "<A-C-e>", async () => {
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

const closeCurrentTab = async () => {
  const tab = await glide.tabs.active();
  if (!tab.pinned) {
    const tabs = await browser.tabs.query({ currentWindow: true });
    const unpinnedTabs = tabs.filter((candidate) => !candidate.pinned);
    if (unpinnedTabs.length === 1) {
      const newTab = await browser.tabs.create({
        active: true,
        url: glide.o.newtab_url,
      });
      try {
        await browser.tabs.remove(tab.id);
      } catch (error) {
        if (newTab.id !== undefined) {
          await browser.tabs.remove(newTab.id);
        }
        await browser.tabs.update(tab.id, { active: true });
        console.warn("Could not close the last unpinned tab", error);
      }
      return;
    }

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
};
glide.keymaps.set("normal", "x", closeCurrentTab, {
  description: "Close tab or unload pinned tab",
});
// Keep Ctrl+W's close-tab behavior consistent across page modes, while leaving
// command-line word editing unchanged.
glide.keymaps.set(["normal", "insert", "visual"], "<C-w>", closeCurrentTab, {
  description: "Close tab or unload pinned tab",
});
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
