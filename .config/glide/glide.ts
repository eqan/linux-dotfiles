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
  // Keep the native popup anchor available; CSS hides its idle artwork.
  "browser.download.autohideButton": false,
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

// Give the URL bar and its page actions their own space, followed by the
// toolbar controls in a fixed order. Firefox then sizes the URL bar to the
// remaining width instead of stacking buttons over it.
const pinnedToolbarWidgetId = "adnauseam_rednoise_org-browser-action";
const obsoleteForcedToolbarWidgetId = "translations-button";
const toolbarWidgetOrder = [
  "urlbar-container",
  "downloads-button",
  "unified-extensions-button",
  pinnedToolbarWidgetId,
  "glide-toolbar-mode-button",
];
const toolbarStatePref = glide.prefs.get("browser.uiCustomization.state");
if (typeof toolbarStatePref === "string") {
  try {
    const toolbarState = JSON.parse(toolbarStatePref) as {
      placements?: Record<string, string[]>;
      seen?: string[];
    };
    const placements = toolbarState.placements;
    const navBar = placements?.["nav-bar"];
    if (placements && Array.isArray(navBar)) {
      for (const widgetId of [...toolbarWidgetOrder, obsoleteForcedToolbarWidgetId]) {
        for (const area of Object.values(placements)) {
          if (Array.isArray(area)) {
            let index = area.indexOf(widgetId);
            while (index !== -1) {
              area.splice(index, 1);
              index = area.indexOf(widgetId);
            }
          }
        }
      }
      navBar.push(...toolbarWidgetOrder);
      toolbarState.seen ??= [];
      toolbarState.seen = toolbarState.seen.filter(
        (widgetId) => widgetId !== obsoleteForcedToolbarWidgetId,
      );
      if (!toolbarState.seen.includes(pinnedToolbarWidgetId)) {
        toolbarState.seen.push(pinnedToolbarWidgetId);
      }
      glide.prefs.set("browser.uiCustomization.state", JSON.stringify(toolbarState));
    }
  } catch (error) {
    console.warn("Could not pin AdNauseam beside the mode indicator", error);
  }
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
  if (updated !== current) await glide.fs.write(newTabStylesPath, updated);
})().catch((error) => console.error("Could not hide the new-tab customize button", error));

// Keep the vertical tab rail visible in its narrow, collapsed state. The
// expanded state remains available from Firefox's sidebar toggle.
glide.o.native_tabs = "show";
glide.o.newtab_url = "about:newtab";
glide.g.mapleader = "<Space>";

const switchModes: GlideMode[] = ["normal", "insert", "visual", "command"];
const isWebPage = (url: string | undefined) => /^https?:\/\//i.test(url ?? "");
const hasContentAccess = async (url: string | undefined) => {
  if (!isWebPage(url)) return false;
  try {
    const origin = new URL(url!).origin;
    return await browser.permissions.contains({ origins: [`${origin}/*`] });
  } catch {
    return false;
  }
};
// Keep native and JS-built date/time segments in insert mode as focus moves
// between their individual fields.
glide.o.switch_mode_on_focus = true;

const scrollCurrentSurface = async (
  direction: "up" | "down" | "top" | "bottom" | "half-up" | "half-down",
  repeatMultiplier = 1,
) => {
  const tab = await glide.tabs.active();
  try {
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
      const page = window as typeof window & {
        __larbsDialogScrollTargets?: WeakMap<HTMLElement, HTMLElement>;
      };
      const dialogScrollTargets = page.__larbsDialogScrollTargets
        ??= new WeakMap<HTMLElement, HTMLElement>();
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
        const cached = dialogScrollTargets.get(dialog);
        if (
          cached?.isConnected
          && dialog.contains(cached)
          && isVisible(cached)
          && isScrollable(cached)
        ) {
          target = cached;
        } else {
          let largestScrollRange = 0;
          for (const element of [
            dialog,
            ...Array.from(dialog.querySelectorAll<HTMLElement>("*")),
          ]) {
            if (!isVisible(element) || !isScrollable(element)) continue;
            const scrollRange = element.scrollHeight - element.clientHeight;
            if (scrollRange > largestScrollRange) {
              target = element;
              largestScrollRange = scrollRange;
            }
          }
          if (target) dialogScrollTargets.set(dialog, target);
        }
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
  } catch {
    // Firefox's built-in PDF viewer is a privileged surface, so content.execute
    // cannot inspect it. Pass equivalent native keys through to PDF.js instead.
    const nativeKey = {
      up: "<ArrowUp>",
      down: "<ArrowDown>",
      top: "<Home>",
      bottom: "<End>",
      "half-up": "<PageUp>",
      "half-down": "<PageDown>",
    }[direction];
    const repeats = direction === "up" || direction === "down"
      ? Math.max(1, repeatMultiplier)
      : 1;
    await glide.keys.send(nativeKey.repeat(repeats), { skip_mappings: true });
  }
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

const isYouTubeUrl = (url: string | undefined) => {
  if (!url) return false;
  try {
    return /(^|\.)youtube\.com$/i.test(new URL(url).hostname);
  } catch {
    return false;
  }
};

const youtubePlayerHasKeyboardFocus = async () => {
  const tab = await glide.tabs.active();
  if (!tab.id || !isYouTubeUrl(tab.url)) return false;

  try {
    return await glide.content.execute(() => {
      const player = document.querySelector<HTMLElement>("#movie_player");
      const focused = document.activeElement;
      return Boolean(player && (
        player.contains(focused)
        || player.matches(":focus-within")
        || player.matches(":hover")
        || player.classList.contains("ytp-keyboard-focused")
      ));
    }, { tab_id: tab.id });
  } catch {
    return false;
  }
};

const forwardYouTubePlayerKey = async (key: string) => {
  if (!await youtubePlayerHasKeyboardFocus()) return false;
  await glide.keys.send(key, { skip_mappings: true });
  return true;
};

const forwardYouTubePageKey = async (key: string) => {
  const tab = await glide.tabs.active();
  if (!isYouTubeUrl(tab.url)) return false;
  await glide.keys.send(key, { skip_mappings: true });
  return true;
};

const extensionsPanelIsOpen = () => {
  const panel = document.getElementById("unified-extensions-panel");
  return panel !== null && !panel.hasAttribute("hidden");
};

const extensionsPanelNavigationState = glide.g as typeof glide.g & {
  larbsExtensionsPanelNavigationDetach?: () => void;
};
extensionsPanelNavigationState.larbsExtensionsPanelNavigationDetach?.();
const navigateExtensionsPanelWithVim: EventListener = (rawEvent) => {
  if (!(rawEvent instanceof KeyboardEvent)) return;
  const event = rawEvent;
  if (!extensionsPanelIsOpen() || event.altKey || event.ctrlKey || event.metaKey) return;
  if (event.key !== "j" && event.key !== "k") return;

  event.preventDefault();
  event.stopPropagation();
  void glide.keys.send(event.key === "j" ? "<ArrowDown>" : "<ArrowUp>", {
    skip_mappings: true,
  });
};
window.addEventListener("keydown", navigateExtensionsPanelWithVim, true);
extensionsPanelNavigationState.larbsExtensionsPanelNavigationDetach = () => {
  window.removeEventListener("keydown", navigateExtensionsPanelWithVim, true);
};

const moveExtensionsWithVim = async (direction: "up" | "down") => {
  if (!extensionsPanelIsOpen()) return false;
  await glide.keys.send(direction === "down" ? "<ArrowDown>" : "<ArrowUp>", {
    skip_mappings: true,
  });
  return true;
};

glide.keymaps.set("normal", "j", async () => {
  if (await moveExtensionsWithVim("down")) return;
  if (await forwardYouTubePlayerKey("j")) return;
  await scrollWithVimKey("down");
}, {
  description: "Scroll the current page or dialog down",
});
glide.keymaps.set("normal", "k", async () => {
  if (await moveExtensionsWithVim("up")) return;
  if (await forwardYouTubePlayerKey("k")) return;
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
  try {
    const tab = await glide.tabs.active();
    // Internal pages, PDFs, and other restricted surfaces cannot be inspected
    // with content.execute. Treat them as ordinary fields and keep `i` usable.
    if (!(await hasContentAccess(tab.url))) return false;

    return await glide.content.execute(() => {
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
  } catch (error) {
    // A regular web tab can still lack host permission. In that case, use the
    // ordinary Vim insert transition instead of surfacing a browser error.
    console.debug("Skipping temporal-field detection for an inaccessible tab", error);
    return false;
  }
};

const temporalFocusMessengers = new Map<
  number,
  glide.ParentMessenger<{ temporal_field_focused: null }>
>();

const installTemporalFocusListener = async (tabId: number, url: string) => {
  if (!(await hasContentAccess(url))) return;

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
      }).catch((error) => {
        console.debug("Could not apply insert mode after a temporal field received focus", error);
      });
    });
    temporalFocusMessengers.set(tabId, messenger);
  }

  try {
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
  } catch (error) {
    // Host permissions may be absent on a site; don't turn an optional focus
    // helper into a Glide notification/error for normal navigation.
    console.debug(`Skipping temporal focus listener for inaccessible tab ${tabId}`, error);
  }
};

