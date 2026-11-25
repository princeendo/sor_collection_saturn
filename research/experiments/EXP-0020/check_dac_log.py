"""Check a reference DAC write log against the Z80 DAC driver model (EXP-0020).

Usage: check_dac_log.py ZRAM_IMAGE DAC_LOG MAILBOX_LOG

ZRAM_IMAGE is the 8 KiB Z80 RAM after the driver upload (offset 0x10010 of
a GENPLUS-GX savestate). DAC_LOG holds ``FRAME MCLK VALUE`` lines from the
instrumented reference; MAILBOX_LOG holds the 68000's ``Z FRAME ADDR VALUE``
lines. Each requested sample must appear as a prefix of its decoded write
sequence (a new request cuts a sample short). The script then reports how
many write intervals match the timing model exactly.
"""

from __future__ import annotations

import sys
from collections import Counter
from pathlib import Path

from tools.z80.sor1_dac import DacState, decode_writes, entries, period_t

FRAME_MCLK = 262 * 3420
MCLK_PER_T = 15


def main() -> int:
    if len(sys.argv) != 4:
        print(__doc__)
        return 2
    zram = Path(sys.argv[1]).read_bytes()
    log = [line.split() for line in Path(sys.argv[2]).read_text().splitlines()]
    values = [int(v, 16) for _, _, v in log]
    times = [int(f) * FRAME_MCLK + int(c) for f, c, _ in log]
    mailbox = [line.split() for line in Path(sys.argv[3]).read_text().splitlines()]
    requests = [
        int(parts[3], 16)
        for parts in mailbox
        if parts[2] == "1FFF" and int(parts[3], 16) != 0x85
    ]

    state = DacState(0)
    pos = full = cut = exact = timed = 0
    misses: Counter[int] = Counter()
    for request in requests:
        if pos >= len(values):
            break
        index = request - 0x81
        writes = decode_writes(zram, index, DacState(state.last_delta))
        n = 0
        while (
            n < len(writes)
            and pos + n < len(values)
            and values[pos + n] == writes[n].value
        ):
            n += 1
        if n == 0:
            print(f"request ${request:02X}: no match at write {pos}")
            return 1
        delay = entries(zram)[index].delay
        for i in range(1, n):
            want = period_t(writes[i - 1].path, writes[i].path, delay) * MCLK_PER_T
            got = times[pos + i] - times[pos + i - 1]
            timed += 1
            if got == want:
                exact += 1
            else:
                misses[got - want] += 1
        if n == len(writes):
            decode_writes(zram, index, state)
            full += 1
        else:
            cut += 1
        pos += n

    print(f"requests matched: {full + cut} ({full} complete, {cut} cut short)")
    print(f"DAC writes explained: {pos} of {len(values)}")
    print(f"intervals matching the timing model: {exact} of {timed}")
    print("largest extra delays (mclk):", sorted(misses, reverse=True)[:5])
    return 0 if pos == len(values) else 1


if __name__ == "__main__":
    sys.exit(main())
