"""Add a per-instruction trace to a scratch copy of Genesis Plus GX (EXP-0019).

Usage: python instrument_gpgx.py SCRATCH_COPY_OF_CORE_SOURCE

Export the pinned core first, for example
``git -C local/retroarch/genesis/core-src archive HEAD | tar -x -C "$copy"``,
then run this script and ``make -f Makefile.libretro`` in the copy. The traced
core writes ``PC MCLK`` (hex PC, frame master clock) before each 68000
instruction and ``F n`` at the start of frame n, for frames
MDRT_TRACE_FIRST..MDRT_TRACE_LAST, to the file named by MDRT_TRACE_FILE.
It uses write(2) because the libretro build wraps stdio. The pinned core in
``local/`` is not modified.
"""

from __future__ import annotations

import sys
from pathlib import Path

CPU_ANCHOR = "    /* Decode next instruction */\n    REG_IR = m68ki_read_imm_16();"
CPU_HOOK = """    {
      extern int mdrt_trace_on;
      extern void mdrt_trace_insn(unsigned pc, unsigned cycles);
      if (mdrt_trace_on) mdrt_trace_insn(REG_PC, m68k.cycles);
    }

"""
FRAME_ANCHOR = "void system_frame_gen(int do_skip)\n{"
FRAME_HOOK = """#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
int mdrt_trace_on;
static int mdrt_trace_fd = -1;
static unsigned mdrt_trace_frame;

void mdrt_trace_insn(unsigned pc, unsigned cycles)
{
  char line[48];
  int n = snprintf(line, sizeof(line), "%06X %u\\n", pc, cycles);
  if (n > 0) (void)!write(mdrt_trace_fd, line, (size_t)n);
}

void system_frame_gen(int do_skip)
{
  {
    static int init;
    static unsigned first, last;
    if (!init) {
      const char *path = getenv("MDRT_TRACE_FILE");
      init = 1;
      if (path) {
        mdrt_trace_fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
        first = (unsigned)atoi(getenv("MDRT_TRACE_FIRST"));
        last = (unsigned)atoi(getenv("MDRT_TRACE_LAST"));
      }
    }
    mdrt_trace_frame++;
    mdrt_trace_on = mdrt_trace_fd >= 0 && mdrt_trace_frame >= first &&
                    mdrt_trace_frame <= last;
    if (mdrt_trace_on) {
      char line[32];
      int n = snprintf(line, sizeof(line), "F %u\\n", mdrt_trace_frame);
      if (n > 0) (void)!write(mdrt_trace_fd, line, (size_t)n);
    }
  }"""


def patch(path: Path, anchor: str, replacement: str) -> None:
    text = path.read_text(encoding="utf-8")
    if text.count(anchor) != 1:
        raise SystemExit(f"{path}: expected one anchor, found {text.count(anchor)}")
    path.write_text(text.replace(anchor, replacement), encoding="utf-8")


def main() -> int:
    if len(sys.argv) != 2:
        print(__doc__)
        return 2
    root = Path(sys.argv[1])
    patch(root / "core/m68k/m68kcpu.c", CPU_ANCHOR, CPU_HOOK + CPU_ANCHOR)
    patch(root / "core/system.c", FRAME_ANCHOR, FRAME_HOOK)
    return 0


if __name__ == "__main__":
    sys.exit(main())
