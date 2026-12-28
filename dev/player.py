"""Pinshift's Windows controller player, using the same Ardens core as the tests."""
import ctypes as ct
from ctypes import wintypes as w
import struct
import time

from emulator import Emulator
from gamepad import A, B, UP, DOWN, LEFT, RIGHT

user = ct.WinDLL("user32", use_last_error=True)
gdi = ct.WinDLL("gdi32", use_last_error=True)
kernel = ct.WinDLL("kernel32", use_last_error=True)
ptr, result = ct.c_void_p, ct.c_ssize_t
procedure = ct.WINFUNCTYPE(result, w.HWND, w.UINT, w.WPARAM, w.LPARAM)


class WindowClass(ct.Structure):
    _fields_ = [("style", w.UINT), ("proc", procedure), ("extra", ct.c_int),
                ("window_extra", ct.c_int), ("instance", ptr), ("icon", ptr),
                ("cursor", ptr), ("background", ptr), ("menu", w.LPCWSTR),
                ("name", w.LPCWSTR)]


def api(lib, name, returns, *arguments):
    fn = getattr(lib, name)
    fn.argtypes, fn.restype = arguments, returns
    return fn


module = api(kernel, "GetModuleHandleW", ptr, w.LPCWSTR)(None)
create = api(user, "CreateWindowExW", ptr, w.DWORD, w.LPCWSTR, w.LPCWSTR, w.DWORD,
             ct.c_int, ct.c_int, ct.c_int, ct.c_int, ptr, ptr, ptr, ptr)
default = api(user, "DefWindowProcW", result, ptr, w.UINT, w.WPARAM, w.LPARAM)
api(user, "RegisterClassW", w.WORD, ptr)
api(user, "UnregisterClassW", w.BOOL, w.LPCWSTR, ptr)
api(user, "LoadCursorW", ptr, ptr, ptr)
api(user, "ShowWindow", w.BOOL, ptr, ct.c_int)
api(user, "DestroyWindow", w.BOOL, ptr)
api(user, "InvalidateRect", w.BOOL, ptr, ptr, w.BOOL)
api(user, "UpdateWindow", w.BOOL, ptr)
api(user, "PeekMessageW", w.BOOL, ptr, ptr, w.UINT, w.UINT, w.UINT)
api(user, "DispatchMessageW", result, ptr)
api(user, "BeginPaint", ptr, ptr, ptr)
api(user, "EndPaint", w.BOOL, ptr, ptr)
api(user, "SetWindowTextW", w.BOOL, ptr, w.LPCWSTR)
stretch = api(gdi, "StretchDIBits", ct.c_int, ptr, *([ct.c_int] * 8), ptr, ptr,
              w.UINT, w.DWORD)
# Top-down 32-bit DIB. Ardens gives us XRGB8888 at the native resolution.
bitmap = struct.pack("<IiiHHIIiiII", 40, 128, -64, 1, 32, 0, 0, 0, 0, 0, 0)
KEYS = {0x25: LEFT, 0x26: UP, 0x27: RIGHT, 0x28: DOWN, ord("A"): A, ord("Z"): A,
        ord("B"): B, ord("S"): B, ord("X"): B}
TITLE = "Pinshift"
NAME = "PinshiftArdensPlayer"
FRAME = 1 / 60
PREPARE = 0.004  # Read input and run Ardens shortly before the display deadline.
TRIM = 0.00105  # Allow a millisecond for Windows to wake the main thread.


def wait_to_present(deadline):
    """Keep variable emulation time out of the presentation interval."""
    left = deadline - time.perf_counter()
    if left > TRIM:
        time.sleep(left - TRIM)
    # Only trim the final part of the wait while playing.
    while time.perf_counter() < deadline:
        pass


def next_frame(deadline, now):
    # Rebase after a stall or reset instead of dumping several frames at once.
    return (now if now - deadline > FRAME/4 else deadline) + FRAME


