# Streets of Rage Collection for Sega Saturn

A *Sonic Jam*-style Sega Saturn compilation bringing the original 16-bit Mega
Drive / Genesis *Streets of Rage* trilogy onto one disc: *Streets of Rage 1, 2,
and 3* alongside *Bare Knuckle I, II, and III* across all seven US, Japanese,
and European editions. `LAUNCHER.BIN` hands control to standalone native SH-2 C
ports (`SOR1.BIN`, `SOR2.BIN`, `SOR3.BIN`) with zero runtime 68000 emulation.
Every game targets an unmodified 2 MiB Sega Saturn at 60 fps and uses a 4 MiB
Extended RAM cartridge automatically as a fast cache when inserted. (*Streets
of Rage 4* is out of scope.)

**Web page:** <https://princeendo.github.io/sor_collection_saturn/> ·
**Build guide:** [docs/building.md](docs/building.md) ·
**Master plan:** [docs/sonic_jam_master_plan.md](docs/sonic_jam_master_plan.md) ·
**Task board:** [TASKS.md](TASKS.md)

| 3D Box Shelf & Region Flip (`LAUNCHER.BIN`) | Sound Room Jukebox (`LAUNCHER.BIN`) |
| :---: | :---: |
| ![3D Box Shelf and Bare Knuckle II flip in LAUNCHER.BIN](site/media/clips/shelf-spin.gif) | ![Sound Room Jukebox playing Go Straight](site/media/shots/hub-sound-room.png) |
| Standing 3D cases spin across the trilogy and flip live to *Bare Knuckle II*. | *Go Straight* with composer credits, loop counter, and stereo dB meters. |

## Features

