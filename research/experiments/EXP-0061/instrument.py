"""Instrumentation patch for EXP-0061, applied to a scratch copy of the
reference core (Genesis Plus GX) only.

``instrument.py DIR`` makes the core write, when MDRT_SND_FILE is set, one
line per event on the Z80 driver's mailbox:

- ``M FRAME MCLK ADDR VALUE``: a 68000 write to Z80 RAM ``$1FF6``-``$1FFF``
- ``R FRAME MCLK VALUE``: a 68000 read of Z80 RAM ``$1FF6``
- ``Z FRAME MCLK PC ADDR VALUE``: a Z80 write to ``$1FF6``, ``$1FF7`` or
  ``$1FFF`` (PC is the Z80's program counter after the store's fetch)
- ``D FRAME MCLK``: a YM2612 ``$2A`` (DAC data) write by the Z80

FRAME is 1-based like step_core's; MCLK is master clocks since that frame
started (68000 or Z80 clock).

``instrument.py mdrt DIR`` patches a scratch copy of ``src/mdrt`` so that the
DAC model prints each change of its ``$1FF6`` byte on stderr
(``F MCLK VALUE``, master clocks since power-on).
"""

from __future__ import annotations

import sys
from pathlib import Path

LOG = """#include <stdio.h>
#include <stdlib.h>
unsigned mdrt_snd_frame;
FILE *mdrt_snd_fp(void)
{
  static FILE *fp;
  static int tried;
  if (!tried) {
    const char *p = getenv("MDRT_SND_FILE");
    tried = 1;
    fp = p ? fopen(p, "w") : NULL;
  }
  return fp;
}
"""
DECL = """#include <stdio.h>
extern unsigned mdrt_snd_frame;
extern FILE *mdrt_snd_fp(void);
"""

FRAME_ANCHOR = """void system_frame_gen(int do_skip)
{
  /* line counters */
  int start, end, line;
"""
FRAME_HOOK = LOG + FRAME_ANCHOR + "  mdrt_snd_frame++;\n"

M68K_READ_ANCHOR = """    default: /* ZRAM */
    {
      return zram[address & 0x1FFF];
    }
  }
}

unsigned int z80_read_word"""
M68K_READ_HOOK = """    default: /* ZRAM */
    {
      if ((address & 0x1FFF) == 0x1FF6 && mdrt_snd_fp())
        fprintf(mdrt_snd_fp(), "R %u %u %02X\\n", mdrt_snd_frame, m68k.cycles, zram[0x1FF6]);
      return zram[address & 0x1FFF];
    }
  }
}

unsigned int z80_read_word"""
M68K_WRITE_ANCHOR = """    default: /* ZRAM */
    {
      zram[address & 0x1FFF] = data;
      return;
    }
  }
}

void z80_write_word"""
M68K_WRITE_HOOK = """    default: /* ZRAM */
    {
      if ((address & 0x1FFF) >= 0x1FF6 && mdrt_snd_fp())
        fprintf(mdrt_snd_fp(), "M %u %u %04X %02X\\n", mdrt_snd_frame, m68k.cycles,
                address & 0x1FFF, data & 0xFF);
      zram[address & 0x1FFF] = data;
      return;
    }
  }
}

void z80_write_word"""
Z80_WRITE_ANCHOR = """void z80_memory_w(unsigned int address, unsigned char data)
{
"""
Z80_WRITE_HOOK = Z80_WRITE_ANCHOR + """  if ((address & 0xC000) == 0) {
    unsigned z = address & 0x1FFF;
    if ((z == 0x1FF6 || z == 0x1FF7 || z == 0x1FFF) && mdrt_snd_fp())
      fprintf(mdrt_snd_fp(), "Z %u %u %04X %04X %02X\\n", mdrt_snd_frame, Z80.cycles,
              Z80.pc.w.l, z, data);
  }
"""
YM_ANCHOR = """    case 2: /* $4000-$5FFF: YM2612 */
    {
      fm_write(Z80.cycles, address & 3, data);
      return;
    }
"""
YM_HOOK = """    case 2: /* $4000-$5FFF: YM2612 */
    {
      static unsigned latch;
      if ((address & 3) == 0) latch = data;
      if ((address & 3) == 1 && latch == 0x2A && mdrt_snd_fp())
        fprintf(mdrt_snd_fp(), "D %u %u\\n", mdrt_snd_frame, Z80.cycles);
      fm_write(Z80.cycles, address & 3, data);
      return;
    }
"""


def patch(path: Path, anchor: str, replacement: str, prefix: str = "", count: int = 1) -> None:
    text = path.read_bytes().decode("utf-8")
    if "\r\n" in text:  # some of the core's files have CRLF line ends
        anchor, replacement = (s.replace("\n", "\r\n") for s in (anchor, replacement))
    if text.count(anchor) != count:
        raise SystemExit(f"{path}: expected {count} anchor(s), found {text.count(anchor)}")
    path.write_bytes((prefix + text.replace(anchor, replacement, 1)).encode("utf-8"))


FLAG_ANCHOR = """static void flag_settle(md_dac_t *dac, int64_t now) {
    if (dac->flag_pending && dac->flag_at <= now) {
"""
FLAG_HOOK = FLAG_ANCHOR + """        fprintf(stderr, "F %lld %02X\\n", (long long)dac->flag_at, dac->flag_next);
"""


def main() -> int:
    if len(sys.argv) == 3 and sys.argv[1] == "mdrt":
        # A scratch copy of src/mdrt: log the model's $1FF6 changes on stderr
        # as "F MCLK VALUE" (master clocks since power-on).
        patch(Path(sys.argv[2]) / "md_dac.c", FLAG_ANCHOR, FLAG_HOOK, "#include <stdio.h>\n")
        return 0
    if len(sys.argv) != 2:
        print(__doc__)
        return 2
    core = Path(sys.argv[1]) / "core"
    patch(core / "system.c", FRAME_ANCHOR, FRAME_HOOK)
    patch(core / "mem68k.c", M68K_READ_ANCHOR, M68K_READ_HOOK, DECL)
    patch(core / "mem68k.c", M68K_WRITE_ANCHOR, M68K_WRITE_HOOK)
    patch(core / "memz80.c", Z80_WRITE_ANCHOR, Z80_WRITE_HOOK, DECL)
    patch(core / "memz80.c", YM_ANCHOR, YM_HOOK)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
