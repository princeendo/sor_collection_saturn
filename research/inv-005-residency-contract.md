# INV-005 — *SoR2* residency and shared-drive contract

**Date:** 2026-12-09. **Tier:** Host. The routes ran on the lag-free
reference `run_mdrt` (the original 68000 code, no natives), the packs came
from `pack_sor2.py`, and the CD and stream figures are arithmetic from the
code's constants. There was no Saturn emulator or console run.
Contract: [agent_execution_plan.md, INV-005](../docs/agent_execution_plan.md#inv-005-specify-residency-and-shared-drive-ownership).
Figures: [inv-005-residency.json](inv-005-residency.json).

**Result: success (Host).** Every LZ stream and cartridge art DMA on all
twelve `M2.2a` routes is replayed in tick order: 199,949 accesses. Each one
finds its pack resident under the rule below, with 0 unmapped reads and 0
placement failures. Nine supplementary routes also pass, adding 8,197
accesses: the mid-stage player 2 join, the attract demo, and Duel on each
of its 7 other stage options. Without them, the rule would leave the
attract demo and six Duel stages unchecked.

- **Stage region peak:** 421,888 B in whole sectors (Stage 3: `COMMON`,
  `STG3`, `OBJ1`, `OBJ3`) of 520,192 B. The fixed layout below bounds every
  stage at 512,000 B. **Player slot peak:** 157,696 B (`P_MAX`) of 163,840 B.
- **When packs are first read.** 145 of the twelve routes' CD loads run in
  a dark window: the display is off or every CRAM colour is black. Each of
  those windows starts at most 1 tick after its trigger, and the first read
  comes at least 1 tick after it. The 35 object pack loads that start in
  live play are first read at least 2,182 ticks (36 s) after their trigger.
  The twelve routes have no other live-play load. The supplementary
  mid-stage join has one: `P_SKATE`, first read 67 ticks after the cursor
  last moved.
- **BGM:** the stream buffers hold 6.144 s when full (128 KiB ring 4.096 s
  + 64 KiB Sound RAM FIFO 2.048 s, at 32,000 B/s). A live pack read starts
  only with 4.608 s buffered. The worst live read is `P_MAX`: 0.513 s of
  transfer at 2× plus 2 × 1.0 s seek allowance (Estimate), 2.513 s in all.
  That leaves **2.095 s**, above the 2 s inconclusive line. So no CD-timed
  probe was due, and none was run.
- **`sat_pak`:** a boot-time FAD table replaces both `A06` defects (below):
  at least 128 files in each directory and no directory reads after boot.

## Entry point and inputs

```sh
tools/pack/sor2_residency.sh build/inv005 research/inv-005-residency.json
```

The script builds `run_mdrt` with `-DMDRT_TRACE_HOOK`. It replays the 21
routes with `--lag-free --timing exact`, `--rom-map` (LZ and DMA events),
`--frame-extra` and `--frame-lit`. The `--frame-extra` offsets are
`FC02,FC03,FC42,FC43,FC44,FC45,EF0C,EF0D,F00C,F00D,FC18,FC19,EF00,EF01,F000,F001`:
mode, stage, section, both kinds, play mode and both player states.
`--frame-lit` is new: per tick, how many CRAM colours are not black. The
script then builds the packs (`pack_sor2.py --no-jp`) and runs
`tools/pack/sor2_residency.py`, which writes the JSON and prints
`RESIDENCY PASS`. Clean run from `0b4617df` plus this change: 49 s,
exit 0, all 21 routes pass. The traces (169 MB) were deleted after the
figures were recorded.

| Input | SHA-256 |
| --- | --- |
| `local/inputs/streets-of-rage-2-usa.md` | `4a314edbfee92282850fe95c4c764921916efd9d3c2277fdec2581279b1369b1` |
| `research/m2.2a-routes/*.txt`, `tests/parity/scripts/sor2_p2_join.txt` | in the JSON's `inputs_sha256` (the twelve match the [M2.2a record](m2.2a-sor2-enumeration.md#entry-point-and-inputs)) |
| `tools/pack/sor2_layout.json` | in the JSON's `inputs_sha256` |
| Packs (`STG*`, `OBJ*`, `P_*`, `COMMON`, `MENU`, `ENDING`, `CORE_US`) | in the JSON's `pack_sha256`; `ENDING`, `MENU`, `STG1`, `P_MAX`, `P_BLAZE`, `OBJ7` equal the M2.2a ones |

Tools: Apple clang 21.0.0 (clang-2100.3.34.2), Python 3.13.13. The
simulator's unit test (`tests/unit/test_sor2_residency.py`, synthetic
data only) passes 6 of 6; `ruff` and `mypy` are clean on both new files.

