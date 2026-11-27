# EXP-0035 — Heavy route benchmark (`BENCH_HEAVY=1`)

PORT-001, 2026-11-26. **Confirmed, Host** (route and parity);
**Confirmed, Saturn emulator** (the window rows below); what the console
will show is a **Hypothesis**.

## Question

On the console, real play slowed down, most of all when the police special
fires ([EXP-0034](../EXP-0034/README.md)). The 2,580-frame combat route's
last window is light. Is slowdown still expected with the current
candidate build (`SOR1-T2S`: transfer timing, slave SH-2 stopped) in the
two heavier windows EXP-0038 found: plain fighting at the L'Devo bar
(frames 3246–3905) and the police special (4741–5400)?

## Route and windows

`BENCH_HEAVY=1` (with `BENCH_COMBAT=1`) plays
[EXP-0038](../EXP-0038/README.md)'s route cut at frame 5400. The first 2,580
frames are the combat route unchanged; then `mash` × 5, `240:R`, `mash` × 18,
`12:A 48:-`, `mash` × 8, and the first 40 frames of a ninth `mash`
(`4:L 6:B 6:- 6:B 6:- 6:B 6:-`), which ends exactly at frame 5400, so no
span is split. 5,400 frames, 475 spans. The span string
(`tools/mdrt/route_parity.sh --heavy`, single spaces, no newline) has
SHA-256 `1d7ed0198bcb5f1d6593b8ca11eaceb973925729d851d30be1bea2d09ee6d2ae`.
`saturn/port/main.c` holds the same route as a table with a `MASH` macro.

| Row | Frames | Length | What |
| --- | --- | ---: | --- |
| 1 | 1–1920 | 1,920 | boot, title and menus, Stage 1 (the old first three windows) |
| 2 | 1921–2580 | 660 | combat (the old last window) |
| 3 | 2581–3245 | 665 | first group of enemies, walk to the bar, first fights |
| 4 | 3246–3905 | 660 | **the fight**: two or three punks at the bar |
| 5 | 3906–4740 | 835 | more fighting, the special called at 4661 |
| 6 | 4741–5400 | 660 | **the special**: camera pans, the fire, the load after it |

The report's rows are one line each in heavy builds:
`FRAMES STEP/F MAX CONV/F VB` (FRT/128 ticks; VB is the VBlanks the window
took). With `MDRT_PROFILE=1` the profile slots cover the last window, the
special. The per-frame records of `BENCH_CARD` cover all 5,400 frames
(Low WRAM `0x00210000`–`0x0021A8C0`).

## Host parity

Apple M4 Pro, macOS 26.7.3, Apple clang 21.0.0, working tree of this task
(based on `a7caaa4`). Cartridge SHA-256 `dd44f120…a95c0`.

```sh
tools/mdrt/route_parity.sh --heavy local/mdrt/exp35/heavy/parity-exact
TIMING=transfer tools/mdrt/route_parity.sh --heavy local/mdrt/exp35/heavy/parity-transfer
```

Both printed `PARITY OK` (interpreter and translated code agree on every
digest). Translated-code summary lines:

```text
exact:    mdrt ntsc-u, 5400 frames, 62150762 insns, 691121539 cycles, 4023225 DMA B, zram_r=18819 zram_w=32032 ym_w=75110 psg_w=3980, vdp=E214B8D3, timing=exact, faulted=0
transfer: mdrt ntsc-u, 5400 frames, 62122583 insns, 691121535 cycles, 4023225 DMA B, zram_r=18819 zram_w=32032 ym_w=75110 psg_w=3980, vdp=E214B8D3, timing=transfer, faulted=0, lateness_max=76, irq_lost=0, held=3161
```

(The interpreter's transfer line differs only in `lateness_max=86, held=0`,
which the script does not compare.)

