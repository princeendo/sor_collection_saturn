"""Write MANIFEST.BIN's executable table (src/common/sat_manifest.h).

M0.2 owns the header and the executable entries; M0.3 adds editions, track
lists and pack CRCs after them. Standard library only, so the Yaul build
container can run it (`python3 -I tools/disc/manifest.py ...`).

    python -m tools.disc.manifest OUT LAUNCHER.BIN [SOR1.BIN SOR2.BIN SOR3.BIN]

Each input's target comes from its file name.
"""

from __future__ import annotations

import struct
import sys
import zlib
from collections.abc import Sequence
from pathlib import Path

MAGIC = b"SJMF"
VERSION = 1
TARGETS = {"LAUNCHER.BIN": 0, "SOR1.BIN": 1, "SOR2.BIN": 2, "SOR3.BIN": 3}
MAX_EXEC_BYTES = 400 * 1024
MAX_MANIFEST_BYTES = 8 * 1024


def build(files: Sequence[tuple[str, bytes]]) -> bytes:
    names = [name for name, _ in files]
    if "LAUNCHER.BIN" not in names:
        raise ValueError("the manifest needs LAUNCHER.BIN")
    if len(set(names)) != len(names):
        raise ValueError("duplicate executable")
    body = bytearray(MAGIC + struct.pack(">HH", VERSION, len(files)))
    for name, data in sorted(files, key=lambda f: TARGETS[f[0]]):
        if name not in TARGETS:
            raise ValueError(f"{name}: not a collection executable")
        if not data or len(data) > MAX_EXEC_BYTES:
            raise ValueError(f"{name}: {len(data)} bytes (1..{MAX_EXEC_BYTES})")
        body += struct.pack(">12sIII", name.encode("ascii"), TARGETS[name], len(data),
                            zlib.crc32(data))
    body += struct.pack(">I", zlib.crc32(bytes(body)))
    if len(body) > MAX_MANIFEST_BYTES:
        raise ValueError("manifest too large")
    return bytes(body)


def parse(blob: bytes) -> list[dict[str, int | str]]:
    if blob[:4] != MAGIC:
        raise ValueError("not a manifest")
    version, count = struct.unpack_from(">HH", blob, 4)
    end = 8 + 24 * count
    if version != VERSION or len(blob) < end + 4:
        raise ValueError("bad manifest header")
    if struct.unpack_from(">I", blob, end)[0] != zlib.crc32(blob[:end]):
        raise ValueError("manifest CRC mismatch")
    out = []
    for i in range(count):
        name, target, size, crc = struct.unpack_from(">12sIII", blob, 8 + 24 * i)
        out.append({"name": name.rstrip(b"\0").decode("ascii"), "target": target,
                    "size": size, "crc32": crc})
    return out


def main(argv: Sequence[str] | None = None) -> int:
    args = list(sys.argv[1:] if argv is None else argv)
    if len(args) < 2:
        print(__doc__, file=sys.stderr)
        return 2
    out, inputs = Path(args[0]), [Path(a) for a in args[1:]]
    try:
        blob = build([(p.name, p.read_bytes()) for p in inputs])
    except ValueError as exc:
        print(f"manifest: {exc}", file=sys.stderr)
        return 1
    out.write_bytes(blob)
    for entry in parse(blob):
        print(f"{entry['name']:<12} target {entry['target']} {entry['size']:7d} B "
              f"crc32 {entry['crc32']:08x}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
