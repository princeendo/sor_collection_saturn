# EXP-0080 — VDP1 sprite commands stored from registers (small gain; the compare-first variant lost)

2026-11-29, parent revision `df2400d` (EXP-0079). **Result: 1–4 ticks
faster in every window with an identical picture, kept. Storing only the
words that differ was 30–41 ticks slower.**

## Where the time goes (Confirmed, Saturn emulator)

A sample of the EXP-0077 tree (`air`, frames 135,000–145,000, 834,376 busy
samples): `saturn_video_present` 9.2%. The buckets `0x06071d80`–`0x06071e40`
(about 1.5%) are `build_vdp1_sprites`' column loop (`sh2eb-elf-objdump`):
each sprite column's command was set field by field in a local command on
the stack (`vdp1_cmdt_param_size_set`, `..._char_base_set`, `cmd_xa`,
`cmd_ya`) and then copied whole, eight longs, into `s_cmdts`. The VDP1
upload (`vdp1_sync_cmdt_put`, inlined) goes by SCU DMA. `vdp_start_dma` is
now its own symbol at 4.4%.

## Changes (`saturn/port/saturn_video.c`)

Both build each command as its eight 32-bit words: words 4–7 (vertices B–D,
gouraud) once per list from the base command, words 0–1 (control, link, draw
mode, color) once per sprite from the Yaul setters, and per column word 2
(char base and size, as `vdp1_cmdt_param_char_base_set` and
`vdp1_cmdt_param_size_set` compute them) and word 3 (`cmd_xa`, `cmd_ya`).
The words follow the struct's big-endian layout (an `#error` guards the byte
order).

- Variant 1 (`local/mdrt/exp80/compare_store.diff`, not kept): store a word
  only where it differs from what `s_cmdts` holds.
- Variant 2 (kept): store all eight words from registers (`put_cmd_words`).

## Picture (Confirmed, Saturn emulator)

Unpaced `BENCH_VERIFY` Stage 1 images (EXP-0079's method, `VSEQ` read with
`tools/saturn/bench_vseq.py`): both variants `D3B6AC3D`, the committed
code's sequence; work RAM `09530CF6`.

## Results (Confirmed, Saturn emulator)

Mednafen 1.32.1, full cache, the four route images; every route ends with
the host's work RAM. Whole-game window means:

| Window | `brawl` 0077 / v1 / v2 | `air` 0077 / v1 / v2 | `grapple` 0077 / v1 / v2 |
| --- | ---: | ---: | ---: |
| Boot + Stage 1 | 2,565 / 2,601 / 2,562 | 2,557 / 2,593 / 2,554 | 2,533 / 2,565 / 2,530 |
| Stage 2 | 2,945 / 2,986 / 2,941 | 2,621 / 2,657 / 2,618 | 2,860 / 2,898 / 2,857 |
| Stage 3 | 2,810 / 2,845 / 2,808 | 2,968 / 3,008 / 2,965 | 2,755 / 2,789 / 2,753 |
| Stage 4 | 2,625 / 2,655 / 2,622 | 2,712 / 2,750 / 2,709 | 2,782 / 2,803 / 2,780 |
| Stage 5 | 2,796 / 2,825 / 2,795 | 2,499 / 2,526 / 2,497 | 2,709 / 2,745 / 2,707 |
| Stage 6 | 2,889 / 2,930 / 2,886 | 2,911 / 2,951 / 2,908 | 2,736 / 2,759 / 2,734 |
| Stage 7 | 2,878 / 2,913 / 2,876 | 2,966 / 2,999 / 2,963 | 2,506 / 2,531 / 2,504 |
| Stage 8 + ending | 2,676 / 2,702 / 2,674 | 2,703 / 2,735 / 2,701 | 2,471 / 2,497 / 2,469 |

Refreshes lost: EXP-0077 8,702 / 8,669 / 7,231; variant 1 9,551 / 9,803 /
8,090; variant 2 8,630 / 8,557 / 7,171. Stage 1 route, the seven windows
after boot: 2,556 2,777 2,706 2,551 2,650 2,506 2,548 → (v2) 2,553 2,774
2,704 2,549 2,647 2,503 2,546.

- Variant 1 reads each command from `s_cmdts` before storing: those reads
  miss the cache (EXP-0035: about 3 cycles a long for a line fill in High
  WRAM, against 3.75 for the store saved), and the words went through a
  stack array. Comparing first does not pay where the destination is not
  already cached.
- Variant 2 removes the local command's stack round trip: about 0.1%, far
  less than the sampled 1.5%, so most of the column loop's samples are its
  remaining work (the column arithmetic and the eight stores).

## Reproduction

```sh
local/mdrt/exp80/verify.sh NAME    # unpaced BENCH_VERIFY Stage 1 image, prints VSEQ
local/mdrt/exp80/timing.sh         # the four route images and runs (EXP-0073's)
```
