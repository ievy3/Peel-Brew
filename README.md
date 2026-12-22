<div align="center">

**English** · [한국어](README.ko.md) · [简体中文](README.zh-CN.md)

<img src="docs/images/peel-brew.png" width="260" height="260" alt="Peel Brew">

# Peel Brew

[![Release v0.1.0](https://img.shields.io/badge/Release-v0.1.0-2ea44f)](https://github.com/ievy3/Peel-Brew/releases/tag/v0.1.0) [![GitHub Downloads](https://img.shields.io/github/downloads/ievy3/Peel-Brew/total?label=GitHub%20Downloads)](https://github.com/ievy3/Peel-Brew/releases) ![Games: 43](https://img.shields.io/badge/Games-43-f46a06) [![License: GPL-3.0-or-later](https://img.shields.io/badge/License-GPL--3.0--or--later-1f6feb)](LICENSE)

A small homebrew store for the RG DS Plus and RG DS: find open-source Nintendo 3DS homebrew and play it in Peel 3DS.
Up to v0.1.1-dev it was called Peel Brew 3DS.

**[v0.1.0 · Release](https://github.com/ievy3/Peel-Brew/releases/tag/v0.1.0)** · BananaOS 0.8.0

**[Download ZIP · AArch64 · 2.6 MiB](https://github.com/ievy3/Peel-Brew/releases/download/v0.1.0/Peel-Brew-3DS-v0.1.0-BananaOS-aarch64.zip)** · [Install](#install) · [User guide](docs/manual.md)

<img src="docs/screenshots/device/02-discover.png" width="260" alt="Game list"> <img src="docs/screenshots/device/05-progress.png" width="260" alt="Download"> <img src="docs/screenshots/device/08-library.png" width="260" alt="Library">

</div>

- **43 entries**: 20 homebrew games and 23 ports.
- Every file comes over HTTPS from the developer's own GitHub release and must match the SHA-256 we recorded.
- Every entry shows its compatibility: Playable, Partial, Broken or Untested, with the versions, device and date of the test.
- New games and new versions arrive with the online game list, without installing the app again.
- Your own files are never replaced or deleted. Nothing runs in the background and nothing starts by itself.
- English, 한국어, 简体中文, 繁體中文.

It contains no emulator and no games. Commercial game files, CIA installs and install scripts are not supported.

## Ports

Ports have their own tab. Most need files from your own copy of the original game. The store says which ones before the
download, and neither provides nor links to them. Ports we could not play are marked Untested.

## Why a game may not be listed

We reviewed games from Universal-DB, several wikis and other public lists. A game is left out when any of these applies:

| Reason | What it means |
|---|---|
| **No clear licence** | The developer has not given permission to pass it on, or the terms are unclear. Free to download is not the same as free to redistribute. |
| **Commercial data inside** | The file contains art, sound, levels or code taken from a commercial game. |
| **Points to unlicensed files** | The program or its instructions lead to game files without the owner's permission. |
| **Copies a commercial game** | It reuses the name, characters or distinctive design of a commercial game. The ports tab is separate: it lists programs that need your own original. |
| **Unknown origin of assets** | Nobody says where the art, music, sounds or fonts come from, even if the code has a licence. |
| **No official file we can install** | There is no `.3dsx` in the developer's GitHub release: only a CIA or an archive, a forum attachment, a file host, or a copy uploaded by someone else. |
| **File changes under the same version** | The developer replaces files without a new version, so a fixed checksum cannot work. |
| **Does not run, or not tested enough** | It fails in Peel 3DS, or we could not confirm real play. Ports may be listed as Untested instead. |
| **Not a complete game** | A demo, an editor or an unfinished prototype, or it needs hardware the device does not have. |

Being left out says nothing about the quality of a game. Most can be reviewed again once the developer adds a licence,
names the sources of the assets, or publishes a `.3dsx` release. This is our own reading of the licences, not legal advice.

**Developers and rights holders:** if something about your work is wrong, or you want it removed, please open an issue.

## Install

[Download the ZIP](https://github.com/ievy3/Peel-Brew/releases/download/v0.1.0/Peel-Brew-3DS-v0.1.0-BananaOS-aarch64.zip) and unpack it at the root of SD card 1, or install it over SSH:
see the [user guide](docs/manual.md). "Peel Brew" then appears next to the other store apps ("Peel Brew 3DS" in v0.1.1-dev and earlier). Games are saved to
`roms/3ds/Homebrew` and are listed by Peel 3DS, not by the BananaOS menu.

Some games stop or stay silent without `3ds/dspfirm.cdc`. Installing one of them creates that file, empty, in Peel's SD
folder if it is missing. It is the only file the app writes outside `roms/3ds/Homebrew` and its own folder.

Tested on an RG DS Plus with BananaOS 0.8.0 and Peel 3DS 0.2.10. The RG DS and BananaOS 0.8.1 are not tested yet. Sound was
not checked. See the [test results](docs/test-results.ko.md) and [screenshots](docs/screenshots/README.ko.md) (Korean).

## Build

In WSL or Linux with `g++-aarch64-linux-gnu` and the arm64 headers of FreeType, libpng, libdrm and libcurl:

```
python3 scripts/pbdb.py all              # game data: fetch, licences, links, checksums, images, build
python3 scripts/pbdb.py publish          # copy the list to database/online; stores read it from there after a push
bash scripts/build.sh device             # the aarch64 program
bash tests/run.sh                        # download and storage checks (address sanitizer)
bash scripts/build.sh host && bash scripts/render.sh build/render      # every screen, 4 languages, 2 panel sizes
python3 scripts/package.py /root/build/peel-brew/device/peel-brew      # release/*.zip and SHA256SUMS
```

## Credits

Made by **NP**. Thank you to:

- **The developers of every listed game and port.** Their names, licences and source repositories are in
  [THIRD_PARTY.md](THIRD_PARTY.md), and each developer is shown in the app.
- **[Universal-Team](https://github.com/Universal-Team/db)** for Universal-DB, the starting point of the game list.
- **[BananaLinux](https://github.com/Bananalinux/BananaLinux)** for BananaOS and the MIT-licensed display, text and input code used here.
- **[Azahar](https://github.com/azahar-emu/azahar)**, the emulator that Peel 3DS is built on.
- **[Noto CJK](https://github.com/notofonts/noto-cjk)** for the Noto Sans KR font (OFL-1.1).
- **[devkitPro](https://devkitpro.org/)** and the 3DS homebrew community, whose tools made these games possible.

> Data from Universal-DB by Universal-Team.
> Compatibility information and additional metadata are maintained by the Peel Brew project.
> Peel Brew is an independent project and is not affiliated with Universal-Team.

Placeholder and status art, the picture at the top, and the icons and store pictures of games whose repository has none were
made for this project: new drawings without original logos or characters, or captures of the running game. Drawn store
pictures are marked as not being screenshots.

## Licence

The code and artwork of Peel Brew are under the MIT License ([LICENSE](LICENSE)). The game list in `database/` uses data
from Universal-DB and is under the GNU GPL, version 3 or later ([database/LICENSE](database/LICENSE)). Games, pictures from
their repositories and third-party parts keep their own licences. Not affiliated with Nintendo, BananaOS, Azahar or the developers of the listed games. Game names belong
to their owners.
