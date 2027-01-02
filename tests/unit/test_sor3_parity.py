"""The parity harness of SoR3's rows (M4.2d) on a made-up cartridge: what it refuses."""

from __future__ import annotations

import re
import shutil
import struct
import subprocess
import threading
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from types import SimpleNamespace
from typing import Any

import pytest

from tools.decomp import sor3_parity as run
from tools.decomp import sor3_rows
from tools.decomp.editions import Token
from tools.decomp.m68k_decode import decode
from tools.decomp.sor3_brief import brief, shown
from tools.decomp.sor3_m42 import REPO
from tools.decomp.sor3_rows import alike, told_apart, want, with_usas
from tools.pack import pack_sor3, spak

ROW = 0x1000
CASES = {0: 0x100E, 2: 0x1016, 4: 0x101E}
JUMP = 0x1004
VALUE = {"us": 0x11, "jp": 0x22, "eu": 0x33}
CORE = 1

SOURCE = """
#include "sor3_spec.h"
SOR3_VALUE(uint16_t, k_first, 0x11, 0x22, 0x33);
/* @routine $001000 */
static void jump(uint32_t place) {
    switch (sor3_index(0x1004u, place, 2u, 3u)) {
    case 0u: sor3_w16(0xFFF700, SOR3_ED(k_first)); break;
    case 1u: sor3_w16(0xFFF700, 2u); break;
    default: sor3_w16(0xFFF700, 3u); break;
    }
}
SOR3_SPEC(001000) { jump(in->d[0] & 0xFFFFu); return true; }
/* $001100: PEA (A0), RTS: the original runs off to where A0 points. */
SOR3_SPEC(001100) { sor3_stop(SOR3_STOP_FAULT, 0x1102u, 0u); }
/* $001110: ADDQ.W #8,A7; RTS. */
SOR3_SPEC(001110) { return sor3_spec_dropped() == 2u; }
SOR3_SPEC(001120) { return true; }
/* $001130: JSR $0011B8 (the frame wait), D0 to $FFF700. */
SOR3_SPEC(001130) {
    sor3_w8(0xFFF501, 0xFFu);
    do sor_yield_frame(); while (sor3_r8(0xFFF501) != 0u);
    sor3_w16(0xFFF700, (uint16_t)in->d[0]);
    return true;
}
/* $001140: a request for the sound driver; its answer to $FFF700. */
SOR3_SPEC(001140) {
    sor3_w32(0xFFF700, sor3_sound_request(in->d[0]));
    return sor3_r32(0xFFF700) == ref->end.d[0];
}
/* $001060: the word at $001008 or, by D0, one that no pack has. */
SOR3_SPEC(001060) {
    sor3_w16(0xFFF700, sor3_be16(sor3_data(0x1008u + in->d[0], 2u)));
    return true;
}
/* $001200: D0 to $FFF700 and to the VDP, the wait, $FFF700 to 0. */
SOR3_SPEC(001200) {
    sor3_w16(0xFFF700, (uint16_t)in->d[0]);
    sor3_dev_write(SOR3_VDP_DATA, (uint16_t)in->d[0], 2u);
    sor3_w8(0xFFF501, 0xFFu);
    do sor_yield_frame(); while (sor3_r8(0xFFF501) != 0u);
    sor3_w16(0xFFF700, 0u);
    return true;
}
/* $001220: the wait, the word at $001008 to $FFF700. */
SOR3_SPEC(001220) {
    sor3_w8(0xFFF501, 0xFFu);
    do sor_yield_frame(); while (sor3_r8(0xFFF501) != 0u);
    const uint8_t *const p = sor3_data(0x1008u, 2u);
    sor3_w16(0xFFF700, sor3_be16(p));
    return true;
}
/* $001240: D0, one more if it is not 0, to $FFF700. */
SOR3_SPEC(001240) {
    sor3_w16(0xFFF700, (uint16_t)(in->d[0] + ((uint16_t)in->d[0] != 0u)));
    return true;
}
/* $001250: MOVEQ #5,D0, which the caller reads after a frame wait. */
SOR3_SPEC(001250) { return true; }
/* $001260: CLR.B $FFF700; bit 7 of $FFF701 set. */
SOR3_SPEC(001260) {
    sor3_w8(0xFFF700, 0u);
    sor3_w8(0xFFF701, sor3_r8(0xFFF701) | 0x80u);
    return true;
}
/* $001280: the word at $001008 to $FFF700. */
SOR3_SPEC(001280) {
    const uint8_t *const p = sor3_data(0x1008u, 2u);
    (void)sor3_data(0x100Au, 2u);
    (void)sor3_data(0x100Cu, 2u);
    if (in->d[0] != 0u) (void)sor3_stream_size(0x1700u);
    sor3_w16(0xFFF700, sor3_be16(p));
    return true;
}
/* $001400: TST.W $FFF710; CLR.B $FFF710; CLR.B $FFF720. */
SOR3_SPEC(001400) {
    sor3_w8(0xFFF710, 0u);
    sor3_w8(0xFFF720, 0u);
    return true;
}
/* $001410: bit 0 of $FFF701 to 0; if it was, bit 0 of $FFF700 too. */
SOR3_SPEC(001410) {
    const uint8_t was = sor3_r8(0xFFF701);
    sor3_w8(0xFFF701, was & 0xFEu);
    if ((was & 1u) == 0u) sor3_w8(0xFFF700, sor3_r8(0xFFF700) & 0xFEu);
    return true;
}
/* $001420: $FFF700 to 1 and to 0. */
SOR3_SPEC(001420) { sor3_w8(0xFFF700, 0u); return true; }
/* $001430: $FFF710 to $FFF712 and to 0. */
SOR3_SPEC(001430) {
    sor3_w16(0xFFF712, sor3_r16(0xFFF710));
    sor3_w16(0xFFF710, 0u);
    return true;
}
/* $001440: $FFF710 to $FFF712, the wait, $FFF710 to $FFF714, $FFF716 to 0. */
SOR3_SPEC(001440) {
    uint16_t v = sor3_r16(0xFFF710);
    sor3_w16(0xFFF712, v);
    sor3_w16(0xFFF716, 0u);
    sor3_w8(0xFFF501, 0xFFu);
    do sor_yield_frame(); while (sor3_r8(0xFFF501) != 0u);
    v = sor3_r16(0xFFF710);
    sor3_w16(0xFFF714, v);
    sor3_w16(0xFFF716, 0u);
    return true;
}
/* $001470: if $FFF710 is 5 (Japan: 6), $FFF712 to 1. */
SOR3_VALUE(uint16_t, k_five, 5, 6, 5);
SOR3_SPEC(001470) {
    if (sor3_r16(0xFFF710) == SOR3_ED(k_five)) sor3_w16(0xFFF712, 1u);
    return true;
}
/* $001480: a colour to the palette, and a DMA of 32 bytes from there. */
SOR3_SPEC(001480) {
    sor3_w16(0xFFFA00, 0x0123u);
    sor3_dev_write(SOR3_VDP_CTRL, 0x93109400u, 4u);
    sor3_dev_write(SOR3_VDP_CTRL, 0x950096FDu, 4u);
    sor3_dev_write(SOR3_VDP_CTRL, 0x977Fu, 2u);
    sor3_dev_write(SOR3_VDP_CTRL, 0xC0000080u, 4u);
    return true;
}
/* $0014C0: D2 and $FFF710, added, to $FFF712. */
SOR3_SPEC(0014C0) {
    sor3_w16(0xFFF712, (uint16_t)(in->d[2] + sor3_r16(0xFFF710)));
    return true;
}
/* $001500: twice a wait and $FFF710 to $FFF712; a wait. */
static void wait(void) {
    sor3_w8(0xFFF501, 0xFFu);
    do sor_yield_frame(); while (sor3_r8(0xFFF501) != 0u);
}
SOR3_SPEC(001500) {
    const uint16_t held = sor3_r16(0xFFF710);
    (void)held;
    for (unsigned i = 0u; i < 2u; i++) {
        wait();
        sor3_w16(0xFFF712, sor3_r16(0xFFF710));
    }
    wait();
    return true;
}
/* $001520: $FFF710 to $FFF712 and to 0; a wait. */
SOR3_SPEC(001520) {
    sor3_w16(0xFFF712, sor3_r16(0xFFF710));
    sor3_w16(0xFFF710, 0u);
    wait();
    return true;
}
/* $001540: if $FFF710 is 5 or more, signed, $FFF712 to 1; a wait. */
SOR3_SPEC(001540) {
    if ((int16_t)sor3_r16(0xFFF710) >= 5) sor3_w16(0xFFF712, 1u);
    wait();
    return true;
}
/* $001560: $FFF711 read, $FFF710 to 0; a wait. */
SOR3_SPEC(001560) {
    sor3_w8(0xFFF710, 0u);
    wait();
    return true;
}
/* $001580: $FFF710 to the VDP; the C has a case for 0 only. */
SOR3_SPEC(001580) {
    sor3_dev_write(SOR3_VDP_DATA, sor3_r16(0xFFF710), 2u);
    (void)sor3_index(0x1580u, sor3_r16(0xFFF710), 1u, 1u);
    return true;
}
/* $0015A0: if $FFF710 is not 0, $FFF712 to 1; the wait; the same with $FFF714. */
SOR3_SPEC(0015A0) {
    if (sor3_r16(0xFFF710) != 0u) sor3_w16(0xFFF712, 1u);
    wait();
    if (sor3_r16(0xFFF710) != 0u) sor3_w16(0xFFF714, 1u);
    return true;
}
/* $0015C0: if $FFF710 is 6, $FFF712 to 1. */
SOR3_SPEC(0015C0) {
    if (sor3_r16(0xFFF710) == 6u) sor3_w16(0xFFF712, 1u);
    return true;
}
/* $0015E0: if $FFF710 is less than $200, the wait and the same. */
SOR3_SPEC(0015E0) {
    if (sor3_r16(0xFFF710) >= 0x200u) return true;
    wait();
    if (sor3_r16(0xFFF710) == 6u) sor3_w16(0xFFF712, 1u);
    return true;
}
/* $001C00: if $FFF710 is $1234 and $FFF712 is 6, $FFF714 to 1. */
SOR3_SPEC(001C00) {
    if (sor3_r16(0xFFF710) != 0x1234u) return true;
    if (sor3_r16(0xFFF712) == 6u) sor3_w16(0xFFF714, 1u);
    return true;
}
/* $001C40: a loop: one more in $FFF714 for each of $FFF710 and $FFF712 that is 6. */
SOR3_SPEC(001C40) {
    if (sor3_r16(0xFFF710) == 6u) sor3_w16(0xFFF714, sor3_r16(0xFFF714) + 1u);
    if (sor3_r16(0xFFF712) == 6u) sor3_w16(0xFFF714, sor3_r16(0xFFF714) + 1u);
    return true;
}
/* $001C60: twice a wait and, if $FFF710 is 6, one more in $FFF714. */
SOR3_SPEC(001C60) {
    uint16_t first = 0u;
    for (unsigned i = 0u; i < 2u; i++) {
        wait();
        const uint16_t now = sor3_r16(0xFFF710);
        if (i == 0u) first = now;
        if (now == 6u) sor3_w16(0xFFF714, sor3_r16(0xFFF714) + 1u);
    }
    (void)first;
    return true;
}
/* $001C80: waits for bit 1 of $A10003, 256 reads at the most; then $FFF712 to 1. */
SOR3_SPEC(001C80) {
    for (unsigned i = 0u; i < 256u; i++) {
        if ((sor3_dev_read(0xA10003, 1u) & 2u) != 0u) return true;
    }
    sor3_w16(0xFFF712, 1u);
    return true;
}
/* $001CA0: $FFF712 to 1 if six reads of $A10003 look like a pad with six buttons. */
SOR3_SPEC(001CA0) {
    const uint32_t pad = 0xA10003;
    const uint32_t high = sor3_dev_read(pad, 1u), low = sor3_dev_read(pad, 1u);
    if (sor3_dev_read(pad, 1u) != high || sor3_dev_read(pad, 1u) != low) return true;
    if (sor3_dev_read(pad, 1u) == high) return true;
    if ((sor3_dev_read(pad, 1u) & 0xFu) == 0u) sor3_w16(0xFFF712, 1u);
    return true;
}
/* $0012C0: if D0 is not 0, D2 to $FFF712. */
SOR3_SPEC(0012C0) {
    if ((uint16_t)in->d[0] != 0u) sor3_w16(0xFFF712, (uint16_t)in->d[2]);
    return true;
}
"""


