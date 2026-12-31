"""Write MANIFEST.BIN (src/common/sat_manifest.h).

Standard library only, so the Yaul build container can run it
(`python3 -I tools/disc/manifest.py ...`).

    python -m tools.disc.manifest OUT LAUNCHER.BIN [SOR1.BIN SOR2.BIN SOR3.BIN]
        [--root CD_ROOT] [--catalog ROM_CATALOG.json]

Each executable's target comes from its file name. With --root, every pack
under CD_ROOT (AUDIO/*.ADP, SOR1/ SOR2/ SOR2J/ SOR3/ GALLERY/ *.PAK) gets a file
entry with its CRC-32, and every .ADP a track entry. --catalog
(tools/pack/rom_catalog.py --json) supplies the editions present; the launcher
offers those marked playable (playable()).
"""

from __future__ import annotations

import json
import struct
import sys
import zlib
from collections.abc import Sequence
from pathlib import Path
from typing import Any

MAGIC = b"SJMF"
EXT_MAGIC = b"SJMX"
VERSION = 2
TARGETS = {"LAUNCHER.BIN": 0, "SOR1.BIN": 1, "SOR2.BIN": 2, "SOR3.BIN": 3}
MAX_EXEC_BYTES = 400 * 1024
MAX_SOR3_BYTES = 847_872  # SAT_SOR3_MAX_BYTES, src/common/boot_handoff.h
MAX_MANIFEST_BYTES = 8 * 1024
PACK_DIRS = ("AUDIO", "SOR1", "SOR2", "SOR2J", "SOR3", "GALLERY")
# The packs a native game opens, by edition id. An edition not listed here has no
# native game yet.
SOR1_PACKS = tuple(f"SOR1/{n}.PAK" for n in ("CORE", "PLAYERS", "ART", "SFX"))
SOR2_PACKS = tuple(
    f"SOR2/{n}.PAK"
    for n in (
        *("CORE_US", "P_AXEL", "P_MAX", "P_BLAZE", "P_SKATE", "MENU", "COMMON"),
        *(f"STG{i}" for i in range(1, 9)),
        *(f"OBJ{i}" for i in range(1, 8)),
        *("ENDING", "SFX"),
    )
)
SOR2J_PACKS = tuple(p.replace("SOR2/", "SOR2J/") for p in SOR2_PACKS)
EDITION_PACKS = {
    0: SOR1_PACKS,
    1: SOR1_PACKS,
    2: SOR2_PACKS,
    3: SOR2J_PACKS,
    7: SOR2J_PACKS,
}
STUB_MARK = b".BIN stub game"  # src/stub_game/main.c's screen text
PATH_BYTES = 24
GAME_PREFIX = {"S1": 1, "S2": 2, "S3": 3}


def adp_track(name: str, data: bytes) -> tuple[int, int, int, int, int, int]:
    """(game, number, loop_start, loop_end, total, flags) from an .ADP header
    (tools/pack/adp.py)."""
    if data[:4] != b"SADP" or struct.unpack_from(">I", data, 60)[0] != zlib.crc32(
        data[:60]
    ):
        raise ValueError(f"{name}: not an .ADP")
    _, flags, _, total, ls, le = struct.unpack_from(">HHIIII", data, 4)
    stem = name.split("/")[-1].split(".")[0]  # S2_13
    game = GAME_PREFIX.get(stem[:2])
    if game is None:
        raise ValueError(f"{name}: track names start S1_, S2_ or S3_")
    return game, int(stem[3:], 16), ls, le, total, flags


def playable(edition: int, game: int, names: set[str], native: set[int]) -> bool:
    """Can the launcher start this edition (its cartridge being present)?"""
    needed = EDITION_PACKS.get(edition)
    return game in native and needed is not None and names.issuperset(needed)


def build(
    files: Sequence[tuple[str, bytes]],
    packs: Sequence[tuple[str, bytes]] = (),
    editions: Sequence[tuple[int, int, bool, int]] = (),
) -> bytes:
    """`packs`: (path under the CD root, bytes); `editions`: (id, game,
    present, first 4 bytes of the cartridge SHA-256)."""
    names = [name for name, _ in files]
    if "LAUNCHER.BIN" not in names:
        raise ValueError("the manifest needs LAUNCHER.BIN")
    if len(set(names)) != len(names):
        raise ValueError("duplicate executable")
    body = bytearray(MAGIC + struct.pack(">HH", VERSION, len(files)))
    for name, data in sorted(files, key=lambda f: TARGETS[f[0]]):
        if name not in TARGETS:
            raise ValueError(f"{name}: not a collection executable")
        limit = MAX_SOR3_BYTES if name == "SOR3.BIN" else MAX_EXEC_BYTES
        if not data or len(data) > limit:
            raise ValueError(f"{name}: {len(data)} bytes (1..{limit})")
        body += struct.pack(
            ">12sIII", name.encode("ascii"), TARGETS[name], len(data), zlib.crc32(data)
        )
    body += struct.pack(">I", zlib.crc32(bytes(body)))
    # Extension (M0.3): editions, pack files, tracks.
    packs = sorted(packs)
    tracks = [
        (adp_track(p, d), i)
        for i, (p, d) in enumerate(packs)
        if p.upper().endswith(".ADP")
    ]
    ext = bytearray(
        EXT_MAGIC + struct.pack(">HHHH", len(editions), len(packs), len(tracks), 0)
    )
    native = {TARGETS[name] for name, data in files if STUB_MARK not in data}
    paths = {path for path, _ in packs}
    for eid, game, present, sha4 in editions:
        play = present and playable(eid, game, paths, native)
        ext += struct.pack(">BBBBI", eid, game, bool(present), play, sha4)
    for path, data in packs:
        raw = path.encode("ascii")
        if len(raw) >= PATH_BYTES:
            raise ValueError(f"{path}: path too long")
        ext += struct.pack(">24sII", raw, len(data), zlib.crc32(data))
    for (game, number, ls, le, total, flags), index in tracks:
        ext += struct.pack(">BBHIIII", game, number, index, ls, le, total, flags)
    ext += struct.pack(">I", zlib.crc32(bytes(ext)))
    out = bytes(body + ext)
    if len(out) > MAX_MANIFEST_BYTES:
        raise ValueError("manifest too large")
    return out


