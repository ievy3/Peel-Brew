# Third-party material

The code and artwork of Peel Brew 3DS are licensed under MIT (`LICENSE`). The game list is licensed under
GPL-3.0-or-later because it uses Universal-DB data (`database/LICENSE`; `GAME-LIST-GPL-3.0.txt` in the package).

> Data from Universal-DB by Universal-Team.
> Compatibility information and additional metadata are maintained by the Peel Brew 3DS project.
> Peel Brew 3DS is an independent project and is not affiliated with Universal-Team.

Not affiliated with Nintendo, BananaOS, Azahar or the developers of the listed games.

## In the package

| What | Licence | Where from | Changes |
|---|---|---|---|
| Display, colour and input code, text rasteriser (`third_party/banana`) | MIT | [BananaLinux](https://github.com/Bananalinux/BananaLinux) v0.8.1 | none; checksums in `third_party/banana/SHA256SUMS` |
| Noto Sans KR, one weight (`assets/fonts/NotoSansKR-600.ttf`) | OFL-1.1 | [Noto CJK](https://github.com/notofonts/noto-cjk) | single static weight; licence text next to it |
| App icon (`assets/icons`) | project artwork | NP | the approved file, byte for byte |
| Placeholders, states, category and progress art (`assets/images`) | project artwork | made for this project with Codex CLI, drawn by `assets/make_art.py` | – |
| Game list data (names, developers, dates) | see below | [Universal-DB](https://github.com/Universal-Team/db) | reduced to the fields we use |
| Project picture (`docs/images`) | project artwork | made for this project with Claude Code, drawn after the app icon | – |
| Game icons and store pictures marked "our drawing" (`database/source/images`) | project artwork | made for this project with Claude Code, drawn by `assets/make_store_art.py` | – |
| Store pictures marked "our capture" (`database/source/images`) | the licence of each game | captured by us from the running game | – |
| Game icons and screenshots marked "repository" | the licence of each game | the source repository of each game | resized |

## Used from BananaOS at run time, not shipped

glibc, libstdc++, libcurl, OpenSSL, FreeType, libpng, zlib, libdrm, the CA certificate bundle, Inter and Fusion Pixel fonts.

## Universal-DB

Universal-DB collects public facts about homebrew and links to each developer's own release. This project keeps an
unchanged-value snapshot (`database/source/universal-db.json`) apart from its own notes (`database/source/games`,
`database/compatibility`). Universal-DB's UniStore install scripts are neither downloaded nor run.

## Games

No game is included in this repository or in the package. The app downloads each file from its developer's GitHub release,
and only the exact version whose SHA-256 we recorded. Licences were read in the source repository on 2026-12-19:

| Game | Developer | Licence | Icon | Screenshot |
|---|---|---|---|---|
| [2048 3DS Port](https://github.com/0rientd/2048-port-3ds) | Carlos '0rientd' Henrique | MIT | repository | our capture |
| [2048-3D](https://github.com/MrJPGames/2048-3D) | Jasper Peters | GPL-3.0-only | our drawing | our capture |
| [3DElf](https://github.com/SuperSaiyajinStackZ/3DElf) | StackZ | GPL-3.0-only | repository | repository |
| [Chess Quest 3DS](https://github.com/LunaSkyx/ChessQuest3ds) | LunaSkyx | GPL-3.0-or-later | our drawing | our capture |
| [Cube Adventures](https://github.com/TheHighTide/CubeAdventures) | HiggyTiggy | Apache-2.0 | our drawing | our capture |
| [EggStrike 3DS](https://github.com/PrevolveCodes/EggStrike3DS) | Prevolve | MIT | our drawing | our capture |
| [Freeciv 3DS](https://github.com/xPsycho999/freeciv3ds) | xPsycho999 | GPL-2.0-or-later | repository | our capture |
| [HexIsoPath](https://github.com/LiquidFenrir/HexIsoPath) | LiquidFenrir | MIT | repository | our capture |
| [Ludo3DS](https://github.com/SuperSaiyajinStackZ/Ludo3DS) | StackZ | GPL-3.0-only | repository | repository |
| [Many Bricks 3DS](https://github.com/463861437/many-bricks-3ds) | Xiaoguai | GPL-3.0-or-later | our drawing | our capture |
| [Mars3DS](https://github.com/BotRandomness/Mars3DS) | Bot Studio | MIT | repository | repository |
| [Mazethingie](https://github.com/joyrider3774/mazethingie_embedded) | Willems Davy | MIT | our drawing | our capture |
| [Pet the cat!](https://github.com/Pet-the-cat/pet_the_cat_3ds_tui) | Tom Olivier | MIT | our drawing | our capture |
| [Pickr](https://github.com/FlagBrew/Pickr) | Bernardo Giordano | MIT | our drawing | our capture |
| [PieceDuel](https://github.com/lafiabrew/3ds_pieceduel) | lafiabrew | MIT | our drawing | our capture |
| [Rubido](https://github.com/joyrider3774/rubido_embedded) | Willems Davy | MIT | our drawing | our capture |
| [Snake for 3DS](https://github.com/Zachary-Rude/Snake-for-3DS) | Zachary Rude | MIT | repository | our capture |
| [StackMill](https://github.com/SuperSaiyajinStackZ/StackMill) | StackZ | GPL-3.0-only | repository | repository |
| [Terminal Clicker](https://github.com/necanna/termiclicker3ds) | necanna | MIT | repository | our capture |
| [Znax](https://github.com/joyrider3774/znax_embedded) | Willems Davy | MIT | our drawing | our capture |

Our drawings use no logo, character or file of the original games. Store pictures we drew say that they are not screenshots.

### Ports

Ports of commercial games are listed on their own tab. They are programs only: the store says which original game and which
files the player needs, and neither provides nor links to those files. Releases that carry game art, sound or levels
without permission are not offered (a 48x48 menu icon inside a file is the one exception; the store does not show it).
The names belong to their owners and only say what a program is made for.

| Port | Developer | Licence of the port | Original game needed | Icon | Screenshot |
|---|---|---|---|---|---|
| [acww-port](https://github.com/toomium/acww-port) | toomium, Lucina | GPL-3.0-only | Animal Crossing: Wild World (DS, USA Rev 1) | our drawing | our drawing |
| [Blake Stone 3DS](https://github.com/xXNukem/bstone-3ds) | xXNukem, Boris I. Bendovsky | GPL-2.0-or-later | Blake Stone: Aliens of Gold (DOS) | our drawing | our drawing |
| [Bugdom](https://github.com/carrotcreamsoup/Bugdom) | Pangea Software, carrotcreamsoup | CC-BY-NC-SA-4.0 | none: the complete game, released again with permission | our drawing | our capture |
| [Cro-Mag Rally](https://github.com/carrotcreamsoup/CroMagRally) | Pangea Software, carrotcreamsoup | CC-BY-NC-SA-4.0 | none: the complete game, released again with permission | our drawing | our capture |
| [CTR-3D](https://github.com/zando95/CTR-3D) | zando95 | GPL-3.0-only | Crash Team Racing (PS1, USA) | our drawing | our drawing |
| [Dethrace](https://github.com/MrHuu/dethrace-3ds) | MrHuu | GPL-3.0-only | Carmageddon (PC, 1997) | our drawing | our drawing |
| [DevilutionX](https://github.com/diasurgical/DevilutionX) | Diasurgical | Sustainable-Use-1.0 | Diablo (PC) | our drawing | our drawing |
| [Doom RPG RE](https://github.com/iNdioNicarao/DoomRPG-RE-3DS) | iNdioNicarao | GPL-3.0-only | Doom RPG (phone, BREW version) | our drawing | our drawing |
| [G-Diffuser 3DS](https://github.com/cruxxxxxx/gdx-3ds) | cruxxxxxx, Zorkats, inspectredc | MIT | F-Zero X (N64, USA) | our drawing | our drawing |
| [HK3DS](https://github.com/silviognotti/HK3DS) | silviognotti | MIT | Hollow Knight (PC, Steam or GOG) | our drawing | our drawing |
| [ioQuake3DS](https://github.com/masterfeizz/ioQuake3DS) | MasterFeizz | GPL-2.0-or-later | Quake III Arena (PC, 1.32) | our drawing | our drawing |
| [JFShadowWarrior](https://github.com/MrHuu/jfsw-3ds) | MrHuu | GPL-2.0-or-later | Shadow Warrior (PC, 1997) | our drawing | our drawing |
| [NBlood](https://github.com/MrHuu/jfblood-3ds) | MrHuu | GPL-2.0-only | Blood (PC, DOS version) | our drawing | our drawing |
| [Postal 1 3DS](https://github.com/Taifuoguru/Postal-1-3DS) | Taifuoguru | GPL-2.0-only | Postal (PC, 1997) | our drawing | our drawing |
| [PrBoom+](https://github.com/Voxel9/PrBoom-Plus-3DS) | Voxel9 | GPL-2.0-or-later | Doom or Doom II (PC) | our drawing | our drawing |
| [Project 3DS](https://github.com/j-v/Project-3DS) | j-v, Hydr8gon | GPL-3.0-or-later | Project DIVA Future Tone or Mega Mix | our drawing | our drawing |
| [sm-3ds](https://github.com/tinaut1986/sm-3ds) | tinaut1986 | MIT | Super Metroid (SNES, Japan/USA) | our drawing | our drawing |
| [smw3ds](https://github.com/VibeMonkey999/smw3ds) | VibeMonkey999 | MIT | Super Mario World (SNES, USA) | our drawing | our drawing |
| [Sonic CD (2011)](https://github.com/Voxel9/Sonic-CD-11-3DS-Redux) | Voxel9 | RSDK-NC | Sonic CD (2011, mobile or PC) | our drawing | our drawing |
| [Sonic Mania](https://github.com/SaturnSH2x2/RSDKv5-Decompilation) | SaturnSH2x2 | RSDK-NC | Sonic Mania (PC) | our drawing | our drawing |
| [Touhou 6: Embodiment of Scarlet Devil](https://github.com/Faveing2/th06-3ds-native) | Faveing2 | GPL-3.0-only | Touhou 6 (PC, 1.02) | our drawing | our drawing |
| [Xash3DS](https://github.com/masterfeizz/Xash3DS) | MasterFeizz | GPL-3.0-only | Half-Life (PC) | our drawing | our drawing |
| [Z3R-3DS](https://github.com/ProbablyRohan/Z3R-3ds) | ProbablyRohan | MIT | Zelda: A Link to the Past (SNES, USA) | our drawing | our drawing |

`RSDK-NC` is the licence of the RSDK decompilation projects; it, `Sustainable-Use-1.0` and `CC-BY-NC-SA-4.0` allow
non-commercial use only. A licence of a port covers the work of its authors, not the original game. No port is tested with
original game data.

The README lists the reasons why a game may not be offered.
