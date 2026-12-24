# References and Provenance

## Public references

- [gsaurus/sor-disassemblies](https://github.com/gsaurus/sor-disassemblies)
  (IDA listings of the three games): the repository has no license file
  (checked 2026-12-03 through the GitHub API, last push 2020-05-09), so it
  stays a read-only lead. `M2.1a` did not use its contents; the SoR2 data
  layout in the census comes from the user's cartridge and the host
  reference alone.

- *Streets of Rage* song titles and composer (`M3.1c`, `"sor1"` in
  `tools/pack/bgm_tables.json`). `label` is the cartridge's own sound test text
  (`$01C684`, 12 bytes a row, in the order of the song numbers at `$00128A`).
  `title` is a public name from two Internet Archive listings, read 2026-12-22:
  [StreetsOfRageMD](https://archive.org/details/StreetsOfRageMD), which says it
  follows the official album, and
  [md_music_streets_of_rage](https://archive.org/details/md_music_streets_of_rage).
  Only names and lengths were used; no audio was downloaded.
  - Evidence for the match: the label, and for `$81`, `$82`, `$83`, `$85`, `$86`,
    `$88`, `$89`, `$8B` and `$8E` the length too (two loops plus 10.6–14.3 s, or the
    one-shot's own length within 2 s, in the second listing).
  - The other titles rest on the label alone. `$8D` (`NAME ENTRY`) has no title of
    its own: it plays the same data as `$8E`.
  - Composer: Yuzo Koshiro for every track, per the second listing and
    [Wikipedia](https://en.wikipedia.org/wiki/Music_of_the_Streets_of_Rage_series).
    The album itself was not seen (Unverified).

- *Streets of Rage 2* song titles and composers (`M1.3-sound`, `"sor2"` in
  `tools/pack/bgm_tables.json`). The cartridge numbers its songs and names none, so
  every title comes from public pages, read 2026-12-24 as text. No audio or other
  file was downloaded. Titles, lengths and names were used, nothing else.
  - The two listings: [md_music_streets_of_rage_2](https://archive.org/details/md_music_streets_of_rage_2)
    (the Project 2612 set: 24 titles, a loop length and a composer for each) and
    [StreetsofRageII](https://archive.org/details/StreetsofRageII) (recorded from the
    game's own sound test, in the order of the Data Discs album: 26 songs, with
    alternates of Go Straight, In the Bar, Never Return Alive and Ready Funk).
    Further: [a listing with the alternates' names](https://archive.org/details/streets-of-rage-ii-sega-mega-drive-megadrivecodex),
    [Square Enix Music Online](https://www.squareenixmusic.com/albums/b/bareknuckle2.shtml)
    (the album's tracks and its Kawashima credits) and
    [Sega-16](https://www.sega-16.com/?p=14308) (Kawashima's songs with their sound
    test numbers).
  - By sound test number, as `sor2_options_screen.c` turns it into a request
    (`$00FA0A`): 05 `$0105` Jungle Base, 09 `$0109` Little Money Avenue, 13 `$010E`
    Max Man, 19 `$0115` Expander (Sega-16).
  - By a loop length no other song has (our stream's, against the first listing's,
    within 1 s): `$01` 74.8, `$03` 36.0, `$06` 67.3, `$07` 128.2, `$09` 85.4, `$0E`
    57.7, `$0F` 59.8, `$15` 70.5, `$18` 19.2, `$1B` 38.4 s.
  - By a loop length that a few songs share, then by where the cartridge plays the
    song (the area handlers at `$0098DC` and the bosses' code): 104 s: `$02`, `$12`
    Never Return Alive (bosses), `$08` Too Deep (Stage 4's second area), `$05` Jungle Base;
    89.7 s: `$00` Go Straight (Stage 1), `$0D` Wave 131 (Stage 6), `$14` Alien Power
    (Stage 3); 44.9 s: `$11` Under Logic (Stage 4), `$16` Ready Funk
    (Stage 3); 29.9 s: `$13` Revenge of Mr. X, `$1A` Back to the Industry (Stage 7).
  - `$17` Ready Funk (Stage 2): not by our stream's loop, which is 1,121.4 s, but by the
    44.9 s figure that this loop repeats 25 times with small pitch changes
    (`bgm_tables.json`), and by its scene.
  - By the scene alone: `$0A` S.O.R. Super Mix (the introduction and Stage 8; the first
    listing's length does not agree with ours), `$0B` Round Clear, `$19` Game Over. By what is left over: `$04`, the
    other In the Bar.
  - One source only: the names "(Round 1)" and "(Round 2)", which fit the scenes
    (`$12` is Stage 1's boss, `$17` plays in Stage 2), and the credit of Player Select,
    Round Clear and Game Over to Koshiro. An alternate has its song's credit.
  - Composers: Yuzo Koshiro; Motohiro Kawashima wrote Expander, Max Man and Little
    Money Avenue, and Jungle Base with Koshiro (three of the pages above agree).
    OC ReMix credits both for Slow Moon, as it does for the whole game; the per-song
    listings give Koshiro, and so does the table.
  - VGMdb, VGMRips, MusicBrainz and Sega Retro refused an automated reader and were
    not read. The album itself was not seen (Unverified).

- [Sonic CD Saturn README](https://github.com/t3chnaztea/sonic-cd-saturn/blob/eabde006e6837359fbe05f6b5491e50077571458/README.md)
  describes the native build and its local-input and validation model. See its
  [source lock](https://github.com/t3chnaztea/sonic-cd-saturn/blob/eabde006e6837359fbe05f6b5491e50077571458/sources.lock.json)
  for a toolchain pinning example and
  [hardware record](https://github.com/t3chnaztea/sonic-cd-saturn/blob/eabde006e6837359fbe05f6b5491e50077571458/HARDWARE-ACCEPTANCE.md)
  for console handoff and reporting.
- [cps2saturn playbook](https://github.com/princeendo/cps2saturn/blob/4efc63ce3cfddfd9009f461fe2c10e55655808ee/playbook/PLAYBOOK.md)
  and [tool catalog](https://github.com/princeendo/cps2saturn/blob/4efc63ce3cfddfd9009f461fe2c10e55655808ee/tools/README.md)
  describe the reference capture method and reusable Saturn checks.
- [Mednafen Saturn documentation](https://mednafen.github.io/documentation/ss.html)
  covers firmware and settings for 1.32.1.
- [SEGA's Genesis Classics catalog](https://support.sega.com/hc/en-us/articles/29776767664145-SEGA-CLASSICS)
  identifies the original trilogy by its English titles.

- The SCSP common register map identifies the slot monitor and address bits.
  [Sega SCSP User's Manual](https://www.infochunk.com/saturn/segahtml_en/hard/scsp/hon/p04_12.htm)
- The manual specifies the monitor's page size and buffer refill procedure.
  [Slot status register](https://www.infochunk.com/saturn/segahtml_en/hard/scsp/hon/p04_28.htm)
  [PCM stream playback](https://docs.exodusemulator.com/Archives/SSDDV1R1E/c/c08/hon/p037.htm)

- The extended RAM cartridge's map (DRAM0 from `22400000h`, DRAM1 from
  `22600000h`, 32 Mbit up to `227FFFFFh`), its read-only ID byte at
  `24FFFFFFh` (`5Ah` 8 Mbit, `5Ch` 32 Mbit), the word write of 1 to
  `257EFFFEh` and the A-bus setting and refresh values (`25FE00B0h` =
  `23301FF0h`, `25FE00B8h` = `13h`) come from SEGA's technical bulletin
  ST-TECH #47, used by EXP-0048's second-game image.
  [Extended RAM Cartridge (STN-47)](https://infochunk.com/saturn/segahtml_en/info/hon/stn47.htm)
  libyaul's `dram_cart_init` in the pinned SDK image (disassembled from
  `libyaul.a`, header `scu/bus/a/cs0/dram-cart/dram-cart.h`) does exactly
  these writes and reads; the port calls it. Mednafen's `ss.cart` setting
  takes `extram4` for the 4 MiB cartridge
  ([Mednafen Saturn documentation](https://mednafen.github.io/documentation/ss.html));
  1.32.1 logs `Cart: 4MiB Extended RAM` when it is set.

## Sibling checkouts reviewed

| Checkout | Revision | Relevant materials |
| --- | --- | --- |
| `msh_vs_sf_saturn_en_translation` | `9fa57f6d29d7216a2aebdf517e96dccf5b71c9eb` | `AGENTS.md`, `TASKS.md`, `docs/research_protocol.md` |
| `xmen_vs_sf_saturn_en_translation` | `a1c82ba191b8caa227abeba9aa460fe627f685bb` | `AGENTS.md`, `TASKS.md`, `docs/mednafen.md` |
| `cyberbots_saturn_en_translation` | `bac6fde0744b67e64c580d4f05dc9c7c66a97d9c` | `AGENTS.md`, `TASKS.md`, `research_log.md` |
| `night_warriors_deluxe` | `8c236757512fe56fcf6b1640fd6b30c95fcd56da` | `AGENTS.md`, `TASKS.md`, `docs/research_protocol.md`, Python setup |
| `cps2saturn` | `4efc63ce3cfddfd9009f461fe2c10e55655808ee` | `playbook/PLAYBOOK.md`, `tools/README.md`, `saturn/README.md` |

The MIT license file, `setup_venv.sh`, `invenv.sh`,
`tools/disc/hash_source.py`, and `tests/unit/test_hash_source.py` come from the
same paths at the reviewed Night Warriors Deluxe revision. The Python files
retain their behavior with updated provenance docstrings. The shell wrappers
enforce the checked-in dependency lock. The hash tool traces back via
Cyberbots and XvSF to `tools/disc/hash_source.py` at MSHvSF revision
`f871e21`.

Record cartridge identities and provenance in the [source catalog](../references/README.md).

## Emulator dependencies

- Mednafen 1.32.1, [Homebrew formula revision 1](https://formulae.brew.sh/formula/mednafen),
  GPL-2.0-or-later. The installed arm64 bottle supplies the stock Saturn emulator.
- [RetroArch 1.22.2](https://github.com/libretro/RetroArch/releases/tag/v1.22.2),
  Git `69a4f0ea`, GPL-3.0. The installed macOS frontend is used as shipped.
- [Genesis Plus GX](https://github.com/ekeeke/Genesis-Plus-GX/tree/2499cd3e3d1d8b7d0130d8b2825adb4cc608b2c0),
  `Makefile.libretro` at revision `2499cd3e3d1d8b7d0130d8b2825adb4cc608b2c0`.
  Built without source changes as a local reference tool under its
  [noncommercial license and component licenses](https://github.com/ekeeke/Genesis-Plus-GX/blob/2499cd3e3d1d8b7d0130d8b2825adb4cc608b2c0/LICENSE.txt).
  The local frame-step frontend compiles against the MIT-licensed
  [libretro API header](https://github.com/ekeeke/Genesis-Plus-GX/blob/2499cd3e3d1d8b7d0130d8b2825adb4cc608b2c0/libretro/libretro-common/include/libretro.h)
  in that checkout. The project does not vendor the header or core.

- [ymfm](https://github.com/aaronsgiles/ymfm/tree/81aec25ccbb98f4873a255f7551ac4dadac59b4a)
  at revision `81aec25ccbb98f4873a255f7551ac4dadac59b4a`,
  [BSD-3-Clause](https://github.com/aaronsgiles/ymfm/blob/81aec25ccbb98f4873a255f7551ac4dadac59b4a/LICENSE).
  The checkout is kept untracked at `local/vendor-src/ymfm` and compiled
  without source changes. These files use it: the host renderer
  `tools/audio/render_sound.cpp`, the host benchmark build
  `tools/audio/audio_bench_host.cpp`, and the Saturn audio cost benchmark
  `saturn/audio_bench/`. That benchmark supplies minimal C++ header shims in
  `saturn/audio_bench/compat/`, and `saturn/audio_bench/build.sh` checks the
  revision ([EXP-0028](../research/experiments/EXP-0028/README.md)). A Saturn
  image built with it carries ymfm's BSD-3-Clause notice requirements.

- [Emir](https://docs.libretro.com/library/ymir/) 0.4.0, GPL-3.0, macOS
  arm64 Libretro buildbot binary used as shipped. The independent
  frame-step frontend shares the above MIT-licensed libretro API header.
  Binary provenance and measurements are in
  [EXP-0015](../research/experiments/EXP-0015/README.md).

The runtime's timing model in [EXP-0018](../research/experiments/EXP-0018/README.md)
uses the reference emulator's behavior as a lead. Its source at the revision
above was read, not copied, for the frame line schedule, VInt delay,
power-on frame position, bus refresh delay, and DMA rates
(`core/system.c`, `core/genesis.c`, `core/m68k/m68kcpu.c`,
`core/vdp_ctrl.c`), and in [EXP-0019](../research/experiments/EXP-0019/README.md)
for interrupt sampling and acknowledge timing (`core/m68k/m68kcpu.h`), VDP
FIFO slots, Z80-area waits (`core/mem68k.c`) and the YM2612 busy period
(`core/sound/sound.c`). The Z80 disassembler in `tools/z80/` follows the
opcode decomposition in the Zilog Z80 CPU User Manual. Instruction and EA times follow the Motorola M68000
User's Manual, Section 8. DIVU/DIVS times follow Jorge Cwik's published
analysis of the 68000 division microcode, which the reference also uses.
mdrt's implementations are original and are checked against the reference
by per-frame RAM comparison.

See the [EMU-001 record](../research/experiments/EXP-0001/README.md) for the
tested executable hashes and build commands.

- [Mednafen source mirror](https://github.com/libretro-mirrors/mednafen-git/tree/f0ee9d595db68ad5247ba5ac6a8367fdced9c3fc)
  at revision `f0ee9d595db68ad5247ba5ac6a8367fdced9c3fc`, the import of
  Mednafen 1.32.1, GPL-2.0. Read, not copied, for SH-2 cache and bus timing
  (`src/ss/sh7095.inc`, `src/ss/ss.cpp`, `src/ss/scu.inc`, `src/ss/db.cpp`)
  in [EXP-0039](../research/experiments/EXP-0039/README.md), and
  `src/ss/sh7095_ops.inc` (the PC-relative loads) in
  [EXP-0035 cache.md](../research/experiments/EXP-0035/cache.md). Byte identity
  with the official 1.32.1 tarball was not checked.
- Hitachi SH7604 hardware manual, cache section: not read. For EXP-0035
  `cache.md`, one fetch of a PDF at `antime.kapsi.fi/sega/files/h12p0.pdf`
  returned LZW-compressed pages that could not be rendered or extracted
  here, so it is not even confirmed to be that manual. The cache
  settings' meaning there rests on the Yaul header and Mednafen's source.
- [Emir](https://github.com/warmenhoven/Emir/tree/8174cbbeea4070654841cdd4604361b3eee8fdd1),
  a fork of [Ymir](https://github.com/ymir-emu/Ymir), `libretro` branch at
  revision `8174cbbeea4070654841cdd4604361b3eee8fdd1` (Ymir 0.4.0), GPL-3.0.
  Read, not copied, for SH-2 cache and bus timing
  (`libs/ymir-core/src/ymir/hw/sh2/sh2.cpp`, `sh2_cache.hpp`,
  `libs/ymir-core/src/ymir/sys/saturn.cpp`) and the libretro option
  (`apps/ymir-libretro/src/libretro.cpp`) in
  [EXP-0039](../research/experiments/EXP-0039/README.md).

## Saturn SDK dependencies

- [Yaul Docker 1.0.0 source](https://github.com/yaul-org/libyaul-docker/tree/964b629118a33416215a84582edb74dd7fed9eb2).
  The build uses the published amd64 image by digest and the contained MIT
  Yaul package `1.0.0-1`, GNU GCC and Binutils, and GPL-3.0-or-later
  xorriso. See [EXP-0002](../research/experiments/EXP-0002/README.md) for
  the exact binaries' package versions and the image digest.
- [Yaul examples](https://github.com/yaul-org/libyaul-examples/tree/334de65fb189b6498faea7855b614b2f8288228f),
  MIT according to package `r470.334de65-1`. The diagnostic Makefile
  follows `_template/Makefile` with local program, region, release date and
  title settings. The VDP2 and controller setup in `main.c` follows
  `dbgio-menu/dbgio-menu.c` with original text and a Start press counter.
  The ISO timestamp wrapper only supplies a date option to xorriso.
- The port's boot loader follows `cd-block/cd-block.c` from the same
  examples package for `cdfs_filelist_default_init`,
  `cdfs_filelist_root_read` and `cd_block_sectors_read`, with a static
  16-entry list instead of the example's heap allocation. `load_aot_cold`
  (EXP-0066) reads `COLD.BIN` the same way.
- `saturn/disc/sor.x` (M0.2) is Yaul 1.0.0's `ldscripts/yaul.x` (MIT,
  Joe Fenton and Israel Jacquez), read in the pinned image and copied with
  one change: `.uncached` moved between `.data` and `.bss`. Its header
  names the source and the change. `saturn/disc/footprint.x` is original.
- `src/common/sat_bup.c` (M0.2) calls the BIOS Backup RAM library through
  the interface of Sega's SBL `sega_bup.h` (the entry at `0x06000358`,
  the function table offsets, and the `BupConfig`/`BupStat`/`BupDir`
  layouts), used as a *Lead* and checked in Mednafen against BIOS
  `mpr-17933`. No SBL file is copied.
- `src/common/sat_hw.c`'s `scu_ihr_guard` and the SNDON start sequence
  are carried over from the project's own archived port
  (`archive/hybrid-exp0100`, `saturn/port/main.c` and
  `saturn/port/saturn_sound.c`).
- `src/common/sat_hw.c`'s CD block reset (EXP-0101, D-138) calls libyaul's
  `cd_block_init` first, as `saturn/port` (tag `archive/hybrid-exp0100`)
  and `saturn/sound_player` did. The fallback's command order and status
  handling, and the H6 reading of `cdfs`, come from disassembling
  `cd-block_*.o` and `cdfs.o` in the pinned SDK image. Standby 0 follows
  Sega's SBL `CDC_CdInit(0, 0, …)`, used as a *Lead*. No SBL or libyaul
  file is copied.
- `saturn/port/aot_cold.x` (EXP-0066) is original. It adds a `SECTIONS`
  block to the image's link after Yaul's `ldscripts/yaul.x` (read in the
  pinned image, not copied) and uses no text from it.
- The subsystem diagnostic follows the same examples package's
  `vdp1-balls/balls.c` for VDP1 commands and `vdp2-nbg0/vdp2-nbg0.c`
  for tile format and VRAM cycles. It generates its own textures, map,
  and PCM data. The tone uses Sega's
  [SCSP slot register map](https://www.infochunk.com/saturn/segahtml_en/hard/scsp/hon/p04_11.htm)
  and [master mixer documentation](https://www.infochunk.com/saturn/segahtml_en/hard/scsp/hon/p01_30.htm).

## Satiator sources

Read through the web for [EXP-0040](../research/experiments/EXP-0040/README.md).
Only libsatiator's two files are included in the repository (below); the other
sources were read only.

- [libsatiator](https://github.com/satiator/libsatiator/tree/36199689204cf5cf3c53344888be606d05828789)
  at revision `36199689204cf5cf3c53344888be606d05828789`, `satiator.c` and
  `satiator.h`. Public domain, stated in each file's header; the repository
  has no license file. The Saturn-side client of the card's file API. **Included**
  with Colin's approval, in `saturn/vendor/libsatiator/` (see its
  [README](../saturn/vendor/libsatiator/README.md)): `satiator.h` unchanged
  (SHA-256 `23bfb70e8fe3de0a844845b33599894a437aca2723e4382b9d1355e29d4a951e`);
  `satiator.c` from SHA-256
  `7676e0b651592e6162cf380e58dc3240526523eff79bc7d6566c60d517d35138` with one
  local change: every wait for a CD block flag is bounded, with two bounds
  (`SAT_WAIT_POLLS` = `0x40000000` polls, at least 225 s, for every wait except
  those of `s_mode`; `SAT_WAIT_POLLS_PRESENCE` = `0x02D00000` polls, about 10 s,
  for `s_mode`'s). On expiry a call returns -100 and `s_mode` returns -1, so
  that a console or emulator without a Satiator returns an error instead of
  waiting for ever. The arithmetic, the flag's behaviour and the assumption
  behind the short bound are in the vendor README. Used by
  `saturn/card/card_write.c`. Task 12b built it for the SH-2 (Yaul 1.0.0, GCC
  11.2.0) with no further change: the images compile it through
  `saturn/card/satiator_os.c`, which includes the vendored file unchanged
  under `#pragma GCC optimize ("Os")` to save High WRAM. The probe and the
  `BENCH_CARD=1` images run its no-card path in Mednafen
  ([EXP-0035 card.md](../research/experiments/EXP-0035/card.md)).
- [satiator-menu](https://github.com/satiator/satiator-menu/tree/75bf6e58cb801baeba9cf0159f6c7c73a8e0edb0)
  at revision `75bf6e58cb801baeba9cf0159f6c7c73a8e0edb0`,
  [MPL-2.0](https://github.com/satiator/satiator-menu/blob/75bf6e58cb801baeba9cf0159f6c7c73a8e0edb0/COPYING).
  Read for its use of the API (`init.c`, `main.c`, `syscall.c`).
- [Save Game Copier](https://github.com/slinga-homebrew/Save-Game-Copier/tree/59e80b5617982b40ba48e422a448596439475708)
  at revision `59e80b5617982b40ba48e422a448596439475708`,
  [GPL-3.0](https://github.com/slinga-homebrew/Save-Game-Copier/blob/59e80b5617982b40ba48e422a448596439475708/LICENSE).
  Read for a disc-booted program's use of the API (`backends/satiator.c`,
  `README.md`).
- [satiator-yabause](https://github.com/satiator/satiator-yabause/tree/3b75bfed39b79c340140211e633735eccda9a179)
  at revision `3b75bfed39b79c340140211e633735eccda9a179`. `yabause/src/satisfier.c`
  is GPL-2.0-or-later. `yabause/src/satisfier/cdb_command_impl.c` may not be
  incorporated in other software without its author's written permission.
  Read as a model of the card's command side only.

## Agent tooling

- [visual-explainer](https://github.com/nicobailon/visual-explainer) by
  nicobailon, MIT per its `.claude-plugin/plugin.json` (the copy carries no
  licence file). Vendored unchanged at `.claude/skills/visual-explainer/` on
  2026-12-08 from `bigdataboxoffice/apple-silicon-setup` revision
  `5f8b357f3c94cf6edcd0cee0b4b9286f48990fde`, path
  `opencode/dot-config/opencode/skills/visual-explainer/` (`SKILL.md` gives
  version 0.20.0). It includes `kit/vendor/pele.mjs` under
  `kit/vendor/PELE-LICENSE`. Used to draw local HTML explanations under
  `build/explainers/`; the rule for its use is in [AGENTS.md](../AGENTS.md).
  It builds nothing that ships in a Saturn image.

## Launcher art

- `assets/launcher/**/*.png` (M1.1, 2026-12-24): original work, drawn by
  `tools/pack/make_launcher_art.py` from coordinates and font rows written by
  hand for this project (project licence, MIT). No retail cover, screenshot,
  ROM graphic, logo or font file was used as a source. The game titles appear
  as plain words in the project's own lettering. Users' own scans stay under
  `local/art/`, which is never tracked
  ([README](../assets/launcher/README.md)).