def parse(blob: bytes) -> list[dict[str, int | str]]:
    """The executable table (what the launcher reads)."""
    if blob[:4] != MAGIC:
        raise ValueError("not a manifest")
    version, count = struct.unpack_from(">HH", blob, 4)
    end = 8 + 24 * count
    if version not in (1, VERSION) or len(blob) < end + 4:
        raise ValueError("bad manifest header")
    if struct.unpack_from(">I", blob, end)[0] != zlib.crc32(blob[:end]):
        raise ValueError("manifest CRC mismatch")
    out = []
    for i in range(count):
        name, target, size, crc = struct.unpack_from(">12sIII", blob, 8 + 24 * i)
        out.append(
            {
                "name": name.rstrip(b"\0").decode("ascii"),
                "target": target,
                "size": size,
                "crc32": crc,
            }
        )
    return out


def parse_extension(blob: bytes) -> dict[str, list[dict[str, Any]]]:
    count = struct.unpack_from(">H", blob, 6)[0]
    at = 8 + 24 * count + 4
    if blob[at : at + 4] != EXT_MAGIC:
        raise ValueError("no manifest extension")
    ne, nf, nt, _ = struct.unpack_from(">HHHH", blob, at + 4)
    end = at + 12 + 8 * ne + 32 * nf + 20 * nt
    if struct.unpack_from(">I", blob, end)[0] != zlib.crc32(blob[at:end]):
        raise ValueError("manifest extension CRC mismatch")
    p = at + 12
    eds, files, tracks = [], [], []
    for _ in range(ne):
        eid, game, present, play, sha4 = struct.unpack_from(">BBBBI", blob, p)
        eds.append(
            {
                "id": eid,
                "game": game,
                "present": bool(present),
                "playable": bool(play),
                "sha256_4": sha4,
            }
        )
        p += 8
    for _ in range(nf):
        path, size, crc = struct.unpack_from(">24sII", blob, p)
        files.append(
            {"path": path.rstrip(b"\0").decode("ascii"), "size": size, "crc32": crc}
        )
        p += 32
    for _ in range(nt):
        game, number, index, ls, le, total, flags = struct.unpack_from(
            ">BBHIIII", blob, p
        )
        tracks.append(
            {
                "game": game,
                "number": number,
                "file": index,
                "loop_start": ls,
                "loop_end": le,
                "total": total,
                "loop": bool(flags & 1),
            }
        )
        p += 20
    return {"editions": eds, "files": files, "tracks": tracks}


def collect_packs(root: Path) -> list[tuple[str, bytes]]:
    out = []
    for d in PACK_DIRS:
        for f in sorted((root / d).glob("*")) if (root / d).is_dir() else ():
            if f.suffix.upper() in (".ADP", ".PAK") and f.is_file():
                out.append((f"{d}/{f.name.upper()}", f.read_bytes()))
    return out


def editions_from(catalog: Path | None) -> list[tuple[int, int, bool, int]]:
    if catalog is None or not catalog.exists():
        return []
    cat = json.loads(catalog.read_text(encoding="utf-8"))
    return [
        (e["id"], e["game"], e["present"], int(e["sha256"][:8], 16))
        for e in cat["editions"]
    ]


def main(argv: Sequence[str] | None = None) -> int:
    args = list(sys.argv[1:] if argv is None else argv)
    root = catalog = None
    if "--root" in args:
        i = args.index("--root")
        root = Path(args[i + 1])
        del args[i : i + 2]
    if "--catalog" in args:
        i = args.index("--catalog")
        catalog = Path(args[i + 1])
        del args[i : i + 2]
    if len(args) < 2:
        print(__doc__, file=sys.stderr)
        return 2
    out, inputs = Path(args[0]), [Path(a) for a in args[1:]]
    try:
        blob = build(
            [(p.name, p.read_bytes()) for p in inputs],
            collect_packs(root) if root else (),
            editions_from(catalog),
        )
    except ValueError as exc:
        print(f"manifest: {exc}", file=sys.stderr)
        return 1
    out.write_bytes(blob)
    for entry in parse(blob):
        print(
            f"{entry['name']:<12} target {entry['target']} {entry['size']:7d} B "
            f"crc32 {entry['crc32']:08x}"
        )
    ext = parse_extension(blob)
    print(
        f"editions {sum(e['present'] for e in ext['editions'])}"
        f"/{len(ext['editions'])} present, "
        f"{sum(e['playable'] for e in ext['editions'])} playable, "
        f"files {len(ext['files'])}, tracks {len(ext['tracks'])}"
    )
    for f in ext["files"]:
        print(f"  {f['path']:<24} {f['size']:8d} B crc32 {f['crc32']:08x}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
