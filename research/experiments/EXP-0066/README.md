# EXP-0066 — Room in High WRAM: cold translated code in Low WRAM

2026-11-28, parent revision `8091193`. Plan item B1 of the
[speed and quality plan](../../../docs/superpowers/specs/2026-11-28-sor2-speed-and-quality-plan.md).

- **Host** Apple M4 Pro, macOS 26.7.3, Apple clang 21.0.0, Python 3.13.13
  (`./invenv.sh`)
- **Saturn SDK** Yaul image `ijacquez/yaul@sha256:68f7dc6f…9e9104` (GCC
  11.2.0 `sh2eb-elf`, `-flto`, `--gc-sections`, linker script
  `ldscripts/yaul.x`)
- **Emulator** Mednafen 1.32.1, quiet profile, NA NTSC, `-ss.cart extram4
  -ss.dbg_cem full`, master only (`PORT_SSHOFF=1`), `FAST=1 FAST_DIV=2`
  (no sound captured)
- **Inputs** `streets-of-rage-2-usa.md` (SHA-256 `4a314edb…b1369b1`),
  `streets-of-rage-world.gen` (`dd44f120…ada95c0`); the EXP-0062 routes
  `brawl`, `air`, `grapple` prepared as in EXP-0064 (host work RAM trace
  SHA-256 `451830f0…`, `84e497bc…`, `32843080…`, the same as EXP-0064's),
  and the default 9,000-frame route

## Layout before (Confirmed, build output and symbols)

Read from `saturn/port/build.sh`, `saturn/port/Makefile`, Yaul's
`post.common.mk` and `yaul.x`, the generated `aot_gen.c` and `nm -S` of the
parent's `brawl` route image (byte-identical to EXP-0064's console image,
BIN `db446cd5…`).

- `build.sh` runs `tools.m68k.aot_recomp` with the profile
  (`sor2_aot_profile_natives.txt` for `NATIVES=1`), the budget
  (`--max-insns`, 6,000; the first game's exact timing 5,850) and the
  native list. Blocks are discovered from the profile's entries hottest
  first (the weight is the instructions run from each entry), then their
  successors, until the budget is spent.
- `build_regions` groups the blocks into region functions (`rgn_N`, at most
  400 instructions each) by breadth-first growth along successor edges from
  the hottest block not yet placed, so a hot region also pulls in the cold
  blocks next to it. Every region is a `static` C function in one
  translation unit, `aot_gen.c`; nothing calls one region from another.
- Dispatch is by table: `k_page_dir` and `k_pages` (256-byte pages of the
  cartridge, one block index per even address), `k_blk_rgn` and
  `k_blk_lab` (region and label of each block), `k_regions` (the function
  pointers). `m68k_aot_run` loops: look up the PC, call the region, which
  jumps to the block's label; a dynamic exit to a block of the same region
  stays in it (`goto next`), any other returns.
- Natives (`src/native/sor2/*.c`) are ordinary functions linked with
  everything else. Everything goes into Yaul's `.text`, `.rodata`, `.data`
  and `.bss` from `0x06004000`; the build fails if High WRAM ends above
  `0x060F8000`.

Where the `brawl` image's High WRAM goes (`nm -S`, LTO names folded):

| Part | Bytes | Share |
| --- | ---: | ---: |
| Translated regions (394 functions, 6,000 instructions) | 501,062 | 52% |
| Dispatch tables (`k_pages` 54 KiB, `k_blk_*`, `k_regions`) | 83,164 | 9% |
| Natives | 85,600 | 9% |
| Other code (interpreter, video, sound, SDK) | 137,332 | 14% |
| Other read-only data | 27,413 | 3% |
| `.bss` | 165,747 | 17% |

Translated code costs about 84 bytes of SH-2 code per 68000 instruction in
transfer timing. High WRAM ended at `0x060F6A70` (5.5 KiB below the limit).

Of the profile's weight (`tools/m68k/aot_recomp` block order, 9,000-
instruction translation): 90% is in the first 673 instructions, 99% in
2,466, 99.9% in 4,583, 99.99% in 6,669, and all of it in 7,749. The budget
of 6,000 left less than 0.05% of the profile's weight, and everything the
profile's routes never reached, to the interpreter.

