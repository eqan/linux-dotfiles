# Clipboard history

## Open and navigate

Press `Ctrl+Shift+H` to open or hide the clipboard overlay. It opens in Vim
navigation mode.

| Key | Action |
| --- | --- |
| `j` / `k`, `gg` / `G` | Move through clipboard history |
| `Ctrl+d` / `Ctrl+u` | Move down / up through history |
| `i` | Enter Insert mode and focus the search field |
| `Ctrl+Space` | Switch between navigation and Insert modes |
| `Enter` | Restore the selected item to the focused application |
| `Esc` | Close the overlay |

In Insert mode, use the arrow keys to select results while keeping the search
field focused. `Ctrl+h` / `Ctrl+k` select the previous result;
`Ctrl+j` / `Ctrl+l` select the next. This lets you keep typing without using
the mouse.

The overlay also closes when focus moves to another application or you use a
dwm shortcut, including switching workspaces. Text is restored through the
UTF-8 clipboard target; images are restored as PNG.

## Search and results

Search covers saved text and ranks matches in this order:

1. Frequently copied matching entries.
2. Exact phrases.
3. Token matches and prefixes.
4. Typo-tolerant fuzzy matches.

Matching ignores accents. When the search field is empty, the list is ordered
by most recently copied. Duplicate content updates its copy count and
recency instead of creating another row.

New input cancels stale page requests, so old results cannot replace the
current search. Existing results stay visible while a query runs, and new
rows are added in small batches so GTK can process typing and navigation.
Search text is normalized once per picker-daemon session, and fuzzy tokens
are cached for the active history.

## Storage and images

The history database lives under `$XDG_CACHE_HOME/clipboard/`, normally
`~/.cache/clipboard/`. Capture is limited to 32 MiB per item. The history
keeps up to 300 recent, deduplicated entries.

Image previews are 160 pixels wide and load without blocking search. Entries
load in pages of 50; the next page starts loading when about 20 entries
remain. Adding a page preserves the visible row, its viewport position, and
the current selection. The original PNG remains stored for restore.