def cartridge(ed: str) -> bytes:
    rom = bytearray(0x2000)

    def put(at: int, *words: int) -> None:
        rom[at : at + 2 * len(words)] = struct.pack(f">{len(words)}H", *words)

    # MOVE.W ($1008,D0.W),D0; JMP ($1008,D0.W); three words; three cases.
    put(ROW, 0x303B, 0x0006, 0x4EFB, 0x0002, *(to - 0x1008 for to in CASES.values()))
    for n, to in enumerate(CASES.values()):
        put(to, 0x31FC, n + 1 if n else VALUE[ed], 0xF700, 0x4E75)
    put(0x1100, 0x4850, 0x4E75)
    put(0x1110, 0x504F, 0x4E75)
    put(0x1120, 0x7005, 0x4E75)  # MOVEQ #5,D0, which the caller reads
    put(0x1130, 0x4EB8, 0x11B8, 0x31C0, 0xF700, 0x4E75)
    put(0x1140, 0x4EB9, 0x001A, 0x8004, 0x21C0, 0xF700, 0x4E75)
    put(0x1060, 0x303B, 0x00A6, 0x31C0, 0xF700, 0x4E75)  # ($1008,D0.W)
    put(0x11B8, 0x50F8, 0xF501, 0x4E71, 0x4E71, 0x4A38, 0xF501, 0x66FA, 0x4E75)
    put(0x1200, 0x31C0, 0xF700, 0x33C0, 0x00C0, 0x0000, 0x4EB8, 0x11B8)
    put(0x120E, 0x4278, 0xF700, 0x4E75)
    put(0x1220, 0x4EB8, 0x11B8, 0x31F8, 0x1008, 0xF700, 0x4E75)
    put(0x1240, 0x4A40, 0x6702, 0x5240, 0x31C0, 0xF700, 0x4E75)  # TST; BEQ; ADDQ
    put(0x1250, 0x7005, 0x4E75)
    put(0x1260, 0x4238, 0xF700, 0x08F8, 0x0007, 0xF701, 0x4E75)
    put(0x1280, 0x31F8, 0x1008, 0xF700, 0x4E75)
    put(0x1400, 0x4A78, 0xF710, 0x4238, 0xF710, 0x4238, 0xF720, 0x4E75)
    put(0x1410, 0x08B8, 0, 0xF701, 0x6606, 0x08B8, 0, 0xF700, 0x4E75)
    put(0x1420, 0x11FC, 1, 0xF700, 0x4238, 0xF700, 0x4E75)
    put(0x1430, 0x3238, 0xF710, 0x31C1, 0xF712, 0x4278, 0xF710, 0x4E75)
    put(0x1440, 0x31F8, 0xF710, 0xF712, 0x4278, 0xF716, 0x4EB8, 0x11B8)
    put(0x144E, 0x31F8, 0xF710, 0xF714, 0x4278, 0xF716, 0x4E75)
    put(0x1470, 0x0C78, 6 if ed == "jp" else 5, 0xF710, 0x6606)
    put(0x1478, 0x31FC, 1, 0xF712, 0x4E75)
    put(0x1480, 0x31FC, 0x0123, 0xFA00)
    put(0x1486, 0x23FC, 0x9310, 0x9400, 0x00C0, 4, 0x23FC, 0x9500, 0x96FD, 0x00C0, 4)
    put(0x149A, 0x33FC, 0x977F, 0x00C0, 4, 0x23FC, 0xC000, 0x0080, 0x00C0, 4, 0x4E75)
    put(0x14C0, 0xD478, 0xF710, 0x31C2, 0xF712, 0x4E75)
    put(0x1500, 0x7201, 0x4EB8, 0x11B8, 0x31F8, 0xF710, 0xF712, 0x51C9, 0xFFF4)
    put(0x1510, 0x4EB8, 0x11B8, 0x4E75)
    put(0x1520, 0x31F8, 0xF710, 0xF712, 0x4278, 0xF710, 0x4EB8, 0x11B8, 0x4E75)
    put(0x1540, 0x0C78, 5, 0xF710, 0x6D06, 0x31FC, 1, 0xF712, 0x4EB8, 0x11B8, 0x4E75)
    put(0x1560, 0x1238, 0xF711, 0x4238, 0xF710, 0x4EB8, 0x11B8, 0x4E75)
    put(0x1580, 0x33F8, 0xF710, 0x00C0, 0, 0x4E75)
    put(0x15A0, 0x4A78, 0xF710, 0x6706, 0x31FC, 1, 0xF712, 0x4EB8, 0x11B8)
    put(0x15B0, 0x4A78, 0xF710, 0x6706, 0x31FC, 1, 0xF714, 0x4E75)
    put(0x15C0, 0x0C78, 6, 0xF710, 0x6606, 0x31FC, 1, 0xF712, 0x4E75)
    put(0x15E0, 0x0C78, 0x200, 0xF710, 0x6412, 0x4EB8, 0x11B8)
    put(0x15EC, 0x0C78, 6, 0xF710, 0x6606, 0x31FC, 1, 0xF712, 0x4E75)
    put(0x1C00, 0x0C78, 0x1234, 0xF710, 0x660E, 0x0C78, 6, 0xF712, 0x6606)
    put(0x1C10, 0x31FC, 1, 0xF714, 0x4E75)
    put(0x1C40, 0x41F8, 0xF710, 0x7201, 0x0C58, 6, 0x6604, 0x5278, 0xF714)
    put(0x1C50, 0x51C9, 0xFFF4, 0x4E75)
    put(0x1C60, 0x7201, 0x4EB8, 0x11B8, 0x0C78, 6, 0xF710, 0x6604)
    put(0x1C6E, 0x5278, 0xF714, 0x51C9, 0xFFEE, 0x4E75)
    put(0x1C80, 0x323C, 0xFF, 0x0839, 1, 0x00A1, 3, 0x660C)
    put(0x1C8E, 0x51C9, 0xFFF4, 0x31FC, 1, 0xF712, 0x4E75, 0x4E75)
    put(0x1CA0, 0x41F9, 0x00A1, 3, 0x1010, 0x1210, 0xB010, 0x6616, 0xB210, 0x6612)
    put(0x1CB2, 0xB010, 0x670E, 0x1010, 0x0200, 0xF, 0x6606)
    put(0x1CBE, 0x31FC, 1, 0xF712, 0x4E75)
    put(0x12C0, 0x4A40, 0x6704, 0x31C2, 0xF712, 0x4E75)
    put(0x1808, 0x4EB8, 0x11B8, 0x31C0, 0xF702, 0x60FE)  # reads D0 after a wait
    put(0x1800, 0x31C0, 0xF702)  # a caller that reads D0: MOVE.W D0,$FFF702
    put(0x1804, 0x60FE)  # the others' caller, for ever
    return bytes(rom)