## Hypothesis

Moving the regions that the profile weighs least into Low WRAM frees most
of the translated code's High WRAM and lets the budget cover the whole
profile; the hot loop stays as fast, since only rarely run code moves.
Predicted: High WRAM end well below `0x060F0000`; per-window step +
conversion ticks within a few ticks of EXP-0064's at the same budget, and
lower at a larger budget (less interpreted code).

## Change

- `tools/m68k/aot_recomp.py`: `--hot-insns N` (`generate_aot_c(hot_insns=)`).
  Blocks starting within the first N translated instructions, in block
  order (hottest first), are hot; the rest are cold. `build_regions` grows
  a region only into blocks of its own kind, so every region is wholly hot
  or cold. Cold region functions are marked `AOT_COLD` (section
  `.aot_cold`, `noinline, noclone`) and their exact-timing offset tables
  `AOT_COLD_DATA` (`.aot_cold_data`); both are empty unless
  `AOT_COLD_SPLIT` is defined, so host builds, and the output without the
  option, are unchanged (byte-identical `aot_gen.c`, checked). The
  source's CRC-32 goes into `aot_cold_tag` and into `.aot_cold_head` and
  `.aot_cold_tail`.
- `saturn/port/aot_cold.x`: a second `SECTIONS` after Yaul's `yaul.x` on
  the link line (`INSERT AFTER` fails there: ld reports the target section
  not found), placing `.aot_cold` at `__aot_cold_addr` with the head tag
  first and the tail tag last, padded to whole CD sectors, and asserting
  its end against `__aot_cold_limit`.
- `saturn/port/Makefile`: with `AOT_COLD_ADDR` set, defines
  `AOT_COLD_SPLIT`, links with the script, removes `.aot_cold` from the
  program binary (`objcopy -R`) and writes it to `cd/COLD.BIN` before the
  ISO is made.
- `saturn/port/main.c` (outside `bench_report`): `load_aot_cold` reads
  `COLD.BIN` to its address after the cartridge image (the second game
  stages that through `0x00280000`), purges the cache and checks the size
  and both tags; a mismatch halts on a yellow screen. Static asserts keep
  the area clear of the guest VRAM copy, the video mirror, the cartridge
  image (first game), the per-frame records and card text, and the
  sampler's histogram.
- `saturn/port/build.sh`: `AOT_SPLIT` (default 1; 0 is the old layout with
  a 6,000 budget), `AOT_HOT_INSNS`, the area per game, and a printout of the
  Low WRAM range and how many regions are in each memory.
  - Second game: budget **9,000**, **3,000** hot, cold code at
    `0x00280000`–`0x00300000` (512 KiB; free once the cartridge is in the
    RAM cartridge).
  - First game: budget 6,000 in every timing again, 5,500 hot, cold code at
    `0x00228000`–`0x00240000` (96 KiB, between the sampler's histogram and
    the card text; the cartridge image stays at `0x00280000`). 5,000 hot
    overflowed it in exact timing (999 cold instructions).
  - Review at merge: the sampler's region totals (`BENCH_SAMPLE`) sit at
    `0x00228000`–`0x00228800`, which the first game's cold code overlapped,
    and the build's check covered only the histogram. The first game's cold
    code now starts at `0x00229000` (92 KiB; it uses 47.7 KiB), and the
    check covers the whole sampler area (`SAMPLER_LOW_END`).
  - Also at merge: `BENCH_SAMPLE` images no longer linked, because the
    split doubles the translated regions and the first game's sampler map
    had 561 entries for a 512-entry table. The sampler counts only High
    WRAM (samples elsewhere are "other"), so `tools/saturn/sample_map.py`
    now leaves symbols outside 0x06004000–0x06100000 out of the map. Both
    games' sampler images build (first game exact, High WRAM end
    `0x060EE970`; second game `brawl`, `0x060BD440`).
  - Merged on top of EXP-0065 (the sound queue fix) and checked again in
    Mednafen: `brawl` passes all 2,118 checks with `WRAM 09530CF6`,
    `VDP2 MAPS 71299693`, `VFIN 0FE16BAD`, `QUEUE WAIT 0 DROP 0`, step +
    conversion 3,175/3,445/3,381/3,197/3,388/3,198/3,320 ticks a frame
    after boot; the first game's exact image passes `CHECKS 192 ALL OK`
    with its cold code at `0x00229000`; free play builds (High WRAM end
    `0x060B7BF0`); pytest 284 passed.
