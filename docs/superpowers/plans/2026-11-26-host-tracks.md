# Host Tracks Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Six independent pieces of host work that prepare the projects after the first console card: a function replay harness, a music driver census, a heavier route, two source studies and a chaos build.

**Architecture:** Each track is one task for one Opus 5.5 subagent in its own git worktree, with its own experiment record. Tracks do not depend on each other. H6 alone needs code from the card plan (its Task 7).

**Tech Stack:** C11 host tools built with `clang` as `tools/mdrt/route_parity.sh` does, Python 3.12 with `./invenv.sh`, the World cartridge at `local/inputs/streets-of-rage-world.gen`.

**Spec:** [docs/superpowers/specs/2026-11-26-first-console-card-design.md](../specs/2026-11-26-first-console-card-design.md), section "Host tracks, alongside". The card plan is [2026-11-26-first-console-card.md](2026-11-26-first-console-card.md).

## Global Constraints

- Follow `AGENTS.md`: one hypothesis per experiment, exact commands and tool versions recorded, evidence labels from `docs/research_protocol.md`.
- Work in the track's own worktree. Do not run Saturn builds (`saturn/*/build.sh`), Docker or Mednafen: ask the coordinating session, which queues them. H6 is the exception noted in its task.
- Do not download archives or binaries, and do not vendor outside code, without Colin's approval through the coordinating session. Reading public repositories through the web is allowed. Record every outside source in `docs/references.md` with URL, revision and license.
- `pytest` tests use synthetic data only. Tools that need the cartridge are scripts, and say so in their usage text.
- Exact timing mode only, unless the card plan's Task 1 has merged and the task says otherwise.
- The cartridge, traces and captures stay under `local/`. Tracked records hold addresses, counts and hashes only, never cartridge bytes beyond short disassembly excerpts needed to identify a routine.
- Each track ends with its record at `research/experiments/EXP-00NN/README.md`, a line in `research_log.md`, a commit, and a report to the coordinating session. The coordinating session merges and pushes.
- Run `./invenv.sh pytest -q`, `./invenv.sh ruff check tools tests` and `./invenv.sh mypy` before the final commit.

## Review Focus

1. **A routine that does not return by `RTS` to its caller** (it jumps away, or pops its return address). Expected: the replay harness reports the capture as unsupported, with its address and frame, and goes on. Test in H1.
2. **A routine that writes outside work RAM** (VDP, YM2612, Z80 RAM). Expected: the harness compares the ordered list of such writes, not only work RAM. Test in H1.
3. **Music driver code that also runs outside the per-frame call** (an initialisation call from game code). Expected: the census counts by call context, and lists such calls separately. Check in H2.
4. **A scripted route on which the player dies or the stage ends early.** Expected: the track's record shows checkpoint images proving the heavy window is ordinary play with enemies on screen. Check in H3.
5. **A source study that reports a setting or API from memory.** Expected: every claim carries a file path, line range and revision. Check in H4 and H5.

---

### Task H1: Function replay harness (EXP-0036)

**Files:**
- Create: `tools/mdrt/replay.h`, `tools/mdrt/replay_capture.c`, `tools/mdrt/replay_run.c`, `tools/mdrt/replay.sh`, `tests/c/test_replay.c`
- Modify: `tests/unit/test_mdrt_c_suite.py`
- Create: `research/experiments/EXP-0036/README.md`

**Interfaces:**
- `replay.h`:
  ```c
  typedef struct {
      uint32_t frame;
      uint32_t d[8], a[8];
      uint16_t sr;
      uint32_t pc;                      /* the routine's entry */
      uint8_t wram[0x10000];
  } replay_state_t;
  typedef struct { uint32_t addr; uint32_t value; uint8_t size; } replay_write_t;
  typedef struct {
      replay_state_t end;               /* state at return */
      uint64_t cycles;                  /* from entry to return */
      uint32_t write_count;             /* bus writes outside work RAM, in order */
      replay_write_t writes[4096];
      bool supported;                   /* false: did not return to its caller */
  } replay_result_t;
  /* Run from `in` until the routine returns to its caller (PC == the return
   * address on the entry stack and A7 == entry A7 + 4) or `max_insns` pass. */
  void replay_reference(const uint8_t *rom, uint32_t rom_size, const replay_state_t *in,
                        uint32_t max_insns, replay_result_t *out);
  /* A replacement under test. */
  typedef void (*replay_candidate_fn)(const uint8_t *rom, uint32_t rom_size,
                                      const replay_state_t *in, replay_result_t *out);
  /* 0 when equal; otherwise a bit mask: 1 registers, 2 SR, 4 work RAM, 8 cycles, 16 writes. */
  unsigned replay_compare(const replay_result_t *ref, const replay_result_t *got);
  ```