@pytest.fixture(scope="module")
def tried(tmp_path_factory: pytest.TempPathFactory):  # type: ignore[no-untyped-def]
    if shutil.which("clang") is None:
        pytest.skip("clang not available")
    tmp = tmp_path_factory.mktemp("sor3")
    build = run.Build(tmp)
    common = [REPO / "src/common" / f for f in ("sat_spak.c", "sat_crc32.c")]
    lookup = [run.GAME / f"sor3_{f}.c" for f in ("data", "packs", "late")]
    base = [REPO / "tests/parity/sor3_parity.c", run.MDRT / "m68k.c"]
    objects = [build.object(p) for p in [*common, *lookup, *base]]

    def go(
        row: int,
        d0: list[int],
        *options: str,
        source: str = SOURCE,
        ed: str = "us",
        f710: int = 0,
    ) -> tuple[bool, str, set[str]]:
        rom = cartridge(ed)
        (tmp / "rom").write_bytes(rom)
        number = list(VALUE).index(ed)
        core = spak.build(CORE, 0, [spak.Entry(ROW, 0x40, rom[ROW : ROW + 0x40])])
        whole = spak.build(11, number, [spak.Entry(0, len(core), core)])
        (tmp / "packs").write_bytes(whole)
        index = bytes([0, 0x17, 0, 0, 0, 0]).ljust(4096, b"\xff")  # one stream, $1700
        stream = struct.pack(">3I", 4, 0, 0)
        (tmp / "all").write_bytes(rom.ljust(0x300000, b"\0") + index + stream)
        wram = bytearray(0x10000)
        wram[0xF710:0xF712] = struct.pack(">H", f710)
        caller = {0x1120: 0x1800, 0x1250: 0x1808}.get(row, 0x1804)
        wram[0xFE00:0xFE0C] = struct.pack(">3I", *[caller] * 3)
        with (tmp / "caps").open("wb") as f:
            for value in d0:
                a = [0xFF9000, 0, 0, 0, 0, 0, 0, 0xFFFFFE00]
                f.write(struct.pack("=I8I8IHxxI", 1, value, *[0] * 7, *a, 0x2700, row))
                f.write(wram)
        spec = build.object(tmp / "spec.c", source, "-Wno-unused-parameter -Wno-error")
        ran = tmp / "ran"
        ran.unlink(missing_ok=True)
        done = subprocess.run(
            [
                str(x)
                for x in (
                    build.program([*objects, spec]),
                    f"{row:06X}",
                    f"{row:X}",
                    tmp / "rom",
                    tmp / "packs",
                    tmp / "all",
                    ran,
                    tmp / "caps",
                    *options,
                )
            ],
            capture_output=True,
            text=True,
            check=False,
        )
        places = set(ran.read_text().split()) if ran.exists() else set()
        return done.returncode == 0, done.stdout + done.stderr, places

    return go