class Player:
    def __init__(self, rom, pad):
        self.rom, self.pad = rom, pad
        self.keyboard = set()
        self.running, self.focused, self.reset = True, False, False
        self.caption, self.frame = "", b""
        self.scale = max(1, min(7, (user.GetSystemMetrics(0)-60)//128,
                               (user.GetSystemMetrics(1)-140)//64))
        self.width, self.height = 128*self.scale, 64*self.scale
        self.scanlines = 0
        self.handler = procedure(self.event)
        wc = WindowClass(proc=self.handler, instance=module, name=NAME,
                         cursor=user.LoadCursorW(None, 32512))
        if not user.RegisterClassW(ct.byref(wc)):
            raise ct.WinError(ct.get_last_error())
        style = 0x00CA0000  # Caption, system menu, minimize.
        bounds = w.RECT(0, 0, self.width, self.height)
        user.AdjustWindowRect(ct.byref(bounds), style, False)
        self.hwnd = create(0, NAME, TITLE, style, -2147483648, 0,
                           bounds.right - bounds.left, bounds.bottom - bounds.top,
                           None, None, module, None)
        if not self.hwnd:
            raise ct.WinError(ct.get_last_error())

    def event(self, hwnd, msg, key, value):
        if msg == 0x000F:  # WM_PAINT
            paint = ct.create_string_buffer(96)
            dc = user.BeginPaint(hwnd, paint)
            if self.frame:
                self.scanlines = stretch(dc, 0, 0, self.width, self.height, 0, 0, 128, 64,
                                         self.frame, bitmap, 0, 0x00CC0020)
            user.EndPaint(hwnd, paint)
            return 0
        if msg in (0x0007, 0x0008):  # Only handle input while this window has focus.
            self.focused = msg == 0x0007
            self.keyboard.clear()
            return 0
        if msg == 0x0100:  # WM_KEYDOWN
            if key == 27:
                self.running = False
            elif key == 0x77 and not value & (1 << 30):
                self.reset = True
            elif key in KEYS:
                self.keyboard.add(key)
            return 0
        if msg == 0x0101:
            self.keyboard.discard(key)
            return 0
        if msg == 0x0010:  # WM_CLOSE
            self.running = False
            return 0
        return default(hwnd, msg, key, value)

    def boot(self):
        self.emu = Emulator(self.rom, direct=True)
        # Boot with buttons released to keep Arduboy system shortcuts inactive.
        # The first playfield is visible by frame 80. Keep the first
        # collision and all four pad activations visible to the player.
        self.emu.run(80)
        if (self.emu.width, self.emu.height, self.emu.stride, self.emu.format) != (128, 64, 512, 1):
            raise RuntimeError("Unexpected Ardens display format")
        self.frame = self.emu.frame

    def step(self, deadline):
        if self.focused:
            if self.reset:
                self.emu.close()
                self.boot()
                self.reset = False
            held = self.pad.poll() | {KEYS[k] for k in self.keyboard}
            self.emu.run(1, *held)
            wait_to_present(deadline)
            if self.frame != self.emu.frame:
                self.frame = self.emu.frame
                user.InvalidateRect(self.hwnd, None, False)
                user.UpdateWindow(self.hwnd)
        pad = self.pad.slot
        status = f"Controller {pad + 1}" if pad is not None else "Controller unplugged"
        if not self.focused:
            status = "Paused - click to resume"
        caption = f"{TITLE}    |    {status}    |    D-pad  Move       A  Select       B  Slow / Back       Hold B on grid  Reset"
        if caption != self.caption:
            user.SetWindowTextW(self.hwnd, caption)
            self.caption = caption

    def play(self, frame_limit=None):
        try:
            self.boot()
            user.ShowWindow(self.hwnd, 5)
            msg = w.MSG()
            due = time.perf_counter() + PREPARE
            frames = 0
            while self.running:
                while user.PeekMessageW(ct.byref(msg), None, 0, 0, 1):
                    user.DispatchMessageW(ct.byref(msg))
                if not self.running:
                    break
                self.step(due)
                frames += 1
                if frame_limit and frames >= frame_limit:
                    break
                if self.focused:
                    now = time.perf_counter()
                    due = next_frame(due, now)
                    time.sleep(max(0, due - PREPARE - now))
                else:
                    time.sleep(1/20)
                    due = time.perf_counter() + PREPARE
        finally:
            if hasattr(self, "emu"):
                self.emu.close()
            user.DestroyWindow(self.hwnd)
            user.UnregisterClassW(NAME, module)


if __name__ == "__main__":
    # Direct GUI entry point for replaying the last build without compiling.
    from gamepad import Pad
    from setup import BUILD
    Player(BUILD / "Pinshift.hex", Pad()).play()
