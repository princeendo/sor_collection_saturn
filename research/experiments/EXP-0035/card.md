# EXP-0035 — Results to the Satiator's SD card (Task 12)

PORT-001, 2026-11-26. This section belongs in the EXP-0035 record. Until now
the console returned results only as a photo of the final screen. Task 12
adds a file on the Satiator's SD card, written after the report is shown,
using the vendored public-domain libsatiator with a bound on every wait
([EXP-0040](../EXP-0040/README.md),
[vendor README](../../../saturn/vendor/libsatiator/README.md)). Task 12a
added the host half (`saturn/card/card_write.c`, `card_text.c`,
`tools/saturn/card_result.py`). This record covers Task 12b: the probe image,
the benchmark's `BENCH_CARD` switch, their builds and their runs in Mednafen.

**No emulator has a Satiator.** Mednafen exercises only the no-card path: the
mode switch, its bounded waits and the screen around them. Nothing below says
anything about a real card beyond a **Hypothesis** until the console run.

## What was built

- **Probe, `saturn/card_probe/`** (`saturn-card-probe`). A standalone image
  with no cartridge data. It writes one file, `SORPnnnn.TXT` (the first free
  number from 0001): the line `SORP1 card-probe <build id>` (the commit,
  `git rev-parse --short=12 HEAD`, `-dirty` if the probe's sources differ),
  then the 20 blocks of `card_probe_fill` (40,960 bytes), then `card_seal`'s
  end line. With build ID `d145cbf3cb85` the file is 41,003 bytes
  (30 + 40,960 + 13). On screen it shows each step before it runs:
  `MODE`, `OPEN <name>` (each name tried), `WRITE <bytes>` (bytes written so
  far, before each 2,048-byte piece and after the last), `CLOSE`, then on
  row 11 `OK <name> FW <n>` or `<step> <code> <detail>`, and `DONE`. The
  steps come from a progress hook added to `card_write_new`
  (`card_write_progress`, NULL by default; host-tested in
  `tests/c/test_card_write.c`). The firmware number is shown, not written to
  the file.
- **`BENCH_CARD=1`** for `saturn/port/build.sh`. After the report has been
  drawn and flushed, the image runs `vdp2_sync()`/`vdp2_sync_wait()` twice
  (the report is on screen for at least one VBlank), finishes the file in
  Low WRAM at `0x00240000` (at most 65,532 bytes plus 4 bytes of slack),
  calls `card_write_new("SORB", ...)` and prints one line under the report:
  `CARD SORB0001.TXT <bytes> OK FW<n>`, `CARD NONE`, or
  `CARD <step> <code> <detail>`. The sound is already stopped and the
  sampler's interrupt off; no SMPC command is sent for the card. Then the
  screen stays as it is.
  - File: line 1 `SORB1 <IMAGE_NAME> <flags>` (from `build.sh`, as the string
    macro `BENCH_CARD_ID`; the flags are the switches that are on, comma
    separated); then every report line as printed (`dbgio_printf` is routed
    through `bench_tee_printf`, which prints the same text with `dbgio_puts`
    and keeps it, escape sequences removed); then `F <frame> <step>
    <convert> <vblanks>` per frame from per-frame records at `0x00210000`
    (the recording part of `BENCH_DUMP`, without its backup RAM writing;
    with `BENCH_CCR_MATRIX` the records hold the last pass); with
    `BENCH_SAMPLE`, `H <address> <count>` for every non-empty bucket
    (address = the bucket's start in the image, 8 hex digits); `TRUNCATED`
    if a line did not fit; the end line.
  - The formatter is `saturn/card/card_bench.c`, which compiles on the host.
  - `BENCH_CARD` with `BENCH_DUMP`, or without `PORT_BENCH`, is a compile
    error and a `build.sh` error. Nothing writes backup RAM.
  - Size: the card code and the library cost about 3.5–4 KiB of High WRAM.
    They run once, so `card_bench.c`, `card_write.c`, `card_text.c`, the
    library (through `saturn/card/satiator_os.c`, which includes the vendored
    file unchanged) and `main.c`'s card functions are compiled with `-Os`.
- **Vendored files: no change.** `satiator.c` compiled for the SH-2 as it is.
  At `-O2` it gave one warning, `-Warray-bounds` at line 144 (`s_getcwd`'s
  2-byte literal read as a word; `s_getcwd` is not called); at `-Os` none.
  `card_write.c`'s `_Alignas` is accepted (the build uses GCC 11's default
  `gnu17`).

## Host test: the C writer against the Python reader

`tests/c/test_card_bench.c` formats synthetic files with `card_bench.c`:
escape sequences and pieces of lines in the screen text, 2,580 frames
(converts of 65535 every 7th frame), 22 histogram buckets. It writes them to
the test's temp folder. `tests/unit/test_card_bench.py` compiles and runs it
and parses each file with `card_result.parse`. It checks that every frame
and bucket comes back, that the report lines equal the screen text with
escapes removed, and that nothing is written past the returned size. Cases:
the full file (fits), a 4 KiB buffer (F lines cut, `TRUNCATED`, sealed), a
full 64 KiB buffer overflowed by 9,000 frames, a histogram cut part-way,
and an empty route. `card_result.parse` now sets `truncated` and refuses
any line after `TRUNCATED`. The CLI takes `--probe FILE` for the probe's
file (`check_probe`).

- RED: before `card_bench.c` existed the 5 tests errored (the C test did not
  compile). Removing the line that writes `TRUNCATED` made all 5 fail again.
- GREEN: 5 passed. Whole suite: 226 passed (219 before). `ruff check tools
  tests`: 41 findings (41 before). `mypy`: 10 (10 before).

**Confirmed** (Host): the text the benchmark builds is accepted by the host
reader, with frames, buckets and truncation recovered.

## Builds

Tree: branch of `main` at `6606a3b`, commit `d145cbf` (Task 12b sources).
Yaul 1.0.0 image `sha256:68f7dc6f…9e9104`. Input
`local/inputs/streets-of-rage-world.gen` (SHA-256 `dd44f120…a95c0`). The
common flags are `PORT_BENCH=1 BENCH_PACED=1 BENCH_COMBAT=1 BENCH_CHECK=1`.

| Image | Command | BIN SHA-256 | `.text` | High WRAM end |
| --- | --- | --- | --- | --- |
| probe | `saturn/card_probe/build.sh` | `ac9e65922c1b86882866d167bf4755d2db0f50dc72600d7b2830f6e253d3f6c2` | 21,648 | `0x060200A0` |
| exact + card | common + `BENCH_CARD=1 IMAGE_NAME=SOR1-T2` | `31cbd5a6d3c4a505ce2e1284cf20066f8acb27fffb6a1d419981f41353fe25e2` | 746,128 | `0x060F6A20` |
| sampler + card | common + `BENCH_SAMPLE=1 BENCH_CARD=1 IMAGE_NAME=SOR1-T2-SAMP` | `a4af55a37d2e9f60b11ff2d7afc13cd5706f4eb83994690e960fbca070528399` | 747,424 | `0x060F8000` |
| matrix + card | common + `BENCH_CCR_MATRIX=1 BENCH_CARD=1 IMAGE_NAME=SOR1-CACHE` | `65fd3ee883a2a597c0aa5b873ce9311e2708583e77c99e1aa277339f82b044a2` | 747,024 | `0x060F7000` |

The probe's screen and file show build ID `d145cbf3cb85`. The sampler image
ends exactly at the limit `build.sh` enforces (it fails only above
`0x060F8000`), so it keeps the required 32 KiB below `0x06100000` and no
more. Any later growth of `main.c` will push it over.

**Switch off: byte-identical.** The same tree without `BENCH_CARD` builds the
recorded images exactly: the exact bench `5b879d63…6c03` (`.text` 743,024,
end `0x060F6080`), the sampler bench `3c2aa14e…d510` (`0x060F7080`) and the
matrix `08681db6…d6df` (`0x060F5D00`), as in [cache.md](cache.md#builds).
**Confirmed** (Host build): with the switch off, nothing changes.

## Runs

Stock Mednafen 1.32.1, quiet profile, North American region, every run
`FAST=1 tools/saturn/run_bench.sh BUILD local/mdrt/exp35/raw LABEL SECONDS`
(unthrottled, sound off), full mode with `MEDNAFEN_ARGS='-ss.dbg_cem full'`.
Each log shows `CPU Cache Emulation Mode: Full` (full) or `Data only`
(default). Times are emulated seconds from the capture's start, read from
`FRAME_TIMES` frames at the spacing given.

### Probe (`t12-probe-default.8OcQ3d`, `t12-probe-full.jcMA2f`; fine timing `t12-probe-default-fine.UEOw7t`, `t12-probe-full-fine.0ZqupM`)

Final screen, both modes:

```
  SATURN CARD PROBE EXP-0035
  BUILD d145cbf3cb85
  FILE 41003 BYTES

  MODE



  NONE -1 -1
  DONE
```

No hang. `MODE` appears at 11.6–11.8 s (default) and 11.8–12.0 s (full);
`NONE -1 -1` at 54.0–54.2 s and 56.2–56.4 s (0.2 s spacing). **The no-card
result takes 42.2–42.6 s (default) and 44.2–44.6 s (full)**: two expired
presence waits (the first call's switch to CD mode, then the switch to API
mode), about 21–22 s each, so about 2.2 million polls per second, about 13
SH-2 cycles per poll in Mednafen's model. That is under 60 s, so no emulator
override of `SAT_WAIT_POLLS_PRESENCE` was made; every image uses the
vendored default. **Confirmed** (Saturn emulator, this image).

### Exact bench with the card (`t12-exact-card-full.auK6UY`, `t12-exact-card-default.BBpRIH`; timing `t12-exact-card-full-t.d98n0o`)

Full mode, final screen (`t12-exact-card-full.auK6UY`):

```
  SOR1 ROUTE BENCHMARK  2580 FRAMES
  FRT /128 TICKS (BUDGET 3507/FRAME)

  FRAMES  STEP/F   MAX  CONV/F VIDEO/F OVER  VB
   360    1804  9510     81   1586    8  361
   740    2199  8403     83   1217  119  746
   820    2237 11425     72   1156  109  821
   660    2611  6120    114    777  112  660

  INSNS 29947588
  CYCLES 330144588
  WRAM 20D29C91 DONE
  VDP2 MAPS 61F5428E
  TILES BAD 0  VSEQ 81?9DC5   (middle digits under a sprite)
  SOUND 5351 TRIES 1
  NOW 0440
  RQ 35E/35E
  DQ CB/CB
  REGION A0
  CHECKS 258
  ALL OK
  CARD NONE
```

The switch-off image `5b879d63…` in the same mode (`t12-exact-off-full.Aiww8F`)
shows the same lines up to `ALL OK`, with Step/F 1824 / 2222 / 2257 / 2630,
Max 9628 / 8520 / 11529 / 6216, `VB` 360 / 747 / 822 / 660, `NOW 2700` and
`DQ F1/F1`. Every deterministic line is equal: `INSNS`, `CYCLES`, `WRAM`,
`VDP2 MAPS`, `TILES BAD`, `VSEQ`, `SOUND 5351 TRIES 1`, `CHECKS 258 ALL OK`.
The timing lines differ: Step/F is 0.7–1.1% lower with the card. The card
image adds per-frame record stores to the route and moves code; which of the
two causes the difference is **Unknown** (moved code changes cache
behaviour in full mode, see [cache.md](cache.md)). `NOW` and `DQ` are the
sound ring's positions when the report is drawn and vary between runs.

Default mode (`t12-exact-card-default.BBpRIH`): Step/F 1368 / 1488 / 1510 /
1664, the same deterministic lines, `ALL OK`, then `CARD NONE`. The recorded
switch-off run in default mode ([cache.md](cache.md#switch-off)) shows
1372 / 1492 / 1514 / 1666.

**Time from report to `CARD NONE`** (1 s spacing): the report appears at
57–58 s in both modes; `CARD NONE` at 100–101 s (default) and 102–103 s
(full). **About 43 s (default) and 45 s (full)**, the probe's figure.

### Sampler bench with the card (`t12-samp-card-full.xxjK9w`)

Full mode, final screen:

```
  SOR1 ROUTE BENCHMARK  2580 FRAMES
  FRT /128 TICKS (BUDGET 3507/FRAME)

  FRAMES  STEP/F   MAX  CONV/F VIDEO/F OVER  VB
   360    1831  9885     80   1560   14  361
   740    2244  8887     83   1182  128  748
   820    2262 11667     72   1131  110  821
   660    2811  6665    118    572  131  660
  SAMPLES 61151 OTHER 81 WAIT 7686
  R23304 I5829 B3977 V1900 S1262
  A11216 M3374 L1793 O729
  R10   5513     R16    496
  R18   3211     R89    480
  R19   2800     R23    470
  R26   2346     R11    317
  R56   1186     R32    288
  R21    811     R3     287
  R13    525     R34    275
  WRAM 20D29C91 INSNS 29947588
  SOUND 5351 TRIES 1
  CHK 258 OK
  CARD NONE
```

The switch-off image `3c2aa14e…` (`t12-samp-off-full.jutPQj`) shows the same
`WRAM 20D29C91 INSNS 29947588`, `SOUND 5351 TRIES 1`, `CHK 258 OK`, with
Step/F 1825 / 2227 / 2251 / 2780 (the card image is 0.3–1.1% higher here)
and `SAMPLES 61262`. The sampler's figures depend on where code lies, so
they differ between the two images by design (region ids are per image).

### Cache matrix with the card (`t12-matrix-card-full.3cacrl`; timing `t12-matrix-card-full-t.YmFYnu`)

Full mode, final screen:

```
  SOR1 CACHE MATRIX  2580 FRAMES
  STEP/F: BOOT TITLE STAGE1 COMBAT

  C0 1824 2213 2243 2622 20D29C91 OK
  C1 2797 3185 3242 3667 20D29C91 OK
  C2 6849 7542 7560 8145 20D29C91 OK
  C3 2175 2657 2660 3014 20D29C91 OK

  C0 INSNS 29947588 CHK 258 SND 1
  C1 INSNS 29947588 CHK 258 SND 1
  C2 INSNS 29947588 CHK 258 SND 1
  C3 INSNS 29947588 CHK 258 SND 1
  CARD NONE
```

The switch-off matrix `08681db6…` (the same bytes as the image of
[cache.md](cache.md#runs),
whose full-mode run is recorded there) shows the same digests, checks,
instruction counts and sound tries, with Step/F C0 1833 / 2230 / 2256 /
2627, C1 2798 / 3193 / 3247 / 3674, C2 6851 / 7543 / 7559 / 8152, C3 2233 /
2681 / 2673 / 2998. With the card, C0–C2 are within 0.8% and C3 is 2.6%
lower in boot, 0.9% lower in title and stage 1, and 0.5% higher in combat.
The file would carry the C lines and the last pass's (C3) frames.

Report at 254–255 s, `CARD NONE` at 299–300 s (1 s spacing): **44–46 s**.
The paced route runs at the game's pace in both modes, so the matrix's four
passes end at about 255 s; a 345 s run is enough (cache.md's 900 s was
generous).

## For the console run

**Probe passes when** (record each):

1. The screen ends on `OK SORPnnnn.TXT FW <n>` (row 11) and `DONE`, after
   `MODE`, `OPEN SORPnnnn.TXT`, `WRITE` counting to `41003` and `CLOSE`.
2. The card holds `SORPnnnn.TXT` of **41,003 bytes** (build `d145cbf3cb85`),
   the name on screen.
3. `./invenv.sh python -m tools.saturn.card_result --probe SORPnnnn.TXT`
   prints `probe OK: 41003 bytes, SORP1 card-probe d145cbf3cb85`.

**Record:** the firmware number shown (`FW <n>`); the time from power-on (or
from the probe's first screen) to `OK`; whether the screen stayed readable
through every step; console model and region; card size and filesystem.
If it ends on `NONE -1 -1` with a Satiator present, the presence bound is the
first suspect (vendor README).

**The benchmark images** then end with `CARD SORB0001.TXT <bytes> OK FW<n>`;
`python -m tools.saturn.card_result SORB0001.TXT` must accept the file and
its window table must agree with the screen. The sampler image's file may end
in `TRUNCATED`: its F lines take about 44 KB, which leaves room for about
1,300 H lines. Whether the histogram has more non-empty buckets than that is
**Unknown** (no emulator writes the file).

## Results and labels

- **Confirmed** (Host): the formatter's output parses, with frames, buckets
  and truncation intact; the switch-off images are byte-identical to those
  before the change.
- **Confirmed** (Saturn emulator, Mednafen 1.32.1, both cache modes, the
  images above): no image hangs; the probe ends on `NONE -1 -1` and each
  benchmark on its unchanged deterministic report lines, then `CARD NONE`,
  about 43 s (default) or 45 s (full) after the report.
- **Hypothesis** until the console run: that a present Satiator answers the
  mode switch within the presence bound; that the file is written, named
  and sized as above; the firmware number; the time a real write takes.
