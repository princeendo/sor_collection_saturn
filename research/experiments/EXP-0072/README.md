# EXP-0072 — Dispatch cost, and joining regions along profiled dynamic exits (no gain, reverted)

2026-11-29, parent revision `a4b3c84` (EXP-0071). After EXP-0071 every
whole-game window met the gate's 3,400-tick mean, but the routes still lose
0.9–1.8% of their refreshes. Slow frames have the same profile as average
frames (EXP-0071), so the steady per-frame cost is the target. This
experiment measures the runtime's dispatch cost and cuts the largest part
of it. **Result: no gain in Mednafen; the change was reverted.** Region
entries turned out to be cheap, so the profile's per-entry estimate below
was wrong.

## Where dispatch time goes (Confirmed, Saturn emulator and host)

A sample of `air` Stage 7 (frames 135,000–145,000, the EXP-0071 tree,
`BENCH_SAMPLE=1`, Mednafen full cache, 920,258 busy samples) puts these
dispatch functions at about 14% of the busy time:

| Function | Share | What it is |
| --- | ---: | --- |
| `m68k_aot_run` | 3.5% | the translated-code run loop: look up a block, call its region |
| `md_run_to` | 3.4% | a time slice: `m68k_run` and its loop, inlined |
| `aot_native_call` | 2.3% | the wrapper around each native routine call |
| `aot_finish` | 1.2% | a region's exit: settle the delay, store time and PC |
| `m68k_bulk_budget` | 0.8% | the budget for each run |
| `exec_one` | 0.9% | interpreted instructions |

(The 64-byte buckets credited to each function, with the bucket before it,
give 3.6%, 3.6%, 3.6%, 1.8% and 1.1%.)

The host counts the same route's events (`MDRT_PROFILE` and counters added
to a copy of the translated code, frames 135,000–145,000): per frame 6.2
time slices, 22.8 translated runs, 54.6 region entries, 41.9 native calls
and 4.8 interpreted steps. So each region entry costs several hundred SH-2
cycles of dispatch (3.5% of a 3,000-tick frame is about 13,400 cycles for
55 entries in the run loop alone). The console measurements of EXP-0035
account for this size: every store to the CPU state in High WRAM costs
3.75 cycles (write-through), and dispatch code fetched from cold cache
lines about 1.9 cycles an instruction. A region entry and exit stores PC,
time, instruction count and delay (64-bit fields), saves and restores eight
registers, and runs the lookup, the call and the region's switch.
(**Disproven** as the main cost by the results below: halving the region
entries saved no time.)

Of the 54.6 region entries a frame, 37.0 come from a dynamic exit (a
return, or a jump through a register or table) whose target block is in
another region: the region returns to the run loop, which looks the block
up and calls the other region. The region size limit is not the cause:
raising `MAX_REGION_INSNS` from 400 to 9,000 changed nothing, because a
region grows only along static successors (branches, calls, returns
addresses), and these targets are reached only dynamically (jump tables,
`JSR (An)`). Over all three whole-game routes the cross-region dynamic exits
number 35.2 a frame (38.9 with the Saturn image's hot/cold split). The
heaviest each run once a frame: the frame's fixed path through the
interrupt handler, the main loop and the object handlers.

## Change (committed as `c039479`, reverted in `4527a12`)

- `tools/m68k/aot_recomp.py`:
  - `merge_regions` joins regions along the edges of an edge profile,
    heaviest first, while the joined regions stay within
    `MAX_MERGED_INSNS` (1,600) and are both hot or both cold. A joined
    edge's target becomes one of its source block's in-region targets,
    tested (`if (exit_pc == ...) goto blk_...`) before the lookup, so the
    exit is a compare and a jump.
  - `--edges FILE` (lines `SRC DST COUNT`, edges below `--edge-min`, default
    1,000, left out) and `--edge-profile`, which marks every dynamic exit
    that leaves its region with `AOT_EDGE_SRC` and `AOT_EDGE_NOTE`.
    Without `--edges` the output is unchanged.
- `src/mdrt/m68k_aot.h`: the two hooks, empty unless `MDRT_EDGE_PROFILE`;
  `tools/mdrt/run_mdrt.c` counts the edges then and writes them to the file
  `MDRT_EDGES` names.
- `tools/mdrt/sor2_edge_profile.sh`: translates as the Saturn image does
  (9,000 instructions, 3,000 hot, the native-aware profile), plays the three
  whole-game routes with `--edge-profile` and writes
  `saturn/port/sor2_aot_edges.txt` (1,063 edges taken at least 1,000 times).
- `saturn/port/build.sh` translates the second game's `NATIVES=1` transfer
  images with the edge profile (`AOT_EDGES` names another, or none when
  empty). `tools/mdrt/sor2_parity.sh` does the same for `NATIVES=1`
  transfer runs and takes `AOT_HOT_INSNS` to split the code as the image
  does.

Region layout does not change what translated code does in transfer timing:
runs end only at test points, whatever region a block is in.

## Correctness (Confirmed, Host)

`NATIVES=1 TIMING=transfer AOT_MAX_INSNS=9000 AOT_HOT_INSNS=3000
tools/mdrt/sor2_parity.sh`: `PARITY OK` on EXP-0042's route and on the
three whole-game routes, with the image's layout and the edge profile. The
`air` summary is EXP-0071's (903,709,179 instructions, `vdp=BAE9685D`).
Host counts over `air` frames 135,000–145,000 with the image's layout:
region entries 58.0 → 27.0 a frame, region-to-region dynamic exits 40.2 →
9.7, translated runs 22.8 either way.

## Results (Confirmed, Saturn emulator)

Mednafen 1.32.1, full cache, the four route images (`BENCH_FRAMES=1`).
Every route ends with the host's final work RAM (`09530CF6`, `9D3173AD`,
`A26E02BF`, `168EDD63`). High WRAM end `0x060D5440` → `0x060D8BF0` (Stage 1
image). Whole-game window means against EXP-0071 (merged up to 1,600
instructions):

