# `LAUNCHER.BIN` (`src/launcher/`)

The collection hub (master plan §7). `main.c` is the M0 stub shelf
(M0.2). It handles boot, `MANIFEST.BIN` → handoff (every boot, so a reset or another image cannot reuse the last disc's files), Backup RAM, and a
text shelf that switches into the stub games and back. The 3D shelf
replaces the UI in M1.