def facts() -> dict[str, object]:
    code = [ROW, JUMP, *(pc for to in CASES.values() for pc in (to, to + 6))]
    # The number in the first case is another one in each edition.
    insns = {
        ed: {f"{pc}": f"{pc:06X}" + (f" {n}" if pc == CASES[0] else "") for pc in code}
        for n, ed in enumerate(VALUE)
    }
    jumps = [[JUMP, to, f"{JUMP:06X}", f"{to:06X}"] for to in CASES.values()]
    none: dict[str, Any] = {ed: {} for ed in VALUE}
    marks = {ed: {f"{CASES[0]}": "other number"} for ed in VALUE}
    jumps_ = dict.fromkeys(VALUE, jumps)
    return {"insns": insns, "jumps": jumps_, "ways": none, "marks": marks}


def test_a_jump_and_an_edition_value(tried) -> None:  # type: ignore[no-untyped-def]
    ran = {}
    for ed in VALUE:
        ok, text, ran[ed] = tried(ROW, [0, 2, 4], ed=ed)
        assert ok, text
    assert run.missing(facts(), ran, []) == ([], [])
    # A case that no capture runs is named, and so is one edition's own number.
    ok, _, places = tried(ROW, [2, 4])
    assert ok
    assert run.missing(facts(), {**ran, "us": places}, [])[0] == ["00100E 0"]
    two = {"us": tried(ROW, [0, 2])[2]}
    left, _ = run.missing(facts(), two, [])
    assert left == ["001004>00101E", "00101E", "001024"]
    assert run.missing(facts(), two, ["001004-001024"]) == (
        [],
        [],
    )
    # Asked for, the case that the C has not stops it; and Europe's number, forgotten.
    short = SOURCE.replace("2u, 3u)", "2u, 2u)")
    ok, text, _ = tried(ROW, [0, 2], "--try", "-", "D0.w=0..4/2", source=short)
    assert not ok and "no case for the jump, $001004, 4" in text
    forgot = SOURCE.replace("0x33", "0x11")
    assert tried(ROW, [0], source=forgot)[0]
    ok, text, _ = tried(ROW, [0], source=forgot, ed="eu")
    assert not ok and "$FFF701: 11, the original 33" in text


def test_odd_ways_out(tried) -> None:  # type: ignore[no-untyped-def]
    # The original's own fault: the C must stop there, and only with the directive.
    assert tried(0x1100, [0], "--faults", "1102")[0]
    assert not tried(0x1100, [0])[0]
    quiet = SOURCE.replace("sor3_stop(SOR3_STOP_FAULT, 0x1102u, 0u);", "return true;")
    assert (
        "the C does not stop" in tried(0x1100, [0], "--faults", "1102", source=quiet)[1]
    )
    # Two callers left; a spec that does not ask; one that says one.
    assert tried(0x1110, [0])[0]
    asks = "sor3_spec_dropped() == 2u"
    assert "does not ask" in tried(0x1110, [0], source=SOURCE.replace(asks, "true"))[1]
    assert not tried(0x1110, [0], source=SOURCE.replace(asks, asks[:-2] + "1u"))[0]


def test_what_callers_read(tried) -> None:  # type: ignore[no-untyped-def]
    ok, text, _ = tried(0x1120, [1])
    assert not ok and "callers read D0.b after the return" in text
    ok, text, _ = tried(0x1120, [1], "--returns", "D0.w")
    assert not ok and "does not compare what @returns names: D0" in text
    compares = SOURCE.replace(
        "(001120) { return true; }", "(001120) { return ref->end.d[0] == 5u; }"
    )
    assert tried(0x1120, [1], "--returns", "D0.w", source=compares)[0]


def test_waits_sound_and_data(tried) -> None:  # type: ignore[no-untyped-def]
    assert tried(0x1130, [7])[0]
    no_wait = SOURCE.replace("do sor_yield_frame(); while", "while")
    no_wait = no_wait.replace("sor3_w8(0xFFF501, 0xFFu);", "")
    assert "0 frame waits, the original 1" in tried(0x1130, [7], source=no_wait)[1]
    assert tried(0x1140, list(range(8)))[0]
    assert not tried(
        0x1140, [5], source=SOURCE.replace("request(in->d[0])", "request(1u)")
    )[0]
    assert tried(0x1060, [0, 2])[0]
    # An object's address that is 0 is no work RAM.
    null = SOURCE.replace(
        "(uint16_t)in->d[0]);\n    return", "sor3_r16(12u));\n    return"
    )
    assert "not work RAM" in tried(0x1130, [7], source=null)[1]
    # $1048 is in the cartridge and in no pack: a recorded game must not ask for it ...
    ok, text, _ = tried(0x1060, [0x40])
    assert not ok and "no pack has the byte or stream at $001048" in text
    # ... chosen values may, and with --late every byte comes that way.
    assert "1 late reads in tries" in tried(0x1060, [0], "--try", "-", "D0.w=40")[1]
    assert tried(0x1060, [0, 0x40], "--late")[0]


def test_each_wait_is_compared(tried) -> None:  # type: ignore[no-untyped-def]
    assert tried(0x1200, [7])[0]
    first = "    sor3_w16(0xFFF700, (uint16_t)in->d[0]);\n    sor3_dev_write"
    text = tried(0x1200, [7], source=SOURCE.replace(first, "    sor3_dev_write"))[1]
    assert "differ at frame wait 1, first $FFF701: 00, the original 07" in text
    write = "    sor3_dev_write(SOR3_VDP_DATA, (uint16_t)in->d[0], 2u);\n"
    late = SOURCE.replace(write, "").replace(
        "!= 0u);\n    sor3_w16(0xFFF700, 0u);",
        f"!= 0u);\n{write}    sor3_w16(0xFFF700, 0u);",
    )
    assert "device access 0 of 2" in tried(0x1200, [7], source=late)[1]
    flag = "2u);\n    sor3_w8(0xFFF501, 0xFFu);"
    text = tried(0x1200, [7], source=SOURCE.replace(flag, "2u);"))[1]
    assert "differ at frame wait 1, first $FFF501: 00, the original FF" in text
    # Bytes of the cartridge held over a wait.
    assert tried(0x1220, [0])[0]
    get = "    const uint8_t *const p = sor3_data(0x1008u, 2u);\n"
    wait = "    sor3_w8(0xFFF501, 0xFFu);\n"
    wait += "    do sor_yield_frame(); while (sor3_r8(0xFFF501) != 0u);\n"
    held = SOURCE.replace(wait + get, get + wait)
    assert "heap-use-after-free" in tried(0x1220, [0], source=held)[1]


def test_both_ways_of_a_branch(tried) -> None:  # type: ignore[no-untyped-def]
    # Added to what is there: 1 - 1.
    less = tried(0x1240, [1], "--try", "-", "D0.w+=FFFF")
    assert less[0] and "001242>001246" in less[2]
    ways = {"001242>001244", "001242>001246"}
    assert tried(0x1240, [0])[2] & ways == {"001242>001246"}
    assert tried(0x1240, [0, 3])[2] >= ways
    way = [0x1242, 0x1244, "001242", "001244"]
    row = {"insns": {"us": {}}, "jumps": {}, "ways": {"us": [way]}}
    assert run.missing(row, {"us": tried(0x1240, [0])[2]}, [])[0] == ["001242>001244"]


