# Password prompts and terminal email

## Password prompts

The shell profile and X session set `SUDO_ASKPASS` to `.local/bin/dmenupass`.
Use `sudo -A command` for a masked dmenu prompt; ordinary terminal `sudo`
continues to prompt in the terminal.

GPG passphrase requests use `pinentry-dmenu`, which masks typed characters
and follows the dmenu theme. Bootstrap installs its Agent and color config,
and copies the sudo helper with the rest of `.local/bin`.

## Set up NeoMutt

Bootstrap installs NeoMutt, Mutt Wizard, isync, msmtp, `pass`, GnuPG, and the
`pinentry-dmenu` AUR package. If needed, create a GPG key and initialize the
password store:

```sh
gpg --full-generate-key
gpg --list-secret-keys --keyid-format LONG
pass init <your-gpg-id>
```

Then create the mail account:

```sh
setup-mutt-wizard
```

For Gmail or Google Workspace, Mutt Wizard cannot use the regular Google
password or browser session. Enable 2-Step Verification and create an
[App Password](https://myaccount.google.com/apppasswords). Paste it without
spaces at both hidden Mutt Wizard prompts. Never put it in a command or commit
it to the dotfiles.

### What is tracked

Shared settings and the Gruvbox theme live in `.config/mutt/x210ai.muttrc` and
`.config/mutt/gruvbox.muttrc`. Bootstrap attaches them to an existing account;
`setup-mutt-wizard` attaches them after creating a new one.

Generated `muttrc`, account files, contacts, and mail transport configs stay
local because they contain account-specific paths and private data. Git ignores
those generated files if they appear in the config checkout.

The helper uses `mw -f` for Google accounts because Gmail folder discovery can
exceed Mutt Wizard's five-second probe timeout. Bootstrap also keeps
`~/.config/isyncrc` linked to the Mutt Wizard config so both `MBSYNCRC` and
older isync defaults work.

## Mail synchronization

Use `neomutt` to read mail and `mail-sync` to synchronize it locally. NeoMutt
opens the local mailbox immediately. Its startup hook queues a background sync
that waits for NeoMutt to close before changing Maildir files; no always-running
sync daemon is configured.

The sync order is:

1. Pull new Inbox mail.
2. Pull other new mail.
3. Backfill older mail after new mail finishes.

Press `o` or `O` to queue the same priority sync. The Inbox pull is not capped
at 20 because mbsync's `MaxMessages` limits local mailbox retention and could
discard older cached mail. NeoMutt checks the local mailbox every 10 seconds,
so synced messages appear without restarting it. Mail sync is pull-only, which
prevents an interrupted import from uploading local duplicates to Gmail.

## Contacts and composing

Address lookup uses NeoMutt's query command and a local SQLite contact cache.
Press `Ctrl-T` in an address field to search it. The bootstrap uses the
packaged NeoMutt binary, not a custom patched build.

The cache reads only `From`, `Sender`, `Reply-To`, `To`, `Cc`, and `Bcc`
headers. It never indexes message bodies. Spam, trash, drafts, and common
automated senders such as `no-reply` and `donotreply` are excluded. Results
rank by name/address fit, communication count, and recency, with at most five
matches.

Mail sync refreshes the cache at low priority; successful outgoing messages
add recipients immediately. NeoMutt loads the regenerated alias list at
startup, while `Ctrl-T` queries the current cache and includes newly added
contacts. The native C++ query and Maildir indexer use SQLite, GMime header
parsing, and Unicode case folding.

NeoMutt owns the recipient, subject, and attachment prompts. Neovim opens for
the message body only. On the compose screen, lowercase `a` opens `lf` to
attach files; use Space to select, `l` to confirm, and `q` to cancel.
Uppercase `A` attaches a message, and `Esc` then `a` opens NeoMutt's
attachment browser.

## Inbox and message navigation

The Inbox is sorted newest-first. Threads are expanded by default, with recent
threads and their newest replies first. The index labels sent messages `To:`
and incoming messages `From:`, removes repeated reply/forward prefixes, and
uses a narrow tree for deep threads.

| Key | Action |
| --- | --- |
| `r` / `R` | Reply / reply to all |
| `m` | Compose a message |
| `Enter` | Open the conversation viewer on its newest message |
| `F4` | Open the selected message in NeoMutt's regular pager |
| `T` | Hide deeper quoted text while keeping one quote level |
| `S` | Skip to the next unquoted section in the regular pager |
| `Esc`, then `V` | Collapse or expand all threads |
| `v` | Open attachments |

The `%Z` status column clears the unread marker when a message is opened.
Gmail's actual Sent folder is `[Gmail]/Sent Mail`; the setup helper points the
sent-record setting and `gs` shortcut there instead of the generic `Sent`
folder.

Gmail folder shortcuts are `gd` (Drafts), `gj` (Spam/Junk), `gt` (Trash),
`gs` (Sent), and `ga` (All Mail/Archive). Gmail's All Mail includes messages
also labeled Inbox or Sent, so enabling it creates intentional local
duplicates. It is needed for a complete Archive view.

NeoMutt uses the included Gruvbox Dark palette to match the terminal and dwm.
New, flagged, and tagged messages have distinct colors. The sidebar, status
line, headers, quotes, and links use the same palette. st's default background
is dwm's `#1d2021`; its existing opacity is unchanged.

## Links mode

Press `Ctrl-B` or `F8` in the index or message view to enter Links mode. It
shows the message with the selected hyperlink highlighted in place, keeping
company, role, and location text visible. LinkedIn company and job-title links
are grouped by job. The mode starts on the first job and annotates each title
with its work arrangement, such as `Senior Engineer [Switzerland (Remote)]`
or `Platform Engineer [Not stated]`.

Use Tab or the arrow keys to move between jobs and links. Press `c` to copy a
URL, Enter to open it in Glide, Page Up/Page Down to scroll, and `q` or `Esc`
to return. The status line shows `Ctrl-B: Links`. HTML-only messages render
through Lynx. In Links mode, `F6` copies the rendered message, including job
annotations; lowercase `c` still copies only the selected URL.

## Translate and copy messages

Press `F9` in the index or pager to translate the readable message body to
English. The source language is detected automatically, and the translation
opens in a separate pager. The helper sends sections concurrently to Google
Translate using a POST body, displays progress, and falls back to Translate
Shell if Google's web endpoint is unavailable. It uses Google's web endpoint,
not the paid Cloud Translation API. `F9` sends the message body to Google, so
use it only for messages you are comfortable translating online.

| Key | Action |
| --- | --- |
| `F6` | Copy the selected email's readable authored content |
| `F7` | Open the conversation viewer |
| `Esc`, then `F6` | Copy the response thread with sender, date, and subject |

The copy helper removes quoted reply text and attribution. In the conversation
viewer, press `t` to show or hide quoted history. Nested replies appear as
separate selectable entries without their `>` prefixes. HTML blockquotes and
RFC 3676 `format=flowed` text use the same navigation. `j` / `k` or the
arrow keys move through messages and quotes; `F6` copies the selection
without quote prefixes. Press `q` to return to the index or the message you
started from. The viewer reads the thread NeoMutt already loaded and restores
your previous tags.

The message body is copied without quoted reply lines. The clipboard image
gallery exports one SQLite BLOB at a time to avoid copying its entire history
into RAM.

## PDF attachment workaround

If Gmail rejects a PDF with a `552 5.7.0` security message, select it in `lf`
and press `P`. This creates a separate `*-no-annotations.pdf` through
Ghostscript; page links, forms, and annotations are removed, while the
original stays untouched. Review the rebuilt file before attaching it because
PDF links and digital signatures will no longer work.

This may address a document-level trigger, but Gmail can also block message
text or links. It cannot guarantee acceptance. If Gmail still rejects the
message, simplify it or share the PDF through Google Drive.
