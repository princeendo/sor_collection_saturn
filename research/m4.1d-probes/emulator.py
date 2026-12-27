"""The driver alone in Genesis Plus GX, beside tools/audio/sor3_sound_log.c.

    OUT=/folder ./invenv.sh python research/m4.1d-probes/emulator.py FRAMES REQUEST...

A copy of the cartridge gets a program at $000400 that starts the driver, runs the
tick once a VBlank, and asks for the request half a frame before the 60th, which waits
for that. The core is a copy of the project's (local/retroarch/genesis/core-src) that
also keeps the sound writes.
The FM writes must be the same bytes in the same order. So must the samples, but for the
bytes of a sample that the next one cuts off: "cuts" counts the places where one side
plays more of them, "bytes" how many in all, "elsewhere" those not at a sample's start.
The PSG's must be the same bytes in the same order from the request on.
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
WRITE = """static void YM2612_Write(unsigned int cycles, unsigned int a, unsigned int v)
{
"""
KEEP = """void fm_keep(unsigned a, unsigned b, unsigned c)
{
  if (fm_log_count < 8000000) {
    unsigned *e = fm_log[fm_log_count++];
    e[0] = fm_log_frame; e[1] = a; e[2] = b; e[3] = c;
  }
}
"""
# Kept: the YM2612's writes, and those to the Z80's $0003 (the 68000's orders, with its
# D0) and $0004 (a block waits), by the 68000 as ports 16 and 17, by the Z80 as 18 (its
# address), and the PSG's, port 19.
PATCHES = (
    (
        "sound/psg.c",
        "void psg_write(unsigned int clocks, unsigned int data)\n{\n",
        "extern void fm_keep(unsigned, unsigned, unsigned);\n"
        "void psg_write(unsigned int clocks, unsigned int data)\n{\n"
        "  fm_keep(clocks, 19, data);\n",
    ),
    (
        "sound/sound.c",
        WRITE,
        "unsigned fm_log[8000000][4]; long fm_log_count, fm_log_frame;\n"
        + KEEP
        + WRITE
        + "  fm_keep(cycles, a, v);\n",
    ),
    (
        "mem68k.c",
        "      zram[address & 0x1FFF] = data;\n",
        """      extern void fm_keep(unsigned, unsigned, unsigned);
      zram[address & 0x1FFF] = data;
      if ((address & 0x1FFF) == 3) fm_keep(m68k.cycles, 16, m68k.dar[0] << 8 | data);
      if ((address & 0x1FFF) == 4) fm_keep(m68k.cycles, 17, data);
""",
    ),
    (
        "memz80.c",
        "      zram[address & 0x1FFF] = data;\n",
        """      extern void fm_keep(unsigned, unsigned, unsigned);
      zram[address & 0x1FFF] = data;
      if ((address & 0x1FFF) == 4) fm_keep(Z80.cycles, 18, Z80.pc.w.l);
""",
    ),
)
PROGRAM = """46FC2700 4FF900FFF800 427900FF0000 33FC800400C00004 33FC815400C00004
33FC8C8100C00004 33FC8F0200C00004 4EB9001A8008
303900C00004 08000003 66F4 303900C00004 08000003 67F4
527900FF0000 0C79003C00FF0000 66000016 203C{:08X} 4EB9001A8004
303C{:04X} 51C8FFFE 4EB9001A8000 6000FFC0"""


def build() -> tuple[Path, Path, Path]:
    core = OUT / "core"
    host, log = OUT / "host", OUT / "log"
    if not (core / LIBRARY).exists():
        shutil.copytree(SOURCE, core, dirs_exist_ok=True)
        for o in core.rglob("*.o"):
            o.unlink()
        for name, old, new in PATCHES:
            text = (core / "core" / name).read_text()
            assert text.count(old) == 1
            (core / "core" / name).write_text(text.replace(old, new))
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


def cartridge(request: int, delay: int = 0x1900) -> bytes:
    """PROGRAM in a copy of the cartridge; 0x1900 turns take half a frame."""
    rom = bytearray(ROM.read_bytes())
    code = bytes.fromhex(PROGRAM.format(request, delay))
    rom[0x400 : 0x400 + len(code)] = code
    rom[0:8] = bytes.fromhex("00FFF80000000400")
    return bytes(rom)


def writes(path: Path, emulator: bool) -> tuple[list, bytes, list[int], bytes]:
    """[(time, half, register, value)] without $2A; the values of $2A; the index in
    those of each sample's start (our log alone has them, port 6); the PSG's bytes."""
    out, dac, reg, starts, psg = [], bytearray(), [0, 0], [], bytearray()
    for line in path.read_text().splitlines():
        a, b, *c = line.split()
        t, p, v = (
            (int(a) * FRAME + int(b), int(c[0]), int(c[1], 16))
            if emulator
            else (int(a), int(b), int(c[0], 16))
        )
        if p == (19 if emulator else 4) and t > 59 * FRAME:
            psg.append(v)
        elif p == 5 or (p == 1 and reg[0] == 0x2A):
            dac.append(v)
        elif p == 6 and not emulator:
            starts.append(len(dac))
        elif p in (0, 2):
            reg[p // 2] = v
        elif p in (1, 3):
            out.append((t, p // 2, reg[p // 2], v))
    return out, bytes(dac), starts, bytes(psg)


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
    for request in sys.argv[2:]:
        cart, a, b = OUT / "cart.md", OUT / "emulator.txt", OUT / "ours.snd"
        cart.write_bytes(cartridge(int(request, 16)))
        run = [str(host), str(core), str(cart), frames, str(a)]
        loudest = subprocess.run(run, check=True, capture_output=True, text=True).stdout
        run = [str(log), str(ROM), frames, str(b), f"60:{request}"]
        subprocess.run(run, check=True, capture_output=True)
        fm, dac, _, psg = writes(a, True)
        our_fm, our_dac, starts, our_psg = writes(b, False)
        k = min(len(psg), len(our_psg))
        tones = "the same" if psg[:k] == our_psg[:k] else "DIFFER"
        n = min(len(fm), len(our_fm))
        same = [x[1:] for x in fm[:n]] == [x[1:] for x in our_fm[:n]]
        # from soon after the request to the last write
        first = next((i for i in range(n) if our_fm[i][0] > 70 * FRAME), n - 1)
        late = (fm[n - 1][0] - fm[first][0]) - (our_fm[n - 1][0] - our_fm[first][0])
        print(
            f"${request}: {n} FM writes {'the same' if same else 'DIFFER'},",
            f"{k} PSG writes {tones},",
            "{} DAC writes, {} samples, {} cuts, {} bytes, {} elsewhere;".format(
                len(our_dac), len(starts), *cuts(dac, our_dac, starts)
            ),
            f"the emulator's last is {late / FRAME:.2f} frames later;",
            f"loudest sample {loudest.strip()}",
            flush=True,
        )


if __name__ == "__main__":
    main()
