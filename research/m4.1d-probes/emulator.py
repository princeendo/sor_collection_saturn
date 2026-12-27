"""The driver alone in Genesis Plus GX, beside tools/audio/sor3_sound_log.c.

    OUT=/folder ./invenv.sh python research/m4.1d-probes/emulator.py FRAMES REQUEST...

A copy of the cartridge gets a program at $000400 that starts the driver, asks for the
request 60 ticks later and then only runs the tick once a VBlank. The core is a copy of
the project's (local/retroarch/genesis/core-src) that also keeps its YM2612 writes.
The FM writes must be the same bytes in the same order. So must the samples, but for the
bytes of a sample that the next one cuts off: "cuts" counts the places where one side
plays more of them, "bytes" how many in all, "elsewhere" those not at a sample's start.
The PSG's writes are not kept: $4xx effects are refused.
"""

import bisect
import os
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
OUT = Path(os.environ["OUT"])
SOURCE = ROOT / "local/retroarch/genesis/core-src"
MDRT = ROOT / "tools/host_ref/mdrt"
ROM = ROOT / "local/inputs/streets-of-rage-3-usa.md"
LIBRARY = "genesis_plus_gx_libretro.dylib"
FRAME = 262 * 3420
KEEP = """unsigned fm_log[8000000][4]; long fm_log_count, fm_log_frame;
static void YM2612_Write(unsigned int cycles, unsigned int a, unsigned int v)
{
  if (fm_log_count < 8000000) {
    unsigned *e = fm_log[fm_log_count++];
    e[0] = fm_log_frame; e[1] = cycles; e[2] = a; e[3] = v;
  }
"""
PROGRAM = """46FC2700 4FF900FFF800 427900FF0000 33FC800400C00004 33FC815400C00004
33FC8C8100C00004 33FC8F0200C00004 4EB9001A8008
303900C00004 08000003 66F4 303900C00004 08000003 67F4
527900FF0000 0C79003C00FF0000 6600000E 203C{:08X} 4EB9001A8004
4EB9001A8000 6000FFC8"""


def build() -> tuple[Path, Path, Path]:
    core = OUT / "core"
    host, log = OUT / "host", OUT / "log"
    if not (core / LIBRARY).exists():
        shutil.copytree(SOURCE, core, dirs_exist_ok=True)
        for o in core.rglob("*.o"):
            o.unlink()
        sound = core / "core/sound/sound.c"
        head = KEEP.split("\n", 1)[1].split("{\n", 1)[0] + "{\n"
        text = sound.read_text()
        assert text.count(head) == 1
        sound.write_text(text.replace(head, KEEP))
        make = ["make", "-C", str(core), "-f", "Makefile.libretro", "platform=osx"]
        subprocess.run([*make, "-j4"], check=True, capture_output=True)
    include = core / "libretro/libretro-common/include"
    here = Path(__file__).with_name("host.c")
    subprocess.run(
        ["clang", "-O2", f"-I{include}", str(here), "-o", str(host)], check=True
    )
    src = [str(ROOT / "tools/audio/sor3_sound_log.c"), str(MDRT / "m68k.c")]
    subprocess.run(["clang", "-O2", f"-I{MDRT}", *src, "-o", str(log)], check=True)
    return core / LIBRARY, host, log


def writes(path: Path, emulator: bool) -> tuple[list, bytes, list[int]]:
    """[(time, half, register, value)] without $2A; the values of $2A; the index in
    those of each sample's start (our log alone has them, port 6)."""
    out, dac, reg, starts = [], bytearray(), [0, 0], []
    for line in path.read_text().splitlines():
        a, b, *c = line.split()
        t, p, v = (
            (int(a) * FRAME + int(b), int(c[0]), int(c[1], 16))
            if emulator
            else (int(a), int(b), int(c[0], 16))
        )
        if p == 5 or (p == 1 and reg[0] == 0x2A):
            dac.append(v)
        elif p == 6 and not emulator:
            starts.append(len(dac))
        elif p in (0, 2):
            reg[p // 2] = v
        elif p in (1, 3):
            out.append((t, p // 2, reg[p // 2], v))
    return out, bytes(dac), starts


def cuts(a: bytes, b: bytes, starts: list[int]) -> tuple[int, int, int]:
    """Lines two runs of samples up: (places where one has more, bytes, elsewhere)."""
    i = j = places = extra = elsewhere = 0
    while i < len(a) - 700 and j < len(b) - 700:
        if a[i : i + 4096] == b[j : j + 4096]:
            i, j = i + 4096, j + 4096
            continue
        while i < len(a) - 700 and j < len(b) - 700 and a[i] == b[j]:
            i, j = i + 1, j + 1
        if i >= len(a) - 700 or j >= len(b) - 700:
            break
        # the nearest way to 64 equal bytes, by leaving some of one side out
        both = ((n, m) for n in range(1, 600) for m in (0, 1))
        for n, m in both:
            x, y = (i + n, j) if m else (i, j + n)
            if a[x : x + 64] == b[y : y + 64]:
                break
        else:
            raise SystemExit(f"no way on after {i} and {j} bytes")
        k = bisect.bisect_left(starts, y - 8)
        elsewhere += not (k < len(starts) and starts[k] <= y + 1)
        i, j, places, extra = x, y, places + 1, extra + n
    return places, extra, elsewhere


def main() -> None:
    core, host, log = build()
    frames = sys.argv[1]
    if any(int(request, 16) >> 8 not in (1, 2, 3) for request in sys.argv[2:]):
        raise SystemExit("only $1xx, $2xx and $3xx: the PSG's writes are not kept")
    for request in sys.argv[2:]:
        rom = bytearray(ROM.read_bytes())
        code = bytes.fromhex(PROGRAM.format(int(request, 16)))
        rom[0x400 : 0x400 + len(code)] = code
        rom[0:8] = bytes.fromhex("00FFF80000000400")
        cart, a, b = OUT / "cart.md", OUT / "emulator.txt", OUT / "ours.snd"
        cart.write_bytes(rom)
        run = [str(host), str(core), str(cart), frames, str(a)]
        loudest = subprocess.run(run, check=True, capture_output=True, text=True).stdout
        run = [str(log), str(ROM), frames, str(b), f"60:{request}"]
        subprocess.run(run, check=True, capture_output=True)
        fm, dac, _ = writes(a, True)
        our_fm, our_dac, starts = writes(b, False)
        n = min(len(fm), len(our_fm))
        same = [x[1:] for x in fm[:n]] == [x[1:] for x in our_fm[:n]]
        late = (fm[n - 1][0] - fm[3][0]) - (our_fm[n - 1][0] - our_fm[3][0])
        print(
            f"${request}: {n} FM writes {'the same' if same else 'DIFFER'},",
            "{} DAC writes, {} samples, {} cuts, {} bytes, {} elsewhere;".format(
                len(our_dac), len(starts), *cuts(dac, our_dac, starts)
            ),
            f"the emulator's last is {late / FRAME:.2f} frames later;",
            f"loudest sample {loudest.strip()}",
            flush=True,
        )


main()
