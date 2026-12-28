"""Write the drive's fault into a disc built with -DSAT_CD_TEST (sat_cd.c).

python research/experiments/EXP-0103/fault.py BUILD_DIR OUT_DIR KIND PLAY TIMES SECTORS

KIND 0 none, 1 refused, 2 silent after SECTORS (the next ones at once),
3 no more than SECTORS asked for; TIMES of the music's plays from the
PLAY-th on. OUT_DIR/satiator is a disc for tools/saturn/sor2_slice_run.sh.
"""

import struct
import sys
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(ROOT))
from tools.disc.iso_to_bin import convert_iso_to_bin_cue  # noqa: E402

MAGIC = b"CDTEST!\0"
build, out, words = Path(sys.argv[1]), Path(sys.argv[2]), sys.argv[3:7]
iso = bytearray((build / "sor-collection.iso").read_bytes())
fault = struct.pack(">4I", *map(int, words))
manifest = iso.find(b"SJMF\0\2")
entries = struct.unpack_from(">H", iso, manifest + 6)[0]
end = manifest + 8 + 24 * entries
at, done = iso.find(MAGIC), 0
while at >= 0:  # a program: its file starts where the manifest's CRC fits
    fits = [
        (start, e, size)
        for start in range(at // 2048 * 2048, max(at - 400 * 1024, 0), -2048)
        for e in range(manifest + 8, end, 24)
        for size, crc in [struct.unpack_from(">II", iso, e + 16)]
        if start + size > at and zlib.crc32(iso[start : start + size]) == crc
    ]
    if fits:  # not the boot copy of the launcher, which plays no music
        start, entry, size = fits[0]
        iso[at + 8 : at + 24] = fault
        crc = zlib.crc32(iso[start : start + size])
        struct.pack_into(">I", iso, entry + 20, crc)
        done += 1
    at = iso.find(MAGIC, at + 8)
assert done > 1, "no game with the option"
struct.pack_into(">I", iso, end, zlib.crc32(iso[manifest:end]))
out.mkdir(parents=True)
(out / "sor-collection.iso").write_bytes(iso)
convert_iso_to_bin_cue(out / "sor-collection.iso", out / "satiator")
(out / "sor-collection.iso").unlink()
