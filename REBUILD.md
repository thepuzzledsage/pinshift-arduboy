# Rebuilding Pinshift with replacement libraries

The game uses Arduino AVR code under [LGPL 2.1](licenses/LGPL-2.1.txt). See [third-party notices](THIRD-PARTY-NOTICES.md) and section 9 of the [game license](LICENSE). You can rebuild with modified, interface-compatible library code for your own use and debug your changes.

## Files

Extract the source ZIP and the library source ZIP into the same empty folder. The two folders should be siblings.

- `Pinshift` contains the game, build and test scripts, data, documentation and licenses.
- `Libraries` contains the unmodified Arduino AVR core, Leonardo variant, EEPROM and SPI sources, platform metadata and Arduboy2 sources used by the Windows build. Original filenames and directory structure are preserved within each component.

## Windows x64

Install 64-bit Python 3.13. Open PowerShell in the extracted **Pinshift** folder. Use a fresh copy each time so that old build objects and existing local edits are safe.

1. Run `python dev/setup.py` to install the pinned tools. This step downloads Arduino IDE 1.8.19, Arduboy2 6.0.0 and Ardens 0.25.15 or reuses matching archives in Downloads. The URLs and SHA-256 values are in `dev/setup.py`. No system-wide IDE install is needed.
2. Run the following commands to overlay the matching source files from the library archive onto this fresh installation.

```powershell
Copy-Item -Path '..\Libraries\arduino\avr\*' -Destination '.tools\arduino-1.8.19\hardware\arduino\avr' -Recurse -Force
Copy-Item -Path '..\Libraries\Arduboy2\*' -Destination '.tools\libraries\Arduboy2' -Recurse -Force
```

3. For a modified build, edit the installed copies under `.tools` now. For example, the Arduino main loop is in `.tools/arduino-1.8.19/hardware/arduino/avr/cores/arduino/main.cpp`. The library entry markers listed in `dev/setup.py` must still exist. The installer skips packages whose markers are present.
4. Run `.\Build.cmd`. The script compiles the game and the installed library sources, then links them with AVR GCC 7.3.0 and emits `build/Pinshift.elf` and `build/Pinshift.hex`. To force a fresh compilation after further edits, rename the local `build` directory to an unused name before running Build.cmd again.
5. Use `.\Play.cmd` to play locally or `.\Test.cmd` to replay all 50 rooms in both modes. None of these commands flashes a device.

The original HEX has SHA-256 `218f685b1ec157fddb7d1a534936dc0218bc0ff2b101337e391a25647ae60990`. Compare it with `Get-FileHash build/Pinshift.hex -Algorithm SHA256`. Edits to linked code can change the hash. The project source includes the artwork and room data needed to build the game. No external FX asset file is required.
