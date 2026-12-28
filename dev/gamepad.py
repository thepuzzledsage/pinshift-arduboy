"""Read one Windows XInput pad into the Ardens libretro core. No system remapping."""
import ctypes as ct
import struct
import time

# Standard libretro joypad IDs. The emulator handles these as Arduboy buttons.
B, UP, DOWN, LEFT, RIGHT, A = 0, 4, 5, 6, 7, 8
DPAD = {0x01: UP, 0x02: DOWN, 0x04: LEFT, 0x08: RIGHT}
FACE = {0x1000: A, 0x2000: B}
DEAD_ZONE = 16000


def controls(buttons, x=0, y=0):
    held = {key for bit, key in FACE.items() if buttons & bit}
    if buttons & 0xF:
        held.update(key for bit, key in DPAD.items() if buttons & bit)
    elif max(abs(x), abs(y)) >= DEAD_ZONE:
        if abs(x) > abs(y):
            held.add(RIGHT if x > 0 else LEFT)
        else:
            held.add(UP if y > 0 else DOWN)
    return held


class Pad:
    def __init__(self):
        self.read = ct.WinDLL("xinput1_4.dll").XInputGetState
        self.read.argtypes = (ct.c_uint, ct.c_void_p)
        self.read.restype = ct.c_uint
        self.state = ct.create_string_buffer(16)
        self.slot = None
        self.next_scan = 0.0

    def poll(self):
        if self.slot is not None and self.read(self.slot, self.state):
            self.slot = None
        if self.slot is None:
            # Scan absent slots infrequently so unplugging won't stall the game.
            now = time.monotonic()
            if now < self.next_scan:
                return set()
            self.next_scan = now + 0.5
            for slot in range(4):
                if self.read(slot, self.state) == 0:
                    self.slot = slot
                    break
            if self.slot is None:
                return set()
        buttons, x, y = struct.unpack_from("<H2xhh", self.state, 4)
        return controls(buttons, x, y)
