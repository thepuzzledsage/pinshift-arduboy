# Verification

Run **Test.cmd** on Windows to build the game and replay 50 rooms in Easy and Hard in Ardens. The replay uses the compiled AVR program and the matching ELF symbols. It exercises FIND, reset, room completion, the Hard flip counter and return to Room 1. The button sequences in `dev/room-inputs.txt` contain puzzle solutions.

For the standalone contact checks, compile `dev/laws.cpp` with a desktop C++17 compiler and the `Pinshift` include directory. For example, in a Visual Studio Developer Command Prompt run `cl /EHsc /std:c++17 /IPinshift dev\laws.cpp` and then `laws.exe`.

## Recorded development measurements

The [per-room measurements](50-room-results.csv) came from separate instrumented Ardens runs. Test.cmd checks gameplay and does not measure frame time.

| Measurement | Result |
| --- | ---: |
| Easy peak, Room 48 | 14.372 ms |
| Hard peak, Room 48 | 14.292 ms |
| Room 49 before and after wall optimization | 16.804 to 14.368 ms |
| Program storage | 26,558 of 28,672 bytes |
| Static RAM | 1,586 of 2,560 bytes |

The final game was uploaded and verified on an Arduboy FX. The frame times above are emulator measurements. Across both replay traces every frame outside the victory screen matched the earlier 50-room build. Before the drawing change, 57,600 Easy trials included 18,872 loops. All those loops cleared with additional flips. Hard can require a restart.