- **All three games and seven retail editions.** US *Streets of Rage 1, 2, 3*,
  Japanese *Bare Knuckle I, II, III* (restoring Sammy's name, Japanese scripts,
  and *Bare Knuckle III*'s original difficulty and uncut story), and European
  Mega Drive releases running at 60 Hz by default with an optional 50 Hz PAL
  pacing toggle.
- **3D Box Shelf and Launch Card.** Spin 3D cases over a midnight skyline, flip
  between US, Japanese, and European box art in place, and choose your edition,
  starting stage, audio mode, sprite limit, and controller layout before
  booting.
- **6-Button Saturn pad upgrades.** Choose `6-Button QoL` (putting the `B+C`
  back attack on `X`), `Classic` 3-button layout, or custom 8-button remapping
  saved per controller port.
- **Smooth or Original sprites.** Eliminate Genesis 20-sprite-per-scanline
  flicker during crowded two-player fights (`Smooth`, default) or toggle
  original hardware limits (`Original`).
- **Dual-mode soundtrack.** Stream gapless 32 kHz stereo ADPCM music tracks
  while firing live FM/PSG/PCM sound effects on the SCSP (`Streamed`, default),
  or switch to live FM synthesis (`Synthesized`) from the Launch Card or with
  `Y` in the Sound Room.
- **Persistent saves and instant Return to Shelf.** Internal Backup RAM
  (`SOR_COLL_01`) stores per-edition Top 10 high scores, settings, and unlocked
  Stage Select (`Stages 2 to 8`). Return directly to the 3D shelf from the Pause
  menu or by holding `L + R + Start`.

| *SoR2* 2P Co-Op vs. Barbon | In-Game Saturn Pause Overlay | *SoR1* 2P Police Special |
| :---: | :---: | :---: |
| ![Streets of Rage 2 two-player boss fight](site/media/shots/sor2-2p-boss-barbon.png) | ![Streets of Rage 2 Saturn pause overlay](site/media/shots/sor2-pause-shelf.png) | ![Streets of Rage 1 two-player police special](site/media/shots/sor1-2p-stage1.png) |
| Rainy Stage 1 boss brawl in flicker-free Smooth mode. | Live pad profile switching and *Return to Shelf*. | Stage 1 napalm special running natively in `SOR1.BIN`. |

## Current Status

| Component | Editions / Scope | Status |
| --- | --- | --- |
| **3D Box Shelf & Launch Card** (`LAUNCHER.BIN`) | All enabled editions (`MANIFEST.BIN`) | Playable now (`M1.2` done) |
| **Sound Room Jukebox** (`LAUNCHER.BIN`) | 43 *SoR1* + *SoR2* tracks (`Streamed` & `Synthesized`) | Playable now (`M1.3-sound` done) |
| ***Streets of Rage 2 / Bare Knuckle II*** (`SOR2.BIN`) | USA, Japan, Europe (60 Hz / 50 Hz) | Feature-complete in Mednafen; hardware kit staged (`M2.3`) |
| ***Streets of Rage / Bare Knuckle*** (`SOR1.BIN`) | USA, Japan | Full game runs title-to-endings in Mednafen; hardware kit staged (`M3.3`) |
| ***Streets of Rage 3 / Bare Knuckle III*** (`SOR3.BIN`) | USA, Japan, Europe | In progress (`M4`) |
| **Box Art & Manual Viewer** (`LAUNCHER.BIN`) | Per-title `.PAK` gallery pages | Offline packer done; Saturn viewer planned (`M1.3-gallery`) |

See [TASKS.md](TASKS.md) for detailed milestone gates and hardware sign-off
records.

## Building Your Own Disc

No ROMs, BIOS files, extracted `.PAK`/`.ADP` archives, raw cover scans, or
playable disc images live in git. Supply one or more of the six retail Mega
Drive / Genesis cartridges identified in [references/README.md](references/README.md)
under ignored `local/inputs/`. `saturn/disc/build_collection.sh` produces both a
`MODE1/2048` `.iso`/`.cue` and an ODE-ready `MODE1/2352` `.bin`/`.cue` (for
Satiator, Fenrir, Saroo, Phoebe, and Rhea) with `MANIFEST.BIN` enabling
whichever editions are present.

Follow **[docs/building.md](docs/building.md)** for full prerequisites, audio
stream rendering, optional cover art overrides, and step-by-step build commands.

## Architecture & Repository Layout

- **Multi-executable handoff.** `LAUNCHER.BIN` validates `MANIFEST.BIN`, reads
  Backup RAM, and swaps straight into standalone native SH-2 game binaries
  (`SOR1.BIN`, `SOR2.BIN`, `SOR3.BIN`) through a sealed Low WRAM
  `boot_handoff_t` structure.
- **Stock 2 MiB packing.** Offline Python packers slice each title into
  sector-aligned `.PAK` archives sized to stock 2 MiB Saturn memory regions.
  When a 4 MiB Extended RAM cartridge is attached, packs are cached in cart RAM
  automatically to skip stage loads.
- **Dual-mode SCSP audio.** The 68EC000 sound driver pins the first 32 KiB of
  each ADPCM track's loop point in Sound RAM for zero-seek stereo looping while
  live FM/PSG/PCM effects share the remaining slots.
- **Isolated host verification.** Genesis Plus GX and `mdrt` stay strictly
  under `tools/host_ref/` for host-side subroutine equivalence checks and are
  never linked into Saturn executables.

```text
src/
  common/       Shared Saturn runtime (boot handoff, CD/PAK, Backup RAM, pad, video)
  launcher/     LAUNCHER.BIN (3D box shelf, Launch Card, Sound Room jukebox)
  audio/        SCSP 68EC000 ADPCM + FM/PSG synth driver
  sor1/, sor2/  Standalone native SH-2 game ports, renderers, and sound tables
saturn/disc/    Reproducible Docker/Yaul ISO and Satiator BIN/CUE collection builder
tools/
  pack/         Offline ROM catalog, .PAK packers, gallery packer, and BGM renderer
  disc/         Source hashing and MODE1/2048 -> MODE1/2352 conversion
  saturn/       Pad scripts, Mednafen runners, and hardware card-result parsers
  host_ref/     Host-only mdrt / Genesis Plus GX reference and parity harnesses
  site/         Showcase media builder and integrity validator
assets/launcher/ Clean-room default covers, bitmap font, and UI icons
site/           GitHub Pages showcase site and curated web media
docs/           Build guide, master plan, hardware notes, and research records
tests/          Synthetic unit tests (no ROMs, BIOS, or emulator required)
```

## Development

Start with the [environment, task board and hardware package checks](docs/project_checks.md).

Install [uv](https://docs.astral.sh/uv/) and use Python 3.12 or newer. Run these
commands from the repository root.

```sh
./setup_venv.sh
./invenv.sh pytest
./invenv.sh ruff check .
./invenv.sh ruff format --check .
./invenv.sh mypy
```

Store source dumps, firmware, and captured evidence under ignored `local/`
paths. Record a source file's identity without changing it. Replace the
example path and description with the actual file and release.

```sh
./invenv.sh python -m tools.disc.hash_source --json \
  --description "Title, region, revision" local/inputs/source.bin
```

## Project Guides

- [Building a bootable Saturn disc from your own cartridges](docs/building.md)
- [Master architecture and execution plan](docs/sonic_jam_master_plan.md)
- [Current state and milestones](TASKS.md) and [agent execution contracts](docs/agent_execution_plan.md)
- [Agent instructions](AGENTS.md) and [research protocol](docs/research_protocol.md)
- [Research log](research_log.md) and [confirmed findings](docs/discoveries.md)
- [Technical direction and lessons from the reference projects](docs/architecture.md)
- [Saturn emulator setup](docs/mednafen.md), [Genesis emulator setup](docs/genesis.md),
  and [hardware results](docs/hardware_acceptance.md)
- [Reference sources and tool provenance](docs/references.md)

The [MIT license](LICENSE) covers this repository's own code, documentation,
and the MIT-licensed tooling carried over from the sibling projects.
