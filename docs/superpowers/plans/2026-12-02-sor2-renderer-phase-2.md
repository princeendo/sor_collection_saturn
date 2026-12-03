# SoR2 Saturn Renderer — Phase 2 Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Move SoR2's sprites, scroll and palette into one renderer module, `saturn/port/sor2_render.c`. It reads the per-frame tables more cheaply than phase 1's snapshots do, draws the sway fight's column scroll, and becomes the default render. This is EXP-0099.

**Architecture:** Phase 1's `sor2_tables` becomes `sor2_render`. Its snapshots are stored as host-order 16-bit words; on the SH-2 that is a plain `memcpy` from work RAM. Its claim window is cached and follows registers 5, 12 and 13, and it now also claims CRAM. The sprite command builder and the line scroll conversion are pure functions in that module, so they can be tested on the host. `saturn_video.c` still owns the VDP1/VDP2 memory, the queues and the VBlank commit, and calls the module under `RENDER=native`. The emulated path is unchanged and stays the comparison baseline. Host builds never set the hook.

**Tech Stack:** C11 (SH-2 via the Yaul SDK in Docker; clang on the host), Python 3 via `./invenv.sh` (standard library only), Mednafen 1.32.1, ffmpeg.

**Spec:** `docs/superpowers/specs/2026-12-02-sor2-saturn-renderer-design.md`

**Starting point:** EXP-0098 (commit `80c873d`).
- `RENDER=native` gives 4.3 hitches a minute on `air`.
- The sway fight's crowded stretch takes 3,234 ticks a frame and loses 46 refreshes.

**The native crowd profile** (`local/exp98/lines-crowd-native.txt`):

| Costs this plan targets | Share of the frame |
| --- | ---: |
| `build_vdp1_sprites` | 4.18% |
| `hs_word` | 1.92% |
| `sat_word` | 1.57% |
| `keep` | 1.27% |
| `memcpy` | 1.16% |
| `sor2_tables_take` | 1.04% |
| `sync_planes` | 1.20% |

`upload_tiles` is under 0.65%.

**Departure from the design's phase 2:** characters on arrival (`rnd_tiles`) move to phase 3. This follows phase 1's precedent of moving the palette.
- Since EXP-0098, claimed tables no longer dirty guest tiles. Tile uploads now happen only for the ROM tile streams (about one every 7 frames) and scene loads, and the profile puts them under 0.65%.
- Taking tiles out of the guest VRAM also takes away the source that the second VDP1 store's catch-up and the plane maps read. That source has to move together with phase 3's maps and scene loads.

**Expected gain** (an estimate, not a gate): the read and take costs above shrink by about 3% of a crowded frame, roughly 100 ticks in the crowded stretch. The sprite builder's own cost is left for phase 5's profile-led decision (approach 2, or one command per sprite with converted characters). This phase alone is not expected to reach full speed.

## Global Constraints

- **68000 time and work RAM unchanged:** both renders pass the work RAM checks every 60 frames against `local/exp93/prep-runners`, with final work RAM `100CB2FD`.
- **Host runtime unchanged:** `research/experiments/EXP-0096/parity.sh` gives `PARITY OK` (exact with `NATIVE PARITY OK`, bulk, transfer, and the three whole-game routes).
- **Video output identical between renders** (Tasks 1–5): `research/experiments/EXP-0099/verify.sh` prints the same VSEQ for both renders. The emulated render's VSEQ stays `ED5B4A19`, and `marks.py` finds 0 differing marks in all four parts.
- **Every sprite shown** (Colin, 2026-12-02). Pictures are compared with `--ppm-all-sprites` host frames at offset 0,8, using EXP-0097's `capture.sh` and `host_frame.sh`.
- **No strict-aliasing hazards** (D-087): any word access to VDP1 commands or snapshots from another type goes through `__may_alias__` types or `memcpy`.
- **Mednafen runs muted.** After figures are recorded, delete the build folders, `.mov` captures and traces.
- **No console runs.**
- **Don't edit build inputs or run scripts while a bench build chain is queued.**
- **Tests:** every new C test is listed in `tests/unit/test_mdrt_c_suite.py`, and `./invenv.sh python -m pytest -q` passes (327 tests before this plan).
- **Commit and push each task on `main`.**
- **Records:** the experiment goes in `research/experiments/EXP-0099/`. Update `TASKS.md`, `research_log.md`, `docs/discoveries.md` and `docs/known_unknowns.md` at the end.
- **Scope:** `src/mdrt` serves SoR1 and SoR3 too, so new behaviour there runs only when a hook is set. `md_vdp_store_vram` is the only new entry point.

