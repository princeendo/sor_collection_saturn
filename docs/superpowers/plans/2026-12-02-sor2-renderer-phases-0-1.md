# SoR2 Saturn Renderer — Phases 0 and 1 Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Build the picture-check harness and a census of SoR2's VDP use (phase 0, EXP-0097), then hand the per-frame sprite table, line scroll and column scroll transfers to Saturn-side snapshots instead of the emulated VDP's memory (phase 1, EXP-0098), with identical video output and 68000 timing.

**Architecture:** The emulated VDP gets a runtime "take" hook: when set, a 68000 DMA or data port write into a range the hook claims hands its source bytes to the hook instead of the VDP's own memory; registers and DMA timing are untouched. On the Saturn, SoR2's build (`RENDER=native`) sets the hook to a snapshot module, and the existing conversion reads the snapshots. Host builds never set the hook, so host runs, preps, parity and replays are unchanged.

**Tech Stack:** C11 (SH-2 via the Yaul SDK in Docker; clang on the host), Python 3 via `./invenv.sh` (standard library only: no numpy, no PIL), Mednafen 1.32.1, ffmpeg.

**Spec:** `docs/superpowers/specs/2026-12-02-sor2-saturn-renderer-design.md`

Phases 2–5 get their own plans after phase 1 is measured.

One departure from the design's phase 1: the palette stays on the emulated VDP's work-RAM-to-CRAM fast path (EXP-0050: a 64-word compare, already cheap) and moves to the renderer with phase 2's module, where colors are converted at VBlank anyway.

## Global Constraints

- 68000 time and work RAM unchanged: Saturn runs keep passing the work RAM checks every 60 frames against `local/exp93/prep-runners`, final work RAM `100CB2FD`.
- Host runtime behaviour unchanged: `PARITY OK` (exact with `NATIVE PARITY OK`, bulk, transfer, three whole-game routes) via `research/experiments/EXP-0096/parity.sh`.
- The renderer shows every sprite (Colin, 2026-12-02): comparisons use host frames rendered without the 20-per-line limit.
- Mednafen runs muted: `-sound 0` (FAST) or `-sound.volume 0`; build folders (`build/saturn-sor2-bench.*`), `.mov` captures and traces deleted once figures are recorded.
- No console runs.
- Every new C test is listed in `tests/unit/test_mdrt_c_suite.py`; `./invenv.sh python -m pytest -q` passes (323 tests before this plan).
- Commit and push each completed task; experiments recorded in `research/experiments/EXP-0097/` and `EXP-0098/`, with `TASKS.md`, `research_log.md`, `docs/discoveries.md`, `docs/known_unknowns.md` updated.
- `src/mdrt` serves SoR1 and SoR3 too: new behaviour only when a hook is set.

## Review Focus

- The game rewrites a DMA's first word through the data port right after the DMA (`$D400`, `$D800`, VSRAM `$0000` each frame): the hook must see data port writes, or the snapshot's first word is stale. Pinned by `test_take_data_port_word` (Task 4).
- A DMA run that only partly overlaps a claimed range (the sprite table base moves, or a long DMA crosses it): the snapshot must take the overlap and the emulated VRAM must still get the whole run. Pinned by `test_tables_partial_overlap_declines` (Task 5).
- The game moves the sprite table or line scroll base (registers 5, 13) between scenes: claims follow the registers at each call. Pinned by `test_tables_follow_register_bases` (Task 5).
- Identical output: the conversion must produce the same VDP1 commands, line scroll tables and scroll registers from snapshots as from emulated VRAM. Pinned by equal `VSEQ` digests (Task 7).
- H40 vs H32 sprite table size (640 vs 512 bytes, register 12 bit 0). Pinned by `test_tables_h32_sprite_table_size` (Task 5).

---

### Task 1: Host renderer can show every sprite

**Files:**
- Modify: `src/mdrt/md_render.h`, `src/mdrt/md_render.c:102-160`
- Modify: `tools/mdrt/run_mdrt.c` (option `--ppm-all-sprites`)
- Test: `tests/c/test_md_vdp.c`

