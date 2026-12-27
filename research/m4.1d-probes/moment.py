"""When the game itself asks for a song, and whether the Z80 loses its first block.

    OUT=/folder ./invenv.sh python research/m4.1d-probes/moment.py u|j|e|driver

The whole game in the Genesis Plus GX core of emulator.py. Each section's set-up, each
scene and the modes $38 to $3E are asked for by hand, as in M4.1a's scenes.py, from a
game in play. For each song that the game then starts: when in the frame (from the
VBlank on), how long until the tick after it hands its block to the Z80, and whether the
Z80 throws that block away ($02EF, at the end of a start's key release). With "driver":
the same for emulator.py's program, $11A asked for at several moments.
"""

import ctypes as C
import sys
from pathlib import Path

from emulator import OUT, ROOT, build, cartridge

GAMES = {
    "u": "streets-of-rage-3-usa.md",
    "j": "bare-knuckle-3-japan.md",
    "e": "streets-of-rage-3-europe.md",
}
LINES = {"u": 262, "j": 262, "e": 313}  # 3,420 master clocks each
START = 3  # the libretro pad's button
SECTIONS = (3, 3, 3, 3, 8, 8, 5, 4)


class Info(C.Structure):
    _fields_ = [
        ("path", C.c_char_p),
        ("data", C.c_char_p),
        ("size", C.c_size_t),
        ("meta", C.c_char_p),
    ]


class Core:
    """One cartridge in the core; pads and work RAM by hand."""

    def __init__(self, path: Path) -> None:
        self.l = lib = C.CDLL(str(build()[0]))
        self.held: set[int] = set()
        size, ptr = C.c_size_t, C.c_void_p

        def environment(command: int, data: int) -> bool:
            if command in (9, 31):  # the folders for BIOS and saves
                C.cast(data, C.POINTER(C.c_char_p))[0] = b"/nonexistent"
            return command in (9, 10, 31)

        self.calls = {
            "environment": C.CFUNCTYPE(C.c_bool, C.c_uint, ptr)(environment),
            "video_refresh": C.CFUNCTYPE(None, ptr, C.c_uint, C.c_uint, size)(
                lambda *a: None
            ),
            "audio_sample": C.CFUNCTYPE(None, C.c_int16, C.c_int16)(lambda *a: None),
            "audio_sample_batch": C.CFUNCTYPE(size, ptr, size)(lambda d, n: n),
            "input_poll": C.CFUNCTYPE(None)(lambda: None),
            "input_state": C.CFUNCTYPE(C.c_int16, *[C.c_uint] * 4)(
                lambda port, device, index, button: port == 0 and button in self.held
            ),
        }
        for name, call in self.calls.items():
            getattr(lib, f"retro_set_{name}")(call)
        lib.retro_init()
        cart = path.read_bytes()
        info = Info(str(path).encode(), cart, len(cart), None)
        lib.retro_load_game.restype = C.c_bool
        assert lib.retro_load_game(C.byref(info))
        lib.retro_get_memory_data.restype = C.POINTER(C.c_uint16)
        self.ram = lib.retro_get_memory_data(2)
        self.frame = C.c_long.in_dll(lib, "fm_log_frame")
        self.count = C.c_long.in_dll(lib, "fm_log_count")
        self.log = (C.c_uint * 4 * 8000000).in_dll(lib, "fm_log")
        lib.retro_serialize_size.restype = size

    def run(self, frames: int, *held: int) -> None:
        self.held = set(held)
        for _ in range(frames):
            self.l.retro_run()
            self.frame.value += 1

    def word(self, address: int, value: int | None = None) -> int:
        if value is not None:
            self.ram[address >> 1] = value
        return self.ram[address >> 1]

    def save(self) -> C.Array[C.c_char]:
        state = C.create_string_buffer(self.l.retro_serialize_size())
        assert self.l.retro_serialize(state, C.c_size_t(len(state)))
        return state

    def load(self, state: C.Array[C.c_char]) -> None:
        assert self.l.retro_unserialize(state, C.c_size_t(len(state)))
        self.count.value = 0


def play(core: Core) -> None:
    """Title, menu, character select, play (M4.1a's common.boot)."""
    core.run(250)
    for wanted, wait in ((0x1A, 114), (0x16, 174), (0x0E, 54)):
        for _ in range(60):
            if core.word(0xFB00) == wanted:
                break
            core.run(6, START)
            core.run(wait)
        assert core.word(0xFB00) == wanted, hex(core.word(0xFB00))
        core.run(60)


def songs(core: Core, lines: int) -> list[tuple[int, float, float, bool]]:
    """(song, moment in the frame, frames to the hand-over, lost) of each start."""
    out, start, handed = [], None, None
    for i in range(core.count.value):
        frame, cycle, port, value = core.log[i]
        at = frame + cycle / (lines * 3420)
        if port == 16 and value & 0xFF == 0x83:
            start, handed = (0x100 + (value >> 8 & 0x3FF) // 4, at), None
        elif start and port == 17 and value:
            handed = at
        elif start and handed and port == 18:
            lost = value in range(0x2EF, 0x2F3)
            out.append((start[0], start[1] % 1, handed - start[1], lost))
            start = None
    return out


def driver() -> None:
    for delay in (0, 0x40, 0x80, 0xC0, 0x100, 0x200, 0x400, 0x1900):
        cart = OUT / "moment.md"
        cart.write_bytes(cartridge(0x11A, delay))
        core = Core(cart)
        core.count.value = core.frame.value = 0
        core.run(70)
        for _, moment, ahead, lost in songs(core, 262):
            print(f"{moment:.3f}, {ahead:.3f} before, {'LOST' if lost else 'kept'}")
        core.l.retro_unload_game()


def main() -> None:
    game = sys.argv[1]
    if game == "driver":
        return driver()
    core = Core(ROOT / "local/inputs" / GAMES[game])
    play(core)
    state = core.save()
    places = [
        (f"section {a}.{b}", ((0xFB04, a), (0xFB02, b), (0xFB00, 0x0C)), 400)
        for a, n in enumerate(SECTIONS)
        for b in range(n)
    ]
    places += [
        (f"scene {n:X}", ((0x88EC, n), (0xFB00, 0x24)), 3000)
        for n in range(14 if game == "j" else 15)
    ]
    places += [(f"mode {n:X}", ((0xFB00, n),), 1500) for n in (0x38, 0x3A, 0x3C, 0x3E)]
    # The routine that takes a song from $FFF674 is called by a few enemies' code only:
    # the second one gets the kind $32.
    places += [("in play", ((0xF674, 0x1910), (0xE20C, 0x32)), 40)]
    for title, pokes, frames in places:
        for later in range(4):  # frames of play before it
            core.load(state)
            core.run(later)
            core.count.value = 0
            for address, value in pokes:
                core.word(address, value)
            core.run(frames)
            for song, moment, ahead, lost in songs(core, LINES[game]):
                print(
                    f"{game} {title} +{later}: ${song:X} at {moment:.3f} of the frame,",
                    f"{ahead:.3f} before its block, {'LOST' if lost else 'kept'}",
                    flush=True,
                )


if __name__ == "__main__":
    main()