def test_a_result_held_over_a_wait(tried) -> None:  # type: ignore[no-untyped-def]
    assert "callers read D0.b after the return" in tried(0x1250, [1])[1]
    # Where no replay returns to a caller, that was not looked for.
    assert "results not checked: no capture" in tried(0x1130, [7], "--waits", "0")[1]
    assert "results not checked" not in tried(0x1130, [7])[1]


def test_each_part_of_a_result(tried) -> None:  # type: ignore[no-untyped-def]
    for cast, left in (("uint8_t", "D0.w"), ("uint16_t", "D0"), ("uint32_t", "")):
        compares = SOURCE.replace(
            "(001120) { return true; }",
            f"(001120) {{ return ({cast})ref->end.d[0] == 5u; }}",
        )
        ok, text, _ = tried(0x1120, [1], "--returns", "D0", source=compares)
        assert ok == (left == "")
        assert ok or f"does not compare what @returns names: {left}\n" in text


def test_a_write_of_what_was_there(tried) -> None:  # type: ignore[no-untyped-def]
    set_bit = ("--try", "-", "FFF701.b=80")
    assert tried(0x1260, [0], *set_bit)[0]
    for line in (
        "    sor3_w8(0xFFF700, 0u);\n",
        "    sor3_w8(0xFFF701, sor3_r8(0xFFF701) | 0x80u);\n",
    ):
        ok, text, _ = tried(0x1260, [0], *set_bit, source=SOURCE.replace(line, ""))
        assert not ok and "spoilt " in text
        assert "frame 1: 1 bytes of work RAM differ" in text


def refused(
    tried: Any, row: int, old: str, new: str, *options: str, f710: int = 0
) -> str:
    """What the run says of C with NEW in the place of OLD; the C as it is passes."""
    ok, text, _ = tried(row, [0], *options, f710=f710)
    assert ok, text
    start = SOURCE.index(f"SOR3_SPEC({row:06X})")
    assert old in SOURCE[start:]
    wrong = SOURCE[:start] + SOURCE[start:].replace(old, new, 1)
    ok, text, _ = tried(row, [0], *options, source=wrong, f710=f710)
    assert not ok
    return str(text)


def test_a_write_too_many(tried) -> None:  # type: ignore[no-untyped-def]
    # A byte that the original does not touch, and one that it only reads.
    for at in (0xFFF720, 0xFFF710):
        old, new = (f"sor3_w{n}(0x{at:X}, 0u)" for n in (8, 16))
        assert "spoilt 0 frame 1: 1 bytes" in refused(tried, 0x1400, old, new)


def test_a_missing_write_however_it_hides(tried) -> None:  # type: ignore[no-untyped-def]
    # Behind a branch on a bit that the original writes back too.
    write = "sor3_w8(0xFFF700, sor3_r8(0xFFF700) & 0xFEu)"
    assert "$FFF700 changed at the entry" in refused(tried, 0x1410, write, "{}")
    # Another value in between, and a byte that was read long before.
    assert "spoilt 0" in refused(tried, 0x1420, "sor3_w8(0xFFF700, 0u);", "")
    capture = ("--try", "-", "FFF710.w=5")
    for options in ((), capture):
        text = refused(tried, 0x1430, "sor3_w16(0xFFF710, 0u);", "", *options)
        assert "$FFF710" in text


def test_what_changes_during_a_wait(tried) -> None:  # type: ignore[no-untyped-def]
    held = refused(tried, 0x1440, "    v = sor3_r16(0xFFF710);\n", "")
    assert "$FFF710 changed at frame wait 1, for $00144E" in held
    # @fixed: what that instruction reads is left as it is.
    old = "    v = sor3_r16(0xFFF710);\n"
    source = SOURCE.replace(old, "")
    assert tried(0x1440, [0], "--fixed", "144E", source=source)[0]
    last = "    sor3_w16(0xFFF716, 0u);\n    return"
    assert "spoilt 0" in refused(tried, 0x1440, last, "    return")
    once = refused(tried, 0x1440, "while (sor3_r8(0xFFF501) != 0u)", "while (false)")
    assert "1 frame waits, the original 2" in once


def test_a_value_held_over_the_waits_of_a_loop(tried) -> None:  # type: ignore[no-untyped-def]
    read = "sor3_w16(0xFFF712, sor3_r16(0xFFF710))"
    text = refused(tried, 0x1500, read, "sor3_w16(0xFFF712, held)")
    assert "$FFF710 changed at frame wait 1, for $001506" in text
    assert "differ at frame wait 2" in text


@pytest.mark.parametrize(
    ("row", "old", "new"),
    [
        (0x1520, "    sor3_w16(0xFFF710, 0u);\n", ""),
        (0x1540, "(int16_t)", ""),
        (0x1560, "sor3_w8(0xFFF710", "sor3_w16(0xFFF710"),
    ],
)
def test_what_first_shows_at_a_wait(tried, row, old, new) -> None:  # type: ignore[no-untyped-def]
    assert "differ at frame wait 1" in refused(tried, row, old, new)


def test_a_test_for_0_left_out(tried) -> None:  # type: ignore[no-untyped-def]
    # No flipped bits turn the $1234 of the capture into 0.
    test = "if (sor3_r16(0xFFF710) != 0u) "
    for write, where in (
        ("712", "the entry, for $0015A0"),
        ("714", "wait 1, for $0015B0"),
    ):
        write = f"sor3_w16(0xFFF{write}, 1u)"
        text = refused(tried, 0x15A0, test + write, write, f710=0x1234)
        assert where in text


def test_what_was_wrong_before_a_stop(tried) -> None:  # type: ignore[no-untyped-def]
    # With $FFF710 changed the C stops, but the wrong word went to the VDP before.
    text = refused(tried, 0x1580, "_DATA, sor3_r16(0xFFF710)", "_DATA, 0u")
    assert "device access 0 of 1, the original's 1, differs" in text


def test_a_fixed_that_keeps_nothing(tried) -> None:  # type: ignore[no-untyped-def]
    options = ("--fixed", "144E", "--fixed", "1452")
    places = tried(0x1440, [0], *options)[2]
    assert "fixed:00144E" in places and "fixed:001452" not in places
    insns = {f"{pc}": f"{pc:06X} 0" for pc in (0x144E, 0x1452)}
    row = {"001440": {"insns": {"us": insns}}}
    waivers = ["00144E", "001452", "001999"]
    assert run.idle_fixed(row, {"us": places}, waivers) == waivers[1:]


def test_an_editions_number_must_show(tried) -> None:  # type: ignore[no-untyped-def]
    usas = ("--number", "1470", "0C780005F710")
    at_the_border = ("--try", "-", "FFF710.w=5..6")
    ok, text, _ = tried(0x1470, [0], *usas, ed="jp")
    assert not ok and "with the USA's number at $001470 every replay ends the" in text
    assert tried(0x1470, [0], *usas, *at_the_border, ed="jp")[0]
    forgot = SOURCE.replace("k_five, 5, 6, 5", "k_five, 5, 5, 5")
    assert not tried(0x1470, [0], *usas, *at_the_border, ed="jp", source=forgot)[0]