- `replay_capture`: the route runner with `--capture ADDR:EVERY:MAX FILE`; it writes a `replay_state_t` at every `EVERY`th entry to `ADDR`, up to `MAX`. Arguments otherwise as `run_mdrt`.
- `replay_run ROM CAPTURES {aot|fault}`: replays each capture through the interpreter and through the candidate, prints one line per difference (`capture <n> frame <f> mask <m>`), a final `captures <n> unsupported <u> different <d>`, and exits 1 when `d > 0`. Candidate `aot` runs the translated code (`m68k_aot_run`) from the same state; candidate `fault` is `aot` with one work RAM byte flipped at the end.
- `replay.sh ADDR OUT_DIR`: generates the translated code, builds both tools, captures on the 2,580-frame USA route and runs both candidates.

- [ ] **Step 1: Write the failing tests** in `tests/c/test_replay.c` with a synthetic ROM:
  - A routine `ADDQ.W #1,(A0); RTS` entered with A0 pointing into work RAM: `replay_reference` returns `supported`, the word is incremented, `cycles == 28`, `write_count == 0`.
  - A routine `MOVE.W D0,$C00000; RTS`: `write_count == 1`, `writes[0].addr == 0xC00000`, `size == 2` (Review Focus 2).
  - A routine `ADDQ.L #4,A7; JMP (A1)`: `supported == false` (Review Focus 1).
  - `replay_compare` of a result with itself is 0; with one work RAM byte changed it is 4; with `cycles` changed it is 8; with a write's value changed it is 16.
- [ ] **Step 2: Run** `./invenv.sh pytest tests/unit/test_mdrt_c_suite.py -q`. Expected: fail to compile.
- [ ] **Step 3: Implement** the three C files and the script. The reference and the candidate each get their own bus over a copy of the state; writes outside work RAM are logged and otherwise ignored, reads outside ROM and work RAM return 0 and are logged as unsupported if any occur.
- [ ] **Step 4: Run the tests.** Expected: pass.
- [ ] **Step 5: Pick the routine.** Prefer a routine that contains one of the batch kernels of `tools/m68k/aot_kernels.py`, so the candidate exercises hand-written code. It must be entered by `JSR`/`BSR`, return by `RTS`, and read no memory-mapped register. If no kernel routine qualifies, take the most-run entry of `saturn/port/sor1_aot_profile.txt` that does. Record how it was chosen.
- [ ] **Step 6: Run** `tools/mdrt/replay.sh ADDR local/mdrt/exp36/run1`.
  Expected: candidate `aot` prints `different 0` and exits 0; candidate `fault` reports every capture with mask 4 and exits 1.
- [ ] **Step 7: Write the record and commit.**

---

### Task H2: Music driver census (EXP-0037)

**Files:**
- Create: `tools/mdrt/access_census.py`, `tests/unit/test_access_census.py`
- Modify: `tools/mdrt/run_mdrt.c` (a debug-build option only)
- Create: `research/experiments/EXP-0037/README.md`

**Interfaces:**
- `run_mdrt`, in `-DMDRT_TRACE_HOOK` builds only: `--access-log FILE FIRST LAST` writes, for frames `FIRST..LAST`, binary records `{ uint32_t pc; uint32_t addr; uint8_t kind; }` (`kind`: 0 instruction start, 1 read, 2 write) for every instruction and every work RAM access.
- `access_census.py`:
  ```python
  def call_spans(records: Iterable[Record], entry: int) -> list[tuple[int, int]]   # index ranges inside calls to `entry`
  def census(records: Sequence[Record], spans: Sequence[tuple[int, int]]) -> Census
  # Census: insns_inside, insns_outside, read_inside, write_inside, read_outside, write_outside (sets of addresses)
  def overlap(c: Census) -> dict[str, list[int]]   # "inside writes / outside reads", "outside writes / inside reads", "both write"
  ```

