# Torlink

Torlink's TUI already provides Vim-style `h`, `j`, `k`, and `l` movement. The
local package recipe patches completion behavior so finished TUI downloads stop
instead of seeding. To opt into seeding for a run, launch it with
`TORLINK_SEED_ON_COMPLETE=1 torlnk`.

The local package also adds TorrentGalaxy (`torrentgalaxy.net`) search to the
Games, Movies, TV and Anime tabs, using the site's JSON search endpoint. Each tab
gets the 50 most-seeded matches. The endpoint is undocumented, so it may change.
TorrentGalaxy games come from many uploaders; check who posted what you run.

## Books

The Books tab (`torlnk search <query> --category books`) searches Library
Genesis, The Pirate Bay, and TorrentGalaxy. There is nothing to browse on
Library Genesis, so its rows (tagged `LG`) appear only for a search.

`LG` rows are plain HTTPS downloads, not torrents. They go to the usual download
folder, honor `--interface`, and are checked against their MD5 before the file
gets its name. Pausing one starts it over on resume. The mirrors in use are
`libgen.vg`, `libgen.la`, and `libgen.gl`, listed in `src/sources/bookLink.ts`;
if they all move, search and download stop working until that list is updated.

## Patches

The changes are source patches applied, in this order, to the upstream release
before it is built: `torrentgalaxy.patch`, `no-auto-seed.patch`, `books.patch`.

The dotfiles bootstrap installs `webtorrent-cli` and fetches the matching
package from this dotfiles repository's GitHub release. The installer verifies
the checksum and package version before installing it with pacman.

## Build remotely with GitHub Actions

`.github/workflows/build-torlink-package.yml` builds the patched x86_64 Arch
package on GitHub Actions when `PKGBUILD` or a patch changes on `main`, then
publishes it as a versioned prerelease asset. The bootstrap records the
GitHub `owner/repo` from the clone's `origin` URL. After pushing the workflow
and recipe, wait for its Actions run to publish the matching package release;
the installer downloads the release matching the local recipe version.

```sh
.config/larbs/install-torlink
```

Use `.config/larbs/install-torlink --local` to build on this machine, or
`--package /path/to/package.pkg.tar.zst` to install a downloaded package. The
installer checks SHA-256, package name, version, and architecture. This release
asset is a pacman package, not a standalone executable: Node.js and
`webtorrent-cli` remain runtime dependencies, so remote building saves local
build resources but does not reduce Torlink's RAM use while running. Increment
`pkgrel` whenever a local patch changes so the installed package version advances.

Build/update the locally patched AUR package from this directory with:

```sh
yay -S --needed webtorrent-cli
makepkg -si
```

The current `webtorrent-cli` package lacks its optional native WebRTC module;
Torlink prints a notice at launch, while TCP/UDP peers remain available. Its
package build also reported 18 npm audit findings (2 critical, 14 high, and 2
moderate) in the dependency tree.

When updating Torlink, update `pkgver` and both upstream checksums, and refresh
either patch if it no longer applies. Keep `epoch`: it is what stops `yay -Syu`
from replacing this build with the AUR one, so new releases are not installed
until you update the recipe here.
