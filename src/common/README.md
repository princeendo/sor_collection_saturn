# libsor_saturn (`src/common/`)

Shared Saturn platform code for `LAUNCHER.BIN`, `SOR1.BIN`, `SOR2.BIN` and
`SOR3.BIN`. Created empty by `M0.1`; `M0.2` adds `sat_hw.c`, `boot_handoff.h`,
`exec_switch.S`, `sat_pad.c`, `sat_bup.c`, `sat_video.c`, `sat_pak.c` and
`sor_fiber.S` (master plan §2.1, §8).

Nothing here may include or link `tools/host_ref/` (master plan §1.2 rule 1).
`sat_video.c` and `sat_audio.c` start from the retained
`saturn/port/saturn_video.c` and `saturn/port/saturn_sound.c`.
