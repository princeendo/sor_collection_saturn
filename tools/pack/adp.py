"""The `.ADP` stream format (master plan §4.1) and its IMA ADPCM codec.

A stream is stereo 4-bit IMA ADPCM (differences clamped to 16 bits, see
`step_diff`; the encoder never lets a sum leave 16 bits, so the decoder needs
no clamp), one byte per stereo sample at 32 kHz (M0.3: 44.1 kHz does not fit
the 68EC000), the high
nibble is the left channel, the low nibble the right. Body byte `n` is
sample `n`; there are no per-block headers. The decoder state is reset only
at the two splices of a looping stream, from `loop_state`.

File layout (every part starts on a 2,048-byte CD sector):

    0x0000  sector 0: the 64-byte header (below), zero-padded
    0x0800  sectors 1-16: the loop head, `loop_head_bytes` long, zero-padded
    0x8800  sector 17 on: the body, samples 0 .. loop_end (looping) or
            0 .. total (one-shot)

Header (big-endian, 64 bytes):

    0   "SADP"
    4   u16 version (1)
    6   u16 flags: bit 0 = loop
    8   u32 sample_rate
    12  u32 total_samples (body length: loop_end for a looping stream)
    16  u32 loop_start_sample
    20  u32 loop_end_sample
    24  u32 loop_head_bytes = 32,768 - loop_start mod 2,048 (0: one-shot)
    28  u32 rejoin_sector: file sector of body sample loop_start + loop_head_bytes
    32  loop_state[2][2]: (i16 predictor, u16 step index) for left, right,
        at the start of the loop head, then at the rejoin point
    48  u32 body_offset (0x8800)
    52  u32 CRC-32 of the loop head bytes
    56  u32 CRC-32 of the body bytes
    60  u32 CRC-32 of header bytes 0..59

Playback: body 0 .. loop_end from the body, then the loop head (state
loop_state[0]), then body loop_start + loop_head_bytes .. loop_end (state
loop_state[1]), then the loop head again, and so on.
"""

from __future__ import annotations

import struct
import zlib
from collections.abc import Sequence
from dataclasses import dataclass

RATE = 32000
SECTOR = 2048
HEADER_BYTES = 64
HEAD_SECTORS = 16
HEAD_OFFSET = SECTOR
BODY_OFFSET = SECTOR * (1 + HEAD_SECTORS)  # 0x8800
HEAD_MAX = HEAD_SECTORS * SECTOR  # 32,768
MAGIC = b"SADP"
VERSION = 1
FLAG_LOOP = 1

STEPS = (
    7,
    8,
    9,
    10,
    11,
    12,
    13,
    14,
    16,
    17,
    19,
    21,
    23,
    25,
    28,
    31,
    34,
    37,
    41,
    45,
    50,
    55,
    60,
    66,
    73,
    80,
    88,
    97,
    107,
    118,
    130,
    143,
    157,
    173,
    190,
    209,
    230,
    253,
    279,
    307,
    337,
    371,
    408,
    449,
    494,
    544,
    598,
    658,
    724,
    796,
    876,
    963,
    1060,
    1166,
    1282,
    1411,
    1552,
    1707,
    1878,
    2066,
    2272,
    2499,
    2749,
    3024,
    3327,
    3660,
    4026,
    4428,
    4871,
    5358,
    5894,
    6484,
    7132,
    7845,
    8630,
    9493,
    10442,
    11487,
    12635,
    13899,
    15289,
    16818,
    18500,
    20350,
    22385,
    24623,
    27086,
    29794,
    32767,
)
INDEX_ADJUST = (-1, -1, -1, -1, 2, 4, 6, 8)


def step_diff(index: int, nibble: int) -> int:
    """The signed difference a nibble adds at a step index: IMA's, clamped
    to 16 bits so the 68EC000 adds it with one `add.w` (only step indexes 80
    and up reach past 32,767)."""
    step = STEPS[index]
    diff = step >> 3
    if nibble & 4:
        diff += step
    if nibble & 2:
        diff += step >> 1
    if nibble & 1:
        diff += step >> 2
    return max(-32768, -diff) if nibble & 8 else min(32767, diff)


def next_index(index: int, nibble: int) -> int:
    return min(88, max(0, index + INDEX_ADJUST[nibble & 7]))


# DIFF[index][nibble] and NEXT[index][nibble], as the 68EC000 table holds them.
DIFF = tuple(tuple(step_diff(i, n) for n in range(16)) for i in range(89))
NEXT = tuple(tuple(next_index(i, n) for n in range(16)) for i in range(89))


def clamp16(v: int) -> int:
    return 32767 if v > 32767 else -32768 if v < -32768 else v


@dataclass
class ChannelState:
    predictor: int = 0
    index: int = 0

    def copy(self) -> ChannelState:
        return ChannelState(self.predictor, self.index)


