# EXP-0010 — Native Saturn VDP2/VDP1 boot of Streets of Rage (World) in Mednafen

- **Date** 2026-11-25
- **Task** PORT-001 (Checkpoint 2: Saturn native VDP2/VDP1 port and Satiator BIN/CUE verification)
- **Evidence** Confirmed, Saturn emulator
- **Host** Apple Silicon, macOS 26.7.3 (25G342)
- **Emulator** Mednafen `1.32.1` (`ss` module, quiet profile `-sound 1 -sound.volume 0`)
- **SDK** `docker.io/ijacquez/yaul@sha256:68f7dc6fe3997e84941cc058bbde03c9dd2c79baf66491d502975a57285e9104` (Yaul 1.0.0, `sh2eb-elf-gcc` 11.2.0, GNU Binutils 2.38, `xorriso` 1.5.4)

## Inputs

- Verified local copy of [Streets of Rage (World) (En,Ja)](../../../references/README.md):
  `local/inputs/streets-of-rage-world.gen` (524,288 bytes, SHA-256
  `dd44f120446654bb91c448762f3e0cd0d9b034f35d0e3266a4dc34402ada95c0`), untouched after all builds and runs.
- Portable C11 Mega Drive runtime ([`src/mdrt/`](../../../src/mdrt/)) compiled natively for SH-2 with Saturn Yaul bridge ([`saturn/port/`](../../../saturn/port/)).

## Architecture

- **VDP2 layout** (`md_four_plane_2word_layout()` in [`tools/saturn/vdp2_budget.py`](../../../tools/saturn/vdp2_budget.py)):
  4 scroll screens in `VDP2_VRAM_CTL_MODE_PART_BANK_BOTH` using 2-word PNDs (`pnd_size = 2`, `VDP2_SCRN_PND_CONFIG_8`) across `NBG1` (Plane B, prio 1), `NBG0` (Plane A low, prio 2), `NBG2` (Plane A high, prio 5), `NBG3` (Window HUD, prio 7), H-line scroll tables on `NBG0`/`NBG1`, and 64-entry MD CRAM → RGB1555 conversion.
- **VDP1 sprites** ([`saturn_video.c`](../../../saturn/port/saturn_video.c)):
  Sprite Type 0 (`vdp1_env_t.color_mode = VDP1_ENV_COLOR_MODE_PALETTE`, `.sprite_type = 0`), 4 bpp color bank (`CMDT_PMOD_CM_COLOR_BANK_16_COLORS`, `end_code_disable = true`), priorities `3` (`pr=0`) and `6` (`pr=1`), back-to-front Mega Drive SAT link traversal.
- **SH-2 memory & hot-path tuning** (`main.c`, `m68k.{h,c}`, `md_bus.c`, `saturn_video.c`):
  Placed `md_system_t` in High WRAM (`static md_system_t g_sys __aligned(16);`), added optional `fast_rom`/`fast_rom_size`/`fast_wram` inline fast paths (with big-endian aligned 16-bit read/write helpers), and gated VDP2 nametable and H-scroll rewrites by dirty-tile range and layout register changes.

## Build & Satiator Image Verification

Command:

```sh
./saturn/port/build.sh
```

Final clean output directory: `build/saturn-sor1.8NPqpO/`

- **ELF section sizes (`sh2eb-elf-size -A build/saturn-sor1.elf`)**:
  `.text` 50,848 B, `.rodata` 532,044 B, `.data` 144 B, `.bss` 209,584 B, `.uncached` 48 B; `.uncached` ends at `0x060c5b70` (~233 KiB High WRAM headroom remaining below `0x06100000`).
- **Cooked ISO/CUE**:
  - `saturn-sor1.iso`: 1,175,552 B (`574` sectors), SHA-256 `d4f367277cce86c5cc9815d2e5bc0fedbfd43c6eca819564b9b2a1a2ad6a02d3`
  - `saturn-sor1.cue`: SHA-256 `ee2d8d25208e4f87c0f98893c5074393911468a7306881193c119f5d643756de`
- **Satiator `MODE1/2352` `BIN/CUE` (`build/saturn-sor1.8NPqpO/satiator/`)**:
  - `saturn-sor1.bin`: 1,350,048 B (`574` × `2352`-byte sectors), SHA-256 `b9ca1e18f37065b813daf563a4644d596abdae298b324f885b7d68574a0df4ec`
  - `saturn-sor1.cue`: 74 B, SHA-256 `4a097f6ecad0436974cd558389416d87c17457a3e6967ed18efe5b3e303d6712`
  - `shasum -a 256 -c SHA256SUMS` passed and `bchunk saturn-sor1.bin saturn-sor1.cue` extracted `MODE1/2048` track matching `saturn-sor1.iso` (`d4f367277cce86c5cc9815d2e5bc0fedbfd43c6eca819564b9b2a1a2ad6a02d3`) byte-for-byte.

## Muted Mednafen Observations & Performance Finding

1. **Frame advancement probe (`probe-fps`, Low WRAM + indirect bus)**:
   A 25 s muted capture shifting VDP2 backdrop red every MD frame during `!disp` proved the main loop was not stalled: red stepped continuously across `t=12..22 s` at **~3.0 MD fps** (~333 ms per MD frame), meaning the initial ~20 s black/blue delay after Saturn BIOS came from interpreter throughput before the ~65–70 frame boot sequence enabled VDP display.
2. **Optimized boot verification (`boot-opt` and `satiator-verify`)**:
   - With `g_sys` in High WRAM, `fast_rom`/`fast_wram` inline fast paths, and dirty-range VDP2 nametable gating, Mednafen cleared Saturn BIOS around `t=12 s` cleanly with black `!disp` (`t=15 s`, `t=25 s`, `0x0000` pixels only) and rendered a crisp **SEGA™** logo directly from the embedded ROM by `t=30..32 s` (`~3.6 MD fps`, confirmed visually via 4:3 scaled frames `t=32 s`, `t=38 s`, `t=42 s` booted directly from `satiator/saturn-sor1.cue`).
   - Host `run_mdrt` regression after the `src/mdrt/` edits matched `EXP-0009` byte-for-byte on all 1,920 `usa` frames (`27,006,714` insns, `245,987,961` cycles, `1,800,505` DMA bytes, `0` faults), and `tests/unit/test_mdrt_c_suite.py` passed 3/3.
3. **Decisive timing conclusion**:
   Even after moving emulator state to 32-bit High WRAM and inlining ROM/WRAM accesses, the ~50 KiB C11 68000 interpreter exceeds SH-2's 4 KiB I-cache and runs SoR1 boot code at ~3.6 MD fps (~16× below 60 Hz NTSC). Ahead-of-time (AOT) static 68000-to-C translation (`tools/m68k/`) is therefore required to achieve 60 fps on Saturn alongside SCSP audio bridging.

## Remaining PORT-001 Work

- Implement static AOT 68000-to-C translation for 60 fps execution on Master SH-2.
- Bridge Mega Drive YM2612/PSG/Z80 audio streams to Saturn SCSP (and Slave SH-2 if needed).
- Verify Title, Mode Select, Stage 1 scrolling/movement/combat, two-pad input, and reference route replay in Mednafen and on physical Sega Saturn hardware via Satiator.
