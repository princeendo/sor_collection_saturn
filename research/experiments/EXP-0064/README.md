# EXP-0064 — Picture faults: nothing the VDPs are reading is written mid-screen

2026-11-28, parent revision `bc4771a`. Part C of the
[speed and quality plan](../../../docs/superpowers/specs/2026-11-28-sor2-speed-and-quality-plan.md).
On the console Axel's walking sprite is sometimes drawn with wrong tiles for
a moment, and small segments of horizontal lines are displaced; Mednafen
shows neither.

- **Host** Apple M4 Pro, macOS 26.7.3, Apple clang 21.0.0
  (clang-2100.3.34.2), Python 3.13.13 (`./invenv.sh`)
- **Saturn SDK** Yaul image `ijacquez/yaul@sha256:68f7dc6f…9e9104` (pinned in
  `saturn/port/build.sh`); `libyaul.a` objects `vdp_sync.o`,
  `vdp2_scrn_ls.o`, `vdp2_scrn.o` disassembled with its `sh2eb-elf-objdump`
- **Emulator** Mednafen 1.32.1, quiet profile, NA NTSC, `-ss.cart extram4
  -ss.dbg_cem full`, master only (`PORT_SSHOFF=1`), `FAST=1 FAST_DIV=2`
- **Input** `streets-of-rage-2-usa.md`, SHA-256 `4a314edb…b1369b1`; routes
  [`route-brawl.txt`](../EXP-0062/route-brawl.txt) (`64a399f8…`),
  [`route-air.txt`](../EXP-0062/route-air.txt) (`6ed00265…`),
  [`route-grapple.txt`](../EXP-0062/route-grapple.txt) (`114b6f3c…`), and
  the default 9,000-frame route; life held as in EXP-0062

## What the code and the SDK do (Confirmed, code reading and disassembly)

- `vdp1_sync_interval_set(0)` writes FBCR 0 and selects Yaul's "auto"
  mode, whose put handler writes PTMR 2: the VDP1 changes frame buffers and
  draws the whole command table again at **every** field, whatever the CPU
  does. `vdp1_sync_cmdt_put` starts the SCU DMA of the table at once (level
  0), not at a VBlank; `vdp1_sync_wait` only waits for the VBlank-out after
  the previous `vdp1_sync`. So a field that starts between the tile upload
  and the table's DMA draws the old table with the new pixels: the wrong
  tiles. A late frame, which starts converting anywhere, or a conversion
  long enough to cross a VBlank (1.3–1.6 times longer on the console) does
  exactly that.
- `vdp2_sync` only marks the register buffer; the VBlank-in handler first
  calls the program's callback, then DMAs the whole register buffer (scroll,
  map, line scroll table address, SCRCTL, display) to the VDP2. Everything
  the conversion wrote to VRAM and CRAM (tiles, maps, line scroll tables,
  colors, backdrop) took effect at once, mostly during the display, while
  the vertical scroll and NBG2's horizontal scroll waited for the VBlank:
  below the beam the line scroll table and the other scroll values
  disagreed for one field (the line segments), and maps, tiles and colors
  changed mid-screen.
- **Observed, Saturn emulator** (new counters, brawl route): 96% of
  conversions wrote during the display, 4.6% crossed a VBlank-in (902 of
  19,701: each such frame would have shown the old command table with new
  tiles), and at 8.4% of hand-overs the VDP1 was still drawing the previous
  table.

## Change

`saturn/port/saturn_video.c`:

1. **Two VDP1 tile stores** (`0x10000` and `0x20000` of VDP1 VRAM). Each
   frame's changed tiles, and the tiles that store still lacks from earlier
   frames, go into the store the current table does not use; the new table
   points at it (rebuilt, or its character addresses moved by 0x2000), and
   it is handed over as before. Before writing a store, the conversion
   waits until a VBlank has passed since the last hand-over or EDSR's CEF
   says the VDP1 has finished its field (that store was in the table before
   the last one). Tiles of the last frame are copied from the VBlank queue's
   buffer (High WRAM) rather than the guest VRAM (Low WRAM).
