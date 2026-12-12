"""Function map for the route benchmark's sampling profiler (EXP-0035).

A BENCH_SAMPLE=1 image counts timer samples in 64-byte buckets of High WRAM
and names them with a table of function start addresses, written from the
image's own symbols. Each function gets one of the CLASS_NAMES classes, by
name prefix or, for static functions, by the names in its source file.
build.sh links twice: first with a table of padding entries, then with the
table made from the first link's symbols, and fails unless the second link's
symbols give the same table:

    python -m tools.saturn.sample_map inc NM_OUTPUT > sampler_map.inc
    python -m tools.saturn.sample_map check NM_OUTPUT sampler_map.inc
    python -m tools.saturn.sample_map regions AOT_GEN_C

NM_OUTPUT is `sh2eb-elf-nm -n` of the ELF. `regions` lists the 68000 entry
addresses of each translated region's blocks. The script needs only the
standard library: build.sh runs it inside the SDK container (Python 3.10).
"""

from __future__ import annotations

import argparse
import re
import sys
from collections.abc import Sequence
from pathlib import Path

TABLE_SIZE = 512
ADDRESS_MASK = 0x1FFFFFFF  # cache-through addresses fold onto the cached ones
# The sampled span (sampler.h SAMPLER_BASE, SAMPLER_SPAN): High WRAM. Samples
# elsewhere, such as cold translated code in Low WRAM (EXP-0066), count as
# "other", so the map leaves those symbols out.
SPAN_START = 0x06004000
SPAN_END = 0x06100000
OTHER = 8
PAD = (0xFFFFFFFF, 0, OTHER)
CLASS_NAMES = (
    "region",
    "interpreter",
    "bus and VDP",
    "video",
    "sound",
    "translated-code helpers",
    "main",
    "library",
    "other",
)


def _words(text: str) -> frozenset[str]:
    return frozenset(text.split())


# Static functions keep their own names in the image; these are the ones in
# each class's source files (EXP-0035). LTO suffixes (.constprop.0 and so on)
# and leading underscores are ignored.
_NAMES = {
    1: _words(  # tools/host_ref/mdrt/m68k.c
        "alu_add alu_long_to_reg_base alu_sub at_static_test_point bcd_add bcd_sub"
        " bulk_settle_now bulk_skip calc_index ctrl_time decode_sz2 divs_time"
        " divu_time do_shift ea_index ea_read ea_resolve ea_time ea_write eval_cc"
        " fast_be_read16 fast_be_write16 fault_op fetch16 fetch32"
        " held_to_test_point idle_poll_at irq_level_taken logic_time move_dst_time"
        " mul_time note_irq_request popcount16 raise_exception read16 read32 read8"
        " refresh_skip set_nz_vc0 set_sr sign_extend size_mask size_msb sr_written"
        " take_irq try_idle_spin_skip write16 write32 write8"
    ),
    2: _words(  # tools/host_ref/mdrt/md_vdp.c
        "vdp_block_holds vdp_copy_tiles vdp_copy_words vdp_fill_tiles"
        " vdp_mark_vram_word vdp_run_dma_68k vdp_run_dma_copy vdp_run_dma_fill"
        " vdp_sync_sat_range vdp_tile_changed vdp_write_target16"
    ),
    3: _words(  # saturn/port/saturn_video.c
        "build_vdp1_sprites commit_staged configure_line_scroll configure_map_copy"
        " configure_nbg_plane convert_cram digest_words ls_regs_access map_regs_access"
        " md_cram_to_rgb1555 plane_cells plane_size pnd_2word put_map put_plane_entry"
        " range_dirty read_vram_word reset_state retarget_sprite_cmds"
        " select_line_scroll select_map_copy shadow_copy stage_back_color sync_planes"
        " sync_scroll_registers shadow_update tile_dirty update_plane_dirty"
        " upload_tiles video_line chunk_in"
    ),
    4: _words(  # saturn_sound.c, src/audio/ym_scsp.c, tools/host_ref/mdrt/md_dac.c
        "sound_write sound_write_body io_ram16 io_ram8 io_ram_read16 io_reg16"
        " io_wait_sample ym_samples_in block_fnum_for dac_entry dac_pace"
        " dac_release dac_sample_at dac_sample_in_frame dac_shift pitch_word"
        " ratio_pitch reg_force reg_out reg_write seq_commit seq_push seq_room"
        " sine_q15 slot_of stack_select update_channel update_psg dac_next"
    ),
    6: frozenset(["main"]),
    7: frozenset(["div0", "memset", "memcpy", "memmove"]),
}
_PREFIXES = (
    (("saturn_sound_", "ym_scsp_", "md_dac_"), 4),
    (("exec_", "m68k_"), 1),
    (("md_",), 2),
    (("saturn_video_", "vdp1_", "vdp2_"), 3),  # the port's and the SDK's video
    (("aot_",), 5),
    # libgcc's shift, division and block-move helpers
    (
        (
            "ashlsi3",
            "ashrsi3",
            "lshrsi3",
            "ashiftrt_r4_",
            "udiv",
            "sdiv",
            "divdi3",
            "movmem",
            "movstr",
            "clzsi2",
            "ffssi2",
        ),
        7,
    ),
)
_RGN = re.compile(r"rgn_(\d+)$")
_NM_LINE = re.compile(r"^([0-9A-Fa-f]+)\s+([Tt])\s+(\S+)$")
_RGN_DEF = re.compile(r"^static uint32_t rgn_(\d+)\(")
_LABEL = re.compile(r"^blk_([0-9a-fA-F]+):")

