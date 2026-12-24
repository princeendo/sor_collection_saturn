# Launcher art (`assets/launcher/`)

Clean-room art for the collection's shelf (M1.1). Every picture is drawn by
[make_launcher_art.py](../../tools/pack/make_launcher_art.py) from shapes,
letters and font rows written by hand in that file. No retail cover, game
screenshot, ROM graphic, logo or font file was traced, copied or sampled.
The project's [licence](../../LICENSE) covers it.

| Files | Size | What |
| --- | --- | --- |
| `covers/SOR1.png`, `SOR2.png`, `SOR3.png` | 128 x 176 | fronts, *Streets of Rage* (USA, Europe) |
| `covers/SOR1_JP.png`, ... | 128 x 176 | fronts, *Bare Knuckle* (Japan) |
| `covers/SOR1_spine.png`, `SOR1_JP_spine.png`, ... | 24 x 176 | spines |
| `covers/SOR1_back.png`, ... | 128 x 176 | backs, without a title: all editions share them |
| `font8x8.png` | 16 x 6 glyphs | UI font, ASCII 32-127 |
| `icons.png` | 16 icons of 16 x 16 | A B C X Y Z L R START, left, right, cursor, sound, gallery, lock, scores |

To change them, edit the script and run
`./invenv.sh python -m tools.pack.make_launcher_art`. A test checks that the
PNGs are what the script draws. `tools/pack/pack_gallery.py` packs them; its
docstring gives the pack format.

## Your own art

Put your files under `local/art/` (never tracked). `ART_DIR=DIR` gives
`saturn/disc/build_collection.sh` another folder, which must exist. It holds
`covers/` and `gallery/` and nothing else. PNG and JPEG only, at most
8,192 pixels a side. A damaged, oversized or misnamed file stops the build with
a message that names it. Files whose names start with a dot are ignored, and
capitals do not matter. A photo's rotation tag is applied.

**Covers:** `local/art/covers/<title>[_spine|_back].png` (or `.jpg`, `.jpeg`).
`<title>` is an edition (`SOR1_USA`, `SOR1_JP`, `SOR2_USA`, `SOR2_JP`,
`SOR2_EU`, `SOR3_USA`, `SOR3_JP`, `SOR3_EU`) or a game (`SOR1`, `SOR2`, `SOR3`:
all its editions). For each face the packer takes the edition's file, then the
game's, then the art in this folder (again edition, then game). Each picture is
stretched to the sizes above, so crop a scan to one face first.

**Gallery pages:** `local/art/gallery/sor1/`, `sor2/`, `sor3/`, one file a
page, in file name order: number them `01.jpg`, `02.jpg`, ... `10.jpg`. At most
126 pages a game. A page is shrunk to fit 384 x 576 (or 576 x 384 when it is
wider than high) and never enlarged. A game without pages gets no pack.

## Memory budget (stock 2 MiB Saturn)

Calculated from the pack sizes; the launcher that uses them (M1.2, M1.3) is not
written yet, and nothing here is measured on a Saturn.

| | Bytes |
| --- | ---: |
| One box: front, back (45,056 each) and spine (8,448), RGB1555 | 98,560 |
| Three boxes in VDP1 VRAM | 295,680 |
| A fourth set, for the edition being switched to | 98,560 |
| Icons | 8,192 |
| Left of VDP1's 524,288 for command lists and the rest | 121,856 |

- Do not load `COVERS.PAK` (479,232 B) whole. Read its first sector (the
  index), then the pictures needed: each starts on a sector. One box is 49
  sectors, about 0.33 s at double speed plus the seek.
- Other editions' boxes can wait in Low WRAM `0x00200000`-`0x0024FFFF` (320
  KiB, three boxes). With the art in this folder the three Japanese fronts and
  spines are all there is to hold. The launcher must keep nothing it needs at
  `0x00250000` or above: `sat_exec` stages the next program there (master plan
  3.1).
- A gallery page is at most 54 tiles of 8,192 B: 442,368 B. A whole page fits
  VDP1 VRAM with 81,920 B left, so panning and zooming need no disc read, but
  the boxes must be loaded again afterwards. The largest page is 216 sectors,
  about 1.4 s at double speed.