2. **VBlank queues**, written by `saturn_video_vblank_in` (called from
   `main.c`'s and `frame_timing.c`'s VBlank-in callbacks, before Yaul's
   register commit): changed map entries (192), VDP2 tile copies (64 tiles;
   more are written at once), colors (only changed entries are converted)
   and the backdrop. The queue and `vdp2_sync` are armed together with
   interrupts masked, so they land at the same VBlank as the scroll
   registers. A present that finds the last frame uncommitted waits for it
   (never happens with the pacing; counted as `LATE`).
3. **Maps**: changed entries are found against a mirror of the guest VRAM's
   map ranges in Low WRAM (`0x270000`, 64 KiB), so a column write converts
   32 entries instead of 32 chunks of 16. A change of layout or base, or
   more changes than the queue holds, converts everything into the **second
   map copy** (A0/A1 `+0x10000`/`+0x14000`), and the map registers switch to
   it at the commit (13 register words stored in Yaul's buffer).
4. **Horizontal scroll**: a uniform scroll (the mode the game uses) goes in
   SCXIN0/1 with line scroll off, committed with the vertical scroll; per-line
   or per-cell scroll goes into the line scroll table copy not shown
   (A0/A1 `+0x8000`/`+0x8400`), selected at the commit.
5. Cold code (`init`, full map rewrite, digests) compiled with `-Os`.

The VDP2 cycle pattern is unchanged (maps stay in A0/A1, tiles in B0/B1;
`tools/saturn/vdp2_budget.py` models slots, not addresses).

`saturn/port/main.c`: the benchmark report's video counts (four rows; the
SoR2 report merges INSNS/CYC, NOW/RQ/DQ, REGION/CHECKS and the failure rows
to stay within 27 of the 28 rows), and **VFIN**. `saturn/port/build.sh`:
the first game's translation budget is 5,850 instructions in exact timing
(below). `tools/saturn/sor2_route_prep.py` takes a route file and `--ends`;
`tools/saturn/sample_map.py` knows the new function names.

### Tradeoffs

- Maps double-buffered in full on every change (tried first: two copies
  kept up to date, line scroll tables in both) cost 86 conversion ticks a
  present against 47 before, because each change was converted twice. The
  queue plus mirror costs 49, and the second copy is used only for full
  rewrites.
- VDP2 tiles cannot be double-buffered: two 64 KiB sets fill a 128 KiB bank
  and the map entries would all have to move. They are queued instead.
- Queues in Low WRAM (measured) cost 5–17 conversion ticks a frame more;
  they stay in High WRAM. The change takes 9.1 KiB of High WRAM in the
  route images (5.5 KiB left in `brawl`), 9.1 KiB in free play (23.4 KiB
  left). The first game had only 2 KiB left, so its exact-timing budget is
  150 instructions smaller; its bulk and transfer check tables were made
  with 6,000 instructions and those images need new tables first.

### VFIN

`BENCH_VERIFY`'s per-frame digest is a sequence over every frame, and which
frames pacing drops differs between the console and Mednafen, so it is
comparable only in unpaced `BENCH_VERIFY` runs. Without `BENCH_VERIFY` the
report now shows **VFIN**: the digest of the last frame's output (command
list as if it used the first store, converted colors, shown maps and
scroll), which every run converts after the route. **Confirmed, Saturn
emulator:** the `brawl` image gives `0FE16BAD`, the same as the parent's
conversion code (old `saturn_video.c` with the new report), so the final
picture is unchanged. (An earlier draft read the copied command through a
`volatile uint32_t` pointer after a struct copy and gave other values; the
copy is now `memcpy`.)

## Results (Confirmed, Saturn emulator)

