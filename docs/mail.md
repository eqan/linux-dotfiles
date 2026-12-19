# Password prompts and terminal email

## Password prompts

The shell profile and X session export `SUDO_ASKPASS` to
`.local/bin/dmenupass`, which masks password input in dmenu. Use
`sudo -A command` for an explicit dmenu prompt; ordinary terminal `sudo`
continues to prompt in the terminal. GPG passphrase requests use
`pinentry-dmenu`, which masks typed characters and follows the dmenu theme; the
bootstrap installs its GPG Agent and color configuration. The bootstrap copies
the sudo helper with the rest of `.local/bin`.

## Terminal email

The bootstrap installs Neomutt, Mutt Wizard, isync, msmtp, `pass`, GnuPG, and
the `pinentry-dmenu` AUR package.
After bootstrap, initialize a GPG key and password store if needed:

```sh
gpg --full-generate-key
gpg --list-secret-keys --keyid-format LONG
pass init <your-gpg-id>
```

Then run:

```sh
setup-mutt-wizard
```

For Gmail or Google Workspace accounts, Mutt Wizard cannot use the normal
Google password or browser session. Enable 2-Step Verification and create an
App Password at [Google App Passwords](https://myaccount.google.com/apppasswords).
Paste the 16-character App Password without spaces at both hidden Mutt Wizard
prompts; never place it in a command or commit it to the dotfiles.

The helper uses `mw -f` for Google accounts because Gmail folder discovery can
take longer than Mutt Wizard's built-in five-second probe timeout. The bootstrap
also keeps `~/.config/isyncrc` linked to the Mutt Wizard config, so both the
configured `MBSYNCRC` path and older isync defaults work. Use `neomutt` to read
mail and `mail-sync` to synchronize it locally. Opening NeoMutt returns to the
local mailbox immediately while the initial sync runs in the background. It
pulls new Inbox mail first, then other new mail, and backfills older mail only
after new mail finishes. Pressing `o`/`O` starts the same priority sync. The
Inbox priority pull is not capped at 20 because mbsync's `MaxMessages` limits
local mailbox retention and could discard older cached mail. NeoMutt checks
the local mailbox every 10 seconds so new arrivals appear without restarting
it. The Inbox is sorted newest-first. Gmail’s actual
sent mailbox is `[Gmail]/Sent Mail`; the setup helper maps
Neomutt’s sent-record folder and `gs` shortcut there instead of the generic
`Sent` label. Mail sync is pull-only so an interrupted local import cannot
upload duplicate local messages back to Gmail.

NeoMutt owns the recipient, subject, and attachment prompts; Neovim opens only
for the message body, ready to type or paste. The bootstrap builds a pinned
NeoMutt release with a native live suggestion popup in the To, Cc, Bcc, and From
prompts. After two characters, it shows up to five ranked contacts above the
prompt as you type. `Tab` inserts the highlighted address and keeps the prompt
open; `Enter` inserts it and accepts the field. Suggestions are matched in
memory against NeoMutt's already-loaded contact aliases, so typing does not
start helper processes. `Ctrl-T` remains available to query the contact cache
directly. The cache uses a small local SQLite database.
The cache reads only `From`, `Sender`, `Reply-To`, `To`, `Cc`, and `Bcc` mail
headers; it never reads or indexes message bodies. Spam, trash, drafts, and
common automated senders such as `no-reply` and `donotreply` are excluded.
Matches rank by name/address fit, communication count, and recency. It refreshes
at low priority after mail sync; successful outgoing messages add recipients
immediately. The alias list is regenerated with the cache and loaded when
NeoMutt starts. `Ctrl-T` queries the current cache directly, including contacts
added since NeoMutt was opened. The contact query and low-priority Maildir
indexer are native C++ helpers using SQLite, GMime header parsing, and Unicode
case folding; the query returns at most five ranked matches. Clipboard image
history is exported to its gallery one SQLite BLOB at a time, avoiding a
RAM-sized copy of all stored images.

The Gmail special-folder shortcuts are `gd` (Drafts), `gj` (Spam/Junk), `gt`
(Trash), `gs` (Sent), and `ga` (All Mail/Archive). Gmail’s All Mail contains
messages also labeled Inbox or Sent, so enabling it creates intentional local
duplicates; it is required for a complete Archive view.
Threads are expanded by default, with recently active threads and their newest
replies first. The index uses NeoMutt's author/recipient field to label sent
messages `To:` and incoming messages `From:`, removes repeated reply/forward
prefixes from displayed subjects, and uses a narrow tree so deep threads remain
readable. `Enter` opens the conversation viewer on its newest message; `F4`
opens the selected email in NeoMutt's regular pager. The `%Z` status column
clears the unread marker as soon as you open a message. In the regular pager,
`T` hides deeper quoted text while preserving one quote level; `S` skips to the
next unquoted section. Press `Esc` then `V` to toggle collapse or expansion of
all threads.

Neomutt uses the included Gruvbox Dark palette, matching the terminal and dwm
colors. It colors new, flagged, and tagged messages distinctly and keeps the
sidebar, status line, headers, quotes, and links within the same palette.
The st default background uses dwm's `#1d2021`; its existing opacity remains
unchanged.

In Neomutt, the index and pager headers show the main actions: `r` replies,
`R` replies to all, `m` starts a message, `F6` copies, `F9` translates, `o`
syncs mail, and `Ctrl-B`/`F8` opens Links mode. Use `gs` for Gmail Sent. Press `Ctrl-B` or `F8` in
the index or message view to enter link mode. It displays the message text with
the selected hyperlink highlighted in place, so the company, role, and location
remain visible while you navigate. LinkedIn company and title links are grouped
as one entry per job. The mode starts on the first job and shows its title and
work arrangement separately. Each job title in the displayed message also gets
its own annotation, for example `Senior Engineer [Switzerland (Remote)]` or
`Platform Engineer [Not stated]`. Tab or the arrow keys move between jobs and
other links; `c` copies the selected URL, Enter opens it in Glide Browser, Page
Up/Page Down scroll the message, and `q`/Escape returns. The Neomutt status
lines show `Ctrl-B: Links` as a reminder. HTML-only messages also render in the
pager through Lynx.

Press `F9` in the message index or pager to translate the readable message
body to English. The source language is detected automatically, and the
translation opens in a separate pager; the original message stays unchanged.
The helper sends sections concurrently to Google Translate using a POST body,
and shows a status while it waits. If Google's web endpoint is unavailable, it
falls back to Translate Shell. It uses Google's web translation endpoint, not
the paid Cloud Translation API. Pressing `F9` sends the message body to Google;
use it only for messages you are comfortable translating online.

Press `F6` in the index or message pager to copy the selected email's readable
authored content; quoted reply lines and their attribution are removed. Press
`F7` in the index or open message pager to open the conversation viewer. It
starts on the newest email, shows sent messages as `To:` and received messages
as `From:`, and displays the new response without the old quoted history. Press
`t` to show or hide that history; nested quoted replies are shown as separate
selectable entries with their `>` prefixes removed. HTML blockquotes and
RFC 3676 `format=flowed` text are normalized so quoted replies use the same
navigation in both formats. `j`/`k` or the arrow keys move through emails and
quoted replies, and `F6` copies the selected content without quote prefixes.
Press `q` to return to the index or the same open message where you started.
The viewer reads the thread NeoMutt already loaded and restores your previous
tags. Lowercase `v` continues to open attachments. From the index or pager,
press `Esc` then `F6` to copy the whole response thread, with sender, date, and
subject labels.
In Links mode, `F6` copies the rendered message text, including job
work-arrangement annotations; lowercase `c` still copies only the selected
URL.

On the compose screen, lowercase `a` opens `lf` to attach files. Use Space to
select files, `l` to confirm, and `q` to cancel. Uppercase `A` attaches a
message, and `Esc` then `a` opens NeoMutt's built-in attachment browser.

If Gmail rejects a PDF with a `552 5.7.0` security message, select it in `lf`
and press `P`. This creates a separate `*-no-annotations.pdf` using
Ghostscript; its page links, forms, and annotations are removed, while the
original stays untouched. Review the rebuilt file before attaching it, since
PDF links and digital signatures will no longer work. This can help with a
document-level trigger, but Gmail can also block message text or links, so it
cannot guarantee acceptance. If Gmail still rejects it, simplify the message
or share the PDF through Google Drive.
