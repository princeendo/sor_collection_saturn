# libsor_saturn (`src/common/`)

Shared Saturn platform code for `LAUNCHER.BIN`, `SOR1.BIN`, `SOR2.BIN` and
`SOR3.BIN` (master plan §2.1, §3, §6). Built by `saturn/disc/Makefile`;
evidence in the [M0.2 record](../../research/m0.2-libsor-saturn.md).

| File | Role |
| --- | --- |
| `sat_hw.c/.h` | CD block reset (`cd_block_init`, default standby), `scu_ihr_guard`, SSHOFF, SNDOFF → DSP clear → program → SNDON (`0x5351`), RAM cart probe, VBlank-out INTBACK, §3.1 teardown (INTBACK, sound, slave, DMA, interrupts); the `SAT_BOOT_TRACE` stage colours |
| `boot_handoff.h` | §3.1 handoff struct (92 bytes) and the Low WRAM map |
| `exec_switch.S`, `sat_exec.c/.h` | Low WRAM copy-and-jump stub; staging, CRC check, shelf / retry-screen recovery |
| `sat_pad.c/.h` | two ports, QoL / Classic / custom profiles, L + R + Start, scripted-pad hook (`tools/saturn/pad_script.py`) |
| `sat_bup.c/.h` | `SOR_COLL_01` through the BIOS Backup RAM library; never writes another file |
| `sat_video.c/.h` | 320×224 mode set, VBlank-in commit queue, mask, text |
| `sat_loading.c/.h`, `sat_loading_bar.h`, `sat_vdp_boot.c` | The loading screen's life over the program switch: the note in VDP2 VRAM, the bar, and Yaul's `__vdp_init` without its clearing (D-166) |
| `sat_cd.c/.h` | Every read of the disc: the CD block's commands, each waited for and sent again when refused (EXP-0102) |
| `sat_pak.c/.h`, `sat_spak.c` | CD root/subdirectory loader (`DIR_ENTRIES = 48` single-dir cache in `M0.2`; raised to `>= 128` + dual caching in `M2.3-load`); SPAK pack reader and address lookup (`M2.1b`) |
| `sat_audio.c/.h`, `sat_audio_layout.h`, `scsp_drv68k.inc` | Dual-Mode SCSP audio runtime (`M0.3`): 32 kHz 4-bit ADPCM gapless `loop_head` streaming on 68EC000 + PCM/PSG SFX slots + full `0x5351` reset across `Streamed` / `Synthesized` Sound RAM layouts |
| `sor_fiber.S`, `sor_fiber.c/.h`, `sor_fiber_host.c` | frame-wait context switch; host twin for arm64 and x86-64 |
| `sor_game_mem.c/.h` | §3.2 High WRAM regions as `.bss` arrays (games only) |
| `sat_heap.c/.h`, `sat_diag.h`, `sat_crc32.c/.h`, `sat_manifest.h` | heap sampling, gate evidence block, CRC-32, `MANIFEST.BIN` layout |

Rules: call `sat_hw_init` from `user_init`. Call `sat_bup_init` before
`sat_video_init` and `sat_video_text_init` (see `sat_bup.h`). Never name a
High WRAM address for the §3.2 regions (`tests/unit/test_sat_common.py`).
Nothing here may include or link `tools/host_ref/` (master plan §1.2 rule 1).