def test_a_dma_takes_what_is_there(tried) -> None:  # type: ignore[no-untyped-def]
    write = "    sor3_w16(0xFFFA00, 0x0123u);\n"
    start = "    sor3_dev_write(SOR3_VDP_CTRL, 0xC0000080u, 4u);\n"
    at = SOURCE.index(write)
    late = SOURCE[:at] + SOURCE[at:].replace(write, "").replace(start, start + write)
    assert tried(0x1480, [0])[0]
    text = tried(0x1480, [0], source=late)[1]
    assert "differs (the work RAM that a DMA takes)" in text


def test_a_term_that_is_always_0(tried) -> None:  # type: ignore[no-untyped-def]
    # A field is changed by the run itself; an argument has to be tried.
    try_ = ("--try", "-", "D2.w=3")
    text = refused(tried, 0x14C0, " + sor3_r16(0xFFF710)", "", *try_)
    assert "$FFF710 changed at the entry, for $0014C0" in text
    ok, text, _ = tried(0x14C0, [0])
    assert not ok and "D2 is 0 in every replay, and the original reads it" in text


def test_a_streams_size_is_an_ask(tried) -> None:  # type: ignore[no-untyped-def]
    assert tried(0x1280, [0])[0]
    text = tried(0x1280, [0], "--try", "-", "D0.w=1")[1]
    assert "heap-use-after-free" in text


@pytest.mark.parametrize("row", [0x15C0, 0x15E0])
def test_a_tried_value_is_changed_whatever_ran_before(  # type: ignore[no-untyped-def]
    row: int, tried
) -> None:
    # Ten captures with another value use up what an instruction gets; only in a state
    # with the value tried does it show that the C reads no more than the low byte.
    low = ("sor3_r16(0xFFF710) == 6u", "sor3_r8(0xFFF711) == 6u")
    captures, try_ = [0] * 10, ("--try", "-", "FFF710.w=6")
    assert tried(row, captures, *try_, f710=0x0101)[0]
    ok, text, _ = tried(row, captures, *try_, f710=0x0101, source=SOURCE.replace(*low))
    assert not ok and "$FFF710 changed at" in text


@pytest.mark.parametrize("row", [0x1C00, 0x1C40])
def test_a_tried_value_read_in_two_parts(row: int, tried) -> None:  # type: ignore[no-untyped-def]
    # By two instructions, and by one in a loop.
    low = ("sor3_r16(0xFFF712) == 6u", "sor3_r8(0xFFF713) == 6u")
    captures, try_ = [0] * 10, ("--try", "-", "FFF710.l=12340006")
    assert tried(row, captures, *try_, f710=0x1234)[0]
    ok, text, _ = tried(row, captures, *try_, f710=0x1234, source=SOURCE.replace(*low))
    assert not ok and "$FFF712 changed at" in text


def test_a_tried_value_held_over_a_later_wait(tried) -> None:  # type: ignore[no-untyped-def]
    captures, try_ = [0] * 10, ("--try", "-", "FFF710.w=6")
    assert tried(0x1C60, captures, *try_, f710=0x1234)[0]
    held = SOURCE.replace("if (now == 6u)", "if (first == 6u)")
    ok, text, _ = tried(0x1C60, captures, *try_, f710=0x1234, source=held)
    assert not ok and "$FFF710 changed at frame wait 2" in text


def test_a_device_that_stops_answering(tried) -> None:  # type: ignore[no-untyped-def]
    ok, text, places = tried(0x1C80, [0] * 40)
    assert ok and "001C92" not in places, text
    ok, text, places = tried(0x1C80, [0] * 40, "--stuck")
    assert ok and {"001C92", "001C9A"} <= places, text
    early = SOURCE.replace("i < 256u", "i < 255u")
    assert not tried(0x1C80, [0] * 40, "--stuck", source=early)[0]


def test_a_pad_with_six_buttons(tried) -> None:  # type: ignore[no-untyped-def]
    assert "001CBE" not in tried(0x1CA0, [0] * 40)[2]
    ok, text, places = tried(0x1CA0, [0] * 40, "--pad6")
    assert ok and {"001CBC>001CC4", "001CBE"} <= places, text
    wrong = SOURCE.replace("& 0xFu) == 0u", "& 0xFu) != 0u")
    assert not tried(0x1CA0, [0] * 40, "--pad6", source=wrong)[0]


def test_what_a_dead_byte_hides_is_named(tried) -> None:  # type: ignore[no-untyped-def]
    dead = ("--dead", "FFF710", "FFF711", "--try", "-", "FFF710.w=6")
    assert "$0015C0 reads bytes under @dead" in tried(0x15C0, [0], *dead)[1]


def test_an_argument_that_only_a_try_reads(tried) -> None:  # type: ignore[no-untyped-def]
    # $0012C0 reads D2 only if D0 is not 0, which no capture has.
    ok, text, _ = tried(0x12C0, [0] * 10, "--try", "-", "D0.w=1")
    assert not ok and "D2 is 0 in every replay, and the original reads it" in text
    assert tried(0x12C0, [0] * 10, "--try", "-", "D0.w=1 D2.w=3")[0]


def test_a_change_that_never_counts_is_named(tried) -> None:  # type: ignore[no-untyped-def]
    # The C has a case for 0 only, and 0 is no change.
    assert "no changed value of what $001580 reads" in tried(0x1580, [0])[1]


def test_a_try_that_would_be_cut(tried) -> None:  # type: ignore[no-untyped-def]
    for wrong in ("D0.b=1FF", "D0.w=0..10000/8", "FFF710.b!=100"):
        assert "not a value to try" in tried(0x15C0, [0], "--try", "-", wrong)[1]
    many = " ".join(["D0.w=1"] * 33)
    assert "too many values" in tried(0x15C0, [0], "--try", "-", many)[1]
    assert "nothing to run" in tried(0x15C0, [])[1]


def test_directives() -> None:
    spec = run.read_spec(
        "/*\n * @returns D0.w Z\n * @try from 01BCD2 D0.w=0..4/2 x4\n"
        " * @unreached 001000-001004 dead\n * @mutant a => b\n"
        " * @mutant c =>\n * @faults 015D88 no slot\n */"
    )
    assert spec.returns == ["D0.w", "Z"]
    assert spec.tries == [("01BCD2", "D0.w=0..4/2 x4")]
    assert spec.mutants == [("a", "b"), ("c", "")]
    assert spec.faults == "015D88"
    # Japan's instruction lies elsewhere; Europe's code leaves it out.
    code = {"us": {"89480": "015D88 1"}, "jp": {"93146": "015D88 0"}, "eu": {}}
    row: dict[str, Any] = {"insns": code}
    assert run.fault_at(row, "us", "015D88") == ["--faults", "15D88"]
    assert run.fault_at(row, "jp", "015D88") == ["--faults", "16BDA"]
    assert run.fault_at(row, "eu", "015D88") == []
    with pytest.raises(SystemExit):
        run.fault_at(row, "us", "015D8A")
    row["numbers"] = {"jp": {"16BDA": "0C780005F710"}}
    asked = ["--number", "16BDA", "0C780005F710"]
    assert run.numbers(row, "jp", []) == (asked, set())
    assert run.numbers(row, "jp", ["015D88"]) == ([], {"015D88"})
    assert run.numbers(row, "us", ["015D88"]) == ([], set())
    values = "D1.b=0..1 A0+1C.w+=F000 A0+12.l!=0 FFF710.w=0..8/2 D0.l=? x4"
    assert run.read_spec(f"/*\n * @mutant a => b\n * @try {values}\n */").tries
    many = " * @try D0.w=0\n" * 65
    with pytest.raises(SystemExit):
        run.read_spec(f"/*\n * @mutant a => b\n{many} */")
    for wrong in (
        "@try D0.w=0,1",
        "@try D0.w=0..4,8",
        "@try D0=1",
        "@try F710.w=1",
        "@try from 01BCD2",
        "@retuns D0",
        "@unreached 001000",
        "@unread D0",
        "@unread D0 D1 why",
        "@dead FFF800 FFF9FF",
    ):
        with pytest.raises(SystemExit):
            run.read_spec(f"/*\n * @mutant a => b\n * {wrong}\n */")
    with pytest.raises(SystemExit):
        run.read_spec("/*\n * @try D0.w=0\n */")


