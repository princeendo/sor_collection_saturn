# EXP-0078 — Line scroll tables written only where a line changes (no gain, reverted)

2026-11-29, parent revision `0d178f8` (EXP-0077). Video conversion
(`saturn_video_present`) is about 9% of `air` Stage 7. **Result: no gain;
reverted.** Also: the `BENCH_VERIFY` video sequence (`VSEQ`) depends on
conversion timing, so it cannot verify a change that makes conversion
faster or slower.

## Where conversion time goes (Confirmed, Saturn emulator)

The EXP-0077 sample (`air`, frames 135,000–145,000, 845,248 busy samples),
`saturn_video_present`'s hottest 64-byte buckets and the code in them
(`sh2eb-elf-objdump`):

| Bucket | Share | Code |
| --- | ---: | --- |
| `0x06071900`, `0x06071940` | 1.90% | the per-line horizontal scroll loop: 224 lines, two guest VRAM words read and two longs written to the VDP2 line scroll tables (B-bus) |
| `0x06071180` | 0.73% | staging a changed tile: eight longs from guest VRAM to two buffers |
| `0x06071d40`–`0x06071e00` | 1.6% | building the VDP1 sprite commands (`build_vdp1_sprites`, a 32-byte command copied into `s_cmdts` per sprite column) |

## Change (reverted)

`saturn/port/saturn_video.c`: `s_ls_held[copy][table][line]` holds what
each of the two table copies holds; a line is written only when its value
differs (reset to unknown by `reset_state`). The tables live at
`A0`/`A1` + `0x8000` and `0x8400`, apart from the maps, and nothing else
writes them. The diff is kept in `local/mdrt/exp78/ls_shadow.diff` (not
tracked).

## Results (Confirmed, Saturn emulator)

The four route images, Mednafen 1.32.1 full cache; every route ends with
the host's work RAM. Whole-game window means against EXP-0077:

| Window | `brawl` | `air` | `grapple` |
| --- | ---: | ---: | ---: |
| Boot + Stage 1 | 2,565 → 2,564 | 2,557 → 2,556 | 2,533 → 2,533 |
| Stage 2 | 2,945 → 2,949 | 2,621 → 2,620 | 2,860 → 2,864 |
| Stage 3 | 2,810 → 2,819 | 2,968 → 2,972 | 2,755 → 2,764 |
| Stage 4 | 2,625 → 2,628 | 2,712 → 2,713 | 2,782 → 2,795 |
| Stage 5 | 2,796 → 2,807 | 2,499 → 2,502 | 2,709 → 2,712 |
| Stage 6 | 2,889 → 2,894 | 2,911 → 2,915 | 2,736 → 2,738 |
| Stage 7 | 2,878 → 2,890 | 2,966 → 2,980 | 2,506 → 2,505 |
| Stage 8 + ending | 2,676 → 2,676 | 2,703 → 2,708 | 2,471 → 2,471 |

Refreshes lost: 8,702 / 8,669 / 7,231 → 8,769 / 8,780 / 7,276. No window
is faster by more than 1 tick, and the windows that use line scroll are up
to 14 ticks slower: the values change on most lines each frame (scrolling
moves every line), so the compares and the 3.5 KiB shadow cost more than
the stores they save. The sampled 1.9% for the loop is the loop's own work.

## Verification note (Confirmed, Saturn emulator)

`BENCH_VERIFY=1` digests each frame's video output (`saturn_video_frame_digest`)
into `VSEQ`. The Stage 1 route image of the EXP-0077 tree gave `39A8CB84`
twice (the run repeats exactly). With the shadow it gave `272D43E6`, and with
the shadow plus a read-back check of the tables (time added only) `5207C16F`,
while work RAM (`09530CF6`), the final map digest (`71299693`) and `TILES BAD
0` stayed the same. The digest reads the maps back from VDP2 VRAM after each
conversion, but map writes are queued and committed in the next VBlank-in
interrupt (`put_map`, `saturn_video_vblank_in`), so whether a frame's
writes are in VRAM when it is digested depends on conversion timing. A
picture check for conversion changes needs the digest taken at a fixed
point (after the commit) or the queue included. The Stage 1 route never
uses per-line scroll (the read-back check counted 0 lines), so it does not
exercise the line scroll code at all.

## Reproduction

```sh
git apply local/mdrt/exp78/ls_shadow.diff   # the shadow and its BENCH_VERIFY check
local/mdrt/exp78/timing.sh                   # as EXP-0073's images and runs
local/mdrt/exp78/verify_img.sh NAME          # Stage 1 BENCH_VERIFY image (VSEQ)
```
