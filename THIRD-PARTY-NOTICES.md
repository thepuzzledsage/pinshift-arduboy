# Pinshift third-party notices

**Pinshift.hex contains Arduino AVR code covered by the GNU Lesser General Public License version 2.1 (LGPL). The library and its use in the game are covered by that license.** Read the [complete LGPL 2.1 text](licenses/LGPL-2.1.txt). The [Pinshift license](LICENSE) covers the original game materials. Third-party terms take priority for the components they cover.

## Source and relinking

The matching downloads are `Pinshift-source.zip`, `Pinshift-library-sources.zip` and `Pinshift-notices.zip`. Keep them available alongside `Pinshift.hex`. The [rebuild guide](REBUILD.md) describes how to replace library code, recompile and relink. Recipients may modify the combined work for their own use and reverse engineer it to debug those modifications. Each library retains its independent license, including its redistribution rights.

## Components in the firmware

| Component | Use and applicable materials |
| --- | --- |
| Arduino AVR Boards 1.8.3 from Arduino IDE 1.8.19 | ATmega32U4 core, Leonardo variant, EEPROM and SPI. Core and EEPROM files generally use LGPL 2.1 or later. This build uses the LGPL 2.1 option for dual-licensed SPI files. Other files, including USB support, carry individual permissions. See [Arduino notices](licenses/Arduino-AVR-notices.txt), [LGPL 2.1](licenses/LGPL-2.1.txt), [GPL 2.0](licenses/GPL-2.0.txt) and [upstream core](https://github.com/arduino/ArduinoCore-avr/tree/1.8.3). |
| Arduboy2 6.0.0 | Display, buttons and boot logo. See the [upstream notices](docs/Arduboy2-notices.txt) for copyright holders, BSD and MIT conditions, disclaimers and terms for other components of the upstream distribution. Only the library source, metadata and notices are included. [Upstream](https://github.com/MLXXXp/Arduboy2/tree/6.0.0). |
| AVR-Libc 2.0.0 | Startup, memory, EEPROM and math routines. See [modified BSD terms](licenses/AVR-Libc.txt) and [individual notices](licenses/AVR-Libc-file-notices.txt). The latter include a wider set of floating point routines and headers for completeness. [Upstream](https://github.com/avrdudes/avr-libc/tree/avr-libc-2_0_0-release). |
| AVR GCC 7.3.0 runtime | For runtime files bearing the exception, see [GPL 3.0](licenses/GPL-3.0.txt) and the [GCC Runtime Library Exception 3.1](licenses/GCC-Runtime-Exception.txt). [Upstream](https://github.com/gcc-mirror/gcc/tree/releases/gcc-7.3.0). |

## Development tools

The build helper downloads the Arduino toolchain and [Ardens 0.25.15](https://github.com/tiberiusbrown/Ardens/releases/tag/v0.25.15) for Windows. The archives here contain neither the IDE and compiler executables nor the emulator. Ardens runs on the computer and is not linked into the game.

## Sharing a copy

Keep the Pinshift license, credit, third-party notices and license texts with the game. For an online mirror, offer matching sources and rebuild materials at the same download location. For an offline collection, include those materials with the collection. Keep the upstream notices intact. No endorsement by any library author or platform is implied.
