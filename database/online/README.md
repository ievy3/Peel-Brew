# Published game list

Peel Brew 3DS reads `v1/catalog.json` from here when it opens. Other apps may read it as well:

`https://raw.githubusercontent.com/ievy3/Peel-Brew-3DS/main/database/online/v1/catalog.json`

- `revision` grows with every published list. `content` changes when a game or a picture does.
- `games`: name, developer, descriptions, controls, licence, and the developer's own download (`url`, `size`, `sha256`, always a `.3dsx`).
  Check the size and the SHA-256 after downloading.
- `games[].port`: not empty for ports of commercial games. With `original` filled in, the player needs files from their own copy.
  `folder` is where Peel 3DS expects them; other emulators use other folders.
- `games[].compat`: our tests in Peel 3DS only. It says nothing about other emulators.
- `pictures`: size and SHA-256 of the files in `v1/images/`.

A change that old readers cannot understand will get a new folder (`v2`).

The list is under the GNU GPL, version 3 or later (`database/LICENSE`). Please keep the credit:
"Data from Universal-DB by Universal-Team". Pictures taken from a game's repository keep the licence of that game;
[THIRD_PARTY.md](../../THIRD_PARTY.md) says which ones.

Do not edit these files by hand: run `pbdb.py build`, then `pbdb.py publish`.
To take a published list back, do not only revert the commit: stores ignore a lower `revision`. Correct the records, then build
and publish again. In a fresh clone, add `--version` with a new name to `build`.
