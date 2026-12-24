"""The .ADP format, its codec and the M0.3 audio tools (synthetic data only)."""

from __future__ import annotations

import itertools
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
    left = intro + [
        body[(i - loop_start) % loop_len]
        for i in range(loop_start, loop_start + loop_len + extra)
    ]
    right = [-v // 2 for v in left]
    return left, right


@pytest.mark.parametrize("loop_start", [0, 1, 2047, 2048, 5123, 100_000])
def test_layout_is_sector_aligned(loop_start: int) -> None:
    loop_len = 40_000
    left, right = periodic(loop_start, loop_len, 32_768)
    end = loop_start + loop_len
    hb = adp.loop_head_bytes(loop_start)
    blob, hdr = adp.build(
        left[:end],
        right[:end],
        adp.RATE,
        (loop_start, end),
        (left[end : end + hb], right[end : end + hb]),
    )
    assert adp.BODY_OFFSET % adp.SECTOR == 0
    assert (
        adp.BODY_OFFSET + loop_start + hdr.loop_head_bytes
    ) % adp.SECTOR == 0  # the rejoin byte
    assert 30_721 <= hdr.loop_head_bytes <= 32_768
    assert (
        hdr.rejoin_sector * adp.SECTOR
        == adp.BODY_OFFSET + loop_start + hdr.loop_head_bytes
    )
    assert len(blob) % adp.SECTOR == 0
    assert adp.check_layout(hdr) == []
    assert adp.parse(blob)[0] == hdr


def test_check_layout_rejects_bad_headers() -> None:
    left, right = periodic(5000, 40_000, 32_768)
    hb = adp.loop_head_bytes(5000)
    _, hdr = adp.build(
        left[:45_000],
        right[:45_000],
        adp.RATE,
        (5000, 45_000),
        (left[45_000 : 45_000 + hb], right[45_000 : 45_000 + hb]),
    )
    for change in (
        {"loop_head_bytes": 32_769},
        {"loop_head_bytes": hb - 1},
        {"rejoin_sector": hdr.rejoin_sector + 1},
        {"loop_end": 44_999},
    ):
        bad = adp.AdpHeader(**{**hdr.__dict__, **change})
        assert adp.check_layout(bad), change


def test_head_longer_than_the_loop_is_refused() -> None:
    left, right = periodic(100, 20_000, 40_000)
    with pytest.raises(ValueError):
        adp.build(
            left[:20_100],
            right[:20_100],
            adp.RATE,
            (100, 20_100),
            ([0] * 32_668, [0] * 32_668),
        )


def test_playback_is_continuous_at_the_wrap() -> None:
    loop_start, loop_len = 3000, 50_000
    left, right = periodic(loop_start, loop_len, 32_768)
    end = loop_start + loop_len
    hb = adp.loop_head_bytes(loop_start)
    blob, _ = adp.build(
        left[:end],
        right[:end],
        adp.RATE,
        (loop_start, end),
        (left[end : end + hb], right[end : end + hb]),
    )
    out_l, out_r = adp.playback(blob, 2)
    assert len(out_l) == end + 2 * loop_len
    # Body then head decode exactly as one continuous encoding of the PCM:
    # the wrap is a plain continuation of the stream.
    whole, _ = adp.build(left[: end + hb], right[: end + hb], adp.RATE, None)
    cl, cr = adp.decode_stereo(
        adp.parse(whole)[2], adp.ChannelState(), adp.ChannelState()
    )
    assert out_l[: end + hb] == cl and out_r[: end + hb] == cr


def test_encoder_never_leaves_16_bits() -> None:
    # Full-scale square waves drive the step index to its top.
    sq = [32767 if (i // 7) % 2 else -32768 for i in range(20_000)]
    blob, _ = adp.build(sq, sq[::-1], adp.RATE, None)
    hdr, _, body = adp.parse(blob)
    adp.decode_stereo(
        body, adp.ChannelState(), adp.ChannelState()
    )  # raises on overflow
    assert not hdr.looping


def test_driver_constants_match_the_layout_header() -> None:
    text = (REPO / "src/common/sat_audio_layout.h").read_text()
    defs = {
        k: int(v, 16)
        for k, v in re.findall(r"#define (SAT_AUDIO_\w+)\s+(0x[0-9A-Fa-f]+)u", text)
    }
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
    assert (
        head["count"] == 2 and head["data_offset"] % 2048 == 0 and len(blob) % 2048 == 0
    )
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
        phase = (
            k if k < 250 else 250 + (k - 250) % 700
        )  # intro 250 frames, then period 700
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
    blob, hdr = adp.build(
        left[:end],
        right[:end],
        adp.RATE,
        (loop_start, end),
        (left[end : end + hb], right[end : end + hb]),
    )
    pl, pr = adp.playback(blob, 1)
    tau = 3000.4
    n = int(tau + len(pl) / audio_gate.SLOT_STEP) + audio_gate.WIN + 200
    good = audio_gate.check_play(
        _capture(pl, tau, n, None), _capture(pr, tau, n, None), blob, 3000, 1
    )
    assert good["seamless"], good
    bad = audio_gate.check_play(
        _capture(pl, tau, n, hdr.loop_end), _capture(pr, tau, n, None), blob, 3000, 1
    )
    assert (
        not bad["seams"][0]["seamless"]
        and not bad["seams"][0]["left"]["no_drop_or_repeat"]
    )


def test_audio_gate_aligns_a_channel_that_is_silent_for_a_moment() -> None:
    """S2_08's left channel is silent for the first 600 samples that the fit reads."""
    loop_start, loop_len = 2000, 40_000
    left, right = periodic(loop_start, loop_len, 32_768)
    end = loop_start + loop_len
    for at in (24_000, 24_000 + loop_len):  # 2 s into the play, in both passes
        left[at - 300 : at + 500] = [0] * 800
    hb = adp.loop_head_bytes(loop_start)
    head = (left[end : end + hb], right[end : end + hb])
    blob, _ = adp.build(left[:end], right[:end], adp.RATE, (loop_start, end), head)
    pl, pr = adp.playback(blob, 1)
    tau = 3000.4
    n = int(tau + (len(pl) - 2) / audio_gate.SLOT_STEP)
    cl, cr = _capture(pl, tau, n, None), _capture(pr, tau, n, None)
    res = audio_gate.check_play(cl, cr, blob, 3000, 1)
    assert res["locked"] and abs(res["left_tau"] - tau) < 0.05, res
    assert res["events"] == []


def test_audio_gate_aligns_a_song_whose_channels_start_apart() -> None:
    """S2_17's right channel starts 40 ms before its left, under the launch effect."""
    loop_start, loop_len = 2000, 40_000
    left, right = periodic(loop_start, loop_len, 32_768)
    left[:1600] = [0] * 1600
    end = loop_start + loop_len
    hb = adp.loop_head_bytes(loop_start)
    head = (left[end : end + hb], right[end : end + hb])
    blob, _ = adp.build(left[:end], right[:end], adp.RATE, (loop_start, end), head)
    pl, pr = adp.playback(blob, 1)
    tau = 30_000.4
    n = int(tau + (len(pl) - 2) / audio_gate.SLOT_STEP)
    cl, cr = _capture(pl, tau, n, None), _capture(pr, tau, n, None)
    for i in range(int(tau) - 100, int(tau) + 3000):  # the effect, on the left only
        cl[i] += 3000 if i % 40 < 20 else -3000
    start = audio_gate.find_play(audio_gate.both(cl, cr), audio_gate.both(pl, pr), 0)
    assert start < tau - 1000
    res = audio_gate.check_play(cl, cr, blob, start, 1)
    assert res["locked"] and res["seamless"], res
    assert [e["side"] for e in res["events"]] == ["left"]
    late = audio_gate.check_play([0] * 1500 + cl, cr + [0] * 1500, blob, int(tau), 1)
    assert late["left_resid_db"] <= -20 and not late["locked"], late


def _seam_case() -> tuple[bytes, adp.AdpHeader, list[int], list[int], float, int]:
    loop_start, loop_len = 2000, 40_000
    left, right = periodic(loop_start, loop_len, 32_768)
    end = loop_start + loop_len
    hb = adp.loop_head_bytes(loop_start)
    blob, hdr = adp.build(
        left[:end],
        right[:end],
        adp.RATE,
        (loop_start, end),
        (left[end : end + hb], right[end : end + hb]),
    )
    pl, pr = adp.playback(blob, 1)
    tau = 3000.4
    # The capture ends while the stream still plays (a Mednafen run ends mid-play).
    n = int(tau + (len(pl) - 2) / audio_gate.SLOT_STEP)
    return blob, hdr, _capture(pl, tau, n, None), _capture(pr, tau, n, None), tau, n


@pytest.mark.parametrize("defect", ["click+10", "click+30", "zero30"])
def test_audio_gate_finds_damage_beside_the_seam(defect: str) -> None:
    """§8's step rule looks only at the samples at the seam; a click or gap a
    few samples away must still fail (M0.3 review)."""
    blob, hdr, cl, cr, tau, _ = _seam_case()
    c = round(tau + hdr.loop_end / audio_gate.SLOT_STEP)
    if defect.startswith("click"):
        cl[c + int(defect[6:])] += 12000
    else:
        cl[c + 5 : c + 35] = [0] * 30
    res = audio_gate.check_play(cl, cr, blob, 3000, 1)
    wrap = res["seams"][0]
    assert not wrap["seamless"] and not wrap["left"]["matches_near_seam"], wrap
    assert wrap["right"]["matches_near_seam"]


def test_audio_gate_hears_sfx_on_their_side() -> None:
    blob, _hdr, cl, cr, _tau, _ = _seam_case()
    assert audio_gate.check_play(cl, cr, blob, 3000, 1)["events"] == []
    at = 8000
    for i in range(4000):
        cl[at + i] += int(3000 * math.sin(i / 7))  # left only
        cr[at + 20_000 + i] += int(3000 * math.sin(i / 5))  # right only
        cl[at + 40_000 + i] += 3000  # both
        cr[at + 40_000 + i] -= 3000
    events = audio_gate.check_play(cl, cr, blob, 3000, 1)["events"]
    assert [e["side"] for e in events] == ["left", "right", "both"], events


def test_packed_tables_parse() -> None:
    table = render_bgm_streams.TABLES.read_text()
    import json

    sor2 = json.loads(table)["sor2"]
    assert all(re.fullmatch(r"S2_[0-9A-F]{2}", t["name"]) for t in sor2["tracks"])
    assert struct.calcsize(">IIHBBI") == 16


def _played(
    wraps_played: int, silence_s: float = 1.0
) -> tuple[bytes, adp.AdpHeader, list[int], list[int], float, int]:
    """A capture of a play that wraps `wraps_played` times, then stops (exact zeros)."""
    loop_start, loop_len = 2000, 40_000
    left, right = periodic(loop_start, loop_len, 32_768)
    end = loop_start + loop_len
    hb = adp.loop_head_bytes(loop_start)
    blob, hdr = adp.build(
        left[:end],
        right[:end],
        adp.RATE,
        (loop_start, end),
        (left[end : end + hb], right[end : end + hb]),
    )
    pl, pr = adp.playback(blob, wraps_played)
    tau = 3000.4
    stop = int(tau + (len(pl) - 2) / audio_gate.SLOT_STEP)
    n = stop + int(silence_s * audio_gate.RATE)
    cl = _capture(pl, tau, stop, None) + [0] * (n - stop)
    cr = _capture(pr, tau, stop, None) + [0] * (n - stop)
    return blob, hdr, cl, cr, tau, stop


def test_audio_gate_scans_to_the_end_of_the_play() -> None:
    """The SFX scan runs past the last checked seam to where the play stops
    (M2.1b review: it used to end 100 ms after the last seam)."""
    blob, hdr, cl, cr, tau, stop = _played(2)
    res = audio_gate.check_play(cl, cr, blob, 3000, 1)
    assert res["seamless"] and res["events"] == [] and res["scan_complete"]
    assert res["play_end"] == stop
    last_seam = round(tau + (hdr.loop_end + hdr.loop_head_bytes) / audio_gate.SLOT_STEP)
    at = last_seam + 3 * audio_gate.WIN  # beyond where the old scan ended
    assert at + 4000 < stop
    for i in range(4000):
        cr[at + i] += int(3000 * math.sin(i / 7))  # right only
    ev = audio_gate.check_play(cl, cr, blob, 3000, 1)["events"]
    assert len(ev) == 1 and ev[0]["side"] == "right"


@pytest.mark.parametrize("lost", ["", "right", "both"])
def test_audio_gate_says_when_sound_is_lost_after_the_last_seam(
    lost: str, monkeypatch: pytest.MonkeyPatch
) -> None:
    monkeypatch.setattr(audio_gate, "TAIL", 0.7)  # this play goes on for 0.9 s
    blob, hdr, cl, cr, tau, _ = _played(2)
    seam = round(tau + (hdr.loop_end + hdr.loop_head_bytes) / audio_gate.SLOT_STEP)
    at = seam + 2 * audio_gate.WIN
    if lost:
        cr[at:] = [0] * (len(cr) - at)
    if lost == "both":
        cl[at:] = [0] * (len(cl) - at)
    res = audio_gate.check_play(cl, cr, blob, 3000, 1)
    assert res["seamless"] and res["scan_complete"]
    assert res["stops_early"] is bool(lost)


def test_audio_gate_says_when_the_play_outlasts_the_model() -> None:
    blob, _, cl, cr, _, _ = _played(3)
    res = audio_gate.check_play(cl, cr, blob, 3000, 1)  # the model covers two wraps
    assert not res["scan_complete"]


def test_a_one_shot_fades_from_its_last_level_to_zero() -> None:
    out = render_bgm_streams.fade_to_zero([0, 9000, 4122])
    assert list(out[:3]) == [0, 9000, 4122] and out[-1] == 0
    assert len(out) == 3 + round(render_bgm_streams.ONESHOT_FADE * adp.RATE)
    assert max(abs(a - b) for a, b in itertools.pairwise(out[2:])) <= 2