| Digest (SHA-256) | exact | transfer |
| --- | --- | --- |
| CPU trace | `8e470834…d03420` | `348215f2…a60aae` |
| Work RAM trace | `7318f9ea…719a4e` | `99fd5d13…45b2b2df` |
| Checkpoint PPMs | `419fbb07…bd9eecd` | `419fbb07…bd9eecd` |

The work RAM check tables `saturn/port/bench_check_heavy.inc` and
`bench_check_heavy_transfer.inc` (540 checks each, every 10 frames) were made
with `python -m tools.saturn.bench_check` from a second run of each
translated-code runner with `--wram-trace` only; each trace had the same
SHA-256 as the parity run's. Their first 258 entries equal
`bench_check.inc` and `bench_check_transfer.inc` exactly: the first 2,580
frames are unchanged. The final work RAM's FNV-1a digest (the image's
`WRAM` line) is `C091B30A` in both modes. The traces were deleted.

## Images

```sh
RUN_SECONDS=170 tools/saturn/build_card_image.sh SOR1-EXACT-HEAVY BENCH_HEAVY=1 MDRT_PROFILE=1
RUN_SECONDS=170 tools/saturn/build_card_image.sh SOR1-T2S-HEAVY BENCH_HEAVY=1 TIMING=transfer PORT_SSHOFF=1 MDRT_PROFILE=1
```

(`build_card_image.sh` adds `PORT_BENCH=1 BENCH_PACED=1 BENCH_COMBAT=1
BENCH_CHECK=1 BENCH_CARD=1 IMAGE_NAME=<name>`.) Stock Mednafen 1.32.1, quiet
profile, sound off and unthrottled (`FAST=1`), default cache mode and
`-ss.dbg_cem full`. 170 seconds was enough: every final screen was complete.

| Image | BIN SHA-256 | `.text` | High WRAM end |
| --- | --- | ---: | --- |
| `SOR1-EXACT-HEAVY` | `3bac9e805501e3a6d20eb3844af3aa9320bfdc82ca6bafdc09b9f1b04af090cf` | 747,120 | `0x060F7800` (2 KiB below the limit) |
| `SOR1-T2S-HEAVY` | `92b775222946692ece766131887394d2f47a95c8e8203b15be59e0869032e54a` | 537,456 | `0x060C26A0` |

Every screen shows `5400 FRAMES`, `WRAM C091B30A`, `CHK 540 OK`, `SOUND
5351 TRIES 1` and `CARD NONE`. `INSNS` is `62150762` (exact) and
`62122583` (transfer), the host's figures; the last two digits are partly
covered by the final frame's sprite, and what is visible matches. `STACK`
is 1444 (exact) and 1496 (T2S). Screens:
`local/mdrt/exp35/card/SOR1-{EXACT,T2S}-HEAVY-{default,full}.png`.

### Window rows

Step/F, Max, Conv/F, VB; FRT/128 ticks.

| Row (frames) | EXACT default | EXACT full | T2S default | T2S full |
| --- | --- | --- | --- | --- |
| 1–1920 (1920) | 1547, 7300, 68, 1921 | 2264, 11554, 78, 1936 | 1433, 7564, 67, 1921 | 1893, 9903, 73, 1921 |
| 1921–2580 (660) | 1711, 4198, 101, 660 | 2709, 6516, 114, 660 | 1580, 4088, 100, 660 | 2198, 5554, 107, 660 |
| 2581–3245 (665) | 1802, 3372, 118, 664 | 2790, 5122, 135, 665 | 1713, 3456, 116, 664 | 2353, 4622, 123, 664 |
| **3246–3905 (660)** | 2419, 4400, 141, 660 | 3756, 6777, 164, 764 | 2376, 4832, 139, 660 | 3294, 6420, 149, 677 |
| 3906–4740 (835) | 2298, 4231, 150, 837 | 3564, 6137, 170, 924 | 2265, 4648, 148, 837 | 3146, 6241, 156, 843 |
| **4741–5400 (660)** | 2800, 9470, 144, 682 | 4395, 14776, 159, 885 | 2868, 10693, 140, 692 | 4046, 15439, 149, 829 |