def test_two_rows_with_one_function_and_one_mutant(tmp_path: Path) -> None:
    if shutil.which("clang") is None:
        pytest.skip("clang not available")
    source = tmp_path / "both.c"
    tags = "/* @routine $001000\n * @routine $001010 */\n"
    source.write_text(tags + "int main(void) { return 2; }\n")
    rows: Any = [
        SimpleNamespace(name=n, source=source, at=["us"], spec=run.Spec())
        for n in ("001000", "001010")
    ]
    batch = object.__new__(run.Batch)
    batch.build, batch.rows = run.Build(tmp_path), rows
    batch.objects = {source: source}
    batch.specs = [batch.build.object(source, f"int x{n};") for n in range(2)]
    both = threading.Barrier(2, timeout=60)  # neither is through before the other ran

    made: list[Path] = []
    build_object = batch.build.object

    def remember(*args: Any) -> Path:
        made.append(build_object(*args))
        return made[-1]

    batch.build.object = remember  # type: ignore[method-assign,assignment]

    def replay(row: Any, ed: str, program: Path) -> tuple[bool, str, set[str]]:
        both.wait()
        return False, "", set()

    batch.replay = replay  # type: ignore[method-assign]
    with ThreadPoolExecutor(2) as pool:
        assert (
            list(pool.map(lambda r: batch.reject(r, ("2;", "3;")), rows)) == [True] * 2
        )
    assert len(set(made)) == 2  # deleting one shared file twice can pass


class TwoRuns:
    """In the place of run.play: of two runs at once, the first goes on recording until
    the second records too, or for half a second if that one waits for it."""

    def __init__(self, monkeypatch: pytest.MonkeyPatch) -> None:
        self.played, self.both = 0, threading.Event()
        self.started = threading.Event()
        monkeypatch.setattr(run, "play", self.play)
        monkeypatch.setattr(run, "ROUTES", ["eu-2p"])
        monkeypatch.setattr(run, "capture_tool", lambda home: (Path("tool"), "key"))

    def play(self, route: str, command: list[Any], pictures: Path) -> None:
        self.played += 1
        if self.played == 2:
            self.both.set()
        self.started.set()
        self.both.wait(0.5)
        if command[1] == "first":
            command[3].write_text("001000 1\n001010 1\n")
            return
        for line in command[2].read_text().splitlines():
            (command[4] / f"{int(line.split()[0], 16):06X}.caps").touch()

    def go(self, *runs: Any) -> None:
        with ThreadPoolExecutor(2) as pool:
            one = pool.submit(runs[0])
            self.started.wait(10)
            two = pool.submit(runs[1])
            one.result()
            two.result()


def test_two_runs_of_one_batch_at_once(
    tmp_path: Path, monkeypatch: pytest.MonkeyPatch
) -> None:
    (tmp_path / "first").mkdir()
    (tmp_path / "first/eu-2p").write_text("001000 1\n001010 1\n")
    (tmp_path / "first/key").touch()
    monkeypatch.setattr(run, "first_calls", lambda home, facts: tmp_path / "first")
    runs = TwoRuns(monkeypatch)

    def capture(at: int) -> Path:
        return run.capture(tmp_path, "b010", {"us": set(), "jp": set(), "eu": {at}}, {})

    runs.go(lambda: capture(0x1000), lambda: capture(0x1010))
    here = {f.name for f in (tmp_path / "caps/b010/eu-2p").glob("*.caps")}
    assert here == {"001000.caps", "001010.caps"}


def test_a_lost_capture_is_named(
    tmp_path: Path, monkeypatch: pytest.MonkeyPatch
) -> None:
    (tmp_path / "first").mkdir()
    (tmp_path / "first/eu-2p").write_text("001000 1\n")
    (tmp_path / "first/key").touch()
    monkeypatch.setattr(run, "first_calls", lambda home, facts: tmp_path / "first")
    monkeypatch.setattr(run, "capture_tool", lambda home: (Path("tool"), "key"))
    monkeypatch.setattr(run, "ROUTES", ["eu-2p"])
    monkeypatch.setattr(run, "play", lambda *_: None)
    with pytest.raises(SystemExit, match=r"captures lost.* eu-2p 001000"):
        run.capture(tmp_path, "b010", {"us": set(), "jp": set(), "eu": {0x1000}}, {})


def test_two_runs_find_the_first_calls(
    tmp_path: Path, monkeypatch: pytest.MonkeyPatch
) -> None:
    runs = TwoRuns(monkeypatch)
    runs.go(*[lambda: run.first_calls(tmp_path, {})] * 2)
    assert runs.played == 1


def test_packs_of_another_version(
    tmp_path: Path, monkeypatch: pytest.MonkeyPatch
) -> None:
    def main(argv: list[str]) -> int:
        try:
            (Path(argv[0]) / "SOR3").mkdir(parents=True)
        except FileExistsError:
            return 1
        return 0

    monkeypatch.setattr(pack_sor3, "main", main)
    (tmp_path / "packs/SOR3").mkdir(parents=True)
    (tmp_path / "packs/SOR3/OLD.PAK").touch()
    (tmp_path / "packs/key").write_text("another version")
    assert list(run.packs(tmp_path).iterdir()) == []
    assert (tmp_path / "packs/key").read_text() != "another version"


def copied(tmp_path: Path, monkeypatch: pytest.MonkeyPatch, *files: str) -> None:
    for f in files:
        (tmp_path / f).parent.mkdir(parents=True, exist_ok=True)
        (tmp_path / f).write_bytes((REPO / f).read_bytes())
    monkeypatch.setattr(run, "REPO", tmp_path)
    monkeypatch.setattr(run, "MDRT", tmp_path / "tools/host_ref/mdrt")


def test_packs_follow_every_module_that_makes_them(
    tmp_path: Path, monkeypatch: pytest.MonkeyPatch
) -> None:
    files = ("pack_sor3.py", "nemesis.py", "sor3_layout.json")
    copied(tmp_path, monkeypatch, *(f"tools/pack/{f}" for f in files))
    made = []

    def main(argv: list[str]) -> int:
        made.append(argv)
        Path(argv[0]).mkdir()
        return 0

    monkeypatch.setattr(pack_sor3, "main", main)
    run.packs(tmp_path)
    run.packs(tmp_path)
    assert len(made) == 1
    (tmp_path / "tools/pack/nemesis.py").write_text("another")
    run.packs(tmp_path)
    assert len(made) == 2