- `tools/saturn/sor2_bench_check.sh`: its comment no longer says the budget
  must match the image's (see the parity results below).

Every cold region was checked to link in Low WRAM (340 of 340 in the first
split image; `nm`), and nothing else but the tags. The cartridge's spare
2 MiB was not tried: Low WRAM held everything.

## Results

All Saturn runs: **Saturn emulator**, Mednafen 1.32.1 full cache, as above.
Ticks are FRT/128 step + conversion per frame, as the report shows them.

### Baseline reproduced (Confirmed)

The parent's `brawl` image built in this worktree is byte-identical to
EXP-0064's console image (BIN `db446cd5…`) and gave EXP-0064's figures
exactly (3,257 / 3,717 / 3,487 / 3,317 / 3,545 / 3,456 / 3,376). An
`AOT_SPLIT=0` default-route image gave EXP-0064's default figures exactly
(2,338 / 3,211 / 2,666 / 2,271 / 2,764 / 2,988).

### Same budget, split only (6,000 instructions, 4,000 hot)

Every route passed all checks with EXP-0064's final work RAM and maps.
High WRAM end `brawl` `0x060F6A70` → `0x060CDC40` (167 KiB freed); cold
code 178 KiB (2,000 instructions, 340 regions; 91 bytes an instruction,
in smaller regions). The hot loop got faster, not slower:

| `brawl` frames | EXP-0064 | split |
| ---: | ---: | ---: |
| 1,440 | 3,257 | 3,233 |
| 1,920 | 3,717 | 3,660 |
| 1,380 | 3,487 | 3,461 |
| 5,340 | 3,317 | 3,290 |
| 2,220 | 3,545 | 3,503 |
| 4,380 | 3,456 | 3,416 |
| 2,640 | 3,376 | 3,371 |

`grapple` 3,202 / 3,670 / 3,535 / 3,350 / 3,336 / 3,513 / 3,229 (EXP-0064
3,216 / 3,717 / 3,563 / 3,360 / 3,366 / 3,550 / 3,225); default 2,350 /
3,192 / 2,641 / 2,246 / 2,738 / 2,959; `air` windows 2–6 3,601 / 3,435 /
3,191 / 3,510 / 3,673 (EXP-0064 3,657 / 3,473 / 3,202 / 3,553 / 3,724).
**Likely:** the hot regions no longer carry the cold blocks next to them,
so the hot code is denser in the instruction cache, and no code in these
windows runs often enough from Low WRAM to cost more than that saves.

### Larger budgets and the hot size (`brawl`)

| frames | EXP-0064 | 6,000/4,000 | 9,000/4,000 | 10,000/4,000 | 9,000/3,000 | 9,000/2,600 |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 1,860 (boot) | 2,217 | 2,239 | 2,246 | 2,253 | 2,251 | 2,269 |
| 1,440 | 3,257 | 3,233 | 3,192 | 3,184 | 3,163 | 3,160 |
| 1,920 | 3,717 | 3,660 | 3,459 | 3,447 | 3,428 | 3,427 |
| 1,380 | 3,487 | 3,461 | 3,392 | 3,383 | 3,365 | 3,367 |
| 5,340 | 3,317 | 3,290 | 3,204 | 3,198 | 3,180 | 3,176 |
| 2,220 | 3,545 | 3,503 | 3,396 | 3,383 | 3,375 | 3,383 |
| 4,380 | 3,456 | 3,416 | 3,211 | 3,204 | 3,183 | 3,186 |
| 2,640 | 3,376 | 3,371 | 3,332 | 3,327 | 3,308 | 3,312 |
| High WRAM end | `0x060F6A70` | `0x060CDC40` | `0x060D0440` | `0x060D13F0` | `0x060BC440` | `0x060B3440` |
| cold code | | 178 KiB | 394 KiB | 466 KiB | 474 KiB | 506 KiB |

(budget/hot instructions; all passed every check with the same final work
RAM, maps and `VFIN 0FE16BAD`.)

