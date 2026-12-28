# `LAUNCHER.BIN` (`src/launcher/`)

The collection hub (master plan §7).

- `main.c`: boot, `MANIFEST.BIN` → handoff (every boot, so a reset or another
  image cannot reuse the last disc's files), Backup RAM, the frame loop and the
  launch, and the shelf's song (`MENU_SONG`; `Y` turns it off, kept in the save). It also holds the M0 text shelf, which the gates' recorded pads drive
  (a build with `PAD_SCRIPT` and without `PAD_SHELF`) and which shows a disc
  problem.
- `shelf_model.c/.h`: the menus without their drawing: what can be launched,
  the launch card's options, the button remap, and what goes into
  `boot_handoff_t` and `SOR_COLL_01`. Host-tested
  (`tests/c/test_shelf_model.c`).
- `ui_shelf.c/.h`: the pictures. The boxes are VDP1 distorted sprites with the
  covers of `COVERS.PAK`; the city, the street and the text are on VDP2.
  Also the loading screen that stays up into the game (`src/common/sat_loading.h`).
- `jukebox_model.c/.h`: the Sound Room without its drawing and its sound: the lists
  (only what `MANIFEST.BIN` has), the selection, the clock and the loop counter,
  the refusals, the meters' scale. Host-tested (`tests/c/test_jukebox_model.c`).
- `ui_jukebox.c/.h`: the room's screen, and its sound through
  `src/common/sat_sound_provider.c`: Streamed songs, `SFX.PAK`'s samples and, for
  *SoR2*, the native driver of `src/sor2/sound`. Titles and composers come from
  `/GALLERY/SNDROOM.PAK` (`tools/pack/pack_gallery.py`).

The Gallery is a menu entry without a screen yet (`M1.3-gallery`).
