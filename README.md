# Pinshift

![Pinshift · House of Pineau · 50 rooms for Arduboy FX](docs/media/social-preview.png)

**Runner never stops. You can take all the time you need.**

Watch where Runner bounces. Flip a diagonal deflector and see where the next bounce leads. Can you turn a loop into a path to the flashing exit?

**[Play in your browser](https://thepuzzledsage.itch.io/pinshift)** · **[Download Pinshift.hex](https://github.com/thepuzzledsage/pinshift-arduboy/releases/download/v1.0.0/Pinshift.hex)** · [Version 1.0.0, sources and checksums](https://github.com/thepuzzledsage/pinshift-arduboy/releases/tag/v1.0.0)

![Runner moving through Room 3, with the portrait following along](docs/media/runner.gif)

Each of the 50 rooms fits on one screen. The little face beside the board follows Runner’s every turn. Watch for a grin after a good bounce.

## Install on Arduboy FX

1. Download **Pinshift.hex** above. Connect your Arduboy FX with a USB data cable and turn it on.
2. Open the [Arduboy Web Flasher](https://bateske.github.io/ArduboyWebFlasher/) in Chrome or Edge. Choose Arduboy FX, enter the bootloader as prompted and select your device.
3. Use **File Select** to choose **Pinshift.hex**. Check the filename before uploading. A full cart image (.bin) can replace your FX library.
4. Upload the HEX and wait for completion before disconnecting. This replaces the active game. It leaves the FX library in place.

## Play

![Pinshift title screen with Easy and Hard modes](docs/media/title.png)

Choose **A EASY** for unlimited flips or **B HARD** for a limited number of flips per room. Both modes follow the same rooms in the same order. In Hard, only a successful flip costs a move. Runner keeps moving after the last flip. If Runner gets stuck in a loop, flip a deflector to change the approach. If you are out of flips, hold B to try again.

| Control | During a puzzle |
| --- | --- |
| D-pad | Move the cursor |
| A | Flip the deflector under the cursor |
| Tap B | Highlight the deflectors |
| Hold B | RESET appears after 0.2 seconds. Hold for one second total to restart the room. |
| Hold Up + Down | Return to the FX menu after three seconds |

On the completion card, **A** continues and **B** replays the room. On the victory screen, A starts Room 1 again and B replays Room 50. Progress is not saved.

<details>
<summary>Start at a later room</summary>

At the title screen, hold **Left + Right** together for two seconds, then release. Right or Up advances one room. Left or Down goes back one. The list wraps around. Choose A or B to play from that room onward.

</details>

## Build and play on Windows

1. Install 64-bit Python 3.13 and make sure Windows can find it. Clone this repository or extract the source ZIP to a writable folder.
2. Run **Build.cmd** in the repository root. The first build checks Downloads for the pinned archives and fetches missing ones. It verifies their SHA-256 checksums and installs the tools locally in `.tools`.
3. Run **Play.cmd** to open the game in Ardens. Connect an Xbox-compatible controller before launch to use the controller player. Otherwise the standalone player opens.

The build produces `build/Pinshift.hex` and `build/Pinshift.elf`. Neither command writes to a connected device. The game fits in internal program memory and needs no external FX data file.

Run **Test.cmd** to replay all 50 rooms in both modes in Ardens. This takes several minutes.

## From the first flip to the final five

| Room 01 | Room 48 |
| --- | --- |
| ![First Flip](docs/media/room-01.png) | ![The Gauntlet](docs/media/room-48.png) |

[Development story](docs/development.md) · [Testing and frame times](docs/testing.md) · [Third-party software](docs/third-party.md)

## Credits

A game by **[E.L. Pineau](https://elpineau.com) · House of Pineau**. I used AI tools to help write the code, explore room layouts and test solutions. The [development story](docs/development.md) explains how the puzzles took shape.

Pinshift is free to play. If you enjoyed it, you can [leave a tip on Ko-fi](https://ko-fi.com/thepuzzledsage) to support my next game.

## License and sharing

Copyright © 2026 E.L. Pineau · House of Pineau

Pinshift is source-available. You can play, study and modify it privately, share unmodified copies for free under the [Pinshift Source-Available License v1.0](LICENSE), and monetize gameplay videos and reviews. Commercial distribution and publishing modified games require written permission, subject to the exceptions in the license.

**The firmware uses Arduino AVR code covered by the [GNU LGPL 2.1](licenses/LGPL-2.1.txt).** See the [third-party notices](THIRD-PARTY-NOTICES.md) and [source and relinking guide](REBUILD.md). Keep the licenses and matching source materials available when sharing the game.