def encode_channel(samples: Sequence[int], state: ChannelState) -> list[int]:
    """Encode 16-bit samples to nibbles; `state` advances as the decoder's."""
    pred, idx = state.predictor, state.index
    out = []
    for s in samples:
        step = STEPS[idx]
        delta = s - pred
        nib = 0
        if delta < 0:
            nib = 8
            delta = -delta
        # Greedy bits as the reference encoder, then the exact decoder step.
        if delta >= step:
            nib |= 4
            delta -= step
        if delta >= step >> 1:
            nib |= 2
            delta -= step >> 1
        if delta >= step >> 2:
            nib |= 1
        # The 68EC000 adds without clamping: never leave 16 bits. A smaller
        # magnitude, or at worst the smallest step toward zero, always fits.
        while not -32768 <= pred + DIFF[idx][nib] <= 32767:
            nib = nib - 1 if nib & 7 else (nib ^ 8)
        pred = pred + DIFF[idx][nib]
        idx = NEXT[idx][nib]
        out.append(nib)
    state.predictor, state.index = pred, idx
    return out


def decode_channel(nibbles: Sequence[int], state: ChannelState) -> list[int]:
    """Decode as the 68EC000 does; a sum outside 16 bits (which it would
    wrap) is an encoder error."""
    pred, idx = state.predictor, state.index
    out = []
    for nib in nibbles:
        pred = pred + DIFF[idx][nib]
        if not -32768 <= pred <= 32767:
            raise ValueError("ADPCM sum outside 16 bits")
        idx = NEXT[idx][nib]
        out.append(pred)
    state.predictor, state.index = pred, idx
    return out


def encode_stereo(
    left: Sequence[int], right: Sequence[int], ls: ChannelState, rs: ChannelState
) -> bytes:
    if len(left) != len(right):
        raise ValueError("channels differ in length")
    hi = encode_channel(left, ls)
    lo = encode_channel(right, rs)
    return bytes((h << 4) | lo_nib for h, lo_nib in zip(hi, lo, strict=True))


def decode_stereo(
    data: bytes, ls: ChannelState, rs: ChannelState
) -> tuple[list[int], list[int]]:
    return (
        decode_channel([b >> 4 for b in data], ls),
        decode_channel([b & 15 for b in data], rs),
    )


def loop_head_bytes(loop_start: int) -> int:
    """Head length that puts the rejoin point on a body sector boundary."""
    return HEAD_MAX - loop_start % SECTOR


@dataclass
class AdpHeader:
    sample_rate: int
    total_samples: int
    loop_start: int
    loop_end: int
    loop_head_bytes: int
    rejoin_sector: int
    loop_state: tuple[tuple[int, int, int, int], tuple[int, int, int, int]]
    head_crc: int
    body_crc: int
    looping: bool

    def pack(self) -> bytes:
        body = MAGIC + struct.pack(
            ">HHIIIIII",
            VERSION,
            FLAG_LOOP if self.looping else 0,
            self.sample_rate,
            self.total_samples,
            self.loop_start,
            self.loop_end,
            self.loop_head_bytes,
            self.rejoin_sector,
        )
        for st in self.loop_state:
            body += struct.pack(">hHhH", *st)
        body += struct.pack(">III", BODY_OFFSET, self.head_crc, self.body_crc)
        assert len(body) == 60
        return body + struct.pack(">I", zlib.crc32(body))

    @classmethod
    def unpack(cls, blob: bytes) -> AdpHeader:
        if len(blob) < HEADER_BYTES or blob[:4] != MAGIC:
            raise ValueError("not an .ADP header")
        if struct.unpack_from(">I", blob, 60)[0] != zlib.crc32(blob[:60]):
            raise ValueError(".ADP header CRC mismatch")
        version, flags, rate, total, ls, le, head, rejoin = struct.unpack_from(
            ">HHIIIIII", blob, 4
        )
        if version != VERSION:
            raise ValueError(f".ADP version {version}")
        states = tuple(struct.unpack_from(">hHhH", blob, 32 + 8 * k) for k in range(2))
        body_offset, head_crc, body_crc = struct.unpack_from(">III", blob, 48)
        if body_offset != BODY_OFFSET:
            raise ValueError(f"body offset {body_offset:#x}")
        return cls(
            rate,
            total,
            ls,
            le,
            head,
            rejoin,
            states,  # type: ignore[arg-type]
            head_crc,
            body_crc,
            bool(flags & FLAG_LOOP),
        )


