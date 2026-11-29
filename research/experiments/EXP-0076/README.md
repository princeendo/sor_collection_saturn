# EXP-0076 — Fewer trips through the run loop: SR writes that take nothing, and PCs with no block

2026-11-29, parent revision `7f8ffe4` (EXP-0075). Dispatch was about 13% of
`air` Stage 7 in the EXP-0075 sample: `m68k_aot_run` 3.5%, `md_run_to`
(with `m68k_run`) 3.2%, `aot_native_call` 2.5%, `aot_finish` 1.2%,
`m68k_bulk_budget` 1.1%. EXP-0072 showed that region entries are cheap,
so this experiment counts the trips between the run loop (`m68k_run`) and
translated code (`m68k_aot_run`) and why they end. **Result: every
whole-game window 36–70 ticks faster; emulation unchanged.**

## Why translated runs end (Confirmed, Host)

A copy of `m68k.c` with counters, linked with translated code generated as
the parity script does (9,000 instructions, transfer timing, natives, test
points) and played over the whole `air` route. Its summary is the parity
runs' (903,709,179 instructions, `vdp=BAE9685D`). Per frame:

| | Before | SR change | Both changes |
| --- | ---: | ---: | ---: |
| `m68k_run` calls (time slices) | 6.3 | 6.3 | 6.3 |
| calls into translated code | 16.9 | 12.7 | 9.2 |
| … that ran nothing (no block at the PC) | 5.9 | 5.9 | 2.4 |
| … ended by an interrupt check | 6.2 | 0.0 | 0.0 |
| … ended at the slice's end | 2.1 | 2.2 | |
| … ended by a merged slice's break | 2.1 | 2.1 | |
| interpreted steps / idle skips / held steps | 3.9 / 2.0 / 1.1 | the same | |

- **Interrupt checks.** Since EXP-0071 every translated SR write (the
  interrupt code's `MOVE #imm,SR`, `ORI`/`ANDI` to SR, `RTE`) raised an
  interrupt check, which ends the run at that test point; the run loop
  serves it and enters translated code again. Of 1,073,971 checks on the
  route, 58 found an interrupt to take.
- **No block at the PC.** 692,231 of the 1,024,588 calls that ran nothing
  were at `$001A4E` and `$001A52`, the frame-wait poll, which is left
  untranslated for the idle skip. Each paid `m68k_bulk_budget`, the call
  and the lookup before the idle skip ran.

## Change

- `src/mdrt/m68k_aot.h` (`aot_sr_write`) and `src/mdrt/m68k.c`
  (`sr_written`): an SR write raises the interrupt check only when an
  interrupt is ready under the new mask. The check is served at the test
  point right after the write (every SR write is a test point), and within
  a run the level rises only through `m68k_set_irq_delayed`, which raises a
  check of its own, so a check that is not raised would have taken nothing.
- `tools/m68k/aot_recomp.py`: `m68k_aot_run` sets `cpu->aot_missed` when
  its lookup finds no block. `src/mdrt/m68k.c`: the run loop clears it
  before the call and, when the call ran nothing because of it, remembers
  the PC (two slots, `aot_miss_pc`, with the `aot_run` they belong to);
  later it skips the call at those PCs and goes straight to the idle skip
  and the interpreter. Translation is fixed for a build, and the skipped
  call would have changed nothing. `src/mdrt/m68k.h`: the fields, at the
  struct's end. `tests/unit/data/aot_exact_golden.c`: the one new line.

## Correctness (Confirmed, Host)

- Transfer timing with natives, EXP-0042's route and the three whole-game
  routes, against EXP-0072's digests: `PARITY OK`, every digest file
  identical (instructions, cycles, CPU trace, work RAM, frames, lateness).
- Exact timing (`tools/mdrt/sor2_parity.sh`, and with `NATIVES=1`):
  `PARITY OK`, and `NATIVE PARITY OK` with 36 excused frames, the same
  frames as the committed code before the change.
- pytest: 299 passed.

## Results (Confirmed, Saturn emulator)

Mednafen 1.32.1, full cache, the four route images. Every route ends with
the host's final work RAM (`09530CF6`, `9D3173AD`, `A26E02BF`,
`168EDD63`). Whole-game window means against EXP-0075:

| Window | `brawl` | `air` | `grapple` |
| --- | ---: | ---: | ---: |
| Boot + Stage 1 | 2,646 → 2,600 | 2,636 → 2,591 | 2,609 → 2,567 |
| Stage 2 | 3,036 → 2,982 | 2,700 → 2,655 | 2,949 → 2,896 |
| Stage 3 | 2,906 → 2,846 | 3,066 → 3,006 | 2,854 → 2,791 |
| Stage 4 | 2,720 → 2,662 | 2,809 → 2,748 | 2,881 → 2,818 |
| Stage 5 | 2,894 → 2,833 | 2,586 → 2,537 | 2,805 → 2,747 |
| Stage 6 | 2,977 → 2,925 | 2,983 → 2,947 | 2,837 → 2,777 |
| Stage 7 | 2,969 → 2,916 | 3,072 → 3,002 | 2,591 → 2,542 |
| Stage 8 + ending | 2,760 → 2,710 | 2,794 → 2,739 | 2,550 → 2,508 |

Refreshes lost in slowdown: 9,808 / 9,935 / 8,676 → 9,117 / 9,149 /
7,696. Stage 1 route, the seven windows after boot: 2,648 2,867 2,796
2,640 2,742 2,593 2,636 → 2,607 2,816 2,748 2,590 2,689 2,544 2,584
(1,445 refreshes lost). The worst whole-game window is now `air` Stage 3
at 3,006. The two changes were timed together.

## Remaining

- The native call wrapper (`aot_native_call`, about 42 calls a frame):
  its bookkeeping is all used (hand-backs, hand-offs, fault reports,
  nested calls).
- 2.4 calls a frame still find no block, at PCs outside the two slots.
- The run loop and the lookup's five dependent table reads per region
  entry.

## Reproduction

```sh
e=local/mdrt/exp76
NATIVES=1 TIMING=transfer AOT_MAX_INSNS=9000 AOT_HOT_INSNS=3000 \
    tools/mdrt/sor2_parity.sh $e/p-transfer local/mdrt/exp72/parity/transfer/digests.txt
tools/mdrt/sor2_parity.sh $e/p-exact
NATIVES=1 tools/mdrt/sor2_parity.sh $e/p-exact-nat
# images, runs and window ends as EXP-0073's Reproduction
```