Every image passed all work RAM checks with the parent's final work RAM
(`09530CF6`, `555C0CCF`, `DDD6DE92`, `E464F3F1`) and the parent's
`VDP2 MAPS` (`71299693`, `3BA211DE`, `FE533B8D`, `9C7EB20B`), `TILES BAD 0`,
`CACHE BAD 0`, `LATE 0`, `WAIT 0`, `SPILL 0`.

Step + conversion ticks per frame and speed (frames / refreshes), parent
`bc4771a` → EXP-0064, windows after boot:

| `brawl` frames | parent | EXP-0064 | speed |
| ---: | ---: | ---: | --- |
| 1,440 | 3,223 | 3,257 | 97.0% → 96.8% |
| 1,920 | 3,689 | 3,717 | 89.3% → 88.8% |
| 1,380 | 3,459 | 3,487 | 94.8% → 94.3% |
| 5,340 | 3,269 | 3,317 | 98.4% → 97.8% |
| 2,220 | 3,496 | 3,545 | 93.5% → 92.3% |
| 4,380 | 3,427 | 3,456 | 93.3% → 92.8% |
| 2,640 | 3,338 | 3,376 | 89.8% → 89.0% |

| `air` frames | parent | EXP-0064 | speed |
| ---: | ---: | ---: | --- |
| 3,540 | 3,623 | 3,657 | 90.4% → 90.0% |
| 1,800 | 3,441 | 3,473 | 94.3% → 94.1% |
| 6,780 | 3,163 | 3,202 | 98.4% → 98.0% |
| 3,060 | 3,506 | 3,553 | 90.2% → 89.4% |
| 3,240 | 3,698 | 3,724 | 89.4% → 88.9% |
| 3,480 | 24,926 | 3,362 | 14.0% → 92.1% |
| 60 | 32,004 | 1,498 | 10.9% → 100% |

| `grapple` frames | parent | EXP-0064 | speed |
| ---: | ---: | ---: | --- |
| 1,260 | 3,189 | 3,216 | 98.8% → 98.7% |
| 1,740 | 3,702 | 3,717 | 90.4% → 90.1% |
| 1,560 | 3,538 | 3,563 | 94.7% → 94.0% |
| 3,600 | 3,323 | 3,360 | 97.1% → 96.7% |
| 2,880 | 3,325 | 3,366 | 94.2% → 93.7% |
| 2,880 | 3,535 | 3,550 | 90.7% → 90.5% |
| 2,880 | 3,191 | 3,225 | 93.1% → 92.4% |

Default route (windows 2,400/600/3,000/600/1,800/600): 2,319/3,234/2,641/
2,256/2,754/2,978 → 2,338/3,211/2,666/2,271/2,764/2,988 ticks; refreshes
2,648/613/2,994/600/1,800/600 → 2,649/610/2,993/600/1,800/600.

So in Mednafen the change costs 15–49 ticks a frame (0.4–1.4%; up to 1.2
points of speed) on the bot routes and nothing measurable on the default
route. Most of it is the second VDP1 write of each tile and the VBlank
commit (which falls in the step of late frames). The parent's `air`
windows 7–8 are not a video effect: that run's sound request queue had
stalled (`RQ 0E5/0E4` at the end, step 24,748 ticks a frame); this
image's did not (`RQ 156/156`), and EXP-0062 measured 3,032 there.
**Hypothesis** (not tested here): on the console, CPU writes to VDP2 VRAM
during the display get one access slot in eight per bank, so moving them
into the VBlank may make the console's conversion cheaper; the console run
measures it.

Counters (`CONV` conversions, `DISP` written during the display, `XVB`
crossed a VBlank, `V1 BUSY` VDP1 still drawing at the hand-over, `TILE`
staged/written at once, `MAP` staged entries/overflow frames/full
rewrites, `LINE UP/HO` mean VDP2 line at the conversion start and the
hand-over):

