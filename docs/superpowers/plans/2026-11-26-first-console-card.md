# First Console Card Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Build the six console images of EXP-0035 (hardware cost microbenchmarks, a sampling profile, a cache-setting run, two relaxed-timing benches and an `-Os` bench), verified in Mednafen, with a session sheet for Colin.

**Architecture:** A runtime timing mode (`exact`, `bulk`, `transfer`) is added to the 68000 core, the bus and the translator, with host tools that prove host and Saturn agree and report each mode's distance from `exact`. The port's benchmark gains a sampling profiler and a cache-setting switch. A new standalone image measures hardware costs.

**Tech Stack:** C11 (`src/mdrt`, `saturn/port`, new `saturn/hwcost`), Python 3.12 tools run with `./invenv.sh`, Yaul 1.0.0 in the pinned Docker image, Mednafen 1.32.1, Emir 0.4.0 through `research/experiments/EXP-0015/step_emir.c`.

**Spec:** [docs/superpowers/specs/2026-11-26-first-console-card-design.md](../specs/2026-11-26-first-console-card-design.md). Read it with this plan.

## Global Constraints

- Exact mode is the default everywhere and must still give work RAM digest `20D29C91`, 29,947,588 instructions and 330,144,588 cycles on the 2,580-frame USA route, on host and Saturn.
- Speed limit: in a relaxed mode, the refresh delay rate (delay cycles ÷ instruction cycles executed, halted and stopped time in neither) in every frame of both routes is within 0.5 percentage points of the exact mode's rate over the USA route.
- Lateness limit: a slice ends at most 100 cycles after its exact end.
- Mednafen: stock 1.32.1, quiet profile, `-sound.volume 0`, one instance at a time. Use `tools/saturn/run_bench.sh`.
- One Saturn build chain at a time. Do not edit `src/mdrt`, `saturn/port`, `tools/m68k/aot_recomp.py`, `saturn/port/build.sh` or `tools/saturn/run_bench.sh` while a build is queued or running.
- High WRAM: the image must end at or below `0x060F8000` (`build.sh` checks). New buffers go in Low WRAM from `0x00210000` (free in builds without `BENCH_DUMP`; the cartridge starts at `0x00280000`).
- Any new interrupt handler saves every register it uses, MACH and MACL included.
- No image writes backup RAM: never build card images with `BENCH_DUMP`.
- Images with cartridge data stay under `build/` and `local/`. Record each BIN's SHA-256 in the EXP-0035 record.
- `pytest` tests must not need the cartridge, firmware or an emulator. Route checks are scripts.
- Python: `./invenv.sh pytest`, `./invenv.sh ruff check tools tests`, `./invenv.sh mypy`.
- Commit and push after each task. End commit messages with `Co-Authored-By: Claude Fable 5.2 <noreply@anthropic.com>` (or the executing model's line).
- Raw evidence goes in `local/mdrt/exp35/`; the tracked record is `research/experiments/EXP-0035/README.md`.

## Review Focus

1. **Translated code built for one timing mode, run in another.** Expected: the host runner refuses to start, and the Saturn image halts on a white screen at boot. Tests in Tasks 3 and 6.
2. **A relaxed mode that hangs or faults the game** (an interrupt window between two SR writes is missed). Expected: the routes finish with `faulted=0` and the last window still reaches the idle loop. Test in Task 5.
3. **A profiler sample outside the program image** (BIOS, Low WRAM, cache-through addresses). Expected: counted in the "other" bucket, nothing written out of range. Test in Task 7.
4. **The profiler's interrupt landing inside the benchmark's own timer read.** Expected: the emulation digest is unchanged and window times stay within 5% of the unprofiled build. Check in Task 7.
5. **A microbenchmark chunk longer than one timer wrap.** Expected: the row shows `OVF`, not a wrong number. Test in Task 9.

## File Structure

| File | Responsibility |
| --- | --- |
| `src/mdrt/m68k.h`, `m68k.c` | Timing mode, bulk delay settlement, test-point rule, delay counters |
| `src/mdrt/md_bus.h`, `md_bus.c` | `md_system_set_timing`; halts excluded from bulk delay |
| `src/mdrt/m68k_aot.h` | Translated-code helpers per timing mode |
| `tools/m68k/aot_recomp.py`, `aot_kernels.py`, `aot_loops.py` | `--timing` code generation |
| `tools/mdrt/run_mdrt.c`, `route_parity.sh` | `--timing`, `--timing-stats`; `TIMING` |
| `tools/mdrt/timing_distance.py` (new) | Distance report |
| `saturn/port/build.sh`, `Makefile`, `main.c` | `TIMING`, `AOT_OPT`, `BENCH_SAMPLE`, `BENCH_CCR` switches |
| `saturn/port/bench_check_bulk.inc`, `bench_check_transfer.inc` (new, generated) | Check tables per mode |
| `saturn/port/sampler.h`, `sampler.c` (new) | Sampling profiler |
| `tools/saturn/sample_map.py` (new) | Function map for the profiler, and report mapping |
| `saturn/hwcost/` (new: `Makefile`, `build.sh`, `main.c`, `rows.c`, `rows.h`) | `HW-COST` image |
| `research/experiments/EXP-0035/README.md` (new) | Record and session sheet |

---

### Task 1: Timing mode and bulk refresh in the runtime

**Files:**
- Modify: `src/mdrt/m68k.h`, `src/mdrt/m68k.c`, `src/mdrt/md_bus.h`, `src/mdrt/md_bus.c`
- Create: `tests/c/test_m68k_timing.c`
- Modify: `tests/unit/test_mdrt_c_suite.py` (add `("tests/c/test_m68k_timing.c", ("src/mdrt/m68k.c",))` to the parameter list)

**Interfaces:**
- Produces, in `m68k.h`:
  ```c
  typedef enum { M68K_TIMING_EXACT = 0, M68K_TIMING_BULK = 1, M68K_TIMING_TRANSFER = 2 } m68k_timing_t;
  enum { M68K_BULK_PERIOD = 128 }; /* instruction cycles per 2-cycle delay; Task 5 may retune */
  void m68k_set_timing(m68k_t *cpu, m68k_timing_t mode);
  /* Charge the delay owed for instruction cycles run up to absolute cycle `now`; returns it. */
  uint32_t m68k_bulk_settle(m68k_t *cpu, uint64_t now);
  ```
  New `m68k_t` fields: `uint8_t timing; uint64_t bulk_base; uint32_t bulk_carry; uint64_t delay_cycles_total; uint64_t insn_cycles_total;`. `m68k_reset` preserves `timing`.
- Produces, in `md_bus.h`: `void md_system_set_timing(md_system_t *sys, m68k_timing_t mode);` Call it after `md_system_init` and before the first frame.

Bulk algorithm (the tests do not determine it):
- In a relaxed mode `refresh_period` is 0, so no instruction-fetch delay is charged anywhere.
- `m68k_bulk_settle(cpu, now)`: `elapsed = now - bulk_base + bulk_carry`; `delay = 2 * (elapsed / M68K_BULK_PERIOD)`; `bulk_carry = elapsed % M68K_BULK_PERIOD`; `bulk_base = now + delay`; add `delay` to `delay_cycles_total`; return `delay`.
- `m68k_halt_until` adds the halted span to `bulk_base`, so halted time earns no delay. Stopped time (`cpu->stopped`) likewise.
- The interpreter settles after each instruction it runs and at the end of `m68k_run`. So that a run still ends on its target, `m68k_run_inner` gives instructions a budget of `remaining * M68K_BULK_PERIOD / (M68K_BULK_PERIOD + 2)` cycles, settles, and repeats until the target is reached.
- `delay_cycles_total` also counts every exact-mode delay the interpreter charges (`exec_one` and `try_idle_spin_skip`). `insn_cycles_total` counts the cycles of instructions the interpreter runs or skips as idle. These two counters are only complete in a build without translated code.

- [ ] **Step 1: Write the failing tests** in `tests/c/test_m68k_timing.c`, in the style of `tests/c/test_m68k.c` (a ROM buffer of opcodes, a flat bus):

  - `test_exact_is_default`: after `m68k_init` and `m68k_reset`, `cpu.timing == M68K_TIMING_EXACT`.
  - `test_bulk_nop_run_lands_on_target`: a ROM of `NOP` (`0x4E71`, 4 cycles), `refresh_period = 128` set before `m68k_set_timing(&cpu, M68K_TIMING_BULK)`. `m68k_run(&cpu, 13000)`. Assert `cpu.refresh_period == 0`, `cpu.instructions == 3200`, and `cpu.cycles` is in `[13000, 13004]`.
  - `test_bulk_rate`: after the run above, `cpu.delay_cycles_total == 200` and `cpu.insn_cycles_total == 12800`.
  - `test_bulk_carry_across_runs`: after 130 calls of `m68k_run(&cpu, 100)`, `cpu.delay_cycles_total == 2 * (cpu.insn_cycles_total / 128)` (the remainder carries from run to run).
  - `test_halt_earns_no_delay`: in bulk mode, `m68k_halt_until(&cpu, cpu.cycles + 1280, 0)` followed by `m68k_bulk_settle(&cpu, m68k_now(&cpu))` returns 0.
  - `test_reset_keeps_timing`: `m68k_reset` after `m68k_set_timing(..., M68K_TIMING_BULK)` leaves `timing == M68K_TIMING_BULK`.

- [ ] **Step 2: Run to verify it fails**

  Run: `./invenv.sh pytest tests/unit/test_mdrt_c_suite.py -q`
  Expected: the new case fails to compile (`m68k_set_timing` undeclared).

- [ ] **Step 3: Implement** the interfaces above in `m68k.h`/`m68k.c`, and `md_system_set_timing` in `md_bus.c` (sets the CPU mode; in a relaxed mode it also clears `refresh_period` after `md_system_init` set it).

- [ ] **Step 4: Run the tests**

  Run: `./invenv.sh pytest tests/unit/test_mdrt_c_suite.py -q`
  Expected: all pass.

- [ ] **Step 5: Confirm exact mode is untouched**

  Run: `tools/mdrt/route_parity.sh --combat local/mdrt/exp35/parity-exact`
  Expected: `PARITY OK`, and both summary lines contain `29947588 insns, 330144588 cycles`.

- [ ] **Step 6: Commit** (`Add timing modes and bulk refresh to the 68000 core (EXP-0035)`).

---

### Task 2: Host runner switches

**Files:**
- Modify: `tools/mdrt/run_mdrt.c`, `tools/mdrt/route_parity.sh`

**Interfaces:**
- Consumes: `md_system_set_timing`, the two counters (Task 1).
- Produces:
  - `run_mdrt --timing {exact|bulk|transfer}` (default `exact`); the summary line gains `, timing=<mode>` before `, faulted=`.
  - `run_mdrt --timing-stats FILE`: one text line per frame, `frame delay_cycles insn_cycles lag`, where the first two are that frame's increase of the Task 1 counters and `lag` is 1 when the frame ran no idle-loop instruction, else 0. It needs a build without translated code; with `MDRT_ENABLE_AOT` it exits with `--timing-stats needs the interpreter build`.
  - `route_parity.sh` reads `TIMING` (default `exact`) and passes `--timing` to both runs (Task 3 adds the translator side).

- [ ] **Step 1: Add the options.** `transfer` is accepted and passed through; until Task 4 it behaves as `bulk` in the core.
- [ ] **Step 2: Verify**

  Run: `TIMING=bulk tools/mdrt/route_parity.sh --combat local/mdrt/exp35/parity-bulk-t2`
  Expected: the interpreter line shows `timing=bulk` and `faulted=0`. The script reports `MISMATCH: interpreter and translated code differ`; that is expected until Task 3 and is the failing check for it.
- [ ] **Step 3: Run** `./invenv.sh pytest -q`. Expected: all pass.
- [ ] **Step 4: Commit** (`Add timing mode and timing statistics to run_mdrt (EXP-0035)`).

---

### Task 3: Translator output for bulk mode

**Files:**
- Modify: `tools/m68k/aot_recomp.py`, `tools/m68k/aot_kernels.py`, `tools/m68k/aot_loops.py`, `src/mdrt/m68k_aot.h`, `tools/mdrt/route_parity.sh`, `tools/mdrt/run_mdrt.c`
- Test: `tests/unit/test_aot_recomp.py`

**Interfaces:**
- Consumes: `m68k_bulk_settle`, `m68k_timing_t` (Task 1).
- Produces:
  - `python -m tools.m68k.aot_recomp ROM OUT --timing {exact|bulk|transfer}` (default `exact`); `generate_aot_c(..., timing: str = "exact")`.
  - The generated file starts with `#define AOT_TIMING <0|1|2>` before `#include "m68k_aot.h"`, and defines `const uint8_t m68k_aot_timing = AOT_TIMING;`.
  - `m68k_aot_run` returns without running anything when `cpu->timing != AOT_TIMING` and sets `cpu->faulted`; `run_mdrt` checks `m68k_aot_timing` against `--timing` at start and exits with `translated code was generated for timing <n>`.

Bulk output rules:
- No `rdl`, no `AOT_REFRESH*`, no `k_off_*` tables, no refresh phase tables in kernels and loops: `lim` is `budget`.
- A multi-instruction segment's check is `if (AOT_UNLIKELY(cyc + <last_off>u >= budget)) { exit_pc = <first pc>; goto out; }` with no cold stub.
- Out-of-line helpers that reach the bus (not the work RAM or ROM fast paths) call `m68k_bulk_settle(cpu, cpu->cycles + cyc)` and add the result to the block's time before the access. `aot_finish` settles before it folds the block's time into `cpu->cycles`.
- The dispatcher gives a region the scaled budget of Task 1.
- `exact` output is byte-identical to today's except for the two new lines at the top.

- [ ] **Step 1: Write the failing tests** in `tests/unit/test_aot_recomp.py`, using the file's existing synthetic-ROM helpers:
  - `test_exact_output_unchanged_but_for_timing_header`: `generate_aot_c(rom)` with the two header lines removed equals the golden file `tests/unit/data/aot_exact_golden.c`, written from the current generator for the same synthetic ROM before the generator is edited.
  - `test_bulk_output_has_no_refresh_code`: `generate_aot_c(rom, timing="bulk")` contains none of `rdl`, `AOT_REFRESH`, `k_off_`, and contains `#define AOT_TIMING 1`.
  - `test_cli_rejects_unknown_timing`: `main([rom, out, "--timing", "fast"])` exits nonzero.
- [ ] **Step 2: Run** `./invenv.sh pytest tests/unit/test_aot_recomp.py -q`. Expected: the three new tests fail.
- [ ] **Step 3: Implement.** In `route_parity.sh` pass `--timing "$TIMING"` to `aot_recomp`.
- [ ] **Step 4: Run** `./invenv.sh pytest -q`. Expected: all pass.
- [ ] **Step 5: Host parity in both modes**

  Run: `tools/mdrt/route_parity.sh --combat local/mdrt/exp35/parity-exact local/mdrt/exp35/parity-exact/digests.txt` (reference from Task 1; copy it aside first)
  Expected: `PARITY OK`.

  Run: `TIMING=bulk tools/mdrt/route_parity.sh --combat local/mdrt/exp35/parity-bulk`
  Expected: `PARITY OK`, `timing=bulk`, `faulted=0`.
- [ ] **Step 6: Mode mismatch check (Review Focus 1).** Build the `aot` runner from a `--timing bulk` file and run it with `--timing exact`.
  Expected: exit status nonzero and `translated code was generated for timing 1`.
- [ ] **Step 7: Commit** (`Generate translated code for bulk timing (EXP-0035)`).

---

### Task 4: Transfer mode

**Files:**
- Modify: `src/mdrt/m68k.h`, `src/mdrt/m68k.c`, `src/mdrt/m68k_aot.h`, `tools/m68k/aot_recomp.py`, `tools/mdrt/run_mdrt.c`
- Test: `tests/c/test_m68k_timing.c`, `tests/unit/test_aot_recomp.py`

**Interfaces:**
- Produces, in `m68k.h`:
  ```c
  /* True when the budget is tested after this opcode in transfer mode. */
  bool m68k_is_test_point(uint16_t op);
  ```
  True for `Bcc`, `BRA`, `BSR`, `DBcc`, `JSR`, `JMP`, `RTS`, `RTE`, `RTR`, `TRAP`, `MOVE to SR`, `ANDI/ORI/EORI to SR` and `STOP`; false for everything else.
- New `m68k_t` field `uint32_t lateness_max;`, kept by the interpreter only. In a run, the exact end is the first instruction boundary at or after the target; lateness is the cycles from there to where the run really ends. `lateness_max` is the largest seen. `run_mdrt` prints `lateness_max=<n>` at the end of its summary line in relaxed modes; like the Task 1 counters it is complete only in the interpreter build.
- The Python decoder gains the same predicate (`DecodedInsn.test_point: bool`).

Rules:
- Transfer mode is bulk mode plus: a run ends, and a pending bus break (`run_break`, `irq_event`, `aot_brk`) is honoured, only after an instruction for which `m68k_is_test_point` is true. A stopped CPU and a fault end a run at once.
- Translated code tests `cyc >= budget` once at the end of a block whose last instruction is a test point, before the `goto` to its successor, and nowhere else. `AOT_SLOW_BRK` still zeroes `budget`, which makes that next test leave.
- Interrupt sampling rules (EXP-0019) are unchanged.

- [ ] **Step 1: Write the failing tests**
  - C, `test_is_test_point_table`: true for `0x6000` (BRA), `0x6700` (BEQ), `0x51C8` (DBF), `0x4E75` (RTS), `0x4E73` (RTE), `0x4EB9` (JSR abs), `0x4ED0` (JMP (A0)), `0x4E40` (TRAP #0), `0x46FC` (MOVE #,SR), `0x007C` (ORI #,SR), `0x4E72` (STOP); false for `0x4E71` (NOP), `0x3080` (MOVE.W D0,(A0)), `0x4CDF` (MOVEM), `0x80FC` (DIVU #).
  - C, `test_transfer_runs_past_target_to_next_branch`: ROM is 20 `NOP`s then `BRA.S` back to the start. In transfer mode `m68k_run(&cpu, 10)` runs all 21 instructions; in bulk mode it runs 3.
  - C, `test_transfer_sr_write_ends_run`: ROM is `MOVE #$2000,SR` then `NOP`s; `m68k_run(&cpu, 1)` runs exactly 1 instruction.
  - Python, `test_transfer_output_tests_only_at_transfers`: for a synthetic ROM with a block of four `MOVE.W D0,(A0)` and a `BNE`, `generate_aot_c(rom, timing="transfer")` contains exactly one `>= budget` test in that block, after the `BNE`.
- [ ] **Step 2: Run** `./invenv.sh pytest tests/unit/test_mdrt_c_suite.py tests/unit/test_aot_recomp.py -q`. Expected: the new tests fail.
- [ ] **Step 3: Implement.**
- [ ] **Step 4: Run** `./invenv.sh pytest -q`. Expected: all pass.
- [ ] **Step 5: Host parity**

  Run: `TIMING=transfer tools/mdrt/route_parity.sh --combat local/mdrt/exp35/parity-transfer`
  Expected: `PARITY OK`, `timing=transfer`, `faulted=0`, and a `lateness_max=` value on the interpreter line. Note the value for Task 5.

  Run: `tools/mdrt/route_parity.sh --combat local/mdrt/exp35/parity-exact-t4 local/mdrt/exp35/parity-exact/digests.txt`
  Expected: `PARITY OK`.
- [ ] **Step 6: Commit** (`Add transfer timing: budget tests at control transfers (EXP-0035)`).

---

### Task 5: Distance report and limits

**Files:**
- Create: `tools/mdrt/timing_distance.py`, `tests/unit/test_timing_distance.py`
- Create: `research/experiments/EXP-0035/README.md`
- Modify (only if a limit fails): `src/mdrt/m68k.h` (`M68K_BULK_PERIOD`), and the files of Task 5b

**Interfaces:**
- Consumes: `run_mdrt --wram-trace`, `--timing-stats`, the summary line, checkpoint PPMs in the run directory, `tools/mdrt/diff_ppm.py`.
- Produces: `python -m tools.mdrt.timing_distance --exact DIR --mode DIR [--windows 360,1100,1920,2580]`, where each DIR holds `run.out` (summary), `wram.trace`, `timing.stats` and the PPMs of one interpreter-build run. It prints a Markdown table and exits 1 when a limit fails. Functions:
  ```python
  def frame_rates(stats: Sequence[tuple[int, int, int, int]]) -> list[float]
  def reference_rate(stats: Sequence[tuple[int, int, int, int]]) -> float
  def speed_limit_failures(mode: Sequence[...], reference: float, tolerance: float = 0.005) -> list[int]
  def wram_diff_frames(exact: bytes, mode: bytes) -> list[int]
  def lag_frames_by_window(stats: Sequence[...], window_ends: Sequence[int]) -> list[int]
  ```

- [ ] **Step 1: Write the failing tests** with synthetic data:
  - `reference_rate([(1, 150, 10000, 0), (2, 150, 10000, 0)]) == 0.015`.
  - `speed_limit_failures` returns `[2]` for frames with rates 0.015 and 0.021 against reference 0.015; `[]` for 0.019.
  - A frame with `insn_cycles == 0` is skipped, not a division error.
  - `wram_diff_frames` of two 3-frame traces differing in frame 2 returns `[2]`; traces of unequal length raise `ValueError`.
  - `lag_frames_by_window([(1,0,0,1),(2,0,0,0),(3,0,0,1)], [2, 3]) == [1, 1]`.
- [ ] **Step 2: Run** `./invenv.sh pytest tests/unit/test_timing_distance.py -q`. Expected: fails (module missing).
- [ ] **Step 3: Implement.** The report rows are: reference rate; minimum and maximum frame rate of each run; frames outside the speed limit; first differing frame and count of differing frames; instructions per window for both runs and the percentage change, with windows over 3% marked; lag frames per window for both; pixel differences at each checkpoint; `lateness_max`; `faulted`.
- [ ] **Step 4: Run** `./invenv.sh pytest -q`, `./invenv.sh ruff check tools tests`, `./invenv.sh mypy`. Expected: clean.
- [ ] **Step 5: Produce the six runs** with the interpreter build: USA 2,580 frames and Japan 1,920 frames (`ntsc-j`, the route without the combat spans), each in `exact`, `bulk` and `transfer`, into `local/mdrt/exp35/dist/<route>-<mode>/`. The span strings are in `tools/mdrt/route_parity.sh`.
- [ ] **Step 6: Run the report** for `bulk` and `transfer` on both routes.
  - If the speed limit fails because the mean rate is off, set `M68K_BULK_PERIOD` to `round(2 / reference_rate)`, rerun Tasks 1–4's tests and this step.
  - Review Focus 2: every run must show `faulted=0`, and the last window's lag frames must be fewer than its frames.
  - If `lateness_max` in transfer mode is above 100, do Task 5b. Otherwise skip it.
- [ ] **Step 7: Start the record.** `research/experiments/EXP-0035/README.md` gets the hypothesis, the setup, the exact commands, and the four distance tables.
- [ ] **Step 8: Commit** (`Report the relaxed timing modes' distance from exact (EXP-0035)`).

### Task 5b (only if `lateness_max` > 100): Static test points

**Files:**
- Create: `tools/m68k/test_points.py`, `tests/unit/test_test_points.py`, `src/mdrt/sor1_test_points.inc` (generated, tracked)
- Modify: `src/mdrt/m68k.c`, `tools/m68k/aot_recomp.py`, `saturn/port/build.sh`, `tools/mdrt/route_parity.sh`

**Interfaces:**
- Produces: `python -m tools.m68k.test_points ROM --profile saturn/port/sor1_aot_profile.txt > src/mdrt/sor1_test_points.inc`, a sorted `static const uint32_t k_test_points[]` of 68000 addresses. `test_points(rom: bytes, seeds: Sequence[int], limit: int = 100) -> list[int]` walks every straight-line run reachable from the seeds, keeping `since`, the worst-case cycles since the last test point. Before each instruction, if `since > 0` and `since + worst(instruction) > limit`, it marks that instruction and sets `since` to 0; then it adds the instruction's worst case to `since`.
- A listed address is an instruction boundary at which the budget is tested, before that instruction runs. The interpreter looks the PC up by binary search, only when the run is already past its target. The translator emits a budget test before a listed instruction.

- [ ] **Step 1: Failing tests:** a run of 30 `NOP`s then `RTS` gets test points at the 26th `NOP` only (25 × 4 = 100 cycles reached); a run of 10 `NOP`s gets none; a single `DIVU` (140 cycles worst case) gets none (an instruction cannot be split).
- [ ] **Step 2–4:** Run to fail, implement, run to pass.
- [ ] **Step 5:** Rerun Task 4 Step 5 and Task 5 Step 6. Expected: `PARITY OK` and `lateness_max` ≤ 100; record the figure.
- [ ] **Step 6: Commit.**

---

### Task 6: Relaxed-timing and `-Os` bench images

**Files:**
- Modify: `saturn/port/build.sh`, `saturn/port/Makefile`, `saturn/port/main.c`
- Create (generated): `saturn/port/bench_check_bulk.inc`, `saturn/port/bench_check_transfer.inc`

**Interfaces:**
- Consumes: Tasks 1–5.
- Produces: `TIMING={exact|bulk|transfer}` for `saturn/port/build.sh` (default `exact`). It passes `--timing` to the translator, `-DMDRT_TIMING=<0|1|2>` to the compiler, and copies `bench_check_<mode>.inc` as `bench_check.inc` (the existing file for `exact`). `main.c` calls `md_system_set_timing(sys, MDRT_TIMING)` after `md_system_init`. Before that it compares `m68k_aot_timing` (Task 3) with `MDRT_TIMING` and calls `halt_with_color` with white when they differ. To check this once, build with the Makefile's `-DMDRT_TIMING` forced to a different value than `TIMING` and confirm the white screen in Mednafen; do not keep that build.
- In `MDRT_PROFILE` builds the `BENCH_CHECK` result is one line: `CHK <n> OK` or `CHK BAD <n> FIRST <frame>`.

- [ ] **Step 1: Make the check tables.** For each relaxed mode, run the translated-code host runner (`aot`) on the 2,580-frame USA route with `--wram-trace`, then:
  `./invenv.sh python -m tools.saturn.bench_check TRACE > saturn/port/bench_check_<mode>.inc`
  Record each run's final summary line and work RAM digest (the FNV-1a digest the bench prints; compute it from the trace's last frame) in the record.
- [ ] **Step 2: Implement** the switches and the one-line check report.
- [ ] **Step 3: Build and run exact** (regression):
  `PORT_BENCH=1 BENCH_PACED=1 BENCH_COMBAT=1 MDRT_PROFILE=1 BENCH_CHECK=1 saturn/port/build.sh`, then `tools/saturn/run_bench.sh BUILD_DIR local/mdrt/exp35/raw exact`.
  Expected on `report.png`: `WRAM 20D29C91 INSNS 29947588`, `CHK 258 OK`, and step times within 2% of `SOR1-PROF`'s Mednafen figures (1,438 / 1,555 / 1,568 / 1,704).
- [ ] **Step 4: Build and run `SOR1-T1`** (same flags, `TIMING=bulk`) and **`SOR1-T2`** (`TIMING=transfer`).
  Expected: `CHK 258 OK`, and the WRAM digest and instruction count recorded in Step 1 for that mode.
- [ ] **Step 5: Build and run `SOR1-OS`** (`AOT_OPT=Os`, exact, no `BENCH_CHECK`, as `SOR1-PROF`).
  Expected: `WRAM 20D29C91 INSNS 29947588`. If the image no longer fits High WRAM or fails to boot, record that and leave it off the card.
- [ ] **Step 6: Record** the three Mednafen tables (window table and profile slots) in the EXP-0035 record with each BIN's SHA-256.
- [ ] **Step 7: Commit** (`Build the relaxed timing and -Os benches (EXP-0035)`).

---

### Task 7: Sampling profiler (`SOR1-SAMP`)

**Files:**
- Create: `saturn/port/sampler.h`, `saturn/port/sampler.c`, `tools/saturn/sample_map.py`, `tests/unit/test_sample_map.py`, `tests/c/test_sampler_index.c`
- Modify: `saturn/port/main.c`, `saturn/port/Makefile`, `saturn/port/build.sh`, `tests/unit/test_mdrt_c_suite.py`

**Interfaces:**
- Produces, in `sampler.h`:
  ```c
  enum {
      SAMPLER_PERIOD_TICKS = 37,
      SAMPLER_BUCKET_SHIFT = 6,                 /* 64-byte buckets */
      SAMPLER_BASE = 0x06004000,
      SAMPLER_SPAN = 0x000FC000,                /* to 0x06100000 */
      SAMPLER_BUCKETS = SAMPLER_SPAN >> SAMPLER_BUCKET_SHIFT,
      SAMPLER_OTHER = SAMPLER_BUCKETS           /* index of the "other" bucket */
  };
  #define SAMPLER_HIST_ADDR 0x00210000UL        /* uint16_t[SAMPLER_BUCKETS + 1], saturating */
  static inline unsigned sampler_index(uint32_t pc); /* pure; masks the top three address bits */
  void sampler_start(void);  /* clear the histogram, arm FRT output compare A */
  void sampler_stop(void);
  uint32_t sampler_total(void);
  uint16_t sampler_count(unsigned index);
  ```
  `sampler_index` is in the header so the host test can compile it without Yaul.
- `BENCH_SAMPLE=1` for `build.sh`/`Makefile` (`-DBENCH_SAMPLE`). `bench_run` calls `sampler_start()` where it resets `mdrt_profile` today (entry to the last window) and `sampler_stop()` after the route.
- `tools/saturn/sample_map.py`:
  - `python -m tools.saturn.sample_map inc NM_OUTPUT > sampler_map.inc`: from `sh2eb-elf-nm -n` output, a sorted `k_sampler_fn[]` of `{ uint32_t start; uint16_t id; uint8_t cls; }` padded to a fixed 512 entries. Classes: 0 region (`rgn_<id>`), 1 interpreter (`exec_*`, `m68k_*`), 2 bus and VDP (`md_*`), 3 video (`saturn_video_*`), 4 sound (`saturn_sound_*`, `ym_scsp_*`), 5 other.
  - `python -m tools.saturn.sample_map check NM_OUTPUT sampler_map.inc`: exits 1 if the table disagrees with the symbols.
  - `python -m tools.saturn.sample_map regions AOT_GEN_C`: prints each region number with the 68000 entry addresses of its blocks, read from the `rgn_<id>` functions and their `blk_<address>` labels in the generated file.
  - `classify(name: str) -> tuple[int, int]`, `parse_nm(text: str) -> list[tuple[int, str]]` and `region_blocks(aot_c: str) -> dict[int, list[int]]`.
- `build.sh` with `BENCH_SAMPLE=1` builds twice inside the container: the first link with a zero-filled `sampler_map.inc`, then `inc`, then the second link, then `check`; the build fails if `check` fails.
- Final screen (replaces the profile block; the window table stays): `SAMPLES <total> OTHER <n>`, one line of the six class totals, then the regions with the most samples as `R<id> <count>`, as many as fit in two columns.

Handler rules: a raw vector for the FRT output-compare interrupt (`CPU_INTC_INTERRUPT_FRT_OCI`), not `cpu_frt_oca_set`, because the handler needs the interrupted PC from the stack. It advances OCRA by `SAMPLER_PERIOD_TICKS`, clears the flag, increments the bucket, and saves every register it uses. It must not clear or write the counter.

- [ ] **Step 1: Write the failing tests**
  - C (`tests/c/test_sampler_index.c`, includes only `sampler.h`): `sampler_index(0x06004000) == 0`; `sampler_index(0x0600403F) == 0`; `sampler_index(0x06004040) == 1`; `sampler_index(0x060FFFFF) == SAMPLER_BUCKETS - 1`; `sampler_index(0x26004000) == 0` (cache-through); `sampler_index(0x06003FFF)`, `sampler_index(0x06100000)`, `sampler_index(0x00201000)` and `sampler_index(0x00000F00)` all equal `SAMPLER_OTHER`.
  - Python: `classify("_rgn_143.lto_priv.0") == (0, 143)`; `classify("_exec_one.constprop.0") == (1, 0)`; `classify("_saturn_video_present.constprop.0") == (3, 0)`; `classify("_main") == (5, 0)`; `parse_nm` keeps only `T`/`t` symbols, sorted by address; `inc` output for 600 functions raises `ValueError` (table full); `check` returns 1 when one start address differs; `region_blocks` of a two-function sample with labels `blk_00ae12` and `blk_00ae3a` under `rgn_7` returns `{7: [0xAE12, 0xAE3A]}`.
- [ ] **Step 2: Run** `./invenv.sh pytest tests/unit/test_sample_map.py tests/unit/test_mdrt_c_suite.py -q`. Expected: fail.
- [ ] **Step 3: Implement** the tool, the header, `sampler.c`, the report and the two-pass build.
- [ ] **Step 4: Run** `./invenv.sh pytest -q`, `ruff`, `mypy`. Expected: clean.
- [ ] **Step 5: Build and run in Mednafen:** `PORT_BENCH=1 BENCH_PACED=1 BENCH_COMBAT=1 BENCH_CHECK=1 BENCH_SAMPLE=1 saturn/port/build.sh`, then `run_bench.sh`.
  Expected (Review Focus 4): all 258 checks OK and `WRAM 20D29C91`; combat step time within 5% of 1,651; `SAMPLES` between 55,000 and 70,000 (660 frames × 3,507 ÷ 37 ≈ 62,600); the class totals sum to `SAMPLES`.
- [ ] **Step 6: Record** Mednafen's screen and the BIN's SHA-256.
- [ ] **Step 7: Commit** (`Add a sampling profiler to the route benchmark (EXP-0035)`).

---

### Task 8: Cache settings (`SOR1-CACHE`)

**Files:**
- Modify: `saturn/port/main.c`, `saturn/port/Makefile`, `saturn/port/build.sh`

**Interfaces:**
- Produces: `BENCH_CCR={0|1|2|3}` (`-DBENCH_CCR=n`): 0 normal, 1 data replace disabled, 2 instruction replace disabled, 3 two-way mode. `bench_run` applies the setting with the SDK's `cpu_cache_repl_disable` / `cpu_cache_way_mode_set`, then `cpu_cache_purge()`, immediately before the route, and restores the normal setting and purges before it draws the report. The report's title line ends with `CCR <n>`.
- Produces: `BENCH_CCR_MATRIX=1`: the route runs four times, settings 0 to 3, and the report is four lines `C<n> <boot> <title> <stage1> <combat> <digest>` (step ticks per frame and the work RAM digest).

- [ ] **Step 1: Read the SH7604 hardware manual's cache section** and write in the record what each of the three non-normal settings does, with section numbers, and add the manual to `docs/references.md`. If a setting does not mean what the spec says, stop and report.
- [ ] **Step 2: Implement `BENCH_CCR`.** Build settings 1–3 without `MDRT_PROFILE`, with `BENCH_CHECK=1`; run each in Mednafen.
  Expected: `WRAM 20D29C91` and all checks OK for every setting (the cache does not change the emulation).
- [ ] **Step 3: Implement `BENCH_CCR_MATRIX`.** Split `bench_run` into a function that runs the route and returns the window results, and one that reports. Between runs: stop the sound CPU, re-run `md_system_init` and `md_system_set_timing`, restart and reconnect sound, and re-initialise the video conversion state.
- [ ] **Step 4: Run the matrix image in Mednafen.**
  Expected: four lines, each ending `20D29C91`.
  If any run's digest differs after one working session of effort, drop the matrix: the card carries the three `BENCH_CCR` images of Step 2 (setting 0 is `SOR1-BENCH3`, already measured).
- [ ] **Step 5: Record** which form ships, Mednafen's figures and the SHA-256 values.
- [ ] **Step 6: Commit** (`Add cache-setting runs to the route benchmark (EXP-0035)`).

---

### Task 9: `HW-COST` image

**Files:**
- Create: `saturn/hwcost/Makefile`, `saturn/hwcost/build.sh`, `saturn/hwcost/main.c`, `saturn/hwcost/rows.h`, `saturn/hwcost/rows.c`, `tests/c/test_hwcost_format.c`
- Modify: `tests/unit/test_mdrt_c_suite.py`, `docs/saturn-build.md` (one paragraph: how to build it)

**Interfaces:**
- `saturn/hwcost/build.sh` follows `saturn/diagnostic/build.sh` (same SDK image, fixed dates, `iso_to_bin` step) and builds `saturn-hwcost`, title `SATURN HW COST EXP-0035`. No cartridge input.
- `rows.h` (compiles on the host):
  ```c
  enum { HWCOST_OVF_TICKS = 60000 };
  /* SH-2 cycles x100 per unit, from FRT clock/8 ticks; UINT32_MAX when any chunk overflowed. */
  uint32_t hwcost_cycles_x100(uint32_t ticks, uint32_t units, uint32_t overhead_ticks, bool overflowed);
  /* "LABEL       12.34" or "LABEL         OVF"; returns the length written. */
  int hwcost_format(char *out, size_t cap, const char *label, uint32_t cycles_x100);
  ```

Measurement rules:
- FRT at clock/8. Each row runs in chunks, each timed with interrupts masked and kept under one timer wrap; a chunk measuring more than `HWCOST_OVF_TICKS` marks the row overflowed.
- The cache is purged before each row. Interference rows restore the normal cache setting afterwards.
- Unit and label per row:

| Label | What runs | Unit |
| --- | --- | --- |
| `CAL LOOP` | A `dt`/`bf` loop, 100,000 iterations | iteration |
| `CODE HOT` | 16,384 `add #1,r0` executed as a 16-byte loop | instruction |
| `CODE HI` | A 32 KiB straight run of `add #1,r0` in High WRAM, 8 passes | instruction |
| `CODE HI CT` | The same run called through its `0x20000000` address, 1 pass | instruction |
| `CODE LO` | The run copied to Low WRAM `0x00220000`, 8 passes | instruction |
| `CODE LO CT` | Low WRAM, cache-through, 1 pass | instruction |
| `RD HI SEQ`, `RD HI HOT` | 32-bit reads over 64 KiB, and repeated within 1 KiB | read |
| `RD LO SEQ`, `RD LO HOT`, `RD HI CT`, `RD LO CT` | As above for Low WRAM (`0x00230000`) and cache-through | read |
| `WR32 HI SEQ`, `WR32 HI HOT`, `WR32 LO SEQ`, `WR32 LO HOT` | 32-bit stores | store |
| `WR8 HI SEQ`, `WR8 LO SEQ` | 8-bit stores | store |
| `WR VDP2`, `WR VDP1`, `WR SND` | 16-bit stores to VDP2 VRAM, VDP1 VRAM and sound RAM (sound CPU off) | store |
| `MIX NORM`, `MIX OD`, `MIX ID` | The High WRAM code run reading a 64-byte block every 16 instructions, under normal, data-replace-disabled and instruction-replace-disabled settings | instruction |

- Each loop's own overhead is measured by an empty version of the loop and subtracted.
- Bus-store rows run before the text screen is set up, or to memory the text screen does not use.
- Two screens, switched with any button of pad 1.

- [ ] **Step 1: Write the failing tests** (`tests/c/test_hwcost_format.c` with `saturn/hwcost/rows.h` and a host-compilable `rows.c` section guarded so it needs no Yaul):
  - `hwcost_cycles_x100(50000, 100000, 0, false) == 400` (50,000 ticks × 8 cycles ÷ 100,000 units = 4.00).
  - `hwcost_cycles_x100(50000, 100000, 12500, false) == 300`.
  - `hwcost_cycles_x100(1, 1, 0, true) == UINT32_MAX` (Review Focus 5).
  - `hwcost_format` gives `"CAL LOOP          4.00"` for 400 and ends in `"OVF"` for `UINT32_MAX`.
- [ ] **Step 2: Run** `./invenv.sh pytest tests/unit/test_mdrt_c_suite.py -q`. Expected: fail.
- [ ] **Step 3: Implement** the image.
- [ ] **Step 4: Run the tests.** Expected: pass.
- [ ] **Step 5: Build and run in Mednafen** (`saturn/hwcost/build.sh`, then `tools/saturn/run_bench.sh BUILD_DIR local/mdrt/exp35/raw hwcost 30` with `FRAME_TIMES` set to capture both screens; the second screen needs a pad press, so in the unattended run the image also switches screens by itself every 5 seconds).
  Expected: `CAL LOOP` reads `4.00` ± 0.05 (if the loop's real cycle count differs, correct the expectation from the SH7604 manual and say so in the record); no row shows `OVF`; `CODE HOT` is below `CODE HI`.
- [ ] **Step 6: Run the same BIN in Emir** with `research/experiments/EXP-0015/step_emir.c`, as that record describes, and capture both screens.
- [ ] **Step 7: Record** the Mednafen and Emir tables side by side, with an empty console column, and the BIN's SHA-256.
- [ ] **Step 8: Commit** (`Add the hardware cost image (EXP-0035)`).

---

### Task 12: Results to the SD card

Added 2026-11-26. Colin approved using the Satiator library
([EXP-0040](../../../research/experiments/EXP-0040/README.md)). The on-screen
report stays complete and is shown first; the file is an addition.

**Files:**
- Create: `saturn/vendor/libsatiator/satiator.c`, `satiator.h` (from `satiator/libsatiator` at `36199689204cf5cf3c53344888be606d05828789`, public domain by file header), `saturn/vendor/libsatiator/README.md` (source, revision, license, every local change)
- Create: `saturn/card/card_write.h`, `saturn/card/card_write.c`, `saturn/card/card_text.h`, `saturn/card/card_text.c`
- Create: `saturn/card_probe/Makefile`, `saturn/card_probe/build.sh`, `saturn/card_probe/main.c`
- Create: `tools/saturn/card_result.py`, `tests/unit/test_card_result.py`, `tests/c/test_card_text.c`
- Modify: `saturn/port/build.sh`, `saturn/port/Makefile`, `saturn/port/main.c`, `tests/unit/test_mdrt_c_suite.py`, `docs/references.md`, `docs/saturn-build.md`

**Interfaces:**
- `card_text.h` (compiles on the host, no Yaul include):
  ```c
  uint32_t card_crc32(const void *data, uint32_t size);          /* CRC-32, IEEE, as zlib */
  /* "SORB0001.TXT" for ("SORB", 1); n is 1..9999; out holds 13 bytes. */
  void card_name(const char prefix[4], unsigned n, char out[13]);
  /* Append "END xxxxxxxx\n" (the CRC-32 of everything before it, 8 hex digits); returns the new size, or 0 if it does not fit. */
  uint32_t card_seal(char *buf, uint32_t size, uint32_t cap);
  ```
- `card_write.h`:
  ```c
  enum { CARD_OK = 0, CARD_NONE = -1, CARD_OPEN = -2, CARD_WRITE = -3, CARD_CLOSE = -4 };
  /* Write a new file PREFIXnnnn.TXT, stepping nnnn from 0001 while the name exists.
   * Call only after the final screen is shown: disc emulation ends. Returns a CARD_ code;
   * *detail receives the library's code of the failing call, or the firmware version on success. */
  int card_write_new(const char prefix[4], const void *data, uint32_t size, char out_name[13], int *detail);
  ```
- `BENCH_CARD=1` for `saturn/port/build.sh` (`-DBENCH_CARD`): after the report is drawn, flushed and shown for one VBlank, the bench formats a text file and calls `card_write_new("SORB", ...)`, then prints one line: `CARD SORB0001.TXT <bytes> OK`, `CARD NONE`, or `CARD <step> <code>`.
- File format (text, at most 64 KiB, built in Low WRAM at `0x00240000`): line 1 `SORB1 <image name> <flags>`; then the report's lines as on screen; then, one per frame, `F <frame> <step> <convert> <vblanks>` in decimal; with `BENCH_SAMPLE`, `H <address hex> <count>` for every non-empty bucket; last line `END <crc32>`.
- `python -m tools.saturn.card_result FILE` checks the end line and prints the window table recomputed from the `F` lines; `parse(data: bytes) -> CardResult` raises `ValueError` on a missing or wrong end line.

Rules:
- The only local change allowed in the vendored files is a bound on each wait, so that a console without a Satiator, or an emulator, returns an error where the original would wait forever. Record it in the vendor README and `docs/references.md`.
- Low WRAM layout for bench builds: per-frame records at `0x00210000`, the sampler histogram at `0x00220000`, the text buffer at `0x00240000`; the cartridge starts at `0x00280000`. `BENCH_CARD` with `BENCH_DUMP` is a compile error.
- No new interrupt handler. Nothing writes backup RAM.

- [ ] **Step 1: Vendor the two files** at the pinned revision, with the README. Check each file's header states the public domain dedication.
- [ ] **Step 2: Write the failing host tests.** C: `card_crc32("123456789", 9) == 0xCBF43926`; `card_name("SORB", 1, out)` gives `"SORB0001.TXT"` and `("SORB", 9999)` gives `"SORB9999.TXT"`; `card_seal` on `"A\n"` appends `END ` and the CRC of `"A\n"` and returns 15; with `cap` too small it returns 0. Python: `parse` accepts a sealed synthetic file and returns its frames; a changed byte raises `ValueError`; a file cut before the end line raises `ValueError`.
- [ ] **Step 3: Run to fail, implement, run to pass.**
- [ ] **Step 4: Build the probe image** (`saturn/card_probe/build.sh`; no cartridge data). It shows each step on screen, writes 40 KiB of a fixed pattern in 2048-byte pieces with a header line (build ID, firmware version) and the end line, and ends on `OK <name>` or the failing step.
- [ ] **Step 5: Run the probe in Mednafen.** Expected: it does not hang; the screen shows the no-card result. If the first card command never returns even with bounded waits, stop and report.
- [ ] **Step 6: Add `BENCH_CARD` to the port.** Build the exact bench with it and run it in both Mednafen modes. Expected: the report, digest and check line as without it, then the `CARD` line showing the no-card result.
- [ ] **Step 7: Record** the build commands, hashes and Mednafen results in `research/experiments/EXP-0035/card.md`.
- [ ] **Step 8: Commit** (`Write bench results to the Satiator's SD card (EXP-0035)`).

---

### Task 10: Package the card and write the session sheet

**Files:**
- Modify: `research/experiments/EXP-0035/README.md`, `TASKS.md`, `research_log.md`, `docs/known_unknowns.md`

- [ ] **Step 1: Rebuild every card image from the final tree** with `BENCH_CARD=1` (bench images) and run each in Mednafen default and `-ss.dbg_cem full`; the record's tables come from these final runs. Then assemble `build/hardware-card-035/` with one folder per image (`CARD-PROBE`, `HW-COST`, `SOR1-T2S` (transfer timing with the slave SH-2 stopped: the candidate), `SOR1-SSH`, `SOR1-T2`, `SOR1-T1`, `SOR1-SAMP`, `SOR1-CACHE` or `SOR1-CCR1`–`3`, `SOR1-OS`, and the exact image as the control), each holding the BIN and CUE from that build's `satiator/` folder, and a top-level `SHA256SUMS`. Verify with `shasum -a 256 -c`.
- [ ] **Step 2: Confirm every image's Mednafen run** is in the record with its expected result (Tasks 6–9). Rerun any image rebuilt since its run.
- [ ] **Step 3: Write the session sheet** in the record: boot order (`HW-COST` first), about how long each image runs, exactly which screen or screens to photograph, Mednafen's values beside an empty console column, and what to listen for (nothing new: sound is not under test).
- [ ] **Step 4: Update** `TASKS.md` (PORT-001 paragraph), `research_log.md` (a SESSION-0035 entry) and `docs/known_unknowns.md` (the hardware timing question now points at EXP-0035).
- [ ] **Step 5: Run** `./invenv.sh pytest -q`, `./invenv.sh ruff check tools tests`, `./invenv.sh mypy`. Expected: clean.
- [ ] **Step 6: Commit and push** (`Package the EXP-0035 console card and session sheet`). Tell Colin the card folder's path.

---

### Task 11: After the console session

**Files:**
- Modify: `research/experiments/EXP-0035/README.md`, `docs/discoveries.md`, `research_log.md`, `TASKS.md`

- [ ] **Step 1: Copy Colin's photos** to `local/mdrt/exp35/photos/` and transcribe each screen into the record's console columns.
- [ ] **Step 2: For `SOR1-SAMP`,** map the console's top regions to 68000 addresses with `sample_map.py regions` on that build's `aot_gen.c`; table them beside Mednafen's counts.
- [ ] **Step 3: Write the interpretation:** the line-fill and store costs against Mednafen's and Emir's; what the cache settings show; what `bulk`, `transfer` and `-Os` save on the console against `SOR1-PROF` (step time 1,965 / 2,357 / 2,393 / 2,746; profile slots in EXP-0034).
- [ ] **Step 4: Add confirmed findings** to `docs/discoveries.md` with their evidence tier; commit and push.
- [ ] **Step 5: Bring the comparison to Colin** for the engine decision. Do not start the next project without it.