- The budget is what pays: 6,000 → 9,000 (all of the profile, 7,749, plus
  1,251 instructions found from it) cuts 39–205 ticks a window, most where
  the bot's play leaves the profile's routes (windows 2 and 6). 10,000
  adds 5–13 more.
- Fewer hot instructions did not cost: 4,000 → 3,000 hot saved another
  9–29 ticks, and 2,600 was the same as 3,000 within 8. Mednafen charges 56
  cycles a Low WRAM line against 7 in High WRAM (EXP-0035), so the code
  moved runs too rarely to show. 3,000 hot keeps 38 KiB of the 512 KiB
  area free; a 10,000 budget would need about 3,600 hot to fit.
- The boot window, which runs once-only code, is 22–52 ticks slower.

Kept: **9,000 / 3,000**.

### Kept configuration on every route (Confirmed)

All passed every check (`ALL OK`, `TILES BAD 0`, `CACHE BAD 0`, `LATE 0`,
`WAIT 0`, `SPILL 0`) with EXP-0064's final work RAM and maps: `brawl`
`09530CF6`/`71299693` (`CHECKS 2118`), `air` `555C0CCF`/`3BA211DE`
(2382), `grapple` `DDD6DE92`/`FE533B8D` (1866), default
`E464F3F1`/`9C7EB20B` (900). `VFIN`: `0FE16BAD`, `F9568030`, `93D49113`,
`7B6CAB4D` (the default route's equals the `AOT_SPLIT=0` image's).

Ticks and speed (frames / refreshes), EXP-0064 → EXP-0066:

| `brawl` frames | ticks | speed |
| ---: | --- | --- |
| 1,440 | 3,257 → 3,163 | 96.8% → 97.2% |
| 1,920 | 3,717 → 3,428 | 88.8% → 95.5% |
| 1,380 | 3,487 → 3,365 | 94.3% → 96.4% |
| 5,340 | 3,317 → 3,180 | 97.8% → 99.1% |
| 2,220 | 3,545 → 3,375 | 92.3% → 96.0% |
| 4,380 | 3,456 → 3,183 | 92.8% → 97.2% |
| 2,640 | 3,376 → 3,308 | 89.0% → 90.5% |

| `air` frames | ticks | speed |
| ---: | --- | --- |
| 3,540 | 3,657 → 3,346 | 90.0% → 96.0% |
| 1,800 | 3,473 → 3,272 | 94.1% → 98.2% |
| 6,780 | 3,202 → 3,118 | 98.0% → 98.8% |
| 3,060 | 3,553 → 3,299 | 89.4% → 94.6% |
| 3,240 | 3,724 → 3,335 | 88.9% → 96.8% |
| 3,480 | 3,362 → 3,307 | 92.1% → 93.0% |
| 60 | 1,498 → 1,485 | 100% → 100% |

| `grapple` frames | ticks | speed |
| ---: | --- | --- |
| 1,260 | 3,216 → 3,140 | 98.7% → 98.7% |
| 1,740 | 3,717 → 3,386 | 90.1% → 96.9% |
| 1,560 | 3,563 → 3,353 | 94.0% → 97.1% |
| 3,600 | 3,360 → 3,255 | 96.7% → 97.9% |
| 2,880 | 3,366 → 3,186 | 93.7% → 97.6% |
| 2,880 | 3,550 → 3,256 | 90.5% → 96.9% |
| 2,880 | 3,225 → 3,166 | 92.4% → 93.5% |

Default route: 2,338 / 3,211 / 2,666 / 2,271 / 2,764 / 2,988 → 2,365 /
3,202 / 2,642 / 2,255 / 2,742 / 2,970 (boot window +27; refreshes 2,661 /
610 / 2,991 / 600 / 1,800 / 600).

Every bot window now averages under the 3,507-tick budget. The windows
still below 95% speed are the boss windows (`brawl` 7, `air` 6,
`grapple` 7) and `air` 4, where single frames reach 14,000–24,000 ticks
(the `MAX` column).

