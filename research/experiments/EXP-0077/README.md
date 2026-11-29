# EXP-0077 — VDP control writes without the DMA prologue, a tighter sprite table compare, and DMA stores only where VRAM changes

2026-11-29, parent revision `5d2a633` (EXP-0076). **Result: every
whole-game window 34–41 ticks faster; emulation unchanged.**

## Where the time goes (Confirmed, Saturn emulator and host)

A sample of the EXP-0076 tree (`air`, frames 135,000–145,000, 845,248
busy samples) puts `md_vdp_ctrl_write16` at 5.3% (6.0% with its 64-byte
buckets) and `vdp_sync_sat_range` at 2.9%. Within them:

- `md_vdp_ctrl_write16`: 2.3% in one 64-byte bucket, the 32-bit copy loop
  of `vdp_copy_words` (DMA from ROM or work RAM into guest VRAM, inlined
  through `vdp_run_dma_68k`), and 0.7% at its entry: inlining the DMA gave
  the function a prologue saving eight registers and a 72-byte frame, paid
  by every control write, most of which are register writes or address
  commands that return at once.
- `vdp_sync_sat_range`: 2.2% in its word loop, about 19 SH-2 instructions a
  word. A store to the sprite table cache may alias the VRAM bytes, so the
  compiler recomputed the cache index and reloaded the VRAM base each word.

A host count over the whole `air` route (a copy of `md_vdp.c` with
counters): 293 longs a frame through the 32-bit copy, 69% of them
unchanged; 316 sprite table words compared a frame, 12% changed; one
sprite table sync a frame. `host.stats` for the sampled frames: 40.8
control writes, 23.5 data writes and 2,095 DMA bytes a frame.

## Change (`src/mdrt/md_vdp.c`)

- `vdp_start_dma`: the DMA start out of line (`noinline`), so that
  `md_vdp_ctrl_write16` keeps a small frame.
- `vdp_sync_sat_range`: local VRAM and cache pointers and a local dirty
  flag, stored once. The cache still follows every word written in the
  table (the hardware's sprite cache semantics), so nothing is skipped.
- `vdp_copy_words`: a word (32 or 16 bits) is stored only when it differs
  from VRAM. Same result; most DMA rewrites tables with the same contents,
  and every SH-2 store goes through to memory.

## Correctness (Confirmed, Host)

Transfer timing with natives on EXP-0042's route and the three whole-game
routes against EXP-0072's digests: `PARITY OK`, every digest file
identical. Exact timing `PARITY OK`. pytest: 299 passed.

## Results (Confirmed, Saturn emulator)

Mednafen 1.32.1, full cache, the four route images; every route ends with
the host's final work RAM (`09530CF6`, `9D3173AD`, `A26E02BF`,
`168EDD63`). Whole-game window means against EXP-0076:

| Window | `brawl` | `air` | `grapple` |
| --- | ---: | ---: | ---: |
| Boot + Stage 1 | 2,600 → 2,565 | 2,591 → 2,557 | 2,567 → 2,533 |
| Stage 2 | 2,982 → 2,945 | 2,655 → 2,621 | 2,896 → 2,860 |
| Stage 3 | 2,846 → 2,810 | 3,006 → 2,968 | 2,791 → 2,755 |
| Stage 4 | 2,662 → 2,625 | 2,748 → 2,712 | 2,818 → 2,782 |
| Stage 5 | 2,833 → 2,796 | 2,537 → 2,499 | 2,747 → 2,709 |
| Stage 6 | 2,925 → 2,889 | 2,947 → 2,911 | 2,777 → 2,736 |
| Stage 7 | 2,916 → 2,878 | 3,002 → 2,966 | 2,542 → 2,506 |
| Stage 8 + ending | 2,710 → 2,676 | 2,739 → 2,703 | 2,508 → 2,471 |

Refreshes lost in slowdown: 9,117 / 9,149 / 7,696 → 8,702 / 8,669 /
7,231. Stage 1 route, the seven windows after boot: 2,607 2,816 2,748
2,590 2,689 2,544 2,584 → 2,556 2,777 2,706 2,551 2,650 2,506 2,548
(1,402 refreshes lost). The worst whole-game window is `air` Stage 3 at
2,968; seven of 24 run at 100% or more. The three changes were timed
together.

## Reproduction

```sh
e=local/mdrt/exp77
NATIVES=1 TIMING=transfer AOT_MAX_INSNS=9000 AOT_HOT_INSNS=3000 \
    tools/mdrt/sor2_parity.sh $e/p-transfer local/mdrt/exp72/parity/transfer/digests.txt
tools/mdrt/sor2_parity.sh $e/p-exact
# images, runs and window ends as EXP-0073's Reproduction
```