| Window | `brawl` | `air` | `grapple` |
| --- | ---: | ---: | ---: |
| Boot + Stage 1 | 2,778 → 2,790 | 2,766 → 2,779 | 2,731 → 2,747 |
| Stage 2 | 3,208 → 3,226 | 2,858 → 2,872 | 3,114 → 3,135 |
| Stage 3 | 3,057 → 3,070 | 3,236 → 3,262 | 3,006 → 3,018 |
| Stage 4 | 2,872 → 2,880 | 2,950 → 2,956 | 3,024 → 3,074 |
| Stage 5 | 3,039 → 3,053 | 2,722 → 2,734 | 2,957 → 2,972 |
| Stage 6 | 3,133 → 3,141 | 3,124 → 3,152 | 2,992 → 3,026 |
| Stage 7 | 3,127 → 3,114 | 3,241 → 3,269 | 2,727 → 2,734 |
| Stage 8 + ending | 2,900 → 2,935 | 2,948 → 2,974 | 2,687 → 2,702 |

Refreshes lost in slowdown: 12,065 / 12,325 / 10,845 → 12,260 / 12,541 /
11,112. Every window but one is slower.

The merge more than tripled the far jumps in region code (575 → 2,025
`jmp`/`braf`) and added about 7,800 SH-2 instructions (`sh2eb-elf-objdump`
of the two `air` images). A sweep on the Stage 1 route (mean ticks of its
seven windows) separates the size of the joined regions from the targets
tested before the lookup:

| Variant | High WRAM end | Means |
| --- | --- | --- |
| no merge (EXP-0071) | `0x060D5440` | 2,759 2,999 2,939 2,774 2,881 2,731 2,777 |
| up to 1,600, no tested targets | `0x060D8BF0` | 2,794 3,022 2,964 2,807 2,908 2,769 2,818 |
| up to 1,600, 4 tested targets | `0x060D8BF0` | 2,790 3,010 2,946 2,787 2,892 2,752 2,800 |
| up to 600, 4 tested targets | `0x060D6C40` | 2,760 2,991 2,922 2,768 2,865 2,733 2,784 |
| up to 400, 2 tested targets | `0x060D6BF0` | 2,766 2,998 2,922 2,767 2,869 2,729 2,777 |

The no-merge build reproduces EXP-0071 to the tick. Large joined regions
cost 20–40 ticks; testing the joined targets claws back 5–20 of them;
small joins land within about 15 ticks of no merge, either way. Removing
about 30 region entries a frame is therefore worth at most a few tens of
ticks, against the 100+ the profile suggested.

## Conclusion

- Region entries are not where dispatch time goes. The sampler's share for
  `m68k_aot_run` (3.5%) does not scale with region entries: the 22.8
  translated runs a frame, unchanged here, or the way samples land around
  calls, must carry it (**Unknown** which).
- Bigger region functions cost the SH-2 more than they save: far jumps,
  literal pools in hot code and more instruction-cache misses. This agrees
  with EXP-0023 and EXP-0024 (first-fit packing to 400 instructions was 75
  ticks slower).
- The change was reverted. Its record and this sweep stay as the evidence.

## Remaining uncertainty

- Sampler attribution around calls into cold code (where a stalled fetch is
  credited) was not checked; it may inflate the run loop's share.
- Stage 7 was measured only with the 1,600-instruction merge; the small
  merges were timed only on the Stage 1 route.

## Reproduction

```sh
e=local/mdrt/exp72
git checkout c039479
tools/mdrt/sor2_edge_profile.sh saturn/port/sor2_aot_edges.txt
NATIVES=1 TIMING=transfer AOT_MAX_INSNS=9000 AOT_HOT_INSNS=3000 tools/mdrt/sor2_parity.sh "$e/p-transfer"
# images as EXP-0071's Reproduction (they translate with the edge profile);
# the sweep variants add AOT_ARGS="--merge-max-insns N --edge-targets K"
# (a build.sh passthrough made for the sweep and not committed) or
# AOT_EDGES= for none.
```
