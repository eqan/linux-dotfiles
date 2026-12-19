# Clipboard history

Press `Ctrl+Shift+H` to show the clipboard overlay. It opens in Vim navigation:
`j`/`k`, `gg`, `G`, and `Ctrl+d`/`Ctrl+u` move through history. Press `i`
to enter insert mode and search the full saved history. Arrow keys select results;
`Ctrl+h`/`Ctrl+k` move to the previous result and `Ctrl+j`/`Ctrl+l` move to the
next while keeping the search field focused, so you can continue typing without
reaching for the mouse.
`Ctrl+Space` toggles modes. `Enter` restores the selection to the focused
application and `Esc` closes the overlay. It also closes when focus
moves to another application or a dwm shortcut is used, including a workspace
switch. Text is restored through the UTF-8 clipboard target; images use PNG.
The history database is stored under
`$XDG_CACHE_HOME/clipboard/` (normally `~/.cache/clipboard/`).

The overlay creates 160-pixel-wide image previews without blocking search and
retains the original PNG for restore. It loads entries in pages of 50, starts
loading the next page with about 20 entries left, and preserves the visible row,
its position in the viewport, and the selection while appending results. Capture
is capped at 32 MiB per item. Duplicate content updates its copy count and
recency instead of creating another row; the picker shows that count and lists
the most recently copied entries first when the search field is empty. Search
results put the most frequently copied matching entries first, then rank by exact phrases, token
matches, prefixes, and typo tolerant fuzzy matches. Accents are ignored while
matching. New input cancels stale page requests so results from an earlier
query cannot replace the current search. Search normalizes clipboard text once
per picker-daemon session and caches fuzzy tokens for the active history,
avoiding a full UTF-8 normalization pass on every keystroke. Existing results
stay visible while the next query runs; result rows are added in small batches
so GTK can process typing and navigation between batches.
