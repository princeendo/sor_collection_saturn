"""The pad script of exec_gate --flow room-long (M1.3-sound): every SoR2 song in the
Sound Room, Synthesized, to 4 s past its first loop's end (S2_17, whose loop is 19
minutes: 320 s), with a sample and the next one chosen each second.

    python saturn/disc/gates/m13_long.py AUDIO_DIR/AUDIO > long.pad

Build with SOR2_SLICE=0: every program gets the script, and the native SOR2.BIN
has no room for one this long.
"""

import struct
import sys
from pathlib import Path

print("60:-\n2:R 40:-\n2:D 10:-\n2:A 60:-\n2:Y 60:-")
for song in sorted(Path(sys.argv[1]).glob("S2_*.ADP")):
    with song.open("rb") as f:
        rate, total = struct.unpack(">8xII", f.read(16))
    seconds = min(total // rate + 4, 320)
    print("2:A", "18:- 2:X 36:- 2:R 2:- " * seconds + "2:D 4:-")
print("2:Y 90:-\n2:B 60:-")
