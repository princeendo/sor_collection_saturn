"""Synthetic tests of the effects-in-sequence comparison (no cartridge needed)."""

from __future__ import annotations

import math

from tools.audio import sfx_compare as sc
from tools.audio import sound_window as sw

F = sc.FRAME_MCLK


def test_effect_events_keeps_ym_from_the_request_frame() -> None:
    ev = [
        (5 * F - 1, 0, 0x28),
        (5 * F, 0, 0x28),
        (5 * F + 7, 1, 0xF2),
        (5 * F + 9, 4, 0x9F),
        (6 * F, 5, 0x80),
    ]
    assert sc.effect_events(ev, 6) == [(0, 0, 0x28), (7, 1, 0xF2)]


def test_layout_splits_windows_and_replays_the_state() -> None:
    pre = [(0, 0xB2), (1, 0x07)]
    long = [(0, 0, 0x28), (600 * F, 1, 0xF2)]  # 602 + gap frames
    out = sc.layout({"$A": long, "$B": long, "$C": [(0, 0, 0x28)]}, {}, pre)
    assert [[n for n, _, _ in w] for w, _ in out] == [["$A"], ["$B", "$C"]]
    win, ev = out[1]
    assert win[1][1] == 602 + sc.GAP_FRAMES
    c_base = F * (1 + win[1][1])
    assert ev[:2] == [(0, 0, 0xB2), (0, 1, 0x07)]  # preamble at clock 0
    assert (c_base, 0, 0xB2) in ev and ev[-1] == (c_base, 0, 0x28)
    assert [m for m, _, _ in ev] == sorted(m for m, _, _ in ev)
    sw.pack(ev, 2, 1 + win[-1][1] + win[-1][2])  # within the 20-bit index


def test_score_effect_level_and_duration() -> None:
    n = sc.RATE // 2
    tone = [
        round(8000 * math.sin(2 * math.pi * 440 * i / sc.RATE) * (1 - i / n))
        for i in range(n)
    ]
    pad = [0] * 1000
    ref = (pad + tone + pad, pad + tone + pad)
    same = sc.score_effect(ref, ref, 1000, 1000, n)
    assert same["level_db"] == 0.0 and same["loud_r"] == 1.0 and same["bright_r"] == 1.0
    assert same["dur_ref_s"] == same["dur_cand_s"]
    loud = tuple([2 * x for x in ch] for ch in ref)
    row = sc.score_effect(ref, loud, 1000, 1000, n)
    assert (
        row["level_db"] == 6.0
        and abs(row["peak_cand_db"] - row["peak_ref_db"] - 6.0) < 0.15
    )
    assert row["dur_cand_s"] >= row["dur_ref_s"]