### Profile slots (the special, 4741–5400)

Ticks per frame; calls per frame in brackets (the same in both modes).

| Slot | EXACT default | EXACT full | T2S default | T2S full |
| --- | ---: | ---: | ---: | ---: |
| FRAME (1) | 2700 | 4269 | 2769 | 3927 |
| RUN (3) | 2688 | 4248 | 2757 | 3906 |
| AOT (107 exact, 104 T2S) | 1982 | 3172 | 1964 | 2732 |
| IDLE (87 exact, 84 T2S) | 125 | 177 | 119 | 169 |
| STEP (85 exact, 83 T2S) | 388 | 649 | 402 | 641 |
| IRQ (1) | 5 | 9 | 5 | 8 |
| VDPW (19) | 176 | 222 | 174 | 207 |
| SOUND (1) | 98 | 123 | 97 | 117 |
| SNDW (18) | 34 | 44 | 34 | 40 |

## Answer: full cache mode

Step plus conversion ticks per frame against the 3,507-tick budget of one
refresh, and the VBlanks each window used against its frames.

| Window | Image | Step/F + Conv/F | % of 3,507 | VB / frames | Extra refreshes | Max step |
| --- | --- | ---: | ---: | --- | ---: | ---: |
| Fight 3246–3905 | EXACT | 3756 + 164 = 3920 | 111.8% | 764 / 660 | +104 (+15.8%) | 6777 |
| Fight 3246–3905 | T2S (candidate) | 3294 + 149 = 3443 | 98.2% | 677 / 660 | +17 (+2.6%) | 6420 |
| Special 4741–5400 | EXACT | 4395 + 159 = 4554 | 129.9% | 885 / 660 | +225 (+34.1%) | 14776 |
| Special 4741–5400 | T2S (candidate) | 4046 + 149 = 4195 | 119.6% | 829 / 660 | +169 (+25.6%) | 15439 |

For reference, default cache mode, which is 27–38% below the console on
step time: fight 73.0% (EXACT) and 71.7% (T2S), both 660 VBlanks; special
83.9% / 682 VBlanks (EXACT) and 85.8% / 692 (T2S).

**What the emulator predicts (Confirmed, Saturn emulator, Mednafen full
mode):** the candidate still slows down. In the police special it needs
about 20% more than a refresh per frame on average and took 829 refreshes
for 660 frames, so the game ran at about 80% speed there (the exact image:
885, about 75%). In plain fighting at the bar the candidate is just under
budget on average (98.2%) and lost 17 refreshes in 660 frames (about 97%
speed); the exact image lost 104 (about 86%). The candidate's largest single
step in the special, 15,439 ticks, is more than four refreshes.

**What the console will show (Hypothesis):** full mode was 2.0–2.3% below
the console on step time and 13–35% below on conversion for another image
(`SOR1-PROF`, [README](README.md)), and also took a few VBlanks fewer than
the console in two windows. Scaling the candidate's full-mode figures by
those gaps (step +2.3%, conversion +30%) gives about 3,560 ticks per frame
in the fight (about 102% of the budget) and about 4,330 in the special
(about 124%). If the gaps hold for this image and route, the console should
slow down in the special by at least as much as the emulator shows, and
plain fighting at the bar should be at or just over the edge, with some
slowdown. Not measured on the console.

## Byte identity with the switch unset

`CARD=0 tools/saturn/build_card_image.sh CHECK-OFF MDRT_PROFILE=1` before
and after the change: BIN
`f301a5b479e97885a4984761d6d271a5b91a7a0e46aea0ea2b6621b90eddac1c` and CUE
`93e3a277…5e10694b9f` both times (`.text` 743,808, High WRAM end
`0x060F6000`). That folder was deleted afterwards.
