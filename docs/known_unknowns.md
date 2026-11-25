# Known Unknowns

| Question | Where to resolve it |
| --- | --- |
| Can the Japan beta label be independently verified? | Source catalog follow-up if beta work enters scope |
| Which regional editions beyond World (`MK 00001019-00`) should enter release scope? | `ARCH-001` completion, `PORT-003`, `PORT-004` |
| Does the emulator-verified diagnostic show its build ID and register Start on a physical Saturn? | **Resolved (`HW-001`, [EXP-0008](../research/experiments/EXP-0008/README.md)).** User-reported Satiator run confirmed expected cold boot and diagnostic operation. Exact console model/region and Satiator firmware remain optional unrecorded metadata. |
| Are there additional USA and Japan differences, HBlank raster effects, or Shadow/Highlight modes in later stages or endings of the first game? | `PORT-002` |
| Why did the macOS RetroArch recording report different BSV frame counts under the same frame cap? | [EXP-0001](../research/experiments/EXP-0001/README.md). Frame-exact tests now step the pinned core directly. |
| What timing, memory and loading constraints does the physical Saturn configuration impose? | **Partially resolved (`HW-001`, `SYS-001`, [EXP-0008](../research/experiments/EXP-0008/README.md)).** Satiator functional pass confirmed; exact console model, Satiator firmware, expansion cart presence, and numeric hardware `FRT /128` ticks remain optional unrecorded metadata. |
| Does the subsystem diagnostic reproduce the Mednafen graphics, pad, tone and VBlank results on the physical Saturn? | **Resolved (`SYS-001`, [EXP-0008](../research/experiments/EXP-0008/README.md)).** User-reported Satiator run confirmed expected operation of `saturn-subsystems`; numeric hardware `FRT /128` MIN/MAX/SUM ticks remain optional unrecorded metadata. |
| How much do 64 KiB buffer placement and CPU placement affect physical Saturn timing and full-frame runtime throughput? | `PORT-001`. [EXP-0012](../research/experiments/EXP-0012/README.md) measured synthetic word updates in Mednafen. The diagnostic passed on hardware per Colin. The [runtime split](../research/experiments/EXP-0013/README.md) passed a synthetic cartridge test. [EXP-0014](../research/experiments/EXP-0014/README.md) measured the synthetic full-frame effect in Mednafen. Gameplay timing and physical timing remain open. |
| Which Saturn audio synthesis/playback strategy best handles Mega Drive YM2612 FM, PSG, and Z80 DAC within the SCSP and frame budget? | `PORT-001` |
| Do the SoR2 and SoR3 cartridges require CD-ROM bank streaming (`stock_cd_bank_stream`) or optional RAM-cart caching, and do they use raster or Shadow/Highlight VDP modes? | `PORT-003`, `PORT-004`, `COLL-001` |