**Interfaces:**
- Produces: `void md_render_frame_opts(const md_vdp_t *vdp, uint8_t *rgb, bool line_limit);` — `md_render_frame(vdp, rgb)` becomes `md_render_frame_opts(vdp, rgb, true)`. With `line_limit` false, no per-line sprite count or pixel limit; x = 0 masking unchanged. `run_mdrt --ppm-all-sprites` renders PPMs with `line_limit` false.

- [ ] **Step 1: Write the failing test** `test_render_all_sprites_shows_the_21st`: 21 linked 8×8 sprites on line 100 at x = 10, 20, …, 210 (tile filled with color 1, palette 0 color 1 nonzero); `md_render_frame_opts(..., true)` leaves the 21st sprite's pixels at backdrop; `md_render_frame_opts(..., false)` draws them.
- [ ] **Step 2: Run** `./invenv.sh python -m pytest -q tests/unit/test_mdrt_c_suite.py -k md_vdp` — expect FAIL (undefined `md_render_frame_opts`).
- [ ] **Step 3: Implement** `md_render_frame_opts` (the limit check at line 154 applies only when `line_limit`), keep `md_render_frame`, add `--ppm-all-sprites` to `run_mdrt.c` and its usage line.
- [ ] **Step 4: Run** the same command — expect PASS; then the whole suite.
- [ ] **Step 5: Commit** `md_render: option to show every sprite (EXP-0097)`.

### Task 2: VDP census on the host

**Files:**
- Modify: `src/mdrt/md_vdp.h`, `src/mdrt/md_vdp.c` (data port read, register writes)
- Modify: `tools/mdrt/run_mdrt.c` (option `--vdp-census FILE`)
- Test: `tests/c/test_md_vdp.c`

**Interfaces:**
- Produces: `typedef struct { uint32_t vram_reads, vsram_reads, cram_reads, hint_on; } md_vdp_census_t;` and field `md_vdp_census_t *census;` in `md_vdp_t` (NULL by default: no counting). `vram_reads` etc. count data port reads by target; `hint_on` counts register 0 writes with bit 4 set. `run_mdrt --vdp-census FILE` writes per frame `frame,vram_reads,vsram_reads,cram_reads,hint_on,sat_x0` where `sat_x0` counts sprites in the link order (from VRAM at the sprite table base, at frame end) with x position 0 and a y position on screen (128 ≤ y < 352).

- [ ] **Step 1: Write the failing test** `test_census_counts_reads_and_hint`: with a census attached, two VRAM data port reads, one CRAM read, a register 0 write of `$14` → counts 2, 0, 1, 1; with `census` NULL nothing is written.
- [ ] **Step 2: Run** the suite filter `-k md_vdp` — expect FAIL.
- [ ] **Step 3: Implement** the counters in `md_vdp_data_read16` and the register write path; the `sat_x0` scan in `run_mdrt.c` at frame end.
- [ ] **Step 4: Run** — expect PASS.
- [ ] **Step 5: Run the census** on the three whole-game routes with a host built as `research/experiments/EXP-0096/host-stats.sh` builds it (`--vdp-census local/exp97/census-<route>.csv`); summarize: total reads by target, frames with `hint_on`, frames with `sat_x0 > 0` (and the first ten such frames).
- [ ] **Step 6: Commit** `run_mdrt: VDP census (EXP-0097)` with the summary script as `research/experiments/EXP-0097/census.py`.

### Task 3: Pictures at a chosen frame, and their comparison

**Files:**
- Modify: `saturn/port/main.c`, `saturn/port/Makefile`, `saturn/port/build.sh` (`BENCH_STOP_FRAME=N`)
- Create: `tools/saturn/picture_compare.py`
- Create: `research/experiments/EXP-0097/capture.sh`, `research/experiments/EXP-0097/host_frame.sh`
- Test: `tests/unit/test_picture_compare.py`

