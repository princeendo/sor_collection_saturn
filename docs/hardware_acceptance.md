# Saturn Hardware Acceptance

## Native collection checkpoints

Current sign-offs are M2.3-hardware, M3.3-hardware, M4.3-hardware and
REL-001-hardware in [TASKS.md](../TASKS.md). Follow their
[execution contracts](agent_execution_plan.md#validation-procedures), including
stock and 4 MiB configurations, real two-pad play, both audio modes,
input/presentation, save/power cycle and clean launch/return. Colin records
the actual candidate hashes and outcomes; an agent stages a candidate and
marks Ready for sign-off. Historical diagnostics below establish only their
original conditions.

Before staging a native candidate, inspect its build flags: no destructive
SOR2_END_MARK, BUP seeding, scripted-pad/route, held-life, stop-tick, fault or
mutant flags, and no incomplete-asset override. The first kit after *SoR3*'s
speed gate also carries its speed test ([`M4.2` card](agent_execution_plan.md#m42-enumerate-and-lift-complete-sor3-gameplay)). Preserve foreign saves. Record
the actual medium: Satiator acceptance does not establish physical-CD timing.

## Historical diagnostics

The first console checkpoint is a cold boot of the
[diagnostic CUE and ISO verified in Mednafen](../research/experiments/EXP-0003/README.md).
Use that record's checksums to identify the image. Record the on-screen
build ID and verify that Start advances the port 1 press count.

For each console run record:

- Date, source commit, displayed build ID, and SHA-256 of the CUE and each
  track (`.iso` or `MODE1/2352` `.bin` converted with `tools.disc.iso_to_bin`;
  ODEs such as Satiator accept both cooked `ISO/CUE` and raw `BIN/CUE`).
- Saturn model, region and video mode, loading method and firmware if applicable,
  plus any expansion cartridge or accessories used.
- Cold boot outcome, actions performed with the controller, visible response,
  failures and the path to any local evidence.

The [SYS-001 diagnostic](../research/experiments/EXP-0006/README.md)
is a separate CUE and ISO. Record sprite overlap, independent movement
on both pads, tile scrolling toggled by port 1 Start, and the tone
toggled by port 2 Start. Copy the FRT minimum, maximum and total after
120 intervals appear on screen. The static layout is in EXP-0006. Keep
captures in an ignored location and record the result in the
[research log](../research_log.md).

For the [WRAM timing diagnostic](../research/experiments/EXP-0012/README.md),
cold boot the `saturn-wram` BIN/CUE and photograph the four rows of `HH`,
`HL`, `LH`, and `LL` ticks and their `PASS` or `FAIL` status. The two
letters identify the placement of CPU state and the RAM buffer in that
order. The image runs automatically with no controller input.

For the [master/slave SH-2 images](../research/experiments/EXP-0082/README.md),
cold boot `HW-DUAL` (no input, cartridge optional) and photograph its nine
screens (pad 1 advances; they also advance every 5 seconds). Then, with the
4 MiB RAM cartridge, cold boot `SOR2-S1-A`, `-B`, `-C` and `-E` in turn and
photograph each route report (about 6½ minutes each, no input). Check the
`SLV` row and `CHECKS 2118 ALL OK` on each.
