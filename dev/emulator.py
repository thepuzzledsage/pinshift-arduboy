"""Small libretro test frontend for Ardens on Windows x64, using Python stdlib."""
from ctypes import (CDLL, CFUNCTYPE, Structure, c_bool, c_uint, c_short, c_size_t,
                    c_char_p, c_void_p, byref, cast, POINTER, string_at, create_string_buffer)
from pathlib import Path

from setup import SIM

# SSD1306 pages hold one vertical strip of 8 pixels per byte.
PLANES = tuple(bytes(255 if v & (1 << bit) else 0 for v in range(256))
               for bit in range(8))


def mono_frame(pages):
    """Convert Pinshift's one-bit display RAM to an upright XRGB8888 frame."""
    frame = bytearray(128 * 64 * 4)
    for page in range(8):
        # The Arduboy display is wired with segment remapping enabled.
        row = pages[page*128:(page+1)*128][::-1]
        for bit, plane in enumerate(PLANES):
            start = (page*8 + bit)*512
            pixels = row.translate(plane)
            for channel in range(3):
                frame[start+channel:start+512:4] = pixels
    return bytes(frame)


class GameInfo(Structure):
    _fields_ = [('path', c_char_p), ('data', c_void_p),
                ('size', c_size_t), ('meta', c_char_p)]

class Emulator:
    def __init__(self, rom, direct=False):
        self.core = lib = CDLL(str(SIM / "ardens_libretro.dll"))
        self.frame = b""
        self.display = None
        self.last_pages = None
        self.held = set()
        self.format = 0
        self.savedir = str(Path(rom).resolve().parent).encode('utf8')
        self.callbacks = []
        def bind(name, fn, result, *args):
            callback = CFUNCTYPE(result, *args)(fn)
            self.callbacks.append(callback)
            setter = getattr(lib, "retro_set_" + name)
            setter.argtypes = [type(callback)]
            setter.restype = None
            setter(callback)

        bind("environment", self.env, c_bool, c_uint, c_void_p)
        bind("video_refresh", self.video, None, c_void_p, c_uint, c_uint, c_size_t)
        bind("audio_sample", lambda l,r: None, None, c_short, c_short)
        bind("audio_sample_batch", lambda data,n: n, c_size_t, c_void_p, c_size_t)
        bind("input_poll", lambda: None, None)
        bind("input_state", self.read, c_short, c_uint, c_uint, c_uint, c_uint)
        lib.retro_init.restype = None
        lib.retro_init()
        self.data = create_string_buffer(Path(rom).read_bytes())
        self.info = GameInfo(str(Path(rom).resolve()).encode('utf8'), cast(self.data, c_void_p),
                             len(self.data)-1, None)
        lib.retro_load_game.restype = c_bool
        lib.retro_load_game.argtypes = [POINTER(GameInfo)]
        if not lib.retro_load_game(byref(self.info)):
            raise RuntimeError('Ardens did not load the ROM')
        lib.retro_run.restype = None
        if direct:
            # The desktop player uses the emulated panel, not Ardens' averaged
            # preview. This keeps single-pixel eyes sharp through fast impacts.
            video_ram = 3  # RETRO_MEMORY_VIDEO_RAM
            lib.retro_get_memory_size.argtypes = [c_uint]
            lib.retro_get_memory_size.restype = c_size_t
            lib.retro_get_memory_data.argtypes = [c_uint]
            lib.retro_get_memory_data.restype = c_void_p
            if lib.retro_get_memory_size(video_ram) == 1024:
                self.display = lib.retro_get_memory_data(video_ram)
            if not self.display:
                raise RuntimeError("Ardens did not expose the 128 x 64 OLED")

    def env(self, cmd, data):
        if cmd in (9, 31):
            cast(data, POINTER(c_char_p))[0] = self.savedir
            return True
        if cmd in (11, 16, 18, 35, 37):
            return True
        if cmd == 10:   # RETRO_ENVIRONMENT_SET_PIXEL_FORMAT
            self.format = cast(data, POINTER(c_uint))[0]
            return self.format in (0, 1, 2)
        if cmd == 17:   # No changes to the core's default options.
            cast(data, POINTER(c_bool))[0] = False
            return True
        return False

    def video(self, ptr, w, h, pitch):
        if ptr:
            self.width, self.height, self.stride = w,h,pitch
            if not self.display:
                self.frame = string_at(ptr, h*pitch)

    def read(self, port, device, idx, key):
        return int(port == 0 and key in self.held)

    def run(self, ticks, *keys):
        self.held = set(keys)
        for _ in range(ticks):
            self.core.retro_run()
        if self.display:
            pages = string_at(self.display, 1024)
            if pages != self.last_pages:
                self.frame = mono_frame(pages)
                self.last_pages = pages

    def close(self):
        self.core.retro_unload_game()
        self.core.retro_deinit()