const installTemporalFocusListenerForActiveTab = async () => {
  const tab = await glide.tabs.active();
  if (tab.url) await installTemporalFocusListener(tab.id, tab.url);
};

glide.autocmds.create("UrlEnter", /.*/, ({ tab_id, url }) => {
  if (isWebPage(url)) {
    void installTemporalFocusListener(tab_id, url).catch((error) => {
      console.debug(`Could not install temporal focus listener for tab ${tab_id}`, error);
    });
  }
});
const temporalFocusRuntime = glide.g as typeof glide.g & {
  larbsTemporalFocusDetach?: () => void;
};
glide.autocmds.create("ConfigLoaded", () => {
  temporalFocusRuntime.larbsTemporalFocusDetach?.();
  const onTabRemoved = (tabId: number) => temporalFocusMessengers.delete(tabId);
  browser.tabs.onRemoved.addListener(onTabRemoved);
  temporalFocusRuntime.larbsTemporalFocusDetach = () => {
    browser.tabs.onRemoved.removeListener(onTabRemoved);
  };
  void installTemporalFocusListenerForActiveTab().catch((error) => {
    console.debug("Could not install the active tab's temporal-field listener", error);
  });
});

glide.autocmds.create("ModeChanged", "insert:normal", () => {
  void temporalFieldIsFocused().then((focused) => {
    if (focused) return glide.excmds.execute("mode_change insert");
  }).catch((error) => {
    console.debug("Could not restore insert mode for a temporal field", error);
  });
});

