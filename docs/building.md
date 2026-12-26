# Building Your Own Disc

No ROMs, BIOS files, extracted `.PAK`/`.ADP` archives, or playable disc images
are stored in this repository. If you own retail Mega Drive / Genesis copies of
the *Streets of Rage* trilogy, you can build a bootable Sega Saturn disc image
from your own cartridges on macOS or Linux.

## Requirements

- macOS or Linux
- Docker with `linux/amd64` container support (runs the pinned Yaul 1.0.0
  `sh2eb-elf` GCC 11.2.0 toolchain)
- Python 3.12 or newer with [uv](https://docs.astral.sh/uv/)
- `ffmpeg` (for audio stream rendering)
- macOS `sips` (currently used by `tools/pack/pack_gallery.py` when packing
  launcher covers and gallery pages)

## 1. Set up the environment

Run these commands from the repository root:

```sh
./setup_venv.sh
./invenv.sh pytest -q
```

Pull the pinned Yaul Saturn SDK container image once:

```sh
docker pull --platform=linux/amd64 \
  docker.io/ijacquez/yaul@sha256:68f7dc6fe3997e84941cc058bbde03c9dd2c79baf66491d502975a57285e9104
```

## 2. Place your retail ROM dumps in `local/inputs/`

Copy one or more of the six recognized retail Mega Drive / Genesis cartridge
dumps into `local/inputs/` (gitignored). `tools.pack.rom_catalog` identifies
cartridges by SHA-256 hash rather than filename, and `MANIFEST.BIN` enables
whichever editions are present on disk.

| Game | Recognized retail release |
| --- | --- |
| *Streets of Rage* | World (English / Japanese) |
| *Streets of Rage 2* | USA |
| *Streets of Rage II* | Japan / Europe (English / Japanese) |
| *Streets of Rage 3* | USA *(planned for M4)* |
| *Bare Knuckle III* | Japan *(planned for M4)* |
| *Streets of Rage 3* | Europe *(planned for M4)* |

See [references/README.md](../references/README.md) for the full catalog and
SHA-256 prefixes.

## 3. Render gapless `.ADP` music streams

Generate the 32 kHz stereo ADPCM streams from your cartridges into
`local/audio/` (gitignored). Skip either line if you do not have that game's
cartridge:

```sh
./invenv.sh python -m tools.pack.render_bgm_streams --game sor2 render local/audio
./invenv.sh python -m tools.pack.render_bgm_streams --game sor1 render local/audio
```

## 4. Optional cover art and manual scans (`local/art/`)

The launcher ships with clean-room default covers and works with no extra art.
To use your own box covers or manual pages on the 3D shelf, place them under
gitignored `local/art/`:

- **Covers:** `local/art/covers/` (`SOR1_USA.png`, `SOR1_USA_spine.png`,
  `SOR1_USA_back.png`, `SOR1_JP.png`, `SOR2_USA.png`, `SOR2_JP.png`,
  `SOR2_EU.png`, `SOR3_USA.png`, `SOR3_JP.png`, `SOR3_EU.png`, etc.).
- **Manual / gallery pages:** `local/art/gallery/sor1/`,
  `local/art/gallery/sor2/`, `local/art/gallery/sor3/`.

See [assets/launcher/README.md](../assets/launcher/README.md) for exact naming
rules and dimensions.

## 5. Build the bootable Saturn disc

With both *Streets of Rage* and *Streets of Rage 2* cartridges present:

```sh
SOR1_PACKS=1 SOR2_PACKS=1 AUDIO_DIR=local/audio \
  sh saturn/disc/build_collection.sh my-disc
```

### Single-cartridge builds

- ***Streets of Rage 2* only:** add `SOR1_SLICE=0` and drop `SOR1_PACKS=1`:

  ```sh
  SOR1_SLICE=0 SOR2_PACKS=1 AUDIO_DIR=local/audio \
    sh saturn/disc/build_collection.sh my-disc
  ```

- ***Streets of Rage 1* only:** add `SOR2_SLICE=0` and drop `SOR2_PACKS=1`:

  ```sh
  SOR2_SLICE=0 SOR1_PACKS=1 AUDIO_DIR=local/audio \
    sh saturn/disc/build_collection.sh my-disc
  ```

### Build output

The script prints a new directory under `build/my-disc.XXXXXX/` containing:

- `sor-collection.iso` and `sor-collection.cue` (`MODE1/2048` image)
- `satiator/` with a verified `MODE1/2352` `.bin`/`.cue` pair suitable for
  Satiator, Fenrir, Saroo, Phoebe, and Rhea ODEs
- `SHA256SUMS` for verifying the generated image files
- `footprint.txt` recording each executable's binary size and end address

## 6. Run the disc

- **Emulator (Mednafen):** see [docs/mednafen.md](mednafen.md) for setup,
  controller configuration, and unattended capture commands.
- **Sega Saturn hardware:** see
  [docs/hardware_acceptance.md](docs/hardware_acceptance.md) for console
  testing notes and ODE setup checks.
