"""Synthetic tests for the access-log census (EXP-0037)."""

from __future__ import annotations

import struct
from pathlib import Path

from tools.host_ref.mdrt.access_census import (
    FRAME,
    INSN,
    READ,
    WRITE,
    Record,
    call_spans,
    census,
    frame_shares,
    load_records,
    overlap,
    touchers,
)

ENTRY = 0x1000
SP = 0xFFFE00


def _insn(pc: int, cycles: int = 0) -> Record:
    return Record(pc, cycles, INSN)


def _rd(pc: int, addr: int, size: int = 1) -> Record:
    return Record(pc, (size << 24) | addr, READ)


def _wr(pc: int, addr: int, size: int = 1) -> Record:
    return Record(pc, (size << 24) | addr, WRITE)


def _log() -> list[Record]:
    """Caller at 0x200 calls ENTRY, which calls itself once, then returns."""
    return [
        Record(1, 0, FRAME),  # 0
        _insn(0x100, 0),  # 1 outside
        _wr(0x100, 0xFF0010),  # 2 outside writes 0xFF0010
        _insn(0x200, 10),  # 3 JSR ENTRY
        _wr(0x200, SP - 4, 4),  # 4 push return address
        _insn(ENTRY, 28),  # 5 inside
        _rd(ENTRY, 0xFF0010),  # 6 inside reads what outside wrote
        _wr(ENTRY, 0xFF0020, 2),  # 7 inside writes 0xFF0020-21
        _wr(ENTRY, 0xFF0030),  # 8 inside-only address
        _insn(0x1010, 40),  # 9 nested JSR ENTRY
        _wr(0x1010, SP - 8, 4),  # 10
        _insn(ENTRY, 58),  # 11 nested entry
        _insn(0x1020, 66),  # 12 nested RTS
        _rd(0x1020, SP - 8, 4),  # 13
        _insn(0x1030, 82),  # 14 RTS
        _rd(0x1030, SP - 4, 4),  # 15
        _insn(0x204, 98),  # 16 outside again
        _rd(0x204, 0xFF0021),  # 17 outside reads a byte inside wrote
        _wr(0x204, 0xFF0040),  # 18
        _insn(0x208, 110),  # 19
        Record(2, 0, FRAME),  # 20
        _insn(0x20C, 120),  # 21
        _wr(0x20C, 0xFF0040),  # 22
    ]


def test_span_runs_from_entry_to_matching_return() -> None:
    spans = call_spans(_log(), ENTRY)
    # The nested call stays inside the outer span, which ends after the RTS.
    assert spans == [(5, 16)]


def test_entry_without_a_call_is_not_a_span() -> None:
    log = [_insn(0x0FFE, 0), _insn(ENTRY, 4), _insn(0x1002, 8)]
    assert call_spans(log, ENTRY) == []


def test_unfinished_call_is_dropped() -> None:
    log = _log()[:12]
    assert call_spans(log, ENTRY) == []


def test_census_and_overlap() -> None:
    log = _log()
    c = census(log, call_spans(log, ENTRY))
    assert c.insns_inside == 5
    assert c.insns_outside == 5
    assert 0xFF0021 in c.write_inside
    assert 0xFF0040 in c.write_outside
    lists = overlap(c)
    assert 0xFF0021 in lists["inside writes / outside reads"]
    # The caller's pushed return address is read back by the RTS inside.
    stack = list(range(SP - 4, SP))
    assert lists["outside writes / inside reads"] == [0xFF0010, *stack]
    assert lists["both write"] == []
    # Touched only inside: in no list.
    for addrs in lists.values():
        assert 0xFF0030 not in addrs


def test_touchers_lists_pcs_per_side() -> None:
    log = _log()
    spans = call_spans(log, ENTRY)
    who = touchers(log, spans, [0xFF0010, 0xFF0021])
    assert who[0xFF0010] == {"inside read": {ENTRY}, "outside write": {0x100}}
    assert who[0xFF0021] == {"inside write": {ENTRY}, "outside read": {0x204}}


def test_frame_shares_count_instructions_and_cycles() -> None:
    log = _log()
    shares = frame_shares(log, call_spans(log, ENTRY))
    # Frame 1: 9 instructions from cycle 0 to frame 2's first start (120).
    # Inside: cycles 28..98 (70 cycles), 5 instructions.
    assert shares[0] == (1, 5, 9, 70, 120)
    # Frame 2: its one instruction has no successor, so no cycles counted.
    assert shares[1] == (2, 0, 1, 0, 0)


def test_frame_shares_leave_out_idle_pcs() -> None:
    log = _log()
    shares = frame_shares(log, call_spans(log, ENTRY), idle=frozenset({0x204}))
    # 0x204 ran from cycle 98 to 110.
    assert shares[0] == (1, 5, 8, 70, 108)


def test_load_records_reads_packed_little_endian(tmp_path: Path) -> None:
    path = tmp_path / "log.bin"
    path.write_bytes(
        struct.pack("<IIB", 0x123456, 0x04FF0010, WRITE)
        + struct.pack("<IIB", 7, 0, FRAME)
    )
    assert list(load_records(path)) == [
        Record(0x123456, 0x04FF0010, WRITE),
        Record(7, 0, FRAME),
    ]
