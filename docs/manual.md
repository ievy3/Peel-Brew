# Peel Brew user guide

**English** · [한국어](manual.ko.md) · [简体中文](manual.zh-CN.md)

For version 0.1.0. Peel Brew is a homebrew store app for the RG DS Plus and RG DS on BananaOS.
Get the ZIP from the [release page](https://github.com/ievy3/Peel-Brew/releases/tag/v0.1.0).

## Install

### With an SD card
1. Turn the device off and connect SD card 1 to a PC.
2. Unpack `Peel-Brew-3DS-v0.1.0-BananaOS-aarch64.zip` at the top of the card's data partition, where the `roms` folder is.
3. Put the card back and turn the device on. **Peel Brew** appears next to Peel 3DS (**Peel Brew 3DS** in v0.1.1-dev and earlier).

Up to v0.1.1-dev the store was called **Peel Brew 3DS**. When you update from such a version, the old menu entry goes away
the first time you open the store. If the menu still shows it, go back to the system list and open Apps again.

### Over SSH
Turn on SSH in the BananaOS settings, then run this on the PC. Replace the address with the one shown on the device.

```
ssh root@DEVICE-ADDRESS "cat > /data/pb.zip && cd /data && python3 -m zipfile -e pb.zip . && rm pb.zip && sync" < Peel-Brew-3DS-v0.1.0-BananaOS-aarch64.zip
```

If it does not show up in the menu, refresh the menu or restart the device.

### Uninstall
Delete the folder `store/apps/peelbrew`, the file `store/tiles/Peel Brew.sh`, `Peel Brew.png` in both
`store/tiles/media/box` and `store/tiles/media/label`, and the settings folder `peel-brew`.
Versions up to v0.1.1-dev used `Peel Brew 3DS.sh` and `Peel Brew 3DS.png` instead. Downloaded games stay in `roms/3ds/Homebrew`.

## Controls

| Button | Action |
|---|---|
| D-pad, left stick | Move. Left and right jump a page |
| A | Select, download |
| B | Back, cancel. On the first Discover screen: exit |
| X | Search |
| Y | Sort and filter |
| L / R | Switch tab |
| START | Menu |
| Touch | The first tap selects, a second tap opens. Drag to scroll |

## Download a game
1. Pick a game in **Discover**. The top screen shows its description, version, size, licence and how it runs in Peel 3DS.
2. Press A. With two cards, choose where to save it. You can set a default card in Settings under "Download to".
3. The file is saved to `roms/3ds/Homebrew` only after it matches the file we reviewed.
4. **Open Peel 3DS** and the game is in its library. It does not appear in the BananaOS menu.

You can cancel a download with B at any time; the unfinished file is deleted. Games are never started by themselves.

## Ports

The Ports tab lists programs that bring commercial games from other systems to the 3DS. Most of them **need files from the original game**.

1. Before the download, the store shows which game and files are needed and where they go. Only the program is downloaded.
2. Put the files from your own copy of the game under `peel/save/Azahar/sdmc` on SD card 1. Create the folder if it is missing.
   The files go on SD card 1 even if you saved the program to SD card 2.
3. To read this again, select the downloaded port and open "Required files".

Without the original files, some ports show a message and others only a black screen. `MENU + START` takes you back to the Peel 3DS library.

Some games do not run, or have no sound, without `3ds/dspfirm.cdc`. When you download one of them, the app creates this file,
**empty**, in `peel/save/Azahar/sdmc/3ds` on SD card 1. A file that is already there is left alone. It stays when you delete the game.

The store neither provides original game files nor helps to find them. Bugdom and Cro-Mag Rally were released again in full with
permission, so they need nothing else.

## Updating the game list
- When you open the store, it looks for a newer list on the project page on GitHub and switches to it. New games and new versions appear without installing the app again.
- To look right away, open **Game database** in Settings and choose "Check now". You can turn off "Check when the store opens" in the same place.
- Without internet, or if something is wrong with the new list, the store keeps the list it has. Closing the app also stops the check.
- When a new version of the store itself is out, you are told once. The app does not replace itself: download the new ZIP and install it like the first time.

## Light theme
Choose "Dark" or "Light" under **Theme** in Settings. It changes at once and is kept the next time you open the app.

## Menu sounds
Moving, choosing and going back make short sounds, the same ones Peel 3DS makes. They follow **Menu volume** in Peel 3DS's settings; set it to 0% to mute both apps. When sounds are turned off in BananaOS, the store is silent too.

## Game pictures
When a game's repository has no picture we may use, we made one. Games we could run have a capture of the real game. Ports we could
not play without the original files have a new drawing, marked `PEEL BREW ART, NOT A SCREENSHOT`.

## Compatibility

| Label | Meaning |
|---|---|
| 🟢 Playable | We played it on the device |
| 🟡 Partial | It can be played but has problems, listed below the description |
| 🔴 Broken | It does not start or cannot be played |
| ⚪ Untested | Not tested yet |

## Library
- **Installed**: downloaded with this app. You can delete it; save data in Peel 3DS is kept.
- **Your file**: you added it yourself. The app never changes or deletes it.
- **Modified**: changed after the download. To be safe, the app does not delete it.

## Troubleshooting
- **"The connection could not be verified"**: the clock is wrong. Connect to Wi-Fi and wait a moment until the time is set.
- **SD card 2 is missing**: the card needs a `roms` folder.
- The log of the last run is in `/data/peel-brew/app.log`.

---
Data from Universal-DB by Universal-Team.
Compatibility information and additional metadata are maintained by the Peel Brew project.
Peel Brew is an independent project and is not affiliated with Universal-Team.
