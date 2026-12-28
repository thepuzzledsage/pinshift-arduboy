"""Build an Arduino Leonardo / Arduboy game and run it locally. No USB writes."""
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import hashlib
import subprocess
import sys
from setup import BIN, BUILD, IDE, LIB, ROOT, SIM, ensure_tools

NAME = "Pinshift"
GAME = ROOT / NAME
AVR = IDE / "hardware" / "arduino" / "avr"
CORE = AVR / "cores" / "arduino"
VARIANT = AVR / "variants" / "leonardo"
INCLUDES = [CORE, VARIANT, AVR / "libraries" / "EEPROM" / "src",
            AVR / "libraries" / "SPI" / "src", LIB / "src", GAME]
CHIP = "-mmcu=atmega32u4"
FLAGS = ["-Os", "-g", "-flto", "-ffunction-sections", "-fdata-sections", CHIP,
         "-DF_CPU=16000000L", "-DARDUINO=10819", "-DARDUINO_AVR_LEONARDO",
         "-DARDUINO_ARCH_AVR", "-DUSB_VID=0x2341", "-DUSB_PID=0x8036",
         '-DUSB_MANUFACTURER="Unknown"', '-DUSB_PRODUCT="Arduino Leonardo"']
FLAGS += ["-I" + str(p.relative_to(ROOT)) for p in INCLUDES]

ELF = BUILD / (NAME + ".elf")
HEX = BUILD / (NAME + ".hex")


def tool(name):
    return str(BIN / ("avr-" + name + ".exe"))


def build():
    ensure_tools()
    # These sketches are C++ directly. Keep declarations ahead of first use.
    sources = [p for d in (CORE, INCLUDES[3], LIB / "src", GAME)
               for p in sorted(d.iterdir()) if p.suffix in (".c", ".cpp", ".S", ".ino")]
    cache = BUILD / "obj"
    cache.mkdir(exist_ok=True)
    # Check every local header (including level edits) and all compile options.
    key = hashlib.sha256(Path(__file__).read_bytes())
    for d in INCLUDES:
        for header in sorted(d.glob("*.h")):
            key.update(header.read_bytes())
    def compile_unit(src):
        unit = src.relative_to(ROOT)
        obj = cache / (src.parent.parent.name + "_" + src.name + ".o")
        stamp = obj.with_suffix(".sum")
        checksum = key.copy()
        checksum.update(str(unit).encode())
        checksum.update(src.read_bytes())
        signature = checksum.hexdigest()
        if obj.exists() and stamp.exists() and stamp.read_text() == signature:
            return obj
        cpp = src.suffix in (".cpp", ".ino")
        opts = (["-x", "c++", "-std=gnu++11", "-fno-exceptions", "-fno-threadsafe-statics"]
                if cpp else (["-std=gnu11"] if src.suffix == ".c" else []))
        if src.parent == GAME:
            opts.extend(["-Wall", "-Wextra"])
        stamp.unlink(missing_ok=True)
        subprocess.run([tool("g++" if cpp else "gcc"), *FLAGS, *opts,
                        "-c", unit, "-o", obj], cwd=ROOT, check=True)
        stamp.write_text(signature)
        return obj

    print("Building", NAME, "for Arduboy FX (ATmega32U4, 16 MHz)", flush=True)
    with ThreadPoolExecutor(max_workers=4) as pool:
        objects = list(pool.map(compile_unit, sources))
    subprocess.run([tool("gcc"), CHIP, "-Os", "-g", "-flto", "-fuse-linker-plugin",
                    "-Wl,--gc-sections,--relax", "-o", ELF, *objects, "-lm"], check=True, cwd=ROOT)
    rows = subprocess.check_output([tool("size"), ELF], text=True).splitlines()
    code, data, bss = map(int, rows[-1].split()[:3])
    print(f"Program {code + data:,} / 28,672 bytes   Static RAM {data + bss:,} / 2,560 bytes")
    if code + data > 28672 or data + bss > 2560:
        raise RuntimeError("This build exceeds the target's memory limits.")
    subprocess.run([tool("objcopy"), "-O", "ihex", "-R", ".eeprom", ELF, HEX], check=True)
    print("Built", HEX, flush=True)


if __name__ == "__main__":
    action = sys.argv[1] if len(sys.argv) > 1 else "build"
    if action not in ("build", "play", "debug", "test"):
        raise SystemExit("Use build, play, debug or test")
    build()
    if action == "play":
        from gamepad import Pad
        pad = Pad()
        pad.poll()
        if pad.slot is not None:
            from player import Player
            print(f"Controller {pad.slot + 1} connected. Press A to start.", flush=True)
            Player(HEX, pad).play()
            raise SystemExit(0)
    if action in ("play", "debug"):
        debugger = action == "debug"
        app = SIM / ("Ardens.exe" if debugger else "ArdensPlayer.exe")
        subprocess.Popen([app, "intscale=true", "palette=highcontrast", "autofilter=false",
                          "file=" + str(ELF if debugger else HEX)], cwd=BUILD)
    if action == "test":
        subprocess.run([sys.executable, ROOT / "dev" / "test.py", HEX], cwd=BUILD, check=True)