**Interfaces:**
- Produces: `BENCH_STOP_FRAME=N` — the bench loop stops stepping after presenting guest frame N and waits for VBlanks forever, so the display holds frame N.
- Produces: `tools/saturn/picture_compare.py HOST_PPM SATURN_PPM [--offset X,Y | --find-offset] [--diff OUT.png]` printing `mismatched <n> of <total> at offset X,Y`; exit 0. Functions: `saturn_level(v8: int) -> int` (8-bit Mednafen channel to 5-bit, `v8 >> 3`), `host_level(v8: int) -> int` (8-bit host channel to 5-bit via the 3-bit index of `0,36,73,109,146,182,219,255` and `k_3to5 = 0,4,9,13,18,22,27,31`), `compare(host, saturn, offset) -> int`, `find_offset(host, saturn, radius=24) -> tuple[int, int]` (the offset with fewest mismatches of the host's 320×224 inside the Saturn frame).
- Produces: `capture.sh FRAME LABEL [RENDER]` → `local/exp97/pic/<LABEL>-<FRAME>.ppm` (Saturn), and `host_frame.sh FRAME` → `local/exp97/pic/host-<FRAME>.ppm` (host, `--ppm-all-sprites`, route cut after FRAME, `--ppm-every FRAME`).

- [ ] **Step 1: Write the failing tests** in `tests/unit/test_picture_compare.py`: `test_levels_match_for_each_genesis_level` (for i in 0..7: `host_level(lut[i]) == saturn_level((k_3to5[i] << 3) | (k_3to5[i] >> 2))`); `test_compare_counts_one_changed_pixel` (synthetic 320×224 host, 352×240 Saturn copy at offset 16,8 with one pixel changed → 1); `test_find_offset_recovers_16_8`.
- [ ] **Step 2: Run** `./invenv.sh python -m pytest -q tests/unit/test_picture_compare.py` — expect FAIL.
- [ ] **Step 3: Implement** `picture_compare.py` (PPM read via `tools.saturn.ppm_tools.read_ppm`, diff via `write_png`: mismatches red on a darkened host image).
- [ ] **Step 4: Run** — expect PASS.
- [ ] **Step 5: Implement `BENCH_STOP_FRAME`** in `main.c` (after the present of frame N: loop on `vdp2_sync_wait()`), passed through `Makefile` (`-DBENCH_STOP_FRAME=$(BENCH_STOP_FRAME)` when set) and `build.sh` (`--env BENCH_STOP_FRAME`).
- [ ] **Step 6: Write `capture.sh`**: build as EXP-0096's `measure.sh` with `BENCH_STOP_FRAME=$1` (and `RENDER=$3` once Task 6 exists); `NO_CAPTURE=1 FAST=1 FAST_DIV=2 MEDNAFEN_ARGS='-ss.cart extram4 -ss.dbg_cem full -autosave 1' tools/saturn/run_bench.sh` for `FRAME / 59.92 + 60` emulated seconds; resume as `research/experiments/EXP-0083/step.sh` does for 4 wall seconds with `-qtrecord`; extract the last frame unscaled (`ffmpeg -sseof -0.3 -i capture.mov -frames:v 1 -pix_fmt rgb24 OUT.ppm`); delete the `.mov` and the build folder.
- [ ] **Step 7: Write `host_frame.sh`** (host built as `EXP-0096/host-stats.sh` does, route cut as `EXP-0096/step-hist.sh` does).
- [ ] **Step 8: Check one frame**: `capture.sh 8489 base`, `host_frame.sh 8489`, `picture_compare.py --find-offset` — record the offset (it is fixed for all later comparisons) and the mismatch count.
- [ ] **Step 9: Commit** `Picture checks at a chosen frame (EXP-0097)`.

### Task 4: The VDP take hook

**Files:**
- Modify: `src/mdrt/md_vdp.h`, `src/mdrt/md_vdp.c` (`vdp_run_dma_68k`, the VSRAM DMA, `md_vdp_data_write16`)
- Test: `tests/c/test_md_vdp.c`

**Interfaces:**
- Produces: `enum { MD_VDP_TAKE_VRAM = 0u, MD_VDP_TAKE_VSRAM = 1u };`, `typedef bool (*md_vdp_take_fn)(void *ctx, unsigned target, uint16_t addr, const uint8_t *src, uint32_t bytes);`, fields `md_vdp_take_fn take; void *take_ctx;` in `md_vdp_t` (NULL after `md_vdp_init`). Called with the source bytes in bus order: per contiguous run of the work RAM fast path of a 68000→VRAM DMA (`vdp_run_dma_68k`; ROM sources are not offered in phase 1); once for a 68000→VSRAM DMA whose work RAM source does not wrap; per word for data port writes to VRAM or VSRAM (2 bytes). When it returns true, that run or word is not stored (no VRAM copy, tile marking or sprite cache sync); addresses, registers 19–22, `code`, `dma_bytes_total` and `dma_started*` end exactly as without the hook.

- [ ] **Step 1: Write the failing tests**: `test_take_claims_wram_dma_to_vram` (take claims `[0xD400, 0xD680)`; a 320-word work RAM DMA to `$D400` → one call, addr `0xD400`, 640 bytes, `src == wram + off`; VRAM and `sat[]` unchanged; registers 19–22, `addr`, `dma_started_len`, `dma_bytes_total` equal to a second VDP run without the hook); `test_take_declined_copies_as_before` (take returns false → VRAM and `sat[]` equal to the hookless run); `test_take_data_port_word` (data port write of `$1234` at `$D400` → call with bytes `12 34`, VRAM unchanged, `addr` advanced by register 15); `test_take_vsram_dma` (40-word DMA to VSRAM → one call, 80 bytes, `vsram[]` unchanged, end state equal to the hookless run).
- [ ] **Step 2: Run** `-k md_vdp` — expect FAIL.
- [ ] **Step 3: Implement** the hook at the three places.
- [ ] **Step 4: Run** — expect PASS; whole pytest suite; `research/experiments/EXP-0096/parity.sh` → six `PARITY OK`.
- [ ] **Step 5: Commit** `md_vdp: take hook for renderer transfers (EXP-0098)`.

### Task 5: SoR2 table snapshots

**Files:**
- Create: `saturn/port/sor2_tables.h`, `saturn/port/sor2_tables.c` (no Yaul dependency)
- Test: `tests/c/test_sor2_tables.c` (suite entry with sources `saturn/port/sor2_tables.c`, `src/mdrt/md_vdp.c`; include path `saturn/port`)

**Interfaces:**
- Consumes: `md_vdp_take_fn`, `MD_VDP_TAKE_*` (Task 4), `md_vdp_satb`, `md_vdp_hscb`.
- Produces:
  ```c
  typedef struct {
      uint8_t sat[0x280];      /* sprite table, bus order */
      uint8_t hscroll[0x400];  /* line scroll table, bus order */
      uint16_t vsram[40];
      bool sat_changed, hs_changed, vs_changed;
  } sor2_tables_t;
  extern sor2_tables_t sor2_tables;
  void sor2_tables_reset(void);
  bool sor2_tables_take(void *ctx, unsigned target, uint16_t addr, const uint8_t *src, uint32_t bytes);
  ```
  `ctx` is the `md_vdp_t *`. Claims: VRAM `[satb, satb + (H40 ? 0x280 : 0x200))` and `[hscb, hscb + 0x400)` from the registers at the call; all of VSRAM. A run inside a claim is copied into the snapshot (setting `*_changed` only when bytes differ) and taken (true). A run that overlaps a claim but is not inside it copies the overlap into the snapshot and returns false (the emulated VDP stores the whole run too). Anything else: false.

- [ ] **Step 1: Write the failing tests**: `test_tables_take_sprite_table` (640 bytes at `satb` → true, snapshot equal, `sat_changed`; same bytes again → `sat_changed` stays false after a reset of the flag); `test_tables_take_line_scroll`; `test_tables_take_vsram_word`; `test_tables_partial_overlap_declines` (a run from `satb - 32` of 64 bytes → false, snapshot's first 32 bytes updated); `test_tables_follow_register_bases` (register 5 moved → the old range declines, the new one is taken); `test_tables_h32_sprite_table_size` (register 12 bit 0 clear → bytes 0x200–0x27F of the old claim decline).
- [ ] **Step 2: Run** `-k sor2_tables` — expect FAIL.
- [ ] **Step 3: Implement** `sor2_tables.c`.
- [ ] **Step 4: Run** — expect PASS.
- [ ] **Step 5: Commit** `sor2_tables: snapshots of the per-frame tables (EXP-0098)`.

### Task 6: The conversion reads the snapshots (`RENDER=native`)

**Files:**
- Modify: `saturn/port/saturn_video.c` (`build_vdp1_sprites`, the `sprites_stale` decision in `saturn_video_present`, the hscroll reads in `sync_planes` and `sync_scroll_registers`, the VSRAM reads in `sync_scroll_registers`)
- Modify: `saturn/port/main.c` (after each `md_system_init` for SoR2: `vdp->take = sor2_tables_take; vdp->take_ctx = vdp; sor2_tables_reset();` under `PORT_RENDER_NATIVE`)
- Modify: `saturn/port/Makefile` (`RENDER=native` → `-DPORT_RENDER_NATIVE` and `sor2_tables.c`), `saturn/port/build.sh` (`RENDER` default `emulated`; pass it; copy `sor2_tables.[ch]`)

**Interfaces:**
- Consumes: `sor2_tables` (Task 5).
- Produces: build switch `RENDER=emulated|native` (default `emulated` until phase 2 passes its picture checks).

Under `PORT_RENDER_NATIVE`: sprite words 0–3 come from `sor2_tables.sat` (big-endian pairs) instead of `vdp->sat[]` and `read_vram_word`; `sprites_stale` uses `sor2_tables.sat_changed` in place of `vdp->sat_dirty` and clears it after a build; line scroll words come from `sor2_tables.hscroll` (offset from `hscb`) and `update_hs` is also set by `sor2_tables.hs_changed` (cleared after the update); `vs_a`, `vs_b` come from `sor2_tables.vsram[0]`, `[1]`. Nothing else changes.

- [ ] **Step 1: Build both** with `BENCH_VERIFY=1` and without `BENCH_PACED` (an unpaced run, whose video digest sequence does not depend on timing; `tools/saturn/bench_vseq.py`): `RENDER=emulated` and `RENDER=native`, same prep (`local/exp93/prep-runners`).
- [ ] **Step 2: Run both** on `air` (`NO_CAPTURE=1 FAST=1`, `-autosave 1`) and read `VSEQ` with `./invenv.sh python -m tools.saturn.bench_vseq STATE` — expect equal digests, final work RAM `100CB2FD`, 174,180 frames.
- [ ] **Step 3: Commit** `saturn_video: per-frame tables from snapshots, RENDER=native (EXP-0098)`.

### Task 7: Baseline and phase 1 measurement, recorded

**Files:**
- Create: `research/experiments/EXP-0097/README.md`, `research/experiments/EXP-0098/README.md`, `research/experiments/EXP-0098/measure.sh` (EXP-0096's with `RENDER` passed through)
- Modify: `docs/superpowers/specs/2026-12-02-sor2-saturn-renderer-design.md` (accepted differences list), `TASKS.md`, `research_log.md`, `docs/discoveries.md`, `docs/known_unknowns.md`

- [ ] **Step 1: Baseline pictures** (EXP-0097): `capture.sh F base emulated` and `host_frame.sh F` for F in `8489,29725,39894,53606,69069,80514,88986,95439,96000,97500,99000,106987,118784,127586,135953,160902,168086` (four captures at a time); `picture_compare.py --offset X,Y --diff` each. Expected known difference: per-column vertical scroll (the conversion applies only `vsram[0]`, `vsram[1]`) in the sway fight; list every difference found with its diff image in the design's accepted-differences list or in `docs/known_unknowns.md` if unexplained.
- [ ] **Step 2: Record EXP-0097** (census summary; that `md_vdp.c` does not model the sprite collision and overflow status bits, so nothing in the game can depend on them; offset, per-checkpoint mismatches, differences), commit and push.
- [ ] **Step 3: Measure phase 1**: `RENDER=emulated` and `RENDER=native` `measure.sh` runs on `air` (paced, as EXP-0096); scoreboard (`EXP-0091/scoreboard.py`), areas (`EXP-0092/areas.py local/exp93/stages-runners.txt`), mean step + conversion.
- [ ] **Step 4: Pictures for phase 1**: `capture.sh F p1 native` at the 17 checkpoints; mismatches must equal the baseline's at every checkpoint.
- [ ] **Step 5: Profile** the sway fight's crowded stretch with `RENDER=native` (`EXP-0096/sample.sh` with `RENDER=native`, frames 95,400–99,600) for the phase 2 plan.
- [ ] **Step 6: Record EXP-0098** (VSEQ equality, parity, measurements, profile), update ledgers, delete build folders and captures, commit and push.