// Glide's default `i` mapping moves left, which jumps to the previous segment
// in native date/time controls. Preserve the segment there; keep Vim behavior
// for other editable fields.
glide.keymaps.set("normal", "i", async () => {
  if (await forwardYouTubePlayerKey("i")) return;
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
glide.keymaps.set("normal", "f", async () => {
  if (await forwardYouTubePlayerKey("f")) return;
  glide.hints.show({ auto_activate: false });
}, { description: "Show page hints without auto-selecting" });

const downloadHintedResource: glide.HintAction = async ({ content }) => {
  let url: string;
  try {
    url = await content.execute((target) => {
      if (target instanceof HTMLAnchorElement) return target.href;
      if (target instanceof HTMLImageElement) return target.currentSrc || target.src;
      if (target instanceof HTMLMediaElement) {
        return target.currentSrc
          || target.src
          || target.querySelector<HTMLSourceElement>("source[src]")?.src
          || "";
      }
      return "";
    });
  } catch (error) {
    console.debug("Cannot inspect the selected element on this restricted tab", error);
    return;
  }

  if (!/^https?:\/\//i.test(url)) {
    console.warn("The selected element has no directly downloadable URL", url);
    return;
  }

  try {
    const [tab] = await browser.tabs.query({ active: true, currentWindow: true });
    // Use the native Save As picker; the configured file portal opens it in lf.
    await browser.downloads.download({
      url,
      saveAs: true,
      incognito: tab?.incognito ?? false,
    });
  } catch (error) {
    console.warn("Could not start the selected download", error);
  }
};

glide.keymaps.set("normal", ";d", () => {
  glide.hints.show({
    selector: "a[href]",
    auto_activate: false,
    action: downloadHintedResource,
  });
}, { description: "Hint a link and save it" });
glide.keymaps.set("normal", ";i", () => {
  glide.hints.show({
    selector: "img",
    auto_activate: false,
    action: downloadHintedResource,
  });
}, { description: "Hint and save an image" });
glide.keymaps.set("normal", ";m", () => {
  glide.hints.show({
    selector: "video, audio",
    auto_activate: false,
    action: downloadHintedResource,
  });
}, { description: "Hint and save audio or video" });
glide.keymaps.set("normal", ";;", () => {}, {
  description: "Dismiss hint command suggestions",
});

type GlideQuickmark = { name: string; url: string; title: string };
const quickmarksStorageKey = "larbsGlideQuickmarks";
let quickmarks: GlideQuickmark[] = [];
const isGlideQuickmark = (value: unknown): value is GlideQuickmark => {
  if (typeof value !== "object" || value === null) return false;
  const item = value as Record<string, unknown>;
  return typeof item.name === "string"
    && typeof item.url === "string"
    && /^https?:\/\//i.test(item.url)
    && typeof item.title === "string";
};
const quickmarksReady = new Promise<void>((resolve) => {
  glide.autocmds.create("ConfigLoaded", () => {
    void browser.storage.local.get(quickmarksStorageKey).then((saved) => {
      const stored = saved[quickmarksStorageKey];
      if (Array.isArray(stored)) quickmarks = stored.filter(isGlideQuickmark);
    }).catch((error) => {
      console.warn("Could not load Glide quickmarks", error);
    }).finally(resolve);
  });
});

const saveQuickmark = async (nameInput: string) => {
  const name = nameInput.trim();
  if (!name || name.length > 64) return;

  const tab = await glide.tabs.active();
  const url = tab.url ?? "";
  if (!/^https?:\/\//i.test(url)) return;

  await quickmarksReady;
  const quickmark = { name, url, title: tab.title || url };
  quickmarks = [
    ...quickmarks.filter((item) => item.name.toLowerCase() !== name.toLowerCase()),
    quickmark,
  ];
  await browser.storage.local.set({ [quickmarksStorageKey]: quickmarks });
};

const showQuickmarkPicker = async (remove = false) => {
  await quickmarksReady;
  const entries = [...quickmarks].sort((left, right) =>
    left.name.localeCompare(right.name),
  );
  const options = entries.length
    ? entries.map((item) => ({
      label: item.name,
      description: remove ? item.url : item.title,
      execute: async () => {
        if (remove) {
          quickmarks = quickmarks.filter((saved) => saved.name !== item.name);
          await browser.storage.local.set({ [quickmarksStorageKey]: quickmarks });
          return;
        }
        const tab = await glide.tabs.active();
        if (tab.url !== item.url) {
          await browser.tabs.update(tab.id, { url: item.url });
        }
      },
    }))
    : [{
      label: "No quickmarks saved",
      description: "Use ;Q to save the current page",
      execute: () => {},
    }];

  await glide.commandline.show({
    title: remove ? "Delete quickmark" : "Quickmarks",
    options,
  });
};

glide.keymaps.set("normal", ";q", () => showQuickmarkPicker(), {
  description: "Fuzzy-search and open a quickmark",
});
glide.keymaps.set("normal", ";Q", async () => {
  await glide.commandline.show({
    title: "Save quickmark · type a name",
    options: [{
      label: "Save current page",
      description: "Press Enter to save or replace this name",
      matches: ({ input }) => input.trim().length > 0,
      execute: async ({ input }) => {
        try {
          await saveQuickmark(input);
        } catch (error) {
          console.warn("Could not save Glide quickmark", error);
        }
      },
    }],
  });
}, { description: "Save the current page as a quickmark" });
glide.keymaps.set("normal", ";D", () => showQuickmarkPicker(true), {
  description: "Delete a quickmark",
});

type GlideScrollMark = { url: string; x: number; y: number };
const scrollMarksStorageKey = "larbsGlideScrollMarks";
let scrollMarks: Record<string, GlideScrollMark> = {};
const isGlideScrollMark = (value: unknown): value is GlideScrollMark => {
  if (typeof value !== "object" || value === null) return false;
  const mark = value as Record<string, unknown>;
  return typeof mark.url === "string"
    && /^https?:\/\//i.test(mark.url)
    && typeof mark.x === "number"
    && typeof mark.y === "number";
};
const scrollMarksReady = new Promise<void>((resolve) => {
  glide.autocmds.create("ConfigLoaded", () => {
    void browser.storage.local.get(scrollMarksStorageKey).then((saved) => {
      const stored = saved[scrollMarksStorageKey];
      if (typeof stored === "object" && stored !== null && !Array.isArray(stored)) {
        scrollMarks = Object.fromEntries(
          Object.entries(stored).filter(([key, mark]) =>
            /^[a-z]$/i.test(key) && isGlideScrollMark(mark),
          ),
        ) as Record<string, GlideScrollMark>;
      }
    }).catch((error) => {
      console.warn("Could not load Glide scroll marks", error);
    }).finally(resolve);
  });
});

const saveScrollMark = async (key: string) => {
  await scrollMarksReady;
  const tab = await glide.tabs.active();
  const mark = await glide.content.execute(() => ({
    url: location.href,
    x: window.scrollX,
    y: window.scrollY,
  }), { tab_id: tab });
  if (!isGlideScrollMark(mark)) return;

  scrollMarks[key] = mark;
  await browser.storage.local.set({ [scrollMarksStorageKey]: scrollMarks });
};

const navigateToScrollMark = (tabId: number, url: string) => new Promise<void>((resolve, reject) => {
  let settled = false;
  let timeout: ReturnType<typeof setTimeout> | undefined;
  let settleTimer: ReturnType<typeof setTimeout> | undefined;
  const cleanup = () => {
    if (settleTimer !== undefined) clearTimeout(settleTimer);
    if (timeout !== undefined) clearTimeout(timeout);
    browser.tabs.onUpdated.removeListener(onUpdated);
  };
  const finish = () => {
    if (settled) return;
    settled = true;
    cleanup();
    resolve();
  };
  const fail = (error: unknown) => {
    if (settled) return;
    settled = true;
    cleanup();
    reject(error);
  };
  const onUpdated = (
    updatedTabId: number,
    changeInfo: Browser.Tabs.OnUpdatedChangeInfoType,
  ) => {
    if (updatedTabId === tabId && changeInfo.status === "complete") {
      settleTimer = setTimeout(finish, 100);
    }
  };
  timeout = setTimeout(finish, 15_000);
  browser.tabs.onUpdated.addListener(onUpdated);
  void browser.tabs.update(tabId, { url }).catch(fail);
});

const jumpToScrollMark = async (key: string) => {
  await scrollMarksReady;
  const mark = scrollMarks[key];
  if (!mark) return;

  try {
    const tab = await glide.tabs.active();
    const documentUrl = (url: string) => {
      const parsed = new URL(url);
      parsed.hash = "";
      return parsed.href;
    };
    if (!tab.url || documentUrl(tab.url) !== documentUrl(mark.url)) {
      await navigateToScrollMark(tab.id, mark.url);
    }
    let restored = false;
    for (let attempt = 0; attempt < 20; attempt++) {
      restored = await glide.content.execute((left, top) => {
        const root = document.documentElement;
        const oldBehavior = root.style.getPropertyValue("scroll-behavior");
        const oldPriority = root.style.getPropertyPriority("scroll-behavior");
        root.style.setProperty("scroll-behavior", "auto", "important");
        try {
          window.scrollTo(left, top);
          const pageWidth = Math.max(root.scrollWidth, document.body?.scrollWidth ?? 0);
          const pageHeight = Math.max(root.scrollHeight, document.body?.scrollHeight ?? 0);
          const maxX = Math.max(0, pageWidth - window.innerWidth);
          const maxY = Math.max(0, pageHeight - window.innerHeight);
          return maxX >= left - 2
            && maxY >= top - 2
            && Math.abs(window.scrollX - left) < 2
            && Math.abs(window.scrollY - top) < 2;
        } finally {
          if (oldBehavior) {
            root.style.setProperty("scroll-behavior", oldBehavior, oldPriority);
          } else {
            root.style.removeProperty("scroll-behavior");
          }
        }
      }, { tab_id: tab, args: [mark.x, mark.y] });
      if (restored) break;
      if (attempt < 19) {
        await new Promise<void>((resolve) => setTimeout(resolve, 150));
      }
    }
    if (!restored) {
      console.warn(`Scroll mark ${key} could not reach its saved position after page load`);
    }
  } catch (error) {
    console.warn(`Could not jump to scroll mark ${key}`, error);
  }
};

for (const key of "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ") {
  glide.keymaps.set("normal", `m${key}` as `m${string}`, async () => {
    try {
      await saveScrollMark(key);
    } catch (error) {
      console.warn(`Could not save scroll mark ${key}`, error);
    }
  }, { description: `Save scroll position as ${key}` });
  glide.keymaps.set("normal", `'${key}` as `'${string}`, () => jumpToScrollMark(key), {
    description: `Jump to scroll mark ${key}`,
  });
}

glide.keymaps.set("normal", "/", async () => {
  if (await forwardYouTubePageKey("/")) return;
  await glide.findbar.open();
}, { description: "Find text in the current page" });
glide.keymaps.set("normal", "n", async () => {
  await glide.findbar.next_match();
}, { description: "Find the next page match" });
glide.keymaps.set("normal", "N", async () => {
  if (await forwardYouTubePlayerKey("N")) return;
  await glide.findbar.previous_match();
}, { description: "Find the previous page match" });

const escapeModes: GlideMode[] = [
  ...switchModes,
  "ignore",
  "op-pending",
];
glide.keymaps.set(escapeModes, "<Esc>", async () => {
  if (glide.commandline.is_active()) {
    await glide.commandline.close();
    return;
  }
  if (glide.findbar.is_open()) {
    await glide.findbar.close();
    return;
  }

  const hints = document.getElementById("glide-hints-container");
  if (hints && getComputedStyle(hints).display !== "none" && hints.childElementCount > 0) {
    await glide.excmds.execute("hints_remove");
    return;
  }

  await glide.keys.send("<Esc>", { skip_mappings: true });
  await glide.excmds.execute("clear");
  if (["insert", "visual", "op-pending"].includes(glide.ctx.mode)) {
    await glide.excmds.execute("mode_change normal");
  }
}, { description: "Close the active popup, page search, hints, or notices" });

// Keep the Extensions action available to its shortcut without showing its
// toolbar icon. Downloads appear only for active or failed items.
const unifiedExtensionsButton = document.getElementById("unified-extensions-button");
unifiedExtensionsButton?.setAttribute("tooltiptext", "Extensions");
const downloadsButton = document.getElementById("downloads-button");
downloadsButton?.setAttribute("tooltiptext", "Downloads");
const toolbarControlsReserve = () => {
  document.documentElement.style.setProperty("--glide-toolbar-controls-reserve", "148px");
};
const setToolbarButtonVisible = (button: HTMLElement | null, visible: boolean) => {
  if (!button) return;
  if (visible) {
    button.setAttribute("data-glide-toolbar-visible", "true");
  } else {
    button.removeAttribute("data-glide-toolbar-visible");
  }
  // Keep native anchors laid out for Firefox popups; CSS blends idle glyphs
  // into the toolbar without removing either control.
  if (button.hasAttribute("hidden")) button.removeAttribute("hidden");
  if (button.hasAttribute("collapsed")) button.removeAttribute("collapsed");
  toolbarControlsReserve();
};
setToolbarButtonVisible(unifiedExtensionsButton, false);
setToolbarButtonVisible(downloadsButton, false);

// To Google Translate has no toolbar action, but its page command opens this
// same Google Translate URL. Keep that flow available on Alt+Shift+T.
const translateCurrentPage = async () => {
  const tab = await glide.tabs.active();
  if (!tab.url || !/^https?:\/\//i.test(tab.url)) return;

  const targetLanguage = (navigator.language || "en").toLowerCase().split("-")[0];
  const translateUrl = new URL("https://translate.google.com/translate");
  translateUrl.searchParams.set("sl", "auto");
  translateUrl.searchParams.set("tl", targetLanguage || "en");
  translateUrl.searchParams.set("u", tab.url);
  await browser.tabs.create({ active: true, url: translateUrl.href });
};

// Use YouTube's page-world player API so playback and its speed UI stay in sync.
const changeYouTubePlaybackSpeed = async (direction: "increase" | "decrease") => {
  const tab = await glide.tabs.active();
  if (!tab.url) return;

  let hostname: string;
  try {
    hostname = new URL(tab.url).hostname;
  } catch {
    return;
  }
  if (!/(^|\.)youtube\.com$/i.test(hostname)) return;

  try {
    const [injection] = await browser.scripting.executeScript({
      target: { tabId: tab.id },
      world: "MAIN",
      args: [direction],
      func: (step: "increase" | "decrease") => {
        const player = document.querySelector("#movie_player") as (HTMLElement & {
          getPlaybackRate?: () => number;
          setPlaybackRate?: (rate: number) => void;
          getAvailablePlaybackRates?: () => number[];
        }) | null;
        if (!player?.getPlaybackRate || !player.setPlaybackRate || !player.getAvailablePlaybackRates) {
          return { ok: false, reason: "YouTube player API unavailable" };
        }

        const current = player.getPlaybackRate();
        const rates = player.getAvailablePlaybackRates().slice().sort((a, b) => a - b);
        const candidates = rates.filter((rate) => step === "increase"
          ? rate > current + 0.001
          : rate < current - 0.001);
        const next = step === "increase"
          ? candidates[0]
          : candidates[candidates.length - 1];
        if (next === undefined) return { ok: true };

        player.setPlaybackRate(next);
        return { ok: true };
      },
    });
    const result = injection?.result as {
      ok: boolean;
      reason?: string;
    } | undefined;
    if (!result?.ok) console.warn("YouTube playback speed unavailable", result?.reason);
  } catch (error) {
    console.warn("Could not set YouTube playback speed", error);
  }
};

glide.keymaps.set(switchModes, "<A-y>", () => changeYouTubePlaybackSpeed("increase"), {
  description: "Increase YouTube playback speed",
});
glide.keymaps.set(switchModes, "<A-u>", () => changeYouTubePlaybackSpeed("decrease"), {
  description: "Decrease YouTube playback speed",
});

// Use Firefox's native Downloads button and item state. Keep it visible only
// while a transfer is active, a failed item needs attention, or its popup is open.
type DownloadsToolbarRuntime = {
  activeIds: Set<number>;
  failedIds: Set<number>;
  handledDuringInit: Set<number>;
  initialized: boolean;
  detachListeners?: () => void;
  visibilityObserver?: MutationObserver;
};
const downloadsGlobals = glide.g as typeof glide.g & {
  larbsDownloadFailure?: { detachListeners?: () => void };
  glideDownloadsVisibilityObserver?: MutationObserver;
  larbsDownloadsToolbar?: DownloadsToolbarRuntime;
};
glide.autocmds.create("ConfigLoaded", () => {
  // Retire handlers from older versions before attaching the current runtime.
  downloadsGlobals.larbsDownloadFailure?.detachListeners?.();
  downloadsGlobals.larbsDownloadFailure = undefined;
  const previousDownloadsToolbar = downloadsGlobals.larbsDownloadsToolbar;
  if (previousDownloadsToolbar?.detachListeners) {
    previousDownloadsToolbar.detachListeners();
  } else {
    downloadsGlobals.glideDownloadsVisibilityObserver?.disconnect();
  }
  downloadsGlobals.glideDownloadsVisibilityObserver = undefined;
  downloadsButton?.removeAttribute("data-glide-download-failed");
  downloadsButton?.removeAttribute("data-glide-download-active");
  downloadsButton?.removeAttribute("data-glide-download-error");
  downloadsButton?.removeAttribute("data-glide-download-result");
  downloadsButton?.removeAttribute("data-glide-download-state");
  downloadsButton?.removeAttribute("data-glide-download-complete");
  downloadsButton?.removeAttribute("data-glide-download-indeterminate");
  downloadsButton?.removeAttribute("data-glide-download-paused");
  downloadsButton?.style.removeProperty("--glide-download-progress");
  downloadsButton?.querySelectorAll(".glide-download-indicator-label, .glide-download-error-badge")
    .forEach((indicator) => indicator.remove());

  const downloadsToolbar: DownloadsToolbarRuntime = {
    activeIds: new Set(),
    failedIds: new Set(),
    handledDuringInit: new Set(),
    initialized: false,
  };
  downloadsGlobals.larbsDownloadsToolbar = downloadsToolbar;
  const renderDownloadsButton = () => {
    const hasActive = downloadsToolbar.activeIds.size > 0;
    const hasFailure = downloadsToolbar.failedIds.size > 0;
    downloadsButton?.setAttribute("data-glide-download-active", String(hasActive));
    downloadsButton?.setAttribute("data-glide-download-error", String(hasFailure));
    setToolbarButtonVisible(downloadsButton, hasActive || hasFailure);
  };
  const setDownloadItemState = (item: Browser.Downloads.DownloadItem) => {
    if (item.state === "in_progress") {
      downloadsToolbar.activeIds.add(item.id);
      downloadsToolbar.failedIds.delete(item.id);
    } else {
      downloadsToolbar.activeIds.delete(item.id);
      if (item.state === "interrupted" && item.error !== "USER_CANCELED") {
        downloadsToolbar.failedIds.add(item.id);
      } else {
        downloadsToolbar.failedIds.delete(item.id);
      }
    }
  };
  const onDownloadCreated = (item: Browser.Downloads.DownloadItem) => {
    if (!downloadsToolbar.initialized) downloadsToolbar.handledDuringInit.add(item.id);
    setDownloadItemState(item);
    renderDownloadsButton();
  };
  const onDownloadChanged = (delta: Browser.Downloads.OnChangedDownloadDeltaType) => {
    if (!downloadsToolbar.initialized) downloadsToolbar.handledDuringInit.add(delta.id);
    if (delta.state?.current === "in_progress") {
      downloadsToolbar.activeIds.add(delta.id);
      downloadsToolbar.failedIds.delete(delta.id);
    } else if (delta.state?.current === "complete") {
      downloadsToolbar.activeIds.delete(delta.id);
      downloadsToolbar.failedIds.delete(delta.id);
    } else if (delta.state?.current === "interrupted") {
      downloadsToolbar.activeIds.delete(delta.id);
      if (delta.error?.current !== "USER_CANCELED") downloadsToolbar.failedIds.add(delta.id);
      else downloadsToolbar.failedIds.delete(delta.id);
    } else if (delta.error?.current) {
      downloadsToolbar.failedIds.add(delta.id);
    }
    renderDownloadsButton();
  };
  const onDownloadErased = (downloadId: number) => {
    if (!downloadsToolbar.initialized) downloadsToolbar.handledDuringInit.add(downloadId);
    downloadsToolbar.activeIds.delete(downloadId);
    downloadsToolbar.failedIds.delete(downloadId);
    renderDownloadsButton();
  };
  browser.downloads.onCreated.addListener(onDownloadCreated);
  browser.downloads.onChanged.addListener(onDownloadChanged);
  browser.downloads.onErased.addListener(onDownloadErased);
  downloadsToolbar.detachListeners = () => {
    browser.downloads.onCreated.removeListener(onDownloadCreated);
    browser.downloads.onChanged.removeListener(onDownloadChanged);
    browser.downloads.onErased.removeListener(onDownloadErased);
    downloadsToolbar.visibilityObserver?.disconnect();
  };
  if (downloadsButton) {
    downloadsToolbar.visibilityObserver = new MutationObserver(renderDownloadsButton);
    downloadsToolbar.visibilityObserver.observe(downloadsButton, {
      attributes: true,
      attributeFilter: ["hidden", "collapsed"],
    });
  }
  renderDownloadsButton();
  void Promise.all([
    browser.downloads.search({ state: "in_progress" }),
    browser.downloads.search({ state: "interrupted" }),
  ]).then(([activeItems, interruptedItems]) => {
    if (downloadsGlobals.larbsDownloadsToolbar !== downloadsToolbar) return;
    for (const item of [...activeItems, ...interruptedItems]) {
      if (!downloadsToolbar.handledDuringInit.has(item.id)) setDownloadItemState(item);
    }
    downloadsToolbar.handledDuringInit.clear();
    downloadsToolbar.initialized = true;
    renderDownloadsButton();
  }).catch((error) => {
    if (downloadsGlobals.larbsDownloadsToolbar !== downloadsToolbar) return;
    downloadsToolbar.initialized = true;
    console.warn("Could not initialize the Downloads toolbar state", error);
  });
});

// Label and distinguish screen-sharing sources; Firefox builds these options
// lazily, and type glyphs remain visible even when a platform icon fails.
const screenShareSourcePopup = document.getElementById("webRTC-selectWindow-menupopup");
if (screenShareSourcePopup) {
  const sourceIcons: Record<string, string> = {
    screen: "chrome://browser/skin/notification-icons/screen.svg",
    window: "chrome://browser/skin/window.svg",
    application: "chrome://browser/skin/window.svg",
    browser: "chrome://browser/skin/window-firefox.svg",
  };
  const sourceGlyphs: Record<string, string> = {
    screen: "▣",
    window: "▱",
    application: "▦",
    browser: "◉",
  };
  const sourceOrder: Record<string, number> = {
    screen: 0,
    window: 1,
    application: 2,
    browser: 3,
  };
  const popupWithObserver = screenShareSourcePopup as Element & {
    __glideScreenShareSourceObserver?: MutationObserver;
    __glideScreenShareSourceHandler?: EventListener;
  };
  popupWithObserver.__glideScreenShareSourceObserver?.disconnect();
  if (popupWithObserver.__glideScreenShareSourceHandler) {
    screenShareSourcePopup.removeEventListener(
      "popupshowing",
      popupWithObserver.__glideScreenShareSourceHandler,
    );
  }

  const decorateScreenShareSources = () => {
    const menuItems = Array.from(screenShareSourcePopup.querySelectorAll("menuitem"));
    const sourceItems: Element[] = [];

    for (const item of menuItems) {
      const type = item.getAttribute("devicetype");
      if (!type) {
        if (!(item.getAttribute("label") ?? "").trim()) item.setAttribute("hidden", "true");
        continue;
      }

      sourceItems.push(item);
      let originalLabel = item.getAttribute("data-glide-original-label");
      if (originalLabel === null) {
        originalLabel = (item.getAttribute("label") ?? "").trim();
        item.setAttribute("data-glide-original-label", originalLabel);
      }
      if (!originalLabel || /^(?:untitled|unnamed)\b/i.test(originalLabel)) {
        item.setAttribute("hidden", "true");
        continue;
      }
      item.removeAttribute("hidden");

      let label = originalLabel;
      if (type === "screen") {
        label = `${sourceGlyphs.screen} Screen · ${label}`;
      } else if (type === "window") {
        label = `${sourceGlyphs.window} Window · ${label}`;
      } else if (type === "application") {
        label = `${sourceGlyphs.application} App · ${label}`;
      } else if (type === "browser") {
        label = `${sourceGlyphs.browser} Glide tab · ${label}`;
      }

      item.setAttribute("label", label);
      item.setAttribute("tooltiptext", originalLabel || label);
      item.setAttribute("aria-label", `${type}: ${label}`);
      item.setAttribute("crop", "end");
      item.setAttribute("data-glide-share-source", type);

      const icon = sourceIcons[type] ?? sourceIcons.window;
      item.setAttribute("image", icon);
      item.classList.add("menuitem-iconic");
      (item as HTMLElement).style.setProperty(
        "--menuitem-icon",
        `url(\"${icon}\")`,
        "important",
      );
    }

    const orderedItems = [...sourceItems].sort((a, b) =>
      (sourceOrder[a.getAttribute("devicetype") ?? ""] ?? 4)
      - (sourceOrder[b.getAttribute("devicetype") ?? ""] ?? 4),
    );
    if (orderedItems.some((item, index) => item !== sourceItems[index])) {
      for (const item of orderedItems) screenShareSourcePopup.appendChild(item);
    }
  };

  const screenShareSourceObserver = new MutationObserver(decorateScreenShareSources);
  popupWithObserver.__glideScreenShareSourceObserver = screenShareSourceObserver;
  popupWithObserver.__glideScreenShareSourceHandler =
    decorateScreenShareSources as EventListener;
  screenShareSourceObserver.observe(screenShareSourcePopup, { childList: true });
  screenShareSourcePopup.addEventListener(
    "popupshowing",
    popupWithObserver.__glideScreenShareSourceHandler,
  );
  decorateScreenShareSources();
}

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
glide.keymaps.set("normal", "t", async () => {
  if (await forwardYouTubePlayerKey("t")) return;
  await openNewTabAddress();
}, {
  description: "New tab focused on address/search",
});
glide.keymaps.set("normal", "T", async () => {
  await glide.commandline.show({ input: "tab " });
}, { description: "Fuzzy-search open tabs" });

glide.keymaps.set(switchModes, "<A-s>", async () => {
  await browser.tabs.create({ active: true, url: "about:preferences" });
}, { description: "Open browser settings" });

let toolbarPopupOpenTimer: ReturnType<typeof setTimeout> | undefined;
const toolbarPopupIsOpen = (panelId: string) => {
  const panel = document.getElementById(panelId);
  return panel !== null && (
    panel.hasAttribute("panelopen")
    || panel.getAttribute("state") === "open"
    || (
      !panel.hasAttribute("hidden")
      && getComputedStyle(panel).visibility !== "hidden"
      && panel.getClientRects().length > 0
    )
  );
};
const anyToolbarPopupIsOpen = () =>
  toolbarPopupIsOpen("unified-extensions-panel") || toolbarPopupIsOpen("downloadsPanel");
const openToolbarPopupByHint = (selector: string) => {
  // Wait for Alt to be released, then activate the native toolbar control
  // directly. Avoid routing through the command line, which drops popup focus.
  if (toolbarPopupOpenTimer) clearTimeout(toolbarPopupOpenTimer);
  toolbarPopupOpenTimer = setTimeout(() => {
    toolbarPopupOpenTimer = undefined;
    const targetPanel = selector.includes("unified-extensions")
      ? "unified-extensions-panel"
      : "downloadsPanel";
    const openTargetPopup = () => glide.hints.show({
      location: "browser-ui",
      selector,
      auto_activate: "always",
    });

    if (toolbarPopupIsOpen(targetPanel)) {
      void glide.keys.send("<Escape>", { skip_mappings: true });
      return;
    }
    if (anyToolbarPopupIsOpen()) {
      void glide.keys.send("<Escape>", { skip_mappings: true }).then(() => {
        setTimeout(openTargetPopup, 100);
      });
      return;
    }
    openTargetPopup();
  }, 250);
};

glide.keymaps.set(switchModes, "<A-e>", () => {
  openToolbarPopupByHint("#unified-extensions-button");
}, { description: "Open attached Extensions panel" });
glide.keymaps.set(switchModes, "<A-S-e>", toggleExtensionPicker, {
  description: "Toggle the text-based extension picker",
});
glide.keymaps.set(switchModes, "<A-S-t>", translateCurrentPage, {
  description: "Translate the current page with Google Translate",
});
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
}, { description: "Open Downloads page" });
glide.keymaps.set(switchModes, "<A-d>", () => {
  openToolbarPopupByHint("#downloads-button");
}, { description: "Open Downloads popup" });

// Key events keep arriving at the browser chrome while a native panel owns
// focus. Intercept these two shortcuts there so they can close or switch it.
const toolbarPopupHotkeyRuntime = glide.g as typeof glide.g & {
  larbsToolbarPopupHotkeyDetach?: () => void;
};
toolbarPopupHotkeyRuntime.larbsToolbarPopupHotkeyDetach?.();
const handleToolbarPopupHotkey: EventListener = (rawEvent) => {
  if (!(rawEvent instanceof KeyboardEvent)) return;
  const event = rawEvent;
  if (!event.altKey || event.ctrlKey || event.metaKey || !anyToolbarPopupIsOpen()) return;
  const key = event.key.toLowerCase();
  if (key !== "e" && key !== "d") return;
  event.preventDefault();
  event.stopImmediatePropagation();
  openToolbarPopupByHint(key === "e" ? "#unified-extensions-button" : "#downloads-button");
};
window.addEventListener("keydown", handleToolbarPopupHotkey, true);
toolbarPopupHotkeyRuntime.larbsToolbarPopupHotkeyDetach = () => {
  window.removeEventListener("keydown", handleToolbarPopupHotkey, true);
};
glide.keymaps.set(switchModes, "<A-c>", "config_edit", {
  description: "Edit Glide config",
});

const markSplitViewPaneFocus = (
  splitView: NonNullable<ReturnType<typeof glide.unstable.split_views.get>>,
  focusedTabId: number,
) => {
  const wrapper = Array.from(
    document.querySelectorAll("tab-split-view-wrapper"),
  ).find((candidate) =>
    candidate.getAttribute("splitViewId") === String(splitView.id)
  );
  if (!wrapper) return;

  document.querySelectorAll("tab-split-view-wrapper[data-glide-focus-tracked]")
    .forEach((candidate) => {
      if (candidate === wrapper) return;
      candidate.removeAttribute("data-glide-focus-tracked");
      candidate.querySelectorAll("[data-glide-pane-focused]").forEach((tab) => {
        tab.removeAttribute("data-glide-pane-focused");
      });
    });

  const paneTabs = Array.from(wrapper.querySelectorAll(".tabbrowser-tab"));
  splitView.tabs.forEach((tab, index) => {
    paneTabs[index]?.toggleAttribute(
      "data-glide-pane-focused",
      tab.id === focusedTabId,
    );
  });
  wrapper.setAttribute("data-glide-focus-tracked", "true");
};

const clearTrackedSplitViewFocus = (except?: Element) => {
  document.querySelectorAll("tab-split-view-wrapper[data-glide-focus-tracked]")
    .forEach((candidate) => {
      if (candidate === except) return;
      candidate.removeAttribute("data-glide-focus-tracked");
      candidate.querySelectorAll("[data-glide-pane-focused]").forEach((tab) => {
        tab.removeAttribute("data-glide-pane-focused");
      });
    });
};

const splitTabSelectState = glide.g as typeof glide.g & {
  larbsSplitTabSelectDetach?: () => void;
  larbsSplitTabActivatedDetach?: () => void;
};
splitTabSelectState.larbsSplitTabSelectDetach?.();
const splitTabSelectHandler: EventListener = (event) => {
  const selectedPane = event.target;
  if (!(selectedPane instanceof Element)) return;
  const wrapper = selectedPane.closest("tab-split-view-wrapper");

  // The custom blue outline marks the focused pane only while its split group
  // is active. Clear it when selection moves to a regular tab (or another
  // split group), so the browser's normal selected-tab highlight can take over.
  clearTrackedSplitViewFocus(wrapper ?? undefined);
  if (!wrapper) return;

  const paneTabs = Array.from(wrapper.querySelectorAll(".tabbrowser-tab"));
  if (!paneTabs.includes(selectedPane)) return;
  paneTabs.forEach((tab) => {
    tab.toggleAttribute("data-glide-pane-focused", tab === selectedPane);
  });
  wrapper.setAttribute("data-glide-focus-tracked", "true");
};
const splitTabActivatedHandler = (activeInfo: { tabId: number }) => {
  const splitView = glide.unstable.split_views.get(activeInfo.tabId);
  if (!splitView) {
    clearTrackedSplitViewFocus();
    return;
  }
  requestAnimationFrame(() => {
    const currentSplitView = glide.unstable.split_views.get(activeInfo.tabId);
    if (currentSplitView) {
      markSplitViewPaneFocus(currentSplitView, activeInfo.tabId);
    }
  });
};

glide.autocmds.create("ConfigLoaded", () => {
  splitTabSelectState.larbsSplitTabSelectDetach?.();
  splitTabSelectState.larbsSplitTabActivatedDetach?.();
  const splitTabstrip = document.getElementById("tabbrowser-tabs");
  splitTabstrip?.addEventListener("TabSelect", splitTabSelectHandler, true);
  splitTabSelectState.larbsSplitTabSelectDetach = () => {
    splitTabstrip?.removeEventListener("TabSelect", splitTabSelectHandler, true);
  };
  browser.tabs.onActivated.addListener(splitTabActivatedHandler);
  splitTabSelectState.larbsSplitTabActivatedDetach = () => {
    browser.tabs.onActivated.removeListener(splitTabActivatedHandler);
  };
  void glide.tabs.active().then((tab) => {
    const splitView = glide.unstable.split_views.get(tab.id);
    if (splitView) markSplitViewPaneFocus(splitView, tab.id);
  }).catch((error) => console.debug("Could not mark the active split pane", error));
});

const splitCurrentPage = async () => {
  const tab = await glide.tabs.active();
  if (tab.pinned) {
    throw new Error("Unpin this tab before creating a split view");
  }
  if (glide.unstable.split_views.has_split_view(tab.id)) return;

  const duplicate = await browser.tabs.duplicate(tab.id, { active: true });
  if (duplicate.id === undefined) {
    throw new Error("Glide could not identify the duplicated tab");
  }

  try {
    glide.unstable.split_views.create([tab.id, duplicate.id]);
    const splitView = glide.unstable.split_views.get(duplicate.id);
    if (splitView) markSplitViewPaneFocus(splitView, duplicate.id);
  } catch (error) {
    await browser.tabs.remove(duplicate.id).catch((cleanupError) => {
      console.warn("Could not remove the unused duplicate tab", cleanupError);
    });
    throw error;
  }
};

const splitWithExistingTab = async () => {
  const active = await glide.tabs.active();
  if (active.pinned) {
    throw new Error("Unpin this tab before creating a split view");
  }
  if (glide.unstable.split_views.has_split_view(active.id)) {
    throw new Error("Unsplit this page before choosing another tab");
  }

  const tabs = await browser.tabs.query({ currentWindow: true });
  const candidates = tabs.filter((tab) =>
    tab.id !== undefined
    && tab.id !== active.id
    && !tab.pinned
    && !glide.unstable.split_views.has_split_view(tab.id)
  );
  const options = candidates.length
    ? candidates.map((tab) => ({
      label: tab.title || tab.url || "Untitled tab",
      description: tab.url,
      execute: () => {
        const splitView = glide.unstable.split_views.create([active.id, tab.id!]);
        markSplitViewPaneFocus(splitView, active.id);
      },
    }))
    : [{
      label: "No other eligible tabs",
      description: "Open or unpin another tab first",
      execute: () => {},
    }];

  await glide.commandline.show({
    title: "Split current page with another tab",
    options,
  });
};

const unsplitCurrentPage = async () => {
  const tab = await glide.tabs.active();
  if (glide.unstable.split_views.has_split_view(tab.id)) {
    glide.unstable.split_views.separate(tab.id);
  }
};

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
glide.keymaps.set("normal", "<leader>v", splitCurrentPage, {
  description: "Split current page side by side",
});
glide.keymaps.set("normal", "<leader>V", splitWithExistingTab, {
  description: "Split current page with another open tab",
});
glide.keymaps.set("normal", "<leader>u", unsplitCurrentPage, {
  description: "Unsplit the current page",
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
const moveSuggestionOrSwitchTab = async (direction: "up" | "down") => {
  const activeTab = await glide.tabs.active();
  const splitView = glide.unstable.split_views.get(activeTab.id);
  if (splitView) {
    const otherPane = splitView.tabs.find((tab) => tab.id !== activeTab.id);
    if (otherPane?.id !== undefined) {
      await browser.tabs.update(otherPane.id, { active: true });
      markSplitViewPaneFocus(splitView, otherPane.id);
    }
    return;
  }

  if (await glide.ctx.is_editing()) {
    await glide.keys.send(direction === "down" ? "<ArrowDown>" : "<ArrowUp>", {
      skip_mappings: true,
    });
    return;
  }
  await glide.excmds.execute(direction === "down" ? "tab_next" : "tab_prev");
};
glide.keymaps.set(["normal", "insert"], "<C-j>", async () => {
  await moveSuggestionOrSwitchTab("down");
}, { description: "Other pane, next suggestion, or tab" });
glide.keymaps.set(["normal", "insert"], "<C-k>", async () => {
  await moveSuggestionOrSwitchTab("up");
}, { description: "Other pane, previous suggestion, or tab" });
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

type TabSaverMode = "off" | "moderate" | "balanced" | "maximum";
type TabSaverState = {
  mode: TabSaverMode;
  generation: number;
  running: boolean;
  userSelectedMode: boolean;
  inaccessibleTabs: Map<number, string>;
  intervalId?: ReturnType<typeof setInterval>;
  detachListeners?: () => void;
  ready: Promise<void>;
};

const tabSaverGlobals = glide.g as typeof glide.g & {
  larbsTabSaver?: TabSaverState;
};

const tabSaverPresets: Record<TabSaverMode, { label: string; idleMinutes: number }> = {
  off: { label: "Off", idleMinutes: Infinity },
  moderate: { label: "Moderate · 2 hours", idleMinutes: 120 },
  balanced: { label: "Balanced · 1 hour", idleMinutes: 60 },
  maximum: { label: "Maximum · 30 minutes", idleMinutes: 30 },
};
const tabSaverStorageKey = "larbsGlideTabSaverMode";
// Keep active job applications and live meetings available in every preset.
const tabSaverKeepAliveHosts = [
  "linkedin.com",
  "meet.google.com",
  "teams.microsoft.com",
  "zoom.us",
];

const previousTabSaver = tabSaverGlobals.larbsTabSaver;
if (previousTabSaver) {
  previousTabSaver.generation++;
  if (previousTabSaver.intervalId !== undefined) {
    clearInterval(previousTabSaver.intervalId);
  }
}

const tabSaverState: TabSaverState = {
  mode: "balanced",
  generation: previousTabSaver?.generation ?? 1,
  running: false,
  userSelectedMode: false,
  inaccessibleTabs: new Map(),
  ready: Promise.resolve(),
};
tabSaverGlobals.larbsTabSaver = tabSaverState;

tabSaverState.ready = new Promise<void>((resolve) => {
  glide.autocmds.create("ConfigLoaded", () => {
    void browser.storage.local.get(tabSaverStorageKey).then((saved) => {
      const mode = saved[tabSaverStorageKey];
      if (
        !tabSaverState.userSelectedMode
        && typeof mode === "string"
        && mode in tabSaverPresets
      ) {
        tabSaverState.mode = mode as TabSaverMode;
      }
    }).catch((error) => {
      console.warn("Could not load the saved tab memory preset", error);
    }).finally(resolve);
  });
});

const tabIsOldEnoughToUnload = (
  tab: Browser.Tabs.Tab,
  now: number,
  idleMinutes: number,
) => {
  if (
    tab.id === undefined
    || tab.active
    || tab.pinned
    || tab.incognito
    || tab.discarded
    || tab.autoDiscardable === false
    || tab.audible
    || tab.status !== "complete"
    || tab.lastAccessed === undefined
    || !/^https?:\/\//i.test(tab.url ?? "")
  ) return false;

  let hostname: string;
  try {
    hostname = new URL(tab.url!).hostname;
  } catch {
    return false;
  }
  if (tabSaverKeepAliveHosts.some(
    (host) => hostname === host || hostname.endsWith(`.${host}`),
  )) return false;

  return now - tab.lastAccessed >= idleMinutes * 60_000;
};

const pageHasUnsavedInputOrPlayingMedia = () => {
  const inputs = Array.from(document.querySelectorAll("input, textarea, select"));
  const hasChangedInput = inputs.some((element) => {
    if (element instanceof HTMLInputElement) {
      if (element.type === "file") return element.files?.length;
      if (element.type === "checkbox" || element.type === "radio") {
        return element.checked !== element.defaultChecked;
      }
      return element.value !== element.defaultValue;
    }
    if (element instanceof HTMLTextAreaElement) {
      return element.value !== element.defaultValue;
    }
    if (element instanceof HTMLSelectElement) {
      return Array.from(element.options).some(
        (option) => option.selected !== option.defaultSelected,
      );
    }
    return false;
  });
  const hasEditorContent = Array.from(document.querySelectorAll<HTMLElement>(
    "[contenteditable], [role='textbox']",
  )).some((element) => {
    if (
      !element.isContentEditable
      || element.getAttribute("aria-readonly")?.toLowerCase() === "true"
    ) return false;
    const content = element.innerHTML
      .replace(/<br\s*\/?\s*>/gi, "")
      .replace(/&nbsp;/gi, " ")
      .trim();
    return Boolean(content || element.textContent?.trim());
  });
  const hasPlayingMedia = Array.from(document.querySelectorAll<HTMLMediaElement>(
    "audio, video",
  )).some((media) => !media.paused && !media.ended);

  return hasChangedInput || hasEditorContent || hasPlayingMedia;
};

const tabSaverIsEnabled = () => tabSaverState.mode !== "off";

const runTimedTabSaver = async () => {
  if (tabSaverState.running) return;
  tabSaverState.running = true;
  const generation = tabSaverState.generation;

  try {
    await tabSaverState.ready;
    if (generation !== tabSaverState.generation || !tabSaverIsEnabled()) return;

    const now = Date.now();
    const idleMinutes = tabSaverPresets[tabSaverState.mode].idleMinutes;
    const tabs = await browser.tabs.query({});
    for (const tab of tabs) {
      if (generation !== tabSaverState.generation || !tabSaverIsEnabled()) return;
      if (!tabIsOldEnoughToUnload(tab, now, idleMinutes) || tab.id === undefined) continue;
      if (tabSaverState.inaccessibleTabs.get(tab.id) === tab.url) continue;

      let pageNeedsToStayLoaded: boolean;
      try {
        pageNeedsToStayLoaded = await glide.content.execute(
          pageHasUnsavedInputOrPlayingMedia,
          { tab_id: tab.id },
        );
      } catch {
        // If host permissions prevent inspection, preserve the page contents.
        tabSaverState.inaccessibleTabs.set(tab.id, tab.url ?? "");
        continue;
      }
      if (pageNeedsToStayLoaded || generation !== tabSaverState.generation) continue;

      try {
        const currentTab = await browser.tabs.get(tab.id);
        if (
          generation === tabSaverState.generation
          && tabSaverIsEnabled()
          && tabIsOldEnoughToUnload(
            currentTab,
            Date.now(),
            tabSaverPresets[tabSaverState.mode].idleMinutes,
          )
        ) {
          await glide.tabs.unload(currentTab);
        }
      } catch (error) {
        // A tab can become active or close while the page-safety check runs.
        console.debug("Skipped a tab that changed during memory review", error);
      }
    }
  } catch (error) {
    console.warn("Timed tab unloading could not complete", error);
  } finally {
    tabSaverState.running = false;
  }
};

const clearInaccessibleTab = (tabId: number) => {
  tabSaverState.inaccessibleTabs.delete(tabId);
};
const clearInaccessibleTabOnUrlChange = (
  tabId: number,
  changeInfo: Browser.Tabs.OnUpdatedChangeInfoType,
) => {
  if (changeInfo.url) clearInaccessibleTab(tabId);
};
glide.autocmds.create("ConfigLoaded", () => {
  previousTabSaver?.detachListeners?.();
  browser.tabs.onUpdated.addListener(clearInaccessibleTabOnUrlChange);
  browser.tabs.onRemoved.addListener(clearInaccessibleTab);
  tabSaverState.detachListeners = () => {
    browser.tabs.onUpdated.removeListener(clearInaccessibleTabOnUrlChange);
    browser.tabs.onRemoved.removeListener(clearInaccessibleTab);
  };
});

tabSaverState.intervalId = setInterval(() => {
  void runTimedTabSaver();
}, 60_000);

glide.keymaps.set(switchModes, "<A-S-m>", async () => {
  if (glide.commandline.is_active()) {
    await glide.commandline.close();
    return;
  }

  await tabSaverState.ready;
  await glide.commandline.show({
    title: `Tab memory saver · ${tabSaverPresets[tabSaverState.mode].label}`,
    options: (Object.keys(tabSaverPresets) as TabSaverMode[]).map((mode) => ({
      label: mode === tabSaverState.mode
        ? `${tabSaverPresets[mode].label} · current`
        : tabSaverPresets[mode].label,
      description: mode === "off"
        ? "Disable timed unloading; keep Firefox low-memory unloading"
        : "Unload eligible inactive tabs after this idle time",
      execute: async () => {
        tabSaverState.mode = mode;
        tabSaverState.userSelectedMode = true;
        try {
          await browser.storage.local.set({ [tabSaverStorageKey]: mode });
        } catch (error) {
          console.warn("Could not save the tab memory preset", error);
        }
        if (mode !== "off") void runTimedTabSaver();
      },
    })),
  });
}, { description: "Choose timed tab unloading preset" });

glide.keymaps.set("command", "<C-j>", "commandline_focus_next");
glide.keymaps.set("command", "<C-k>", "commandline_focus_back");

// YouTube owns `m` for mute and Space for playback. Scope native passthrough
// to its tab, duplicating the existing mark and leader sequences locally so
// those prefixes still work without stealing the media keys elsewhere.
const youtubeBufferMappings = [
  "m",
  ...Array.from("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ", (key) => `m${key}`),
  "<Space>",
  "<leader>v",
  "<leader>V",
  "<leader>u",
];
const clearYouTubeBufferMappings = () => {
  for (const lhs of youtubeBufferMappings) {
    glide.keymaps.del("normal", lhs, { buffer: true });
  }
};
const syncYouTubeBufferMappings = async (tabId: number, url: string) => {
  const active = await glide.tabs.active();
  if (active.id !== tabId) return;

  clearYouTubeBufferMappings();
  if (!isYouTubeUrl(url)) return;

  glide.keymaps.set("normal", "m", async () => {
    await forwardYouTubePlayerKey("m");
  }, { buffer: true, description: "YouTube mute when its player is focused" });
  for (const key of "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ") {
    glide.keymaps.set("normal", `m${key}` as `m${string}`, async () => {
      await saveScrollMark(key);
    }, { buffer: true, description: `Save scroll position as ${key}` });
  }
  glide.keymaps.set("normal", "<Space>", async () => {
    await glide.keys.send("<Space>", { skip_mappings: true });
  }, { buffer: true, description: "Pass Space to YouTube or the page" });
  glide.keymaps.set("normal", "<leader>v", splitCurrentPage, { buffer: true });
  glide.keymaps.set("normal", "<leader>V", splitWithExistingTab, { buffer: true });
  glide.keymaps.set("normal", "<leader>u", unsplitCurrentPage, { buffer: true });
};

glide.autocmds.create("UrlEnter", /.*/, ({ tab_id, url }) => {
  void syncYouTubeBufferMappings(tab_id, url).catch((error) => {
    console.debug("Could not sync YouTube keyboard shortcuts", error);
  });
});
glide.autocmds.create("ConfigLoaded", () => {
  void glide.tabs.active().then((tab) => {
    return syncYouTubeBufferMappings(tab.id, tab.url ?? "");
  }).catch((error) => {
    console.debug("Could not initialize YouTube keyboard shortcuts", error);
  });
});

void glide.fs.read("zen-theme.css", "utf8").then(
  (styles) => glide.styles.add(styles, { id: "larbs-zen-migration", overwrite: true }),
  (error) => console.error("Could not load migrated Zen theme CSS", error),
);
