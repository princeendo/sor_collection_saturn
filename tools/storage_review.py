"""Read-only inventory of this checkout's generated build tree."""

import hashlib
import os
import stat
from collections import Counter, defaultdict
from pathlib import Path

BUILD = Path(__file__).resolve().parents[1] / "build"


def main() -> None:
    if BUILD.is_symlink() or not BUILD.is_dir() or BUILD.is_mount():
        raise SystemExit("Expected a local build directory")
    device = BUILD.stat().st_dev
    totals: Counter[str] = Counter()
    sizes: dict[int, list[Path]] = defaultdict(list)
    seen = set()

    def fail(error: OSError) -> None:
        raise error

    for root, dirs, files in os.walk(BUILD, onerror=fail):
        folder = Path(root)
        if ".git" in dirs or ".git" in files:
            dirs.clear()
            continue
        dirs[:] = [
            d
            for d in dirs
            if (folder / d).lstat().st_dev == device
            and not (folder / d).is_symlink()
            and not (folder / d).is_mount()
        ]
        for name in files:
            path = folder / name
            info = path.lstat()
            if (
                not stat.S_ISREG(info.st_mode)
                or info.st_dev != device
                or info.st_ino in seen
            ):
                continue
            seen.add(info.st_ino)
            totals[path.relative_to(BUILD).parts[0]] += info.st_size
            if info.st_size and info.st_nlink == 1:
                sizes[info.st_size].append(path)

    print("Dry run: logical build bytes, excluding nested repositories and mounts")
    for name, size in totals.most_common():
        print(size, repr(name))
    matches = 0
    for size, paths in sizes.items():
        if len(paths) < 2:
            continue
        groups: dict[str, list[str]] = defaultdict(list)
        for path in paths:
            with path.open("rb") as stream:
                digest = hashlib.file_digest(stream, "sha256").hexdigest()
            groups[digest].append(str(path.relative_to(BUILD)))
        for names in groups.values():
            if len(names) > 1:
                matches += 1
                print("Review", size, sorted(names))
    print(len(seen), "files,", matches, "matching groups. Nothing removed.")


if __name__ == "__main__":
    main()
