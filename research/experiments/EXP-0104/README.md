# EXP-0104 — Does Janus improve the current Yaul build?

2026-12-28 · B3 first pass · main bd589ae2 · Host and Modelled

**Keep pinned Yaul at -O2.** The hypothesis was that Janus could shrink the
same code or accelerate pack access enough to justify a migration. The tested
release fails the source compatibility gate. Chevoz is useful for repeatable
instruction tests. Give the stock budget zero additional bytes from this study.

## Host — confirmed for these translation units

[Per-unit GNU size output](metrics.csv) covers 23 common and SoR1/2 units.
Sum only the 18 that compile in every configuration. Data totals 8 bytes and
BSS 21,368 bytes in each. Text includes read-only constants. Native sections in
fat objects precede final LTO, garbage collection and library selection.
These sums cannot predict the stripped disc image or peak WRAM.

| ID | Headers / compiler | Built | Text bytes | Delta vs y11 |
|---|---|---:|---:|---:|
| y11 | Yaul GCC 11.2 -O2 | 23 | 67,437 | 0 |
| mix14 | Yaul GCC 14.3 -O2 | 22 | 66,949 | −488 |
| j14 | Janus GCC 14.3 -O2 | 18 | 67,633 | +196 |
| y11s | Yaul GCC 11.2 -Os | 23 | 61,661 | −5,776 |
| j14s | Janus GCC 14.3 -Os | 18 | 61,495 | −5,942 |

Janus needed a yaul.h forwarding include. sat_video, sat_vdp_boot, sat_loading,
sat_exec and sor2_rnd still failed. The header surface changed, including
vdp2_registers_t, VDP1 draw mode bits and CMDT_VTX_SYSTEM_CLIP.
GCC 14 with Yaul headers alone failed in sor2_rnd on a target option mismatch
in always_inline vdp1_cmdt_param_draw_mode_set. This diagnostic mix approximates
Yaul specs and does not establish ABI compatibility. Janus changes libc and
build defaults too. Neither alternative qualifies for the unchanged disc link.

## Modelled — synthetic SH-2 cycles per complete probe

| ID | CRC over 16 KiB | Full lookup | Bounded lookup |
|---|---:|---:|---:|
| y11 | 240,691 | 479,165 | 312,252 |
| mix14 | 240,691 | 478,925 | 312,012 |
| j14 | 240,691 | 478,925 | 312,012 |
| y11s | 273,462 | 585,089 | 387,580 |
| j14s | 273,462 | 586,817 | 389,308 |

Each cold run includes identical index construction and a fixed GCC 14 driver.
Direct ld uses native functions without LTO. The 1,024 queries permute 1,024
raw entries, half hits and half gaps. The caller already knows the correct
32-entry window. Yaul saves 34.8% with this existing API before accounting for
finding that window. GCC 14 saves 0.05% on full lookup. Its two -O2 binaries
match byte for byte. Global -Os costs Yaul 22.1% on full lookup. Try selective
-Os on cold units only if the final map shows a need.

Independent host zlib over big-endian records (64i, 32, 32i, 32) gave 7c9c40ca.
Rolling unsigned hash h = 33h + value from zero gave 71204e00 using 32(j+1)
on hits and 7 on gaps, j = 317i mod 1024. Every result matched twice.
[Raw rows](final.txt) list ID, mode (0 CRC, 1 full, 2 bounded), hash,
instructions and cycles. [Binary hashes](sha256.txt) and [replay](replay.md).

## Scope and next gate

Apple Silicon host, Docker unavailable. Ran the pinned [Yaul image](../../../docs/building.md)
compiler via Blink 5d4016be77e8b9284dbf0e73e46b07d3a0484624.
Used the [Janus v0.1.0 macOS universal release](https://github.com/cheviman/saturn-fullset/releases/tag/v0.1.0)
SHA-256 b7b660d6653fb291ed34ff8658450a8df6fbadb5a0c16b853660a5573e3dbfe6
and [Chevoz](https://github.com/cheviman/saturn-chevoz/tree/71034ea5efbd5dc063d7617eb78e87aa7a1c6c0d)
flat 1 MiB oracle bus, fresh CPU, no console peripherals or region.

**Unknown.** Full SoR1/2 inputs were unavailable locally. Before reconsidering
Janus, isolate VDP adapters and verify the collection's VDP init and DMA hooks,
uncached section placement and loading handoff. Compare identical linked scenes,
stack/heap peaks, frame misses, sprite drops, audio underruns and CD recovery
on console. Stage 3 dispatch and overlapping spans remain deferred under the
SoR3 pause. A synthetic window cannot establish their correctness or cost.