@pytest.mark.parametrize("header", ["md_bus.h", "mdrt_profile.h"])
def test_programs_follow_every_header(
    header: str, tmp_path: Path, monkeypatch: pytest.MonkeyPatch
) -> None:
    here = sorted(f"tools/host_ref/mdrt/{f.name}" for f in run.MDRT.glob("m*.[ch]"))
    here += [f"tools/host_ref/mdrt/{f}" for f in ("run_mdrt.c", "replay.h")]
    here += ["tools/decomp/sor3_capture.c", "tests/parity/sor3_spec.h"]
    copied(tmp_path, monkeypatch, *here)
    monkeypatch.setattr(run, "must", lambda command: Path(command[-1]).touch())
    before = (*run.capture_tool(tmp_path), run.Build(tmp_path).headers)
    assert before == (*run.capture_tool(tmp_path), run.Build(tmp_path).headers)
    (tmp_path / "tools/host_ref/mdrt" / header).write_text("another")
    after = (*run.capture_tool(tmp_path), run.Build(tmp_path).headers)
    assert all(a != b for a, b in zip(before, after, strict=True))


def test_rows_of_another_queue(tmp_path: Path, monkeypatch: pytest.MonkeyPatch) -> None:
    monkeypatch.setattr(sor3_rows, "QUEUE", tmp_path / "queue.tsv")
    (tmp_path / "queue.tsv").write_text("one")
    (tmp_path / "rows.json").write_text("{}")
    (tmp_path / "rows.key").write_text(sor3_rows.rows_key())
    assert sor3_rows.read_rows(tmp_path / "rows.json") == {}
    (tmp_path / "queue.tsv").write_text("another")
    with pytest.raises(SystemExit, match="another queue"):
        sor3_rows.read_rows(tmp_path / "rows.json")


def test_the_rows_key_follows_the_imports() -> None:
    names = {p.name for p in sor3_rows.imported("tools.decomp.sor3_rows")}
    assert {"sor3_rows.py", "sor3_m42.py", "callgraph.py"} <= names
    assert {"batches.py", "aot_recomp.py"} <= names  # two steps away
    assert "sor3_parity.py" not in names


def test_a_recorder_that_is_left_over_keeps_the_lock(
    tmp_path: Path, capfd: pytest.CaptureFixture[str]
) -> None:
    end = re.search(r"# end: (\d+)", (run.ROUTE_DIR / "us-2p.txt").read_text())
    assert end
    left = f"sleep 1 >&- 2>&- & echo {end[1]} frames faulted=0"
    with run.locked(tmp_path / "b010"):
        run.play("us-2p", ["sh", "-c", left], tmp_path / "pictures")
    assert capfd.readouterr().out == ""
    with run.locked(tmp_path / "b010"):
        assert "waiting for another run" in capfd.readouterr().out


def test_mutants_and_literals() -> None:
    source = (
        "static int help(void) { return 1; }\n"
        "/* @routine $001000 */\nint a(void) { return 2; }\n"
        "/* @routine JP $002000 */\nint b(void) { return 2; }\n"
    )
    assert run.mutate(source, "001000", "2;", "3;").count("3;") == 1
    assert "return 3; }\n/* @routine $001000" in run.mutate(
        source, "001000", "1;", "3;"
    )
    for old in ("return", "4;"):
        with pytest.raises(SystemExit):
            run.mutate(source, "JP002000" if old == "4;" else "001000", old + " ;", "x")
    named = "SOR3_ADDR(k, 0x012345, 0x023456, 0x012345);\n/* 0x012345 */\n"
    assert run.cartridge_literals(named, [0x12345, 0x23456]) == []
    assert run.cartridge_literals(named + "x = 0x012345u;", [0x12345]) == ["012345"]


def test_what_a_row_must_run() -> None:
    names = want(facts(), ["us", "eu"])
    assert names["00100E 0"] == ["us:00100E"] and names["00100E 2"] == ["eu:00100E"]
    assert names["001016"] == ["us:001016", "eu:001016"]
    assert run.waived("001004>00101E", ["001004>00101E"])
    assert not run.waived("001004>00101E", ["001004>001016"])


def test_what_one_edition_leaves_out_or_sends_elsewhere() -> None:
    """Japan's code without the USA's second instruction and with another target."""

    def program(*code: tuple[int, int | None]) -> Any:
        tokens = {
            pc: Token((0,), (0, b""), (("code", to),) if to else ()) for pc, to in code
        }
        return SimpleNamespace(tokens=tokens)

    us = program((0x10, None), (0x12, None), (0x14, None), (0x16, 0x40), (0x18, None))
    jp = program((0x20, None), (0x22, None), (0x24, 0x60), (0x26, None))
    names = {
        "us": {pc: f"{pc:06X}" for pc in (*us.tokens, 0x40)},
        "jp": {0x20: "000010", 0x22: "000014", 0x24: "000016", 0x26: "000018"},
    }
    names["jp"][0x60] = "JP000060"
    cells = {
        ed: {
            f"{pc}": (names[ed][pc], alike(p, names[ed], list(p.tokens), i))
            for i, pc in enumerate(p.tokens)
        }
        for ed, p in (("us", us), ("jp", jp))
    }
    insns, marks = told_apart(cells)
    row = {"insns": insns, "jumps": {}, "ways": {}}
    ran = {"us": {f"{pc:06X}" for pc in us.tokens}, "jp": set()}
    left, _ = run.missing(row, ran, [])
    assert [n.split(" ")[0] for n in left] == ["000010", "000014", "000016"]
    beside, goes = "other code beside it", "goes elsewhere"
    assert marks["jp"] == {"32": beside, "34": beside, "36": goes}


def test_an_instruction_with_the_usas_numbers() -> None:
    def both(us: list[int], jp: list[int]) -> str:
        a, b = (struct.pack(f">{len(x)}H", *x).rjust(0x300, b"\0") for x in (us, jp))
        at = 0x300 - 2 * len(us)
        x, y = decode(a, at), decode(b, 0x300 - 2 * len(jp))
        assert x is not None and y is not None
        return with_usas(a, b, x, y)

    compare = [0x0C78, 5, 0xF710]
    assert both(compare, [0x0C78, 6, 0xF710]) == "0c780005f710"
    assert both(compare, compare) == ""
    # LEA of a table, by its address; a distance from the instruction is no number.
    assert both([0x41F9, 0, 0x0280], [0x41F9, 0, 0x0290]) == "41f900000280"
    assert both([0x41FA, 0xFFF0], [0x41FA, 0xFFE0]) == ""
    # A branch has two ways of its own; another length cannot be put in its place.
    assert both([0x6600, 0xFF80], [0x6600, 0xFF70]) == ""
    assert both(compare, [0x0C38, 5, 0xF710]) != ""


def test_brief_names_what_the_listing_does_not_decode() -> None:
    carry = struct.pack(">4H", 0x007C, 1, 0x4E75, 0)
    assert shown(carry, 0).endswith("ori #$0001,SR (bit 0: the carry)")
    assert "not decoded" in shown(struct.pack(">4H", 0x4E66, 0x4E75, 0, 0), 0)


def test_brief_shows_each_editions_number() -> None:
    row = {**facts(), "at": dict.fromkeys(VALUE, ROW)}
    lines = list(brief(row, {ed: cartridge(ed) for ed in VALUE}))
    values = [x for x in lines if "00100E" in x and "jumps" not in x]
    assert [x.split()[0] for x in values] == ["us", "jp", "eu"]
    assert all(x.endswith("<- other number") for x in values)
    assert all(f"v = ${n:X}" in x for x, n in zip(values, VALUE.values(), strict=True))
    assert sum("001016" in x and "jumps" not in x for x in lines) == 1