- [ ] **Step 1: Write the failing tests** with synthetic records: a span is found from an entry PC to the matching return, nested calls stay inside it; an address written inside and read outside appears under `"inside writes / outside reads"`; an address touched only inside appears in no overlap list.
- [ ] **Step 2–4:** Run to fail, implement, run to pass.
- [ ] **Step 5: Find the driver's entry.** Log the combat window (frames 1921–2580 of the USA route). The driver is the routine, called once per frame from the vertical interrupt handler at `0x19D16`, inside which the YM2612 (`0xA04000`–`0xA04003`) and PSG (`0xC00011`) writes happen. Give the entry address and the evidence (YM write counts inside against outside).
- [ ] **Step 6: Run the census** over the combat window.
  Report: the driver's share of instructions and of 68000 cycles per frame (mean, minimum, maximum); the work RAM ranges it reads and writes; the three overlap lists with the PCs that touch each address on each side; calls to driver code from outside the per-frame call, listed separately (Review Focus 3).
- [ ] **Step 7: Write the record,** with a verdict labelled by evidence tier: can the driver run apart from the game, and what would have to be handed across? Commit.

---

### Task H3: Heavier route (EXP-0038)

**Files:**
- Create: `tools/mdrt/route_load.py`, `tests/unit/test_route_load.py`
- Create: `research/experiments/EXP-0038/README.md`