| Image | CONV | DISP | XVB | V1 BUSY | TILE | MAP | LINE UP/HO |
| --- | ---: | ---: | ---: | ---: | --- | --- | --- |
| `brawl` | 19,701 | 18,934 | 902 | 1,657 | 255,077/12,999 | 59,539/14/16 | 148/131 |
| `air` | 22,092 | 21,177 | 1,097 | 1,823 | 292,918/13,840 | 60,955/12/14 | 149/134 |
| `grapple` | 17,390 | 16,738 | 761 | 1,484 | 212,633/10,324 | 58,150/12/14 | 147/127 |
| default | 8,249 | 7,992 | 233 | 359 | 68,198/2,899 | 22,267/6/8 | 137/132 |

Free play (`GAME=sor2 TIMING=transfer PORT_SSHOFF=1 NATIVES=1`): High WRAM
end `0x060F2270` (limit `0x060F8000`; parent `0x060EFEF0`), boots to the
opening ("THE CITY THAT HAD BEEN PLAGUED…" at 45 s). The first game's
route benchmark (`PORT_BENCH=1 BENCH_PACED=1 BENCH_CHECK=1`, budget 5,850):
High WRAM end `0x060F6270` (with 6,000 it overflowed at `0x060F9800`;
parent `0x060F7800`), `CHECKS 192 ALL OK`, `TILES BAD 0`, `CACHE BAD 0`.

## Console image: first milestone

`build/hardware-sor2-<commit>/SOR2-S1-BRAWL` (the `brawl` route benchmark
above, `GAME=sor2 PORT_BENCH=1 BENCH_PACED=1 BENCH_CHECK=1 TIMING=transfer
PORT_SSHOFF=1 NATIVES=1`, route and checks from
`sor2_route_prep … --ends 1860,3300,5220,6600,11940,14160,18540,21180`):
MODE1/2352 BIN SHA-256
`db446cd52d78c5a76eb6dcc0db857da285b961e2ad0deb73143a4eee68dfeff0`, High
WRAM end `0x060F6A70`. Needs the 4 MiB extended RAM cartridge. Expected on
the report: `21180 FRAMES`, `INSNS 118256233 CYC 2711060901`,
`WRAM 09530CF6 DONE`, `VDP2 MAPS 71299693`, `TILES BAD 0`,
`VFIN 0FE16BAD`, `CACHE BAD 0`, `CHECKS 2118`, `ALL OK`. The timing rows
and the video counts are what the console run measures (Mednafen's are in
the tables above); `LATE`, `WAIT` and `SPILL` should be 0. Photograph the
report; watch Axel's walk and the street's horizontal lines.

## Remaining uncertainty

- The console symptoms are explained by the design facts above; that these
  changes remove them is not verified until the console run.
- The VDP1 frame change is taken to happen at VBlank-in; the store guard
  (a VBlank since the hand-over, or CEF) assumes no field's drawing runs
  into the next. A command table DMA landing while the VDP1 draws (`V1
  BUSY`, 8% in Mednafen) can still mix old and new sprite positions for a
  field, with correct pixels.
- 4–5% of tiles exceed the 64-tile queue and are written to the VDP2 at
  once, mid-screen as before (harmless for sprite tiles, which most are).
- The sound request queue can stall in Mednafen (parent `air`; also one
  intermediate image of this experiment, `RQ 1E4/321`); Part D.
- High WRAM: 9.1 KiB used; the first game's relaxed-timing tables need
  remaking at the smaller budget.

## Console milestone 1 (Confirmed, Console)

`SOR2-S1-BRAWL` (BIN `db446cd5…`) on the console with the 4 MiB RAM
cartridge, from the Satiator, 2026-11-28 (photo kept with the image under
`build/hardware-sor2-5a1c4e7/`). Every expected value matched: `21180
FRAMES`, `INSNS 118256233 CYC 2711060901`, `WRAM 09530CF6 DONE`, `VDP2 MAPS
71299693`, `TILES BAD 0`, `VFIN 0FE16BAD`, `CACHE BAD 0`, `CHECKS 2118 ALL
OK`, `WAIT 0 LATE 0 SPILL 0`. The player watched the whole route and saw
no garbled sprites and no line distortion. Counters: `CONV 19757 DISP
18999 XVB 983`, `V1 BUSY 2669`, `TILE 255416/12909`, `MAP 59340/15/17`,
`LINE UP 147 HO 130`.

