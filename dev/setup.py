"""Get only the compiler, board files, library and simulator. No global install."""
from pathlib import Path
import hashlib
import shutil
import tempfile
import urllib.request
import zipfile

ROOT = Path(__file__).resolve().parents[1]
TOOLS = ROOT / ".tools"
IDE = TOOLS / "arduino-1.8.19"
LIB = TOOLS / "libraries" / "Arduboy2"
SIM = TOOLS / "Ardens"
BIN = IDE / "hardware" / "tools" / "avr" / "bin"
BUILD = ROOT / "build"

# Skip unrelated targets and the deep example paths in Arduino's WiFi firmware.
ARDUINO_PATHS = ("tools/avr/", "arduino/avr/cores/arduino/",
                 "arduino/avr/variants/leonardo/", "arduino/avr/libraries/EEPROM/",
                 "arduino/avr/libraries/SPI/", "arduino/avr/platform.txt",
                 "arduino/avr/boards.txt")

# Fixed release URLs and archive hashes make a fresh checkout reproducible.
PACKAGES = (
    ("https://downloads.arduino.cc/arduino-1.8.19-windows.zip",
     "c704a821089eab2588f1deae775916219b1517febd1dd574ff29958dca873945",
     "arduino-1.8.19/hardware/", IDE / "hardware", BIN / "avr-g++.exe"),
    ("https://downloads.arduino.cc/libraries/github.com/MLXXXp/Arduboy2-6.0.0.zip",
     "fd9e141e97deb5a4e7251fc6761b20ed5bb62785394e55a3ac3df5c31d7e20da",
     "Arduboy2-6.0.0/", LIB, LIB / "src" / "Arduboy2.h"),
    ("https://github.com/tiberiusbrown/Ardens/releases/download/v0.25.15/Ardens_windows_x64.zip",
     "2eb7c406734a00e8e0a8244ad9942878bf1b6e259b9abd54c7e31706f9265293",
     "", SIM, SIM / "ArdensPlayer.exe"),
)


def verify(path, expected):
    h = hashlib.sha256()
    with path.open("rb") as f:
        for chunk in iter(lambda: f.read(1024 * 1024), b""):
            h.update(chunk)
    if h.hexdigest() != expected:
        raise ValueError(f"Archive failed SHA-256 verification: {path}")


def ensure_tools():
    BUILD.mkdir(exist_ok=True)
    TOOLS.mkdir(exist_ok=True)
    for url, digest, prefix, destination, marker in PACKAGES:
        if marker.is_file():
            continue
        name = url.rsplit("/", 1)[1]
        with tempfile.TemporaryDirectory(dir=TOOLS) as td:
            # Reuse a verified package from Downloads when working offline.
            archive = Path.home() / "Downloads" / name
            if not archive.is_file():
                print("Downloading", url, flush=True)
                archive = Path(td) / name
                with urllib.request.urlopen(url, timeout=120) as src, archive.open("wb") as out:
                    shutil.copyfileobj(src, out)
            verify(archive, digest)
            print("Installing", name, "inside .tools", flush=True)
            staged = Path(td) / "package"
            with zipfile.ZipFile(archive) as package:
                for member in package.infolist():
                    if not member.filename.startswith(prefix):
                        continue
                    if destination == IDE / "hardware" and not member.filename[len(prefix):].startswith(ARDUINO_PATHS):
                        continue
                    package.extract(member, staged)
            if destination.exists():
                raise RuntimeError(f"Incomplete tools at {destination}. Rename this folder and retry.")
            destination.parent.mkdir(parents=True, exist_ok=True)
            (staged / prefix).rename(destination)
            if not marker.is_file():
                raise RuntimeError(f"Expected file missing: {marker}")


if __name__ == "__main__":
    ensure_tools()