Entry = tuple[int, int, int]  # start, id, class


def classify(name: str) -> tuple[int, int]:
    """(class, region id) of a symbol; the id is 0 outside class 0."""
    base = name.lstrip("_").split(".", 1)[0]
    match = _RGN.match(base)
    if match:
        return 0, int(match.group(1))
    for cls, names in _NAMES.items():
        if base in names:
            return cls, 0
    for prefixes, cls in _PREFIXES:
        if base.startswith(prefixes):
            return cls, 0
    return OTHER, 0


def parse_nm(text: str) -> list[tuple[int, str]]:
    """Text symbols (`T`/`t`) of `nm` output, sorted by address."""
    symbols = []
    for line in text.splitlines():
        match = _NM_LINE.match(line.strip())
        if match:
            symbols.append((int(match.group(1), 16), match.group(3)))
    return sorted(symbols)


def table(symbols: Sequence[tuple[int, str]]) -> list[Entry]:
    """Sorted (start, id, class) entries, one per run of the same class and id.

    Addresses are masked as the sampler masks the program counter, and only
    those in the sampled span are kept. Where several symbols share an
    address the lowest class and id win.
    """
    keyed = sorted(
        (addr & ADDRESS_MASK, *classify(name))
        for addr, name in symbols
        if SPAN_START <= addr & ADDRESS_MASK < SPAN_END
    )
    entries: list[Entry] = []
    for start, cls, rid in keyed:
        if entries and entries[-1][0] == start:
            continue
        if entries and entries[-1][1:] == (rid, cls):
            continue
        entries.append((start, rid, cls))
    return entries


def c_include(entries: Sequence[Entry]) -> str:
    """The table as initializers for sampler.c's k_sampler_fn[TABLE_SIZE]."""
    if len(entries) > TABLE_SIZE:
        raise ValueError(f"{len(entries)} map entries exceed the table's {TABLE_SIZE}")
    padded = [*entries, *[PAD] * (TABLE_SIZE - len(entries))]
    lines = [
        "/* Generated by tools/saturn/sample_map.py (EXP-0035): the sampling",
        f" * profiler's function map, {len(entries)} entries. Do not edit. */",
    ]
    lines += [f"{{ 0x{start:08X}u, {rid}u, {cls}u }}," for start, rid, cls in padded]
    return "\n".join(lines) + "\n"


def check(nm_text: str, inc_text: str) -> int:
    """0 when the include matches the symbols, else 1 (with the first difference)."""
    want = c_include(table(parse_nm(nm_text))).splitlines()
    got = inc_text.splitlines()
    for line, (expect, actual) in enumerate(zip(want, got, strict=False), start=1):
        if expect != actual:
            print(f"sampler map line {line}: {actual!r}, symbols give {expect!r}")
            return 1
    if len(want) != len(got):
        print(f"sampler map has {len(got)} lines, symbols give {len(want)}")
        return 1
    return 0


def region_blocks(aot_c: str) -> dict[int, list[int]]:
    """68000 entry address of each block label, by region, from aot_gen.c."""
    regions: dict[int, list[int]] = {}
    current: list[int] | None = None
    for line in aot_c.splitlines():
        if line[:1].isalpha() and line.rstrip().endswith("{"):
            match = _RGN_DEF.match(line)
            current = regions.setdefault(int(match.group(1)), []) if match else None
        elif line.startswith("}"):
            current = None
        elif current is not None:
            label = _LABEL.match(line)
            if label:
                current.append(int(label.group(1), 16))
    return {rid: sorted(set(blocks)) for rid, blocks in regions.items()}


def main(argv: Sequence[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=(__doc__ or "").splitlines()[0])
    sub = parser.add_subparsers(dest="command", required=True)
    inc = sub.add_parser("inc", help="write the table from nm -n output")
    inc.add_argument("nm_output", type=Path)
    chk = sub.add_parser("check", help="exit 1 if the table disagrees with nm")
    chk.add_argument("nm_output", type=Path)
    chk.add_argument("include", type=Path)
    reg = sub.add_parser("regions", help="list each region's block addresses")
    reg.add_argument("aot_gen_c", type=Path)
    args = parser.parse_args(argv)

    if args.command == "inc":
        text = args.nm_output.read_text(encoding="utf-8")
        sys.stdout.write(c_include(table(parse_nm(text))))
        return 0
    if args.command == "check":
        return check(
            args.nm_output.read_text(encoding="utf-8"),
            args.include.read_text(encoding="utf-8"),
        )
    blocks = region_blocks(args.aot_gen_c.read_text(encoding="utf-8"))
    for rid in sorted(blocks):
        addrs = blocks[rid]
        span = f"{addrs[0]:06X}-{addrs[-1]:06X}" if addrs else "-"
        listing = " ".join(f"{a:06X}" for a in addrs)
        print(f"{rid} {span} {len(addrs)}: {listing}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