## Review Focus

1. **Aliasing.** The builder writes `s_cmdts` (a `vdp1_cmdt_t` array) as 32-bit words from another translation unit, and `retarget_sprite_cmds` then reads `cmd_srca` as a 16-bit field. This is D-087's failure with LTO. Pinned by the `rnd_word_t` type (Task 2) and the VSEQ equality in Task 5.
2. **Base moves.** The game writes registers 5, 12 or 13 with no VRAM write after. The conversion must not draw from the old base's snapshot. Pinned by `test_render_sync_bases_on_register_only_change` (Task 4).
3. **Data-port words into CRAM.** The game sets one color through the data port between palette DMAs (flashes). The renderer must see it, not only DMAs. Pinned by `test_take_cram_data_port_word` (Task 3).
4. **Byte order.** Snapshots are host-order words. The host (little-endian) tests must see the same values the SH-2 sees. Pinned by `test_render_words_are_values` (Task 1).
5. **Odd CRAM run.** A CRAM DMA that wraps past color 63, or whose source wraps work RAM, must not be taken whole. Pinned by `test_take_cram_dma_wrap_declines` (Task 3).

---

### Task 1: `sor2_render` replaces `sor2_tables`: word snapshots and a cached claim window

**Files:**
- Rename (`git mv`): `saturn/port/sor2_tables.[ch]` → `saturn/port/sor2_render.[ch]`, and `tests/c/test_sor2_tables.c` → `tests/c/test_sor2_render.c`
- Modify: `saturn/port/saturn_video.c` (`sat_word`, `hs_word`, `vs_word` and the changed flags under `PORT_RENDER_NATIVE`), `saturn/port/main.c`, `saturn/port/Makefile`, `saturn/port/build.sh` (the file copies), `tests/unit/test_mdrt_c_suite.py`

**Interfaces:**
- Produces, in `sor2_render.h`:

```c
typedef struct {
    uint16_t sat[320];      /* sprite table words, host order (H32 uses 256) */
    uint16_t hscroll[512];  /* line scroll table words, host order */
    uint16_t vsram[40];     /* 11-bit values */
    uint16_t cram[64];      /* Task 3: colors masked 0x0EEE */
    uint32_t cram_changed[2]; /* Task 3: bit i of word i>>5: color i changed */
    uint16_t satb, sat_bytes, hscb; /* claimed window; sat_bytes 0 = none yet */
    bool sat_changed, hs_changed, vs_changed;
} sor2_render_t;
extern sor2_render_t sor2_render;
void sor2_render_reset(void);
bool sor2_render_take(void *ctx, unsigned target, uint16_t addr, const uint8_t *src, uint32_t bytes);
```

