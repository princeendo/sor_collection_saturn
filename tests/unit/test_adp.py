"""The .ADP format, its codec and the M0.3 audio tools (synthetic data only)."""

from __future__ import annotations

import math
import random
import re
import struct
from pathlib import Path

import pytest

from tools.audio import scsp_drv68k as drv
from tools.pack import adp, render_bgm_streams, sfx_pak
from tools.saturn import audio_gate

REPO = Path(__file__).resolve().parents[2]


def periodic(loop_start: int, loop_len: int, extra: int) -> tuple[list[int], list[int]]:
    rnd = random.Random(1)
    body = [rnd.randint(-9000, 9000) for _ in range(loop_len)]
    intro = [int(8000 * math.sin(i / 30)) for i in range(loop_start)]
    left = intro + [body[(i - loop_start) % loop_len] for i in range(loop_start, loop_start + loop_len + extra)]
    right = [-v // 2 for v in left]
    return left, right


@pytest.mark.parametrize("loop_start", [0, 1, 2047, 2048, 5123, 100_000])
def test_layout_is_sector_aligned(loop_start: int) -> None:
    loop_len = 40_000
    left, right = periodic(loop_start, loop_len, 32_768)
    end = loop_start + loop_len
    hb = adp.loop_head_bytes(loop_start)
    blob, hdr = adp.build(left[:end], right[:end], adp.RATE, (loop_start, end),
                          (left[end:end + hb], right[end:end + hb]))
    assert adp.BODY_OFFSET % adp.SECTOR == 0
    assert (adp.BODY_OFFSET + loop_start + hdr.loop_head_bytes) % adp.SECTOR == 0  # the rejoin byte
    assert 30_721 <= hdr.loop_head_bytes <= 32_768
    assert hdr.rejoin_sector * adp.SECTOR == adp.BODY_OFFSET + loop_start + hdr.loop_head_bytes
    assert len(blob) % adp.SECTOR == 0
    assert adp.check_layout(hdr) == []
    assert adp.parse(blob)[0] == hdr


def test_check_layout_rejects_bad_headers() -> None:
    left, right = periodic(5000, 40_000, 32_768)
    hb = adp.loop_head_bytes(5000)
    _, hdr = adp.build(left[:45_000], right[:45_000], adp.RATE, (5000, 45_000),
                       (left[45_000:45_000 + hb], right[45_000:45_000 + hb]))
    for change in ({"loop_head_bytes": 32_769}, {"loop_head_bytes": hb - 1},
                   {"rejoin_sector": hdr.rejoin_sector + 1}, {"loop_end": 44_999}):
        bad = adp.AdpHeader(**{**hdr.__dict__, **change})
        assert adp.check_layout(bad), change


def test_head_longer_than_the_loop_is_refused() -> None:
    left, right = periodic(100, 20_000, 40_000)
    with pytest.raises(ValueError):
        adp.build(left[:20_100], right[:20_100], adp.RATE, (100, 20_100), ([0] * 32_668, [0] * 32_668))


def test_playback_is_continuous_at_the_wrap() -> None:
    loop_start, loop_len = 3000, 50_000
    left, right = periodic(loop_start, loop_len, 32_768)
    end = loop_start + loop_len
    hb = adp.loop_head_bytes(loop_start)
    blob, _ = adp.build(left[:end], right[:end], adp.RATE, (loop_start, end),
                        (left[end:end + hb], right[end:end + hb]))
    out_l, out_r = adp.playback(blob, 2)
    assert len(out_l) == end + 2 * loop_len
    # Body then head decode exactly as one continuous encoding of the PCM:
    # the wrap is a plain continuation of the stream.
    whole, _ = adp.build(left[:end + hb], right[:end + hb], adp.RATE, None)
    cl, cr = adp.decode_stereo(adp.parse(whole)[2], adp.ChannelState(), adp.ChannelState())
    assert out_l[:end + hb] == cl and out_r[:end + hb] == cr


def test_encoder_never_leaves_16_bits() -> None:
    # Full-scale square waves drive the step index to its top.
    sq = [32767 if (i // 7) % 2 else -32768 for i in range(20_000)]
    blob, _ = adp.build(sq, sq[::-1], adp.RATE, None)
    hdr, _, body = adp.parse(blob)
    adp.decode_stereo(body, adp.ChannelState(), adp.ChannelState())  # raises on overflow
    assert not hdr.looping


def test_driver_constants_match_the_layout_header() -> None:
    text = (REPO / "src/common/sat_audio_layout.h").read_text()
    defs = {k: int(v, 16) for k, v in re.findall(r"#define (SAT_AUDIO_\w+)\s+(0x[0-9A-Fa-f]+)u", text)}
    assert defs["SAT_AUDIO_RING_L"] == drv.RING_L
    assert defs["SAT_AUDIO_RING_R"] == drv.RING_R
    assert defs["SAT_AUDIO_TABLE"] == drv.TABLE
    assert defs["SAT_AUDIO_LOOP_HEAD"] == drv.LOOP_HEAD
    assert defs["SAT_AUDIO_FIFO"] == drv.FIFO
    assert defs["SAT_AUDIO_SFX_BANK"] == drv.SFX_BANK
    assert defs["SAT_AUDIO_DRV_MAILBOX"] == drv.MAILBOX
    assert drv.TABLE + drv.TABLE_BYTES <= drv.SFX_BANK
    assert drv.RING_R_END + 2 <= drv.TABLE


def test_sfx_pak_round_trip_and_pitch() -> None:
    blob = sfx_pak.synthetic()
    head, entries = sfx_pak.parse(blob)
    assert head["count"] == 2 and head["data_offset"] % 2048 == 0 and len(blob) % 2048 == 0
    assert entries[0]["pitch"] == sfx_pak.pitch_word(22050) == 0x7800  # octave -1
    assert sfx_pak.pitch_word(44100) == 0
    assert sfx_pak.pitch_word(32000) == drv.SLOT_PITCH  # FNS 462
    corrupt = bytearray(blob)
    corrupt[head["data_offset"]] ^= 1
    with pytest.raises(ValueError):
        sfx_pak.parse(bytes(corrupt))


def test_find_loop_on_a_synthetic_log() -> None:
    F = render_bgm_streams.FRAME_MCLK
    events = []
    for f in range(100, 3000):
        k = f - 100
        phase = k if k < 250 else 250 + (k - 250) % 700  # intro 250 frames, then period 700
        events.append((f * F + 1000 + (phase % 5), 0, phase % 256))
        events.append((f * F + 2000, 1, (phase * 7) % 256))
    loop = render_bgm_streams.find_loop(events, 100)
    assert loop["period_frames"] == 700 and loop["start_frame"] == 250


def _capture(stream_l: list[int], tau: float, n: int, drop_at: int | None) -> list[int]:
    ref = list(stream_l)
    if drop_at is not None:
        del ref[drop_at]
    return [round(0.84 * audio_gate.model(ref, i, tau)) for i in range(n)]


def test_audio_gate_finds_a_dropped_sample() -> None:
    loop_start, loop_len = 2000, 40_000
    left, right = periodic(loop_start, loop_len, 32_768)
    end = loop_start + loop_len
    hb = adp.loop_head_bytes(loop_start)
    blob, hdr = adp.build(left[:end], right[:end], adp.RATE, (loop_start, end),
                          (left[end:end + hb], right[end:end + hb]))
    pl, pr = adp.playback(blob, 1)
    tau = 3000.4
    n = int(tau + len(pl) / audio_gate.SLOT_STEP) + audio_gate.WIN + 200
    good = audio_gate.check_play(_capture(pl, tau, n, None), _capture(pr, tau, n, None), blob, 3000, 1)
    assert good["seamless"], good
    bad = audio_gate.check_play(_capture(pl, tau, n, hdr.loop_end), _capture(pr, tau, n, None),
                                blob, 3000, 1)
    assert not bad["seams"][0]["seamless"] and not bad["seams"][0]["left"]["no_drop_or_repeat"]


def test_packed_tables_parse() -> None:
    table = render_bgm_streams.TABLES.read_text()
    import json
    sor2 = json.loads(table)["sor2"]
    assert all(re.fullmatch(r"S2_[0-9A-F]{2}", t["name"]) for t in sor2["tracks"])
    assert struct.calcsize(">IIHBBI") == 16
