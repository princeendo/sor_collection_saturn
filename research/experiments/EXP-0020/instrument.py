"""Instrumentation patches for EXP-0020, applied to scratch copies only.

``instrument.py gpgx DIR``  adds a YM2612 register ``$2A`` data-write log to
a scratch copy of the reference core that already has the EXP-0019 trace
patch (for the frame number). With MDRT_DAC_FILE set it writes
``FRAME MCLK VALUE`` per DAC write.

``instrument.py mdrt DIR`` adds a log of 68000 writes to Z80 RAM
``$1FF6``-``$1FFF`` (``Z FRAME ADDR VALUE`` on stderr) to a scratch copy of
``src/mdrt``.
"""

from __future__ import annotations

import sys
from pathlib import Path

YM_ANCHOR = (
    "static void YM2612_Write(unsigned int cycles, unsigned int a, unsigned int v)\n{"
)
YM_HOOK = """#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
static void mdrt_dac_log(unsigned int cycles, unsigned int a, unsigned int v)
{
  static int fd = -2;
  static unsigned latch;
  extern unsigned mdrt_frame_number(void);
  if (fd == -2) {
    const char *path = getenv("MDRT_DAC_FILE");
    fd = path ? open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644) : -1;
  }
  if ((a & 3) == 0) latch = v;
  if (fd >= 0 && (a & 3) == 1 && latch == 0x2A) {
    char line[48];
    int n = snprintf(line, sizeof(line), "%u %u %02X\\n",
                     mdrt_frame_number(), cycles, v & 0xFF);
    if (n > 0) (void)!write(fd, line, (size_t)n);
  }
}

static void YM2612_Write(unsigned int cycles, unsigned int a, unsigned int v)
{
  mdrt_dac_log(cycles, a, v);"""
FRAME_ANCHOR = "void mdrt_trace_insn(unsigned pc, unsigned cycles)"
FRAME_HOOK = "unsigned mdrt_frame_number(void) { return mdrt_trace_frame; }\n\n"

MAILBOX_ANCHOR = """    if (zoff < 0x4000u) {
        sys->z80_ram_writes++;"""
MAILBOX_HOOK = """    if (zoff < 0x4000u) {
        if ((zoff & 0x1FFFu) >= 0x1FF6u) {
            fprintf(stderr, "Z %llu %04X %02X\\n",
                    (unsigned long long)sys->frame_count + 1u, zoff & 0x1FFFu, val);
        }
        sys->z80_ram_writes++;"""


def patch(path: Path, anchor: str, replacement: str) -> None:
    text = path.read_text(encoding="utf-8")
    if text.count(anchor) != 1:
        raise SystemExit(f"{path}: expected one anchor, found {text.count(anchor)}")
    path.write_text(text.replace(anchor, replacement), encoding="utf-8")


def main() -> int:
    if len(sys.argv) != 3 or sys.argv[1] not in ("gpgx", "mdrt"):
        print(__doc__)
        return 2
    root = Path(sys.argv[2])
    if sys.argv[1] == "gpgx":
        patch(root / "core/sound/sound.c", YM_ANCHOR, YM_HOOK)
        patch(root / "core/system.c", FRAME_ANCHOR, FRAME_HOOK + FRAME_ANCHOR)
    else:
        bus = root / "md_bus.c"
        bus.write_text("#include <stdio.h>\n" + bus.read_text(encoding="utf-8"))
        patch(bus, MAILBOX_ANCHOR, MAILBOX_HOOK)
    return 0


if __name__ == "__main__":
    sys.exit(main())
