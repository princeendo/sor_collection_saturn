# EXP-0011 — Cycle-exact idle-spin skip and static AOT 68000-to-C Saturn boot

- **Date** 2026-11-25
- **Task** PORT-001 (Checkpoint 3: cycle-exact idle-spin skip + static AOT 68000-to-C translation)
- **Evidence** Confirmed, Host (1,920-frame bit-exact parity) & Confirmed, Saturn emulator (`Mednafen 1.32.1`, quiet profile `-sound 1 -sound.volume 0`)
- **Host** Apple Silicon, macOS 26.7.3 (25G342)
- **SDK** `docker.io/ijacquez/yaul@sha256:68f7dc6fe3997e84941cc058bbde03c9dd2c79baf66491d502975a57285e9104` (Yaul 1.0.0, `sh2eb-elf-gcc` 11.2.0, GNU Binutils 2.38, `xorriso` 1.5.4)

## Inputs

- Verified local copy of [Streets of Rage (World) (En,Ja)](../../../references/README.md):
  `local/inputs/streets-of-rage-world.gen` (524,288 bytes, SHA-256
  `dd44f120446654bb91c448762f3e0cd0d9b034f35d0e3266a4dc34402ada95c0`), untouched after all runs.

## Implementation & Host Parity Verification

1. **Cycle-exact WRAM idle-spin fast-forward & AOT hook (`src/mdrt/`)**:
   - Added `m68k_set_aot()` and `try_idle_spin_skip()` to [m68k.h](../../../src/mdrt/m68k.h) and [m68k.c](../../../src/mdrt/m68k.c) to fast-forward pure 2-instruction `TST.{B,W,L} (wram); B{NE,EQ}.S -disp` VBlank polling loops with exact cycle, instruction-count, PC, and `SR` boundaries when no IRQ is pending.
   - Added non-inlined shared C11 AOT runtime helpers (`AOT_HELPER` with `noinline`, `aot_finish` shared epilogue, fast ROM/WRAM big-endian accessors, flags, shifts, `MOVEM`) in [m68k_aot.h](../../../src/mdrt/m68k_aot.h).
   - Verified `test_idle_spin_skip_parity()` inside `tests/unit/test_mdrt_c_suite.py` (`3 passed`).
2. **Clean-room static AOT 68000-to-C translator ([`tools/m68k/aot_recomp.py`](../../../tools/m68k/aot_recomp.py))**:
   - Discovers basic blocks from ROM exception vectors and branches (including PC-relative displacement tables and `MOVE.{W,L} d8(PC, Xn) ... JMP/JSR (An)` dispatcher tables such as `0x0003AA`), emits compact 2-level 256-byte page lookup tables, optimizes `DBRA` and self-loops cleanly, and falls back to `m68k_step()` on unhandled/SR opcodes or WRAM idle-spin entries.
   - Verified synthetic CPU/WRAM bit-for-bit equality across generous and tiny mid-block budgets in [`tests/unit/test_aot_recomp.py`](../../../tests/unit/test_aot_recomp.py) (`2 passed`).
3. **Host 1,920-frame parity gate (`tools/mdrt/run_mdrt.c` `-DMDRT_ENABLE_AOT`)**:
   - Compiled `sor1_aot.c` (`--max-insns 6000`: `blocks=1671`, `insns=4886`, `self_loops=30`, `pages=116/2048`) with Apple Clang `-O2`.
   - Ran both `ntsc-u` (`usa`) and `ntsc-j` (`japan`) 1,920-frame `EXP-0009` routes (`tools/mdrt/diff_ppm.py`):
     - **`17 / 17` checkpoints `IDENTICAL`** (`0 / 71,680` differing pixels, `100.00%` match, `max_diff=0`, `mean_err=0.0000`) in both regions.
     - Exact telemetry parity: `ntsc-u` (`27,006,714` insns, `245,987,961` cycles, `1,800,505` DMA B, `0` faults); `ntsc-j` (`27,007,358` insns, `245,987,825` cycles, `1,800,505` DMA B, `0` faults).

## Saturn Port Integration & Satiator Package

