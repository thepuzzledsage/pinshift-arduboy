"""Replay all rooms on the compiled AVR game in Ardens. No device access."""
import ctypes as ct
from pathlib import Path
import subprocess
import sys
from build import tool
from emulator import Emulator

B, A = 0, 8
LIMITS = [3,4,6,6,6,6,6,7,7,7,7,7,8,9,9,9,9,9,10,10,10,10,10,11,11,11,11,12,12,13,13,13,13,13,13] + [14]*10 + [15]*4 + [16]


def check(ok, message):
    if not ok:
        raise RuntimeError(message)


def replay(rom, hard):
    mode = "Hard" if hard else "Easy"
    inputs = Path(__file__).with_name("room-inputs.txt").read_text().splitlines()
    check(len(inputs) == len(LIMITS) == 50, "Missing room inputs")
    rows = subprocess.check_output([tool("nm"), "-SC", rom.with_suffix(".elf")], text=True)
    addr, size, _, _ = next(line.split() for line in rows.splitlines() if line.endswith(" game"))
    # Packed AVR Game layout for this build. Stop if the structure changes.
    check(int(size, 16) == 133, "Review Game field offsets before testing")
    emu = Emulator(rom, direct=True)
    try:
        ptr = emu.core.retro_get_memory_data(2) + int(addr[-4:], 16)

        def state():
            g = ct.string_at(ptr, 133)
            return g[0], g[-8], g[-1]  # mode, room index, flips remaining

        def tap(button):
            emu.run(2, button)
            emu.run(2)

        emu.run(99)
        tap(B if hard else A)
        emu.run(19)
        for i, keys in enumerate(inputs):
            label = f"{mode} room {i+1}"
            left = LIMITS[i] if hard else 255
            check(state() == (0, i, left), label + " start")
            emu.run(480)
            for _ in range(5):
                tap(B)
                emu.run(32)
            emu.run(61, B)
            emu.run(2)
            check(state() == (0, i, left), label + " reset")
            for key in keys:
                tap(int(key))
                if hard and int(key) == A:
                    left -= 1
                check(state()[2] == left, label + " flip count")
            for _ in range(100):
                if state()[0]:
                    break
                emu.run(15)
            check(state() == (1, i, left), label + " exit")
            emu.run(65)
            tap(A)
            print(label, "passed", flush=True)
        check(state() == (0, 0, 3 if hard else 255), mode + " restart")
    finally:
        emu.close()


if __name__ == "__main__":
    if len(sys.argv) == 3:
        replay(Path(sys.argv[1]), sys.argv[2] == "hard")
    else:
        for mode in ("easy", "hard"):
            subprocess.run([sys.executable, __file__, sys.argv[1], mode], check=True)
        print("All 50 rooms passed in both modes.")