def check_layout(hdr: AdpHeader) -> list[str]:
    """Every §4.1 layout rule the header breaks (empty when it is valid)."""
    errors = []
    if BODY_OFFSET % SECTOR:
        errors.append("body offset not sector-aligned")
    if hdr.looping:
        if not 0 <= hdr.loop_start < hdr.loop_end == hdr.total_samples:
            errors.append("loop points out of order or body not loop_end long")
        if hdr.loop_head_bytes != loop_head_bytes(hdr.loop_start):
            errors.append("loop_head_bytes is not 32,768 - loop_start mod 2,048")
        if not 0 < hdr.loop_head_bytes <= HEAD_MAX:
            errors.append("loop_head_bytes over 32,768")
        rejoin = hdr.loop_start + hdr.loop_head_bytes
        if (BODY_OFFSET + rejoin) % SECTOR:
            errors.append("rejoin byte not a multiple of 2,048")
        if hdr.rejoin_sector * SECTOR != BODY_OFFSET + rejoin:
            errors.append("rejoin_sector does not hold the rejoin sample")
        if rejoin >= hdr.loop_end:
            errors.append("loop shorter than its head")
    elif hdr.loop_head_bytes or hdr.total_samples <= 0:
        errors.append("one-shot stream with a loop head, or empty")
    return errors


def build(
    left: Sequence[int],
    right: Sequence[int],
    rate: int,
    loop: tuple[int, int] | None,
    head_pcm: tuple[Sequence[int], Sequence[int]] | None = None,
) -> tuple[bytes, AdpHeader]:
    """Encode a stream. `left`/`right` hold the body PCM (0 .. loop_end for a
    loop); `head_pcm` the PCM the loop head plays (loop_head_bytes samples
    cut from the second iteration, with any crossfade already applied)."""
    ls, rs = ChannelState(), ChannelState()
    if loop is None:
        body = encode_stereo(left, right, ls, rs)
        hdr = AdpHeader(
            rate,
            len(body),
            0,
            len(body),
            0,
            0,
            ((0, 0, 0, 0), (0, 0, 0, 0)),
            0,
            zlib.crc32(body),
            False,
        )
        head = b""
    else:
        start, end = loop
        if len(left) != end:
            raise ValueError("a looping body is 0 .. loop_end")
        hb = loop_head_bytes(start)
        rejoin = start + hb
        if rejoin >= end:
            raise ValueError("loop shorter than its head")
        if head_pcm is None or len(head_pcm[0]) != hb:
            raise ValueError(f"the loop head needs {hb} samples")
        encoded = bytearray()
        encoded += encode_stereo(left[:rejoin], right[:rejoin], ls, rs)
        rejoin_state = (ls.predictor, ls.index, rs.predictor, rs.index)
        encoded += encode_stereo(left[rejoin:], right[rejoin:], ls, rs)
        # The head continues from the state the body ends with: the wrap
        # decodes as one stream.
        head_state = (ls.predictor, ls.index, rs.predictor, rs.index)
        hl, hr = (
            ChannelState(ls.predictor, ls.index),
            ChannelState(rs.predictor, rs.index),
        )
        head = encode_stereo(head_pcm[0], head_pcm[1], hl, hr)
        hdr = AdpHeader(
            rate,
            end,
            start,
            end,
            hb,
            (BODY_OFFSET + rejoin) // SECTOR,
            (head_state, rejoin_state),
            zlib.crc32(head),
            zlib.crc32(bytes(encoded)),
            True,
        )
        body = bytes(encoded)
    errors = check_layout(hdr)
    if errors:
        raise ValueError("; ".join(errors))
    out = bytearray(BODY_OFFSET)
    out[:HEADER_BYTES] = hdr.pack()
    out[HEAD_OFFSET : HEAD_OFFSET + len(head)] = head
    out += body
    out += bytes(-len(out) % SECTOR)
    return bytes(out), hdr


def parse(blob: bytes) -> tuple[AdpHeader, bytes, bytes]:
    hdr = AdpHeader.unpack(blob)
    head = blob[HEAD_OFFSET : HEAD_OFFSET + hdr.loop_head_bytes]
    body = blob[BODY_OFFSET : BODY_OFFSET + hdr.total_samples]
    if len(body) != hdr.total_samples:
        raise ValueError("truncated body")
    if zlib.crc32(head) != hdr.head_crc or zlib.crc32(body) != hdr.body_crc:
        raise ValueError("loop head or body CRC mismatch")
    errors = check_layout(hdr)
    if errors:
        raise ValueError("; ".join(errors))
    return hdr, head, body


def playback(blob: bytes, wraps: int) -> tuple[list[int], list[int]]:
    """The PCM the player outputs: the body to loop_end, then `wraps` times
    the loop head and the body from the rejoin point (host reference)."""
    hdr, head, body = parse(blob)
    ls, rs = ChannelState(), ChannelState()
    left, right = decode_stereo(body, ls, rs)
    if not hdr.looping:
        return left, right
    rejoin = hdr.loop_start + hdr.loop_head_bytes
    s0, s1 = hdr.loop_state
    for _ in range(wraps):
        hl, hr = decode_stereo(
            head, ChannelState(s0[0], s0[1]), ChannelState(s0[2], s0[3])
        )
        bl, br = decode_stereo(
            body[rejoin:], ChannelState(s1[0], s1[1]), ChannelState(s1[2], s1[3])
        )
        left += hl + bl
        right += hr + br
    return left, right