High WRAM ends, `AOT_SPLIT=0` (the parent's layout and budget) →
EXP-0066 (limit `0x060F8000`):

| Image | before | after | freed | left below the limit |
| --- | --- | --- | ---: | ---: |
| `brawl` route | `0x060F6A70` | `0x060BC440` | 233.5 KiB | 239 KiB |
| `air` route | `0x060F6A70` | `0x060BCC40` | 231.5 KiB | 237 KiB |
| `grapple` route | `0x060F6270` | `0x060BBC40` | 233.5 KiB | 241 KiB |
| default route | `0x060F4270` | `0x060B9C40` | 233.5 KiB | 249 KiB |
| free play | `0x060F2270` | `0x060B7BF0` | 233.6 KiB | 257 KiB |
| SoR1 exact (6,000) | `0x060F9800` (overflow; 5,850 gave `0x060F6270`) | `0x060ED950` | 47.7 KiB | 42 KiB |
| SoR1 bulk | `0x060C9850` | `0x060C1970` | 31.7 KiB | 218 KiB |
| SoR1 transfer | `0x060C4A70` | `0x060BD230` | 30.1 KiB | 235 KiB |

The second game's "after" holds 9,000 translated instructions against
6,000 before. The first game's bulk and transfer images already fitted at
6,000 (only exact had overflowed, contrary to the parent's `build.sh`
comment); all three now leave room.

### Free play and the first game (Confirmed)

- Free play (`GAME=sor2 TIMING=transfer PORT_SSHOFF=1 NATIVES=1`, BIN
  `d6fffd3e…`): boots and plays the opening ("THE CITY THAT HAD BEEN
  PLAGUED" at 45 s, the next screen at 60 s).
- The first game's route benchmark (`PORT_BENCH=1 BENCH_PACED=1
  BENCH_CHECK=1`) at 6,000 / 5,500 hot, Mednafen full cache: exact, bulk
  and transfer all `CHECKS 192 ALL OK`, `WRAM B1484E6F DONE`, `TILES BAD
  0`, `CACHE BAD 0`, with the tables made at 6,000. Cold code 56 KiB
  (exact), 40 KiB (bulk), 34 KiB (transfer): 500 instructions, 113 regions.

### Host gates (Confirmed, Host)

- `./invenv.sh python -m pytest -q`: 283 passed (278 and five new: the split
  matches the interpreter in bulk and transfer, and with region gotos and
  segments in exact timing; regions are wholly hot or cold; the CLI).
- `NATIVES=1 AOT_MAX_INSNS=9000 tools/mdrt/sor2_parity.sh`: transfer and
  bulk `PARITY OK`; exact `PARITY OK` and `NATIVE PARITY OK` (36 excused
  frames, 5 settling, as in EXP-0063). The 3,000 newly translated
  instructions end every run as the interpreter does, so the route check
  tables made at 6,000 hold at 9,000 (as the Saturn runs above show).

## Console image

`build/hardware-sor2-ce17b24/SOR2-S1-BRAWL-B1` (the `brawl` route
benchmark at the kept configuration, code revision `ce17b24`; `GAME=sor2
PORT_BENCH=1 BENCH_PACED=1 BENCH_CHECK=1 TIMING=transfer PORT_SSHOFF=1
NATIVES=1`, route and checks from `sor2_route_prep … --ends
1860,3300,5220,6600,11940,14160,18540,21180`): BIN SHA-256
`b003b29cfdea6f0e83f1ffcbbc8f3e654bd1d0d101639facf18cffd49bd02cf4` (CUE
`f41d5b86…`), the same BIN as the Mednafen run above. Needs the 4 MiB
extended RAM cartridge. A yellow screen at boot means `COLD.BIN` did not
load or check.

Expected on the report: `21180 FRAMES`, `INSNS 118256233 CYC 2711060901`,
`WRAM 09530CF6 DONE`, `VDP2 MAPS 71299693`, `TILES BAD 0`, `VFIN
0FE16BAD`, `CACHE BAD 0`, `CHECKS 2118`, `ALL OK`; `WAIT 0 LATE 0 SPILL 0`.

How it checks the console's cost of Low WRAM code: in EXP-0064 the
console's whole frame was 1.017–1.020 times Mednafen's in windows 2–7
(the boss window aside, where the sound queue stalled). Mednafen's figures
for this image:

| frames | Mednafen step | conv | total | ×1.02 | EXP-0064 console total |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 1,860 (boot) | 2,178 | 73 | 2,251 | | 2,251 |
| 1,440 | 2,953 | 210 | 3,163 | 3,226 | 3,317 |
| 1,920 | 3,157 | 271 | 3,428 | 3,497 | 3,790 |
| 1,380 | 3,102 | 263 | 3,365 | 3,432 | 3,551 |
| 5,340 | 2,971 | 209 | 3,180 | 3,244 | 3,379 |
| 2,220 | 3,146 | 229 | 3,375 | 3,443 | 3,607 |
| 4,380 | 2,985 | 198 | 3,183 | 3,247 | 3,520 |
| 2,640 | 3,092 | 216 | 3,308 | 3,374 | 5,568 |

If the console charges Low WRAM fetches as Mednafen does, its totals come
out near the ×1.02 column. A larger ratio than EXP-0064's in the same
windows is the console's extra cost for the Low WRAM code; the boot window
runs the most of it (EXP-0064's console boot window was 2,251 against
Mednafen's 2,217). The `HW-COST` image's `CODE LO` and `CODE LO CT` rows
measure the fetch cost directly; its console column in
[EXP-0035's hwcost.md](../EXP-0035/hwcost.md) is still empty, so it has
not been run on the console. Its BIN (`3b77bac1…`, rebuilt unchanged) is
beside this image in `build/hardware-sor2-ce17b24/HW-COST`. Both ran on the
console in the merged form; see "Console result".

## Console result (Confirmed, Console)

The image that went to the console is the merged one: EXP-0065's sound
fix plus this split with the review's sampler fixes, code revision
`1640842`, folder `SOR2-S1-BRAWL2` on the card. It is
`build/hardware-sor2-1640842/SOR2-S1-BRAWL` here, with BIN SHA-256
`48b6a99da26cac4cfa923a75f4f0339013346edb5d56c912f43ac335a709ce16`
(CUE `f41d5b86…`). It ran with the 4 MiB RAM cartridge from the Satiator
on 2026-11-28, and the photo is kept beside the image.

Every expected value matched:
- `21180 FRAMES`, `INSNS 118256233 CYC 2711060901`
- `WRAM 09530CF6 DONE`, `VDP2 MAPS 71299693`
- `TILES BAD 0  VFIN 0FE16BAD`
- `WAIT 0 LATE 0`, `SPILL 0`
- `QUEUE WAIT 0 DROP 0`, `RQ 321/321`, `CACHE 0`
- `REGION A0 CHECKS 2118 ALL OK`

There was no yellow screen, so `COLD.BIN` loaded and passed its check.
Other counters: `STACK 1712`, `CONV 19472 DISP 18700 XVB 902`,
`V1 BUSY 2620`, `TILE 254145/13137`, `MAP 59539/14/16`, `LINE UP 148
HO 131`, `SOUND 5351/2`, `CLK 00FC32A0`, `DAC JUMP +1433 -93 UNDER 211`.

Step + conversion ticks per frame, against the same BIN in Mednafen
(`local/merge66`) and against milestone 1 on the console (EXP-0064):

| frames | console step | conv | total | Mednafen total | console / Mednafen | milestone 1 total | refreshes (console / Mednafen) |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 1,860 (boot) | 2,222 | 78 | 2,300 | 2,260 | 1.018 | 2,251 | 2,131 / 2,122 |
| 1,440 | 3,021 | 215 | 3,236 | 3,175 | 1.019 | 3,317 | 1,494 / 1,482 |
| 1,920 | 3,237 | 274 | 3,511 | 3,445 | 1.019 | 3,790 | 2,046 / 2,018 |
| 1,380 | 3,174 | 266 | 3,440 | 3,381 | 1.017 | 3,551 | 1,457 / 1,437 |
| 5,340 | 3,045 | 214 | 3,259 | 3,197 | 1.019 | 3,379 | 5,431 / 5,400 |
| 2,220 | 3,216 | 233 | 3,449 | 3,388 | 1.018 | 3,607 | 2,353 / 2,320 |
| 4,380 | 3,056 | 201 | 3,257 | 3,198 | 1.018 | 3,520 | 4,542 / 4,511 |
| 2,640 | 3,162 | 227 | 3,389 | 3,320 | 1.021 | 5,568 | 2,967 / 2,923 |

- **The console pays no extra cost for Low WRAM code at this split.**
  The console/Mednafen ratio is 1.017–1.021, the same as milestone 1's
  1.017–1.020, which had all of its translated code in High WRAM. The
  boot window runs the most cold code, and its ratio is 1.018.
- Every window after boot is faster than milestone 1: 2.4–7.5% faster in
  the first six, and the last window drops from 5,568 to 3,389 ticks
  because the sound stall is gone. Window 2 is the only one whose mean
  is still over the 3,507-tick budget, by 4 ticks.
- The windows still overrun on some frames. The refresh counts give
  89.0–98.3% speed (frames ÷ refreshes), the lowest in the last window
  (2,640 frames in 2,967 refreshes). The longest frame there is 24,167
  ticks, in the stage's end, and Mednafen shows the same (24,146).
- `CLK 00FC32A0` is 250,208 samples (5.7 s) short of the clock's 2^31
  crossing. Because the route is now faster, it ends before the crossing
  and does not test EXP-0065's fix on the console (see EXP-0065).

## Remaining uncertainty

- `HW-COST` on the console (EXP-0035 `hwcost.md`) gives 8.01 cycles an
  instruction for Low WRAM code from cold lines, as Mednafen charges
  (8.00). Cold code costs that only when it misses the cache, so hotter
  code moved there would cost about 4× its High WRAM miss cost (1.93).
  Mednafen would show that too.
- Why fewer hot instructions run faster in Mednafen is inferred (denser
  hot code), not traced; EXP-0035 saw Mednafen figures move by up to 10%
  with addresses alone.
- The `air` route stalled on the sound request queue in one run of the
  6,000/4,000 image (`RQ 255/254`, last windows 24,735 ticks a frame; final
  work RAM and maps right), as the parent's did in EXP-0064; the kept
  image did not (`RQ 156/156`). Part D (EXP-0065).
- `VFIN` of the default route was `1B6CAB4D` in the 6,000/4,000 image and
  `7B6CAB4D` in the parent's layout and in the kept image, with the same
  work RAM and maps. The two digests differ by `0x60000000`, which is what
  one input bit 29 changed before the last multiply gives. Which frames
  pacing dropped differs between those runs (2,660 against 2,649 refreshes
  in the first window); the digest may depend on that history.
- The bot routes and the profile disagree: the 9,000 budget helps because
  the bot runs code the profile's routes did not. A profile built from the
  bot's play (B2) may want another split; the area has 38 KiB left, and
  `0x00210000`–`0x00270000` (384 KiB) is the next room in the second game.

## Reproduction

```sh
e=local/exp66
./invenv.sh python -m tools.saturn.sor2_route_prep research/experiments/EXP-0062/route-brawl.txt \
    $e/prep-brawl --ends 1860,3300,5220,6600,11940,14160,18540,21180
# air and grapple as in EXP-0064
GAME=sor2 PORT_BENCH=1 BENCH_PACED=1 BENCH_CHECK=1 TIMING=transfer PORT_SSHOFF=1 NATIVES=1 \
    BENCH_ROUTE_INC=$e/prep-brawl/route.inc BENCH_CHECK_INC=$e/prep-brawl/check.inc saturn/port/build.sh
# variants: AOT_MAX_INSNS=6000|9000|10000 AOT_HOT_INSNS=4000|3000|2600; AOT_SPLIT=0 the old layout
FAST=1 FAST_DIV=2 MEDNAFEN_ARGS='-ss.cart extram4 -ss.dbg_cem full' \
    tools/saturn/run_bench.sh BUILD $e/raw LABEL 460   # 520 for air, 260 for the default route
PORT_BENCH=1 BENCH_PACED=1 BENCH_CHECK=1 TIMING=exact saturn/port/build.sh   # and bulk, transfer
FAST=1 FAST_DIV=2 MEDNAFEN_ARGS='-ss.dbg_cem full' tools/saturn/run_bench.sh BUILD $e/raw LABEL 150
NATIVES=1 TIMING=exact AOT_MAX_INSNS=9000 tools/mdrt/sor2_parity.sh $e/parity   # and bulk, transfer
```
