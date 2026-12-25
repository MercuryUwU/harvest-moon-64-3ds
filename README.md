# Harvest Moon 64 for 3DS

> **Version 1.0.** First release. Played on a real console and through every place in the game in an emulator, but not start to finish.

The N64 game, recompiled to run directly on the New 3DS. It is not an emulator.

![cover](images/cover.png)

![screens](images/screens.png)

## Support

Donations are very much appreciated, but never required: ☕ [ko-fi.com/mercuryuwu](https://ko-fi.com/mercuryuwu)

## Download

- [Download 1.0 (.zip)](downloads/HarvestMoon64-3DS-v1.0.zip): `.cia` for FBI and `.3dsx` for the Homebrew Launcher.
  SHA-256 `c625b53afc500d35426c4737d6a854fe7612b718a3e80ac9791effd4a7f9eef2`

**No ROM is included.** You need your own copy: Harvest Moon 64 (USA), 16 MB, SHA-1 `90631460f1876a14849df0541d534012b410a34c`.

## Install

Your New 3DS, New 3DS XL or New 2DS XL needs custom firmware (Luma3DS).
1. Unzip the download.
2. Put your ROM (any file name) in `/3ds/HarvestMoon64/` (or `/roms/`) on the SD card.
3. Install `HarvestMoon64_3DS.cia` with FBI, or start `HarvestMoon64_3DS.3dsx` from the Homebrew Launcher.

If the `.cia` has no sound, dump the DSP firmware once with DSP1.

## New in 1.0

- First release.
- A bottom screen of its own: live map, people, bag, calendar, and saves.
- Screen size: Wide, 4:3 or Stretch. Speed: normal or 2x.
- No dotted lines where walls meet floors (seen in the test builds).

## Bottom screen

- **Map:** a small live model of the place you are in, with you, people, animals, crops and wild finds, plus the date, gold and stamina.
- **People:** where each girl is, her hearts and her favourite gift.
- **Bag:** tools, items and what the farm has.
- **Calendar:** festivals and birthdays by season. Tap a day to see it.
- **Save:** quick save and load, 3 slots, frames, screen size (Wide, 4:3, Stretch), sound, 2x speed, all options, and Quit game.

Quick saves only work with the version that made them. For saves you want to keep, use the diary in the game.

## Controls

| 3DS | Game |
|---|---|
| Circle Pad | Analog stick |
| D-Pad | D-Pad |
| A / B | A / B |
| L / R | Z / R |
| START | Start |
| X / Y / ZL / ZR | C buttons |
| SELECT | Settings menu |

## Report a bug

Open a [bug report](../../issues/new?template=bug_report.yml) with your 3DS model, the app version, `/3ds/HarvestMoon64/log.txt` and a photo of the screen.

## Build it yourself

See [source/BUILD.txt](source/BUILD.txt). It needs your own ROM. Code made from the ROM is not in this repository's source.

## More 3DS ports

- [Beetle Adventure Racing! (N64)](https://github.com/MercuryUwU/beetle-adventure-racing-3ds)
- [Ogre Battle 64: Person of Lordly Caliber (N64)](https://github.com/MercuryUwU/ogre-battle-64-3ds)
- [Quest 64 (N64)](https://github.com/MercuryUwU/quest-64-3ds)
- [Blast Corps (N64)](https://github.com/MercuryUwU/blast-corps-3ds)
- [Hybrid Heaven (N64)](https://github.com/MercuryUwU/hybrid-heaven-3ds)
- [Chase H.Q. II (Genesis)](https://github.com/MercuryUwU/chase-hq-2-3ds)
- [007 The World Is Not Enough (N64)](https://github.com/MercuryUwU/007-the-world-is-not-enough-3ds)
- [1080 Snowboarding (N64)](https://github.com/MercuryUwU/1080-snowboarding-3ds)
- **Harvest Moon 64 (N64)** ⬅ this repo
- [Super Robot Taisen 64 (N64)](https://github.com/MercuryUwU/super-robot-taisen-64-3ds)
- [Final Fantasy (NES)](https://github.com/MercuryUwU/final-fantasy-3ds)
- [Sonic The Hedgehog (Genesis)](https://github.com/MercuryUwU/sonic-the-hedgehog-3ds)
- [Sonic The Hedgehog 2 (Genesis)](https://github.com/MercuryUwU/sonic-the-hedgehog-2-3ds)
- [Digimon Rumble Arena (PS1)](https://github.com/MercuryUwU/digimon-rumble-arena-3ds)

## Credits and licenses

- 3DS port and testing: [MercuryUwU](https://github.com/MercuryUwU)
- [Harvest Moon 64: Recompiled](https://github.com/HarvestMoon64Recomp/HarvestMoon64Recomp) (GPL-3.0) and the Harvest Moon 64 decompilation it builds on
- Sound code from [mupen64plus-rsp-hle](https://github.com/mupen64plus/mupen64plus-rsp-hle) (GPL-2.0 or later); its source is in `source/rt64-3ds/0005-*.patch`
- [N64Recomp](https://github.com/N64Recomp/N64Recomp) (MIT) and [N64ModernRuntime](https://github.com/N64Recomp/N64ModernRuntime) (GPL-3.0) by Wiseguy and contributors
- [rt64-3ds](https://github.com/oneup03/rt64-3ds) by oneup03 (MIT), based on [RT64](https://github.com/rt64/rt64)
- OpenDSP, [devkitPro](https://github.com/devkitPro), libctru and citro3d
- Icon and banner: the game's own cover and logo, which belong to their owners

License: GPL-3.0 (see LICENSE), following Harvest Moon 64: Recompiled and N64ModernRuntime. Other licenses are in [licenses](licenses).

Harvest Moon 64 is a trademark of its owners. This is a free fan project, not made, approved or supported by the game's publishers. Please don't ask for ROMs or share them.