- `sor2_render_reset` clears everything, including the flags, which stay false (phase 1's ruling). `sat_bytes = 0` means no window has been taken yet.
- **Take:**
  - The window is recomputed only when register 5, 12 or 13 differs from the cached values: one compare of three bytes per call.
  - A run that is wholly outside both claims returns false before any copy.
  - Bytes are copied into words: `memcpy` where `__BYTE_ORDER__` is big-endian, and a swap loop otherwise. The copy goes through a helper, `static void copy_be16(uint16_t *dst, const uint8_t *src, uint32_t bytes)`.
  - The phase 1 semantics stay: compare before copying, set the changed flag, and decline a partial overlap.
- **Readers:** `sat_word`, `hs_word` and `vs_word` become plain array reads, `sor2_render.sat[i * 4 + k]` and `sor2_render.hscroll[(off >> 1) & 511]`.

- [ ] **Step 1: Rename and move the tests over.** `git mv` the three files. Rename the identifiers (`sor2_tables*` → `sor2_render*`) everywhere, including the six phase 1 tests and the suite entry. Change the phase 1 tests' byte compares (`memcmp(sor2_tables.sat, g_src, 640)`) to word compares: element i equals `(g_src[2i] << 8) | g_src[2i+1]`.
- [ ] **Step 2: Write the failing test** `test_render_words_are_values`. Take bytes `12 34 56 78` at `$D400`. Expect `sor2_render.sat[0] == 0x1234` and `sat[1] == 0x5678`. The same check goes through the line scroll claim at `$D800` into `hscroll[0..1]`.
- [ ] **Step 3: Run** `./invenv.sh python -m pytest -q tests/unit/test_mdrt_c_suite.py -k sor2_render`. Expected: FAIL. The words still hold bytes, or the build fails on the new fields.
- [ ] **Step 4: Implement the word copy, the cached window and the early out.** Use the plain array readers in `saturn_video.c`.
- [ ] **Step 5: Run** the same command, then the whole suite. Expected: PASS.
- [ ] **Step 6: Build check.** `GAME=sor2 RENDER=native saturn/port/build.sh` and `RENDER=emulated` both build (non-bench). Then delete the build folders.
- [ ] **Step 7: Commit** `sor2_render: word snapshots, cached claim window (EXP-0099)`.

### Task 2: The sprite command builder in `sor2_render.c`

**Files:**
- Modify: `saturn/port/sor2_render.[ch]` and `saturn/port/saturn_video.c`. Under native, `build_vdp1_sprites` is replaced by a call; the head words are made once with the Yaul setters, as now.
- Test: `tests/c/test_sor2_render.c`

**Interfaces:**
- Consumes: `sor2_render.sat` (Task 1).
- Produces:

```c
typedef uint32_t __attribute__((__may_alias__)) rnd_word_t;
typedef struct {
    uint32_t head[32][2]; /* words 0-1 by priority<<4 | palette<<2 | vflip<<1 | hflip */
    uint32_t tail[4];     /* words 4-7, the same in every sprite command */
} rnd_sprite_words_t;
/* Sprite commands into cmds[first..limit), Mega Drive link order back to
 * front; returns the slot after the last command written. */
uint16_t sor2_render_build_sprites(const rnd_sprite_words_t *w, bool h40, uint16_t srca_base,
                                   rnd_word_t (*cmds)[8], uint16_t first, uint16_t limit);
```

- `srca_base` is `VDP1_CHARS_BASE(store) >> 3`. A command's word 2 is `((srca_base + tile * 4) << 16) | (1 << 8) | height`, where height is `v_cells * 8` for a column command and 8 for a per-cell command. Word 3 is `(x << 16) | (uint16_t)y`.
- The output is the same as today's `build_vdp1_sprites`:
  - link walk with a loop guard, up to 80 entries in H40 and 64 in H32;
  - culling against 320 × 224;
  - one command per 8-pixel column when `col_tile + v_cells <= 2048`, otherwise one per cell;
  - flips as today;
  - stops at `limit`.

The caller writes the end command and counts it.

- [ ] **Step 1: Write the failing tests:**
  - `test_build_sprites_back_to_front`: links 0→2→1. The commands appear for sprite 1, then 2, then 0.
  - `test_build_sprites_columns_and_hflip`: a 3×2-cell sprite at tile 100, hflip. There are 3 commands; the first has tile 104 at x0 and the last tile 100 at x0+16; height 16; `head[1]` words.
  - `test_build_sprites_culls_offscreen`: y = 128 + 224 gives no command; x = 128 − 32 for a 4-cell-wide sprite gives no command; partial columns are kept.
  - `test_build_sprites_link_loop_stops`: 0→1→0 gives 2 sprites.
  - `test_build_sprites_wrap_per_cell`: a sprite at tile 2046 with v = 4 gives 4 per-cell commands with tiles 2046, 2047, 0, 1.
  - `test_build_sprites_limit`: limit = first + 3 with 10 sprites gives a return of first + 3.
- [ ] **Step 2: Run** `-k sor2_render`. Expected: FAIL (undefined `sor2_render_build_sprites`).
- [ ] **Step 3: Implement** it in `sor2_render.c` as hot code: no `VIDEO_COLD` or `Os`, and no shift by a variable amount. Use mask tables instead (EXP-0025). In `saturn_video.c`, under native, fill `rnd_sprite_words_t` once from today's `s_head_words` code and `c4`–`c7`. Call the builder with `(rnd_word_t (*)[8])s_cmdts`, `first` 2 and `limit` `MAX_VDP1_SPRITE_CMDS + 2`.
- [ ] **Step 4: Run** the suite. Expected: PASS. Then build both renders (non-bench).
- [ ] **Step 5: Commit** `sor2_render: sprite command builder (EXP-0099)`.

### Task 3: The palette through the take hook

**Files:**
- Modify: `src/mdrt/md_vdp.h`, `src/mdrt/md_vdp.c`:
  - the CRAM fast path near line 314;
  - `vdp_write_target16`'s CRAM case.
- Modify: `saturn/port/sor2_render.c`, `saturn/port/saturn_video.c`:
  - `convert_cram`;
  - the backdrop colour reads `vdp->cram[bg_idx]` in `convert_cram` and `saturn_video_present` (native reads `sor2_render.cram`).
- Test: `tests/c/test_md_vdp.c`, `tests/c/test_sor2_render.c`

**Interfaces:**
- Produces: `MD_VDP_TAKE_CRAM = 2u` in the enum. `addr` is the CRAM byte address, and `src`/`bytes` are bus-order words.
- The CRAM fast path offers the whole run only when none of these wrap:
  - the 128 KiB source window;
  - work RAM;
  - CRAM itself (`(addr & 0x7F) + 2 * len <= 0x80`).

  When taken, the VDP ends in the loop's end state without storing anything. A data-port CRAM word is offered as one 2-byte run.
- The renderer stores `value & 0x0EEE` per color. When a color changes, it sets its bit in `cram_changed`. Under native, `convert_cram` converts only those colors and clears the bits.

- [ ] **Step 1: Write the failing tests:**
  - in `test_md_vdp.c`:
    - `test_take_cram_dma`: a 64-word work RAM DMA is taken; `vdp.cram` is untouched; the address and source registers equal a hook-less run's;
    - `test_take_cram_data_port_word`;
    - `test_take_cram_dma_wrap_declines`: a CRAM start of `$70` with 16 words is not offered whole;
  - in `test_sor2_render.c`, `test_render_cram_changed_bits`: retaking the same colors sets no bit, and changing color 33 sets bit 1 of word 1.
- [ ] **Step 2: Run** `-k "md_vdp or sor2_render"`. Expected: FAIL.
- [ ] **Step 3: Implement.**
- [ ] **Step 4: Run** the suite. Expected: PASS. Then run `research/experiments/EXP-0096/parity.sh`. Expected: all `PARITY OK`.
- [ ] **Step 5: Commit** `md_vdp, sor2_render: the palette through the take hook (EXP-0099)`.

### Task 4: Claims follow base moves

**Files:**
- Modify: `src/mdrt/md_vdp.[ch]`, `saturn/port/sor2_render.[ch]`, and `saturn/port/saturn_video.c` (call the sync at the start of the native present)
- Test: `tests/c/test_md_vdp.c`, `tests/c/test_sor2_render.c`

**Interfaces:**
- Produces:
  - `void md_vdp_store_vram(md_vdp_t *vdp, uint16_t addr, const uint8_t *src, uint32_t bytes)`. It stores bus-order bytes into VRAM without offering them to the hook, with the same tile and sprite-cache bookkeeping as a DMA run (`vdp_copy_tiles` + `vdp_sync_sat_range`). It wraps at 64 KiB.
  - `void sor2_render_sync_bases(md_vdp_t *vdp)`. When register 5, 12 or 13 gives a window different from the cached one, it does three things:
    - writes the old snapshot back to VRAM with `md_vdp_store_vram`, unless `sat_bytes == 0`;
    - reloads the new window's words from `vdp->vram`;
    - sets the changed flag.
- `sor2_render_take` calls it first, replacing Task 1's recompute.

- [ ] **Step 1: Write the failing tests:**
  - `test_store_vram_bypasses_take_and_marks_tiles`: with a hook that takes everything, a store lands in `vdp.vram` and its tile is dirty.
  - `test_render_sync_bases_on_register_only_change`: take a sprite table at `$D400`, then set register 5 for `$E000` with a known table in `vdp.vram`. After `sor2_render_sync_bases`, `sat` holds the `$E000` words, `vdp.vram` at `$D400` holds the old snapshot, and `sat_changed` is set.
  - `test_render_h32_switch_resizes_claim`.
- [ ] **Step 2: Run.** Expected: FAIL.
- [ ] **Step 3: Implement.**
- [ ] **Step 4: Run** the suite and `EXP-0096/parity.sh`. Expected: PASS and `PARITY OK`.
- [ ] **Step 5: Commit** `sor2_render: claims follow base moves (EXP-0099)`.

### Task 5: Identical output, and the line scroll conversion

**Files:**
- Modify: `saturn/port/sor2_render.[ch]`, `saturn/port/saturn_video.c` (`sync_planes`' horizontal scroll block, under native)
- Create: `research/experiments/EXP-0099/verify.sh`, `measure.sh`, `hold.sh`. These are copies of EXP-0098's writing to `local/exp99`; `marks.py` is reused from EXP-0098.
- Test: `tests/c/test_sor2_render.c`

**Interfaces:**
- Produces: `void sor2_render_line_scroll(uint8_t mode, uint16_t mask_x, volatile int32_t *ls_a, volatile int32_t *ls_b)`. It writes 224 fix16 values (the integer part in the high half) per plane, exactly as today's loops do:
  - mode 2 takes words `2·(y & ~7)` and `+1` for each line;
  - mode 1 takes `2·(y & 7)`;
  - mode 3 takes `2·y`;
  - each value is `((0 − (w & 0x3FF)) & mask_x) << 16`.

  Read A and B as one 32-bit load per line where the words are adjacent, through `memcpy` or `rnd_word_t`.

- [ ] **Step 1: Write the failing tests:** `test_line_scroll_mode3`, `test_line_scroll_mode2_per_cell`, `test_line_scroll_mode1_repeats_8`. Use mask 511 and the values 0, 1 and 0x3FF; for example, the word 1 gives `(511 << 16)`.
- [ ] **Step 2: Run.** Expected: FAIL.
- [ ] **Step 3: Implement** it and call it from `sync_planes` under native.
- [ ] **Step 4: Run** the suite. Expected: PASS.
- [ ] **Step 5: Verify on the Saturn emulator.**
  - Run `EXP-0099/verify.sh emulated; EXP-0099/verify.sh native`. Expected: both show `VSEQ ED5B4A19` and work RAM `100CB2FD`.
  - Run `marks.py` on the two runs. Expected: `differing marks: 0 of 174`.
  - Any difference is a bug in Tasks 1–5. Use `hold.sh` and `cmds_diff.py` at the first differing mark.
- [ ] **Step 6: Commit** `sor2_render: line scroll conversion; renders verified equal (EXP-0099)`. Put the VSEQ lines in the message, and delete the build folders.

### Task 6: Column scroll drawn (native)

**Files:**
- Modify: `saturn/port/saturn_video.c`:
  - `saturn_video_init`'s cycle patterns and the NBG0/NBG1 scroll setup;
  - a vertical cell scroll table, two copies, committed at VBlank like the line scroll copies;
  - `sync_scroll_registers` under native.
- Modify: `saturn/port/sor2_render.c`, where `vs_changed` now drives the update.

**Interfaces:**
- Consumes: `sor2_render.vsram`, `vs_changed`, and register 11 bit 2 (VSRAM per 2-cell column).
- With bit 2 set, NBG0 takes plane A's per-column values `vsram[2c]` and NBG1 takes plane B's `vsram[2c+1]`, each for both 8-dot cells of column c. They use the VDP2 vertical cell scroll table, enabled only while bit 2 is set.
- Left to the implementer, with the pictures as the test:
  - table placement and cycle-pattern slots;
  - whether the table's value replaces or adds to the screen's vertical scroll;
  - the Genesis's partly scrolled first column.
- With bit 2 clear, the output is byte-identical to Task 5.

- [ ] **Step 1: The failing check.** `host_frame.sh 96000 97500 99000`, then `capture.sh F p2 native` for each, then `picture_compare` at offset 0,8. Expected now: 4,340, 8,791 and 6,019 mismatches (EXP-0097's baseline).
- [ ] **Step 2: Implement.**
- [ ] **Step 3: Rerun the captures.** Expected: 0 mismatches at all three. For any that remain, record the cause and its diff image in EXP-0099's accepted-differences list, for Colin's review.
- [ ] **Step 4: Rerun the verify.**
  - Run `verify.sh native`. Expected: `VSEQ ED5B4A19`, work RAM `100CB2FD`.
  - Run `marks.py` against Task 5's emulated run. Expected: parts 1–3 equal at every mark.
  - Part 4 (scroll registers) may differ only at marks inside column-scroll stretches. List each differing mark with its area.
- [ ] **Step 5: Commit** `saturn_video: column scroll through VDP2 vertical cell scroll (EXP-0099)`.

### Task 7: The other three picture differences

**Files:**
- Modify: whatever the cause is in (`saturn_video.c` or `sor2_render.c`, native)
- Create: `research/experiments/EXP-0099/state_at.sh FRAME`. It runs `run_mdrt` to the frame and prints:
  - registers 11, 12, 16, 17 and 18;
  - VSRAM;
  - the line scroll words for lines 0–223;
  - the window position;
  - the diff image's bounding box.

  It uses the existing `--ppm-all-sprites` and a register and memory dump option if `run_mdrt` has one. Otherwise, add `--dump-vdp FILE`, with a test in `test_md_vdp.c` if it touches `src/mdrt`.

- [ ] **Step 1:** Capture 118,784, 127,586 and 135,953 with `RENDER=native` after Task 6, and compare. Expected: either 0 mismatches (column scroll was the cause), or a remaining region.
- [ ] **Step 2: For each remaining region,** run `state_at.sh` and name the feature the conversion does not draw (for example per-cell horizontal scroll in the window plane, or a plane size). Record it in EXP-0099's README.
- [ ] **Step 3:** For each cause in sprites, scroll or palette, fix it and recapture. Expected: 0 mismatches. A cause in planes, window or tiles goes to the accepted-differences list as phase 3 work, with its diff image.
- [ ] **Step 4:** Rerun `verify.sh native` and `marks.py`. The expectations are the same as Task 6's Step 4.
- [ ] **Step 5: Commit** `EXP-0099: the remaining picture differences explained`.

### Task 8: Measure, picture the route, make native the default

**Files:**
- Create: `saturn/port/render_default.sh`, defining `render_default GAME RENDER`. It prints the render to use, or prints the error and returns 1. `build.sh` sources it. The default becomes `RENDER=native` for `GAME=sor2`, and `emulated` for other games. Any value other than `native` or `emulated`, or `native` for a game other than sor2, exits with `RENDER must be native or emulated (native: sor2 only)`.
- Modify: `saturn/port/Makefile`, with the same check (`$(error ...)`).
- Create: `research/experiments/EXP-0099/README.md`.
- Update: `TASKS.md`, `research_log.md`, `docs/discoveries.md` (D-089), `docs/known_unknowns.md`, and the spec's phases section. Phase 2's tile part moves to phase 3, with a one-line reason.
- Test: `tests/unit/test_build_render_switch.py`. It runs `bash -c 'source saturn/port/render_default.sh; render_default GAME RENDER'`.

- [ ] **Step 1: Write the failing test** `test_build_render_switch.py`:
  - sor2 with RENDER unset gives `native`;
  - sor1 with it unset gives `emulated`;
  - `RENDER=nativ` fails with the message above;
  - sor1 with `RENDER=native` fails.
- [ ] **Step 2: Run** `./invenv.sh python -m pytest -q tests/unit/test_build_render_switch.py`. Expected: FAIL.
- [ ] **Step 3: Implement.** Run it again. Expected: PASS, and the whole suite passes.
- [ ] **Step 4: Paced runs.**
  - Run `RENDER=emulated EXP-0099/measure.sh emulated; RENDER=native EXP-0099/measure.sh native`.
  - Run the EXP-0091 `scoreboard.py` on both.
  - Run the per-area breakdown as EXP-0098 did, into `local/exp99/areas.txt`.
  - Record refreshes, mean step plus conversion, hitches a minute, and the sway fight's crowded stretch ticks and lost refreshes.
- [ ] **Step 5: Crowd profile.** `RENDER=native research/experiments/EXP-0096/sample.sh crowd 95400 99600 2600` with `e` set to `local/exp99`: copy the script into EXP-0099 if it writes to `local/exp96`. Record the video and "bus and VDP" class shares and the new top video lines.
- [ ] **Step 6: Pictures.**
  - Capture all 17 EXP-0097 checkpoints with `capture.sh F p2 native`, four at a time, and compare them.
  - Expected: 0 mismatches, or each difference is in the accepted-differences list.
  - Regenerate the comparison page with `compare_assets.py` and republish the artifact at the same URL.
- [ ] **Step 7: Records and cleanup.**
  - Write EXP-0099's README: the result, the changes, the runs table, the picture table, the accepted differences for Colin and the reproduction.
  - Write D-089.
  - Close or refresh the known unknowns: the 26-tick emulated slowdown stays open unless this run explains it.
  - Delete the build folders, captures and traces.
- [ ] **Step 8: Commit and push** `EXP-0099: renderer phase 2 measured; RENDER=native by default`.

Deferred from EXP-0098 and not in this plan:
- the census's y range and route-scoped claims;
- `--ppm-all-sprites` changing `--frame-hash`;
- ROM-sourced DMA on the fast path (phase 3, with the tiles).