Step + conversion ticks per frame, console against this image in
Mednafen:

| frames | console step | console conv | console total | Mednafen | console / Mednafen |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 1,860 (boot) | 2,173 | 78 | 2,251 | | |
| 1,440 | 3,100 | 217 | 3,317 | 3,257 | 1.018 |
| 1,920 | 3,510 | 280 | 3,790 | 3,717 | 1.020 |
| 1,380 | 3,278 | 273 | 3,551 | 3,487 | 1.018 |
| 5,340 | 3,161 | 218 | 3,379 | 3,317 | 1.019 |
| 2,220 | 3,371 | 236 | 3,607 | 3,545 | 1.017 |
| 4,380 | 3,315 | 205 | 3,520 | 3,456 | 1.019 |
| 2,640 | 5,341 | 227 | 5,568 | 3,376 | 1.649 |

- In the first six windows the console's whole frame is within 2% of
  Mednafen's. Earlier images converted 1.3–1.6 times slower on the
  console (EXP-0058, EXP-0059). **Likely:** writing the VDP2 in the VBlank
  removed that difference, so Mednafen now predicts the console's frame
  time, not only its step. Windows 2, 5 and 6 are over the 3,507-tick
  budget (about 89–93% speed): the slowdown the player saw.
- The last window (the boss and the stage end) is 65% slower than in
  Mednafen, with `RQ 2C7/2C6`: the sound CPU's register queue read
  position is one past the write position, so the queue is full. This is
  the stall Mednafen showed once on the parent `air` image (`RQ 0E5/0E4`,
  24,926 ticks a frame). **Likely:** the queue stalled after the boss was
  defeated, and each frame then waited for the sound CPU (`seq_room` in
  `src/audio/ym_scsp.c`). That is the "hang" the player saw before the
  report appeared. **Estimate:** at about 25,000 ticks a stalled frame,
  some 260 frames (about 30 seconds) stalled. The cause is open (Part D).

## Reproduction

```sh
e=local/exp64
./invenv.sh python -m tools.saturn.sor2_route_prep research/experiments/EXP-0062/route-brawl.txt \
    $e/prep-brawl --ends 1860,3300,5220,6600,11940,14160,18540,21180
./invenv.sh python -m tools.saturn.sor2_route_prep research/experiments/EXP-0062/route-air.txt \
    $e/prep-air --ends 1860,5400,7200,13980,17040,20280,23760,23820
./invenv.sh python -m tools.saturn.sor2_route_prep research/experiments/EXP-0062/route-grapple.txt \
    $e/prep-grapple --ends 1860,3120,4860,6420,10020,12900,15780,18660
for r in brawl air grapple; do
    GAME=sor2 PORT_BENCH=1 BENCH_PACED=1 BENCH_CHECK=1 TIMING=transfer PORT_SSHOFF=1 NATIVES=1 \
        BENCH_ROUTE_INC=$e/prep-$r/route.inc BENCH_CHECK_INC=$e/prep-$r/check.inc saturn/port/build.sh
done
FAST=1 FAST_DIV=2 MEDNAFEN_ARGS='-ss.cart extram4 -ss.dbg_cem full' \
    tools/saturn/run_bench.sh BUILD $e/raw LABEL 460   # 520 for air, 260 for the default route
```

SHA-256 of the host work RAM traces behind the checks (`host.wram.sha`):
brawl `451830f0…`, air `84e497bc…`, grapple `32843080…`. Parent images:
the same commands at `bc4771a`. Gates: `./invenv.sh python -m pytest -q`
278 passed.
