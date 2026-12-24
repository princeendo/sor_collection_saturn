# `LAUNCHER.BIN` (`src/launcher/`)

The collection hub (master plan §7).

- `main.c`: boot, `MANIFEST.BIN` → handoff (every boot, so a reset or another
  image cannot reuse the last disc's files), Backup RAM, the frame loop and the
  launch. It also holds the M0 text shelf, which the gates' recorded pads drive
  (a build with `PAD_SCRIPT` and without `PAD_SHELF`) and which shows a disc
  problem.
- `shelf_model.c/.h`: the menus without their drawing: what can be launched,
  the launch card's options, the button remap, and what goes into
  `boot_handoff_t` and `SOR_COLL_01`. Host-tested
  (`tests/c/test_shelf_model.c`).
- `ui_shelf.c/.h`: the pictures. The boxes are VDP1 distorted sprites with the
  covers of `COVERS.PAK`; the city, the street and the text are on VDP2.

The Sound Room and the Gallery are menu entries without a screen yet
(`M1.3-sound`, `M1.3-gallery`).