## Routes

| Route | Ticks | Accesses | Misses | Peak stage region (B) |
| --- | ---: | ---: | ---: | ---: |
| `1p-brawl` | 173,100 | 33,936 | 0 | 421,888 |
| `1p-air` | 186,840 | 33,978 | 0 | 421,888 |
| `1p-grapple` | 179,460 | 32,836 | 0 | 421,888 |
| `2p-ab-brawl` | 141,300 | 47,670 | 0 | 421,888 |
| `2p-ms-air` | 141,720 | 43,103 | 0 | 421,888 |
| `char0`–`char3` | 9,300 each | 1,170 / 1,212 / 1,321 / 1,057 | 0 | 350,208 |
| `duel` | 5,164 | 917 | 0 | 296,960 |
| `continue-gameover` | 24,412 | 2,165 | 0 | 350,208 |
| `options` | 5,438 | 584 | 0 | 296,960 |
| *supplementary:* `p2-join` | 3,150 | 307 | 0 | 350,208 |
| `attract-idle` | 7,800 | 305 | 0 | 350,208 |
| `duel-stage-02`–`0e` (7) | 5,164–7,600 | 917–1,464 | 0 | 305,152–380,928 |

An access is an LZ call (served only by a pack that stores that stream
unpacked) or a DMA from the cartridge (served by a raw range covering all
its bytes). `CORE_US.PAK` is always resident. On the 21 routes it serves
318 art DMAs and no LZ call. DAC samples are in Sound RAM (`SFX.PAK`) and are not replayed.

## The residency rule (state machine)