**Interfaces:**
- Consumes: `run_mdrt --frame-stats FILE` (a `-DMDRT_PROFILE` host build; its columns are documented in EXP-0025's record and `tools/mdrt/run_mdrt.c`).
- `route_load.py`:
  ```python
  def busiest_window(per_frame: Sequence[int], length: int) -> tuple[int, float]   # (first frame, mean) of the window with the highest mean
  def spans_to_c(spans: str) -> str   # "180:R 120:RB" -> "{ 180, MD_BTN_RIGHT }, { 120, MD_BTN_RIGHT | MD_BTN_B },"
  ```
  CLI: `python -m tools.mdrt.route_load STATS --window 660` prints the busiest window and the per-window means.

- [ ] **Step 1: Write the failing tests:** `busiest_window([1, 1, 9, 9, 1], 2) == (3, 9.0)` (frames are 1-based); a window longer than the data raises `ValueError`; `spans_to_c("30:R 30:RB 12:S 60:-")` gives the four C entries with `MD_BTN_RIGHT`, `MD_BTN_RIGHT | MD_BTN_B`, `MD_BTN_START`, `0`; an unknown button letter raises `ValueError`.
- [ ] **Step 2–4:** Run to fail, implement, run to pass.
- [ ] **Step 5: Extend the route.** Starting from the 2,580-frame USA route's spans (`tools/mdrt/route_parity.sh`), add spans that take Axel further into Stage 1 with enemies on screen, and call the police special with button A at least once while enemies are present. Keep the player alive. Iterate with `run_mdrt`, looking at checkpoint images (convert PPMs with `tools/mdrt/diff_ppm.py` or `sips`) to see the play state.
- [ ] **Step 6: Choose the window.** The heavy window is the 660 consecutive frames with the highest mean of non-idle instructions per frame. Report its mean and maximum beside the combat window's (frames 1921–2580).
  Expected: a mean at least 20% above the combat window's. If the stage offers nothing heavier within reach of a scripted route, say so and give the best found.
- [ ] **Step 7: Verify repeatability:** two runs give identical summary lines and work RAM traces. Save checkpoint images at the window's start, middle and end under `local/mdrt/exp38/` and describe them in the record (Review Focus 4).
- [ ] **Step 8: Write the record** with the span string, its C table form, the summary line, the window, and the per-frame load figures. Commit.

---

### Task H4: Emulator cache timing study (EXP-0039)

**Files:**
- Create: `research/experiments/EXP-0039/README.md`
- Modify: `docs/references.md`

No code. Read the sources through their public repositories.

- [ ] **Step 1: Mednafen 1.32.1, Saturn module.** Establish, with file paths and line ranges at the 1.32.1 revision:
  - how an instruction fetch is timed when the address is cached, and when it is cache-through;
  - whether instruction cache misses are modelled, and under what condition (a per-game setting, a database, a build option);
  - how data read misses and stores are timed for High WRAM, Low WRAM and the B-bus;
  - whether the cache control bits for replace-disable and two-way mode are honoured.
- [ ] **Step 2: Ymir at the revision Emir 0.4.0 uses** (see EXP-0015's record for the core's identity). The same four questions, and any user option for cache emulation and how the libretro core exposes it.
- [ ] **Step 3: Predict.** For each emulator, state which of the console's observations it should reproduce and which it should not: large once-per-frame code 1.6–1.7 times slower than Mednafen's default model, small hot routines 1.2–1.3 times (EXP-0034, "Result: `SOR1-PROF` on the console").
- [ ] **Step 4: Recipe.** For the most promising candidate, write what it would take to run the `SOR1-PROF` image under full cache modelling: a setting, or a source change with the exact lines and the build steps on macOS arm64. Do not download or build; the coordinating session asks Colin first.
- [ ] **Step 5: Write the record** (every claim cited; anything not found marked Unknown), add the sources to `docs/references.md`, commit (Review Focus 5).

---

### Task H5: Satiator card writes (EXP-0040)

**Files:**
- Create: `research/experiments/EXP-0040/README.md`
- Modify: `docs/references.md`

No code in this task. Read the published Satiator sources through the web.

- [ ] **Step 1: Find the interface.** Establish, with repository, revision, file paths and line ranges:
  - whether a program booted from a disc image under the Satiator's drive emulation can switch the cartridge to a mode that offers file operations, and how;
  - the calls for creating, writing and closing a file, and their limits (path, size, block size);
  - what happens to drive emulation after the switch, and whether the program can keep running from memory;
  - the license of the code that would have to be included in our image.
- [ ] **Step 2: Fit.** Describe how the route benchmark would use it at its end: after the report is on screen, write one text file of at most 64 KiB. Name the risks (firmware versions, the card's filesystem, a failed write leaving the report unreadable) and how the image would stay safe without it.
- [ ] **Step 3: Propose a test image** in the record: files, the outside code needed and its license, and the pass criterion (a file with known contents appears on the card). Do not build it: including outside code needs Colin's approval.
- [ ] **Step 4: Write the record** (Review Focus 5), add the sources to `docs/references.md`, commit.

---

### Task H6: Chaos build (EXP-0041)

**Depends on:** the card plan's Task 7 (the sampling profiler) merged to `main`.

This task edits `saturn/port/main.c` and runs Saturn builds and Mednafen. The coordinating session runs it itself, or hands it to one subagent while no other Saturn build is queued.

**Files:**
- Modify: `saturn/port/main.c`, `saturn/port/sampler.c`, `saturn/port/sampler.h`, `saturn/port/Makefile`, `saturn/port/build.sh`
- Create: `research/experiments/EXP-0041/README.md`

**Interfaces:**
- `BENCH_CHAOS={1|2}` for `build.sh` (`-DBENCH_CHAOS=n`), Mednafen runs only:
  - `1`: jitter. The sampler's interrupt runs through the whole route with a period that changes on every interrupt, taken from a 16-bit linear-feedback sequence, between 5 and 60 ticks. The MACH/MACL guard stays.
  - `2`: jitter, and each wrapper of a BIOS-dispatched SCU handler (`scu_wrap_<n>` in `main.c`) writes `0xDEADBEEF` to MACH and `0x0BADF00D` to MACL after the handler returns, where the guard would restore them.
- Stack watermark, in every `PORT_BENCH` build: at start the master stack below the current stack pointer down to `0x06002000` is filled with `0x5A`; the final screen shows `STACK <bytes>`, the deepest use found.

- [ ] **Step 1: Implement** the switch and the watermark.
- [ ] **Step 2: Build and run with `BENCH_CHAOS=1`** (`PORT_BENCH=1 BENCH_PACED=1 BENCH_COMBAT=1 BENCH_CHECK=1`).
  Expected: `WRAM 20D29C91`, all 258 checks OK, and a `STACK` figure well under the 8 KiB between `0x06002000` and `0x06004000`. Run it three times; all three must pass.
- [ ] **Step 3: Build and run with `BENCH_CHAOS=2`.**
  Expected: the checks fail (`BAD` with a first bad frame). If they pass, the forced fault is not reaching the emulation: find out why before going on, because the checks would then not have caught EXP-0034's fault either.
- [ ] **Step 4: Build once without `BENCH_CHAOS`** and confirm the exact result and the same `STACK` line, so the watermark costs nothing visible.
- [ ] **Step 5: Write the record** with the three results and the stack figure; add the stack figure to `docs/discoveries.md` beside D-034. Commit.