- Placed `md_system_t` in cached Low WRAM (`0x00200000` in [`saturn/port/main.c`](../../../saturn/port/main.c)) to free ~141 KiB of High WRAM for AOT `.text`, and generated `aot_gen.c` with `--max-insns 4000` (`blocks=1372`, `insns=4000`, `self_loops=28`, `pages=109/2048`, covering Reset `0x000208`, Checksum `0x00033A`, VBlank `0x019D16`, SEGA logo `0x008EAC`, Opening `0x008F44`, and Stage 1 entry `0x0090C8`).
- Built via `./saturn/port/build.sh` into `build/saturn-sor1.Oq0Nvd/`:
  - **ELF layout (`sh2eb-elf-size -A build/saturn-sor1.elf`)**: `.text` 307,648 B, `.rodata` 569,756 B, `.data` 144 B, `.bss` 68,576 B, `.uncached` 48 B; `.uncached` ends at `0x060eb0a0` (< `0x060F0000`, leaving ~83 KiB High WRAM headroom below `0x06100000`).
  - **Cooked ISO/CUE**: `saturn-sor1.iso` (`1,329,152` B, `649` sectors, SHA-256 `59f4518e73d7ac1abbd74dbd16f83776467eaffaf37fdd8ce3cf01e84938d16d`), `saturn-sor1.cue` (SHA-256 `ee2d8d25208e4f87c0f98893c5074393911468a7306881193c119f5d643756de`).
  - **Satiator `MODE1/2352` (`build/saturn-sor1.Oq0Nvd/satiator/`)**:
    - `saturn-sor1.bin`: `1,526,448` B (`649` × `2352`-byte sectors), SHA-256 `f0f13b88fe0c8e027df04f77c0aadfcc496bf2808be08f2d1ae003d74424bea0`
    - `saturn-sor1.cue`: `74` B, SHA-256 `4a097f6ecad0436974cd558389416d87c17457a3e6967ed18efe5b3e303d6712`
    - `shasum -a 256 -c SHA256SUMS` passed and `bchunk` round-trip reproduced `saturn-sor1.iso` (`59f4518e73d7ac1abbd74dbd16f83776467eaffaf37fdd8ce3cf01e84938d16d`) byte-for-byte.

## Muted Mednafen Observations (`Confirmed, Saturn emulator`)

Booted directly from `build/saturn-sor1.Oq0Nvd/satiator/saturn-sor1.cue` (`-sound 1 -sound.volume 0`, isolated `saturn-quiet` config copy):

- **`t=22..26 s`**: SEGA™ logo faded in cleanly at `t=22 s`, held bright (`t=24..26 s`), and completed its ~200-frame fade-out by `t=27..28 s` (~5–6 s wall time vs >25 s in `EXP-0010` under the pure interpreter, thanks to `try_idle_spin_skip` on `0x01050C`/`0x01051E`).
- **`t=38.5..45 s`**: After tile decompression (`0x0085AE` / `0x008622`), the Opening night cityscape faded in (`t=38.5..39.2 s`) at full brightness (`14` unique colors at `t=42..45 s`) with clean VDP2 parallax skyline and foreground layers plus traffic light sprites.
- **`t=54..81 s`**: Opening narration text (*"THIS CITY WAS ONCE A HAPPY, PEACEFUL PLACE... UNTIL ONE DAY, A POWERFUL SECRET CRIMINAL ORGANIZATION TOOK OVER. THIS VICIOUS SYNDICATE SOON HAD CONTROL OF THE GOVERNMENT AND EVEN THE POLICE FORCE."*) scrolled vertically over the parallax-scrolling cityscape with clean transparency, priority, and palette fidelity (`0` CPU faults).
- **Remaining bottleneck & next work**: Init and Nemesis tile-decompression loops (frames `0..64` and `280..330`) still run at ~5–6 MD fps because `md_system_t` (including `cpu` registers and `64 KiB` WRAM) sits in 16-bit wait-stated Low WRAM (`0x00200000`) and each AOT instruction dispatches to non-inlined helpers. Moving hot `m68k_t` + `wram` back into 32-bit High WRAM (splitting only cold `vram` into Low WRAM or compacting AOT codegen), bridging YM2612/PSG/Z80 audio to SCSP, and verifying Title → Stage 1 input/replay on Mednafen and Satiator hardware remain for the next `PORT-001` checkpoints.