The state is read from work RAM: mode `$FC03 & $7C`, stage `$FC42`,
section `$FC44`, kinds `$EF0C`/`$F00C`, player states `$EF00`/`$F000`
(`$36` and up: out of play; `$34`: a joining player's in-stage picker),
and play mode `$FC18`. LZ and DMA events carry the stage and section at
the moment of the access, so a hook that runs where the game writes them
sees the same values.

| Phase (when) | Stage region (508 KiB) | Player slots (2 × 160 KiB) |
| --- | --- | --- |
| Boot, title, menus, options, continue, game over (otherwise) | `MENU` | kept |
| Character select (mode `$18`) | `MENU`, `P_BLAZE`, `P_SKATE` | `P_MAX`, `P_AXEL` |
| Leaving select | (next phase) | each slot takes its cursor's character, **copied** from the slot or region holding it |
| Stage *n* or attract demo (mode `$14` or `$08`, stage word < 16) | `COMMON`, `STG<n>`, objects of the last object-showing section ≤ `$FC44` and of the next one | slot *k*: `P_<kind k>` when player *k*'s state < `$36` (in play or picking); otherwise kept |
| Duel (mode `$20`, option in `$FC44` = 2(*n*−1)) | `MENU`, `STG1`, `STG<n>` (as built: `MENU`, `STG<n>`) | as in a stage |
| Ending (stage word ≥ 16 after Stage 8 has been played) | `ENDING`, `MENU` | kept, not used |

Why each row is what it is:

- **Select animates whichever character a cursor is on**, from the same
  player art the game uses (P1 at VRAM `$3000`, P2 at `$3A00`). The cursor
  changes the kind every ~30 ticks on the options route. Reading a 160 KiB
  pack per cursor move would stall a live screen, so all four packs are
  resident during select. Worst case is 92,160 + 122,880 + 81,920 B in
  the region. The select art the routes read is only 38,464 B over 30
  blocks. But Blaze showed 16 blocks after ~2,000 highlighted ticks
  against 3 for Skate, so the routes do not show every select animation
  frame. A `MENU.PAK` select set would need a static enumeration first
  (follow-up below).
- **Duel** reads stage *n*'s backdrop streams for option 2(*n*−1). This
  was checked on all 8 options, `$00`–`$0E`. Every Duel also unpacks
  `$1BBE80`, which only `STG1.PAK` holds, so Duel holds `STG1` too (worst
  380,928 B with `STG3`). As built, `MENU` has a copy (`M2.3-load`) and
  `COMMON` holds it in place of `STG1` (`M2.3-demo-halt`), so Duel needs no `STG1`.
- **Ending:** after the credits the game unpacks six streams that only
  `MENU` and `STG1` hold (`M2.2a` review), so `MENU` is resident with
  `ENDING`; its first read is 10,518 ticks after the ending starts.
- **Player slots keep their pack while their player is out** (a death, a
  menu). Leaving select, a 1-player game's slot 2 holds player 2's cursor
  character, so a mid-stage join that keeps the default kind reads nothing.

### Stage region layout (fixed)

`COMMON` is placed first at offset 0, then `STG<n>` (first fit). Object
packs take two fixed slots of 112,640 B (the largest, `OBJ5`) at the
region's top: `+$48000` and `+$63800`. No stage window holds more than two
object packs. Stage 8 section `$0A` shows `OBJ6` and `OBJ7` together, but
its window adds nothing beyond them. Bound: `COMMON` 131,072 +
`STG1` 155,648 + 2 × 112,640 = **512,000 B** ≤ 520,192 B. First-fit
placement of everything failed at Stage 8 on the first run: no hole
left by the evicted object packs could take `OBJ5`, although the bytes
fitted.
Phases without objects (select, Duel, ending, menus) use the whole region.

### Ordered transitions (`1p-brawl`; the other whole-game routes match)

"CD bytes" are whole sectors read in that window. "Dark" is the first
tick in the window with the display off or every colour black. The game
first reads the new data at or after the "First read" tick.

| Tick | Phase | Trigger | CD loads | Copies | CD bytes | Dark | First read | Class |
| ---: | --- | --- | --- | --- | ---: | ---: | ---: | --- |
| 1 | menus | boot | `MENU` | | 92,160 | 1 | 306 | dark |
| 1409 | select | mode | `P_MAX`, `P_AXEL`, `P_BLAZE`, `P_SKATE` | | 489,472 | 1410 | 1411 | dark |
| 1622 | stage 1 | mode | `COMMON`, `STG1`, `OBJ1` | `P_AXEL`→1, `P_BLAZE`→2 | 350,208 | 1622 | 1624 | dark |
| 6986 | | section | `OBJ2` | | 69,632 | — | 12331 | live, lead 5,345 |
| 17658 | stage 2 | stage | `STG2` | | 77,824 | 17659 | 17660 | dark |
| 29998 | stage 3 | stage | `STG3`, `OBJ1` | | 196,608 | 29999 | 30000 | dark |
| 38907 | | section | `OBJ3` | | 94,208 | — | 55069 | live, lead 16,162 |
| 57366 | stage 4 | stage | `STG4`, `OBJ5` | | 190,464 | 57367 | 57368 | dark |
| 81810 | stage 5 | stage | `STG5`, `OBJ2` | | 126,976 | 81811 | 81812 | dark |
| 85839 | | section | `OBJ4` | | 75,776 | — | 93804 | live, lead 7,965 |
| 100882 | stage 6 | stage | `STG6`, `OBJ3` | | 155,648 | 100883 | 100884 | dark |
| 117486 | stage 7 | stage | `STG7`, `OBJ1` | | 149,504 | 117487 | 117488 | dark |
| 140022 | stage 8 | stage | `STG8`, `OBJ4`, `OBJ2` | | 215,040 | 140023 | 140024 | dark |
| 143187 | | section | `OBJ3` | | 94,208 | — | 147472 | live, lead 4,285 |
| 147089 | | section | `OBJ5` | | 112,640 | — | 151207 | live, lead 4,118 |
| 150524 | | section | `OBJ7` | | 102,400 | — | 153431 | live, lead 2,907 |
| 153399 | | section | `OBJ6` | | 61,440 | — | 156776 | live, lead 3,377 |
| 161142 | ending | stage | `ENDING`, `MENU` | | 165,888 | 161143 | 162991 | dark |

Other phases, from the other routes:

- **Two-player start** (`2p-*`, tick 1626): player 2's state drops below
  `$36` one tick after Stage 1 is set up. If player 2's character was
  copied from select, there is no read. Otherwise the read (`P_SKATE`,
  81,920 B) runs in the same dark window, with the first read 1 tick later.
- **Duel** (`duel-stage-04`): both slots are copied at 1986. `STG1` loads
  at 1986, then `STG3` at 1989 once the option reaches `$FC44`, both while
  the display is off.
- **Game over** (`continue-gameover`, 20565): `MENU`, display off.
- **Attract demo** (`attract-idle`, 5193): `COMMON`, `STG1`, `OBJ1` while
  the display is off. The demo writes the players' kinds 3 ticks after its
  mode. A hook at the mode change would read `P_MAX` (kind 0) for nothing
  (157,696 B in this replay). The hook must run after the demo set-up
  writes the kinds (`$0060D6`). (`M2.3-load` ran it at the mode change, and
  the game halted there: [m2.3-demo-halt.md](m2.3-demo-halt.md), 2026-12-31.)
- **Mid-stage join** (`p2-join`): player 2 presses Start at 2161, and the
  picker opens on Blaze, already in slot 2. The cursor moves to Skate at
  2273, and the first Skate art read is at 2340: **67 ticks**, all in live
  play.

### Speculative loads

Over the twelve routes, 29 loads are never read: 3,246,080 B. Most are
the select row (the two characters nobody picks) and object packs of the
next section on routes that end first. These loads run in dark windows,
so they cost load time, not frames.

## `sat_pak` contract (frozen for `M2.3-load`)

Defects in today's `src/common/sat_pak.c` (D-120, `A06`):
`DIR_ENTRIES 48` silently truncates a directory past 46 files. The single
cached subdirectory (`s_dir_name[16]`) is evicted by every lookup in
another directory. The next lookup back pays a synchronous
`cdfs_filelist_read` (~9 frames) and stops the CD stream.

Contract:

1. **`sat_pak_init()` reads every directory once, at boot.** It reads the
   root (up to 64 entries), then each subdirectory listed in the root. It
   uses one temporary `cdfs_filelist_t` of 192 entries (6,144 B at Yaul's
   32-byte `cdfs_filelist_entry_t`), placed in the Low WRAM scratch
   (`SAT_LOW_SCRATCH_ADDR`, 36 KiB). The listings are compacted into a
   static table:
   - `sat_pak_file_t { char name[12]; uint32_t fad; uint32_t size; }`
     (20 B), `SAT_PAK_MAX_FILES 384`: 7,680 B of `.bss`;
   - `sat_pak_dir_t { char name[12]; uint16_t first, count; }`,
     `SAT_PAK_MAX_DIRS 8`.

   **≥ 128 files per directory**: 192 per directory, 384 in all. A listing
   that fills its 192-entry buffer is treated as possibly truncated, and
   init fails. Truncation is never silent.
2. **`sat_pak_find(path)` only searches the table.** After `sat_pak_init()`
   returns, no `cdfs_*` call is made, so there are **0 runtime directory
   reads** and no eviction. A directory's files are kept in ISO order
   (sorted), so a binary search works. Today's call
   `sat_pak_find("AUDIO/S2_00.ADP")` in `sor2_sat_main.c:654-658`, which
   pre-warms the cache, goes away.
3. **The manifest checks the table.** At init, every path in
   `MANIFEST.BIN`'s extension (`sat_manifest.h`, `path[24]`, size) must be
   found with the same size. Otherwise init fails, and the fault screen
   names the file. The manifest cannot hold FADs, because it is written
   before the ISO is mastered.
4. **`sat_pak_read(fad, size, dst)` stays synchronous.** It may be called
   directly only while no BGM stream is playing. Otherwise it goes through
   the arbiter below.
5. **Test:** a host test that feeds `sat_pak_init` a fake 130-file
   directory through a `cdfs` shim, plus one disc image with 130 dummy
   files in `AUDIO/`. `cdfs_filelist_read` on a directory longer than one
   sector (about 40 records a sector) is not verified here (known unknown
   below).

## CD arbitration (`sat_pak` ↔ `sat_audio`)

The CD block has one head. The BGM stream (`sat_audio.c`) plays with
`cd_block_cmd_disk_play` from the `.ADP`'s body. Each frame it moves up to
8 sectors into the 64-sector Low WRAM ring, and then into the 64 KiB
Sound RAM FIFO.

**States.** `IDLE` (no stream, no read) → `STREAM` (`disk_play` running) →
`PACK` (stream stopped at a saved sector, pack sectors read) → `RESUME`
(`disk_play` from the saved sector; back to `STREAM` once the ring holds
8 sectors).

- **Dark-window load** (`sat_cd_load_sync(list)`): runs at the start of
  the first tick whose committed picture is dark. In every replayed case
  that tick comes before the first read (gap ≥ 1 tick, 188 of 188 loads).
  If no stream plays, it reads straight. If a stream plays, it uses the
  live-read rules below, busy-waiting with the ring → FIFO feed called
  each VBlank. A BGM start requested during a dark-window load waits until
  the load ends.
- **Live read** (`sat_cd_request(loc, dst)`, at most one in flight; object
  packs and the join picker): the read starts only when (a) the ring holds
  ≥ 48 sectors and the FIFO ≥ 48 KiB (4.608 s buffered), and (b) the
  stream's loop end is more than 3 s of samples away, so a rejoin seek
  never falls inside a pack read. Then: `selector_reset`, save the
  stream's next sector, read the pack in chunks of up to 8 sectors a
  frame. If ring + FIFO fall below 64,000 B (2.0 s), the read pauses: the
  arbiter seeks back to the stream until the ring is refilled, then goes
  on. A slow seek therefore delays the pack, never the music.
- **Priority:** a dark-window load before a live read; a live read
  before the stream's refill only while condition (a) holds.

**Margin arithmetic** (2× CD = 150 sectors/s = 307,200 B/s; stream
32,000 B/s; seek allowance 1.0 s each way, an Estimate):

| Read | Bytes | Transfer | + 2 seeks | Buffered at start | Left at end |
| --- | ---: | ---: | ---: | ---: | ---: |
| `OBJ5` (largest live object load) | 112,640 | 0.367 s | 2.367 s | 4.608 s | 2.241 s |
| `P_MAX` (largest player pack; join) | 157,696 | 0.513 s | 2.513 s | 4.608 s | **2.095 s** |
| same, buffers full | 157,696 | 0.513 s | 2.513 s | 6.144 s | 3.631 s |

The margin stays ≥ 2 s for seeks up to 1.047 s each. The stream starves
only above 2.05 s a seek, and the 2.0 s floor rule pauses the read before
that. The plan's "Stage 8 `208.4 KiB` section swap" never happens. The
window loads the next section's objects one pack at a time, so the
largest live load is 112,640 B (`OBJ5`). The earliest one is read 2,182
ticks after its trigger.

**Mid-stage join (the one live player load).** The picker's cursor kind
is in `$F00C` while player 2's state is `$34`. The loader requests the
cursor's pack on each move and cancels the previous request. On this
script, 67 ticks (1.117 s) pass between the last move and the first read.
`P_SKATE` makes it if each seek takes ≤ 0.425 s, and `P_MAX` if ≤ 0.30 s.
A player who confirms at once could see a stall of one seek plus the
transfer: 1.27 s (`P_SKATE`) to 1.51 s (`P_MAX`) at the 1 s allowance. M2.3-load must measure it (test below).
The music is safe either way.

## 4 MiB cart cache (optional, `extram_mb == 4`)

`0x02400000`–`0x025FCFFF` holds the 22 packs in whole sectors (2,084,864 B
= 2,036 KiB, matching `pack_sor2.py`'s check). The cache table is one
sector at `0x025FD000`: name, offset, size and CRC-32 per pack.
`0x025FD800`–`0x027FFFFF` (2,107,392 B) is free. The cart is filled at
boot: 1,018 sectors, 6.79 s of transfer at 2×. Every load above then
becomes a copy, with no live CD reads besides the stream. Without the
cart, or if its probe or a CRC fails, the CD path runs unchanged.

| Pack | Address | Bytes | Pack | Address | Bytes |
| --- | --- | ---: | --- | --- | ---: |
| `MENU` | `0x02400000` | 92,160 | `STG7` | `0x02537800` | 86,016 |
| `P_AXEL` | `0x02416800` | 126,976 | `STG8` | `0x0254C800` | 69,632 |
| `P_BLAZE` | `0x02435800` | 122,880 | `OBJ1` | `0x0255D800` | 63,488 |
| `P_MAX` | `0x02453800` | 157,696 | `OBJ2` | `0x0256D000` | 69,632 |
| `P_SKATE` | `0x0247A000` | 81,920 | `OBJ3` | `0x0257E000` | 94,208 |
| `COMMON` | `0x0248E000` | 131,072 | `OBJ4` | `0x02595000` | 75,776 |
| `STG1` | `0x024AE000` | 155,648 | `OBJ5` | `0x025A7800` | 112,640 |
| `STG2` | `0x024D4000` | 77,824 | `OBJ6` | `0x025C3000` | 61,440 |
| `STG3` | `0x024E7000` | 133,120 | `OBJ7` | `0x025D2000` | 102,400 |
| `STG4` | `0x02507800` | 77,824 | `ENDING` | `0x025EB000` | 73,728 |
| `STG5` | `0x0251A800` | 57,344 | (table) | `0x025FD000` | 2,048 |
| `STG6` | `0x02528800` | 61,440 | | | |

## Transfer times added at transitions (2× CD, transfer only)

These dark-window loads hold a black frame on the stock Saturn, where the
Genesis showed none. Select entry: 489,472 B, 1.59 s. Stage 1: 350,208 B,
1.14 s. Duel: up to 288,768 B, 0.94 s. Other stages: 77,824–215,040 B,
0.25–0.70 s. Ending: 165,888 B, 0.54 s. Each file adds a seek. Mastering
the four `P_*.PAK` files next to each other on the disc makes select entry
one seek.

## Recommendations for `M2.3-load` (not done here)

1. Move stream `$1BBE80` from `STG1.PAK` to `MENU.PAK` (`sor2_layout.py`'s
   context rule). Duel then holds `MENU` + `STG<n>`, at most 247,808 B.
2. Optionally, enumerate select's animation statically and put the four
   characters' select art in `MENU.PAK`. Select entry then needs no
   player pack read (saving 489,472 B and 1.6 s). The rule above stays
   the fallback until that set is shown complete.
3. Call the residency hook once per tick after the VBlank commit, from
   RAM state, as `sor2_residency_tick()`: dark committed picture → sync
   load; live → `sat_cd_request`. Every pack lookup checks residency.
   A miss forces a sync load, is counted in a probe counter, and stops
   only if the pack does not exist (post-init fault screen, `A15`).
4. **CD-timed test to pass before closing `M2.3-load`** (muted Mednafen
   `-sound.volume 0`, quiet profile, `-ss.cart none`, then the console):
   `p2-join` with the confirm moved to 1 tick after the cursor's move to
   Max, while Stage 1's BGM streams. Record ring + FIFO bytes per frame,
   the seek times and the stall ticks. Pass: 0 starves, ring + FIFO never
   below 64,000 B, and the stall recorded against the 1.51 s bound.

## Not reached at this tier

Seek times on any CD or Satiator; `cdfs_filelist_read` on a directory
longer than one sector; Japanese/European editions (routes are USA);
select animation frames no route reached; the hooks' code placement (the
replay checks states per tick, not code order inside a tick, except that
LZ and DMA events carry their own stage and section).
