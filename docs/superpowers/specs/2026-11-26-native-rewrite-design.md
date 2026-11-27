# Native rewrite: design

Status: direction set by the user on 2026-11-26 ("abandoning our original
path is prudent"). This replaces the translate-and-emulate direction of
[docs/architecture.md](../../architecture.md) and suspends the
[first console card](2026-11-26-first-console-card-design.md).

## Why

The engine emulates a 68000: translated code keeps the 68000's flags, cycle
counts, bus rules and interrupt timing, at 111–134 SH-2 cycles per 68000
instruction. The first game mostly fits in a frame at that price. The second
and third games execute 4,600–7,600 instructions per frame in ordinary
fights and would run at about half speed
([EXP-0042](../../../research/experiments/EXP-0042/README.md)). Full speed
needs 56 cycles or fewer per instruction, which emulation at this fidelity
does not reach.

The later games' work is concentrated. In the second game twelve routines
are 70% of all executed instructions, and one 68-instruction sprite routine
is 23%.

## Goal

Each game's logic runs as C written for the SH-2. The Mega Drive runtime
stays as a development tool that says what the original does.

- Not a goal: frame-exact agreement with the Mega Drive where the original
  itself was late (lag frames) or depended on timing inside a frame.
- Failure even if it runs: a rewritten routine that no test compares with
  the original.

## Approaches considered

1. **A faster translator** (whole-function translation, flags only when
   read, no cycle counts). Automatic and covers all three games, but it is
   the path already tried twice in smaller steps, and its floor is unknown.
2. **Rewrite everything by hand before anything runs.** Fastest code, but
   months with nothing playable and no check until the end.
3. **Rewrite routine by routine inside the running game (chosen).** A
   native C routine takes over a 68000 routine at its entry address. Code
   not yet rewritten keeps running on the existing runtime, so the game
   plays at every step and gets faster as the hot routines are replaced.
   Each routine is checked against the original on real calls.

## How it works

- **State.** The game's 64 KiB of work RAM keeps its layout. The SH-2 is
  big-endian like the 68000, so a native routine reads a field with one
  load. Host builds use the same accessors with a byte swap. Cartridge
  data is read through a pointer, never copied into structures.
- **Entry.** A native routine has the signature
  `uint32_t fn(m68k_t *cpu)`. It reads its arguments from the 68000
  registers in `cpu`, works on work RAM, leaves the registers its callers
  read, and returns the emulated cycles to charge; the runtime then
  performs the `RTS`. A table maps 68000 entry
  addresses to routines. The interpreter consults it at `BSR`/`JSR`; the
  translator later emits direct calls.
- **Time.** A native routine advances the emulated clock by a cheap
  estimate it returns (a constant, or a count of loop passes times a
  constant). Nothing in a native routine counts cycles per instruction.
- **One game per file set.** `src/native/sorN/` holds a game's routines,
  named by entry address until their purpose is known
  (`sor2_020d0e_build_sprites`).

## How a routine is proved

1. **Replay.** The function replay harness
   ([EXP-0036](../../../research/experiments/EXP-0036/README.md)) captures
   real calls on a route and replays each on the interpreter and on the
   native routine. Work RAM, bus writes and the registers
   must be equal: D0–D7 and A0–A6 on every path, with no scratch
   registers (callers were found passing "unused" registers further up,
   EXP-0043). The condition codes are not compared; a static check shows,
   for every executed call site, that they are written before they are
   read.
2. **Whole route.** The route is played with the native routines installed
   and compared with the interpreter alone: work RAM after every frame and
   the checkpoint pictures. A difference is a defect unless it starts at a
   frame where the original was late, which is recorded.
3. **Cost.** The routine's SH-2 time is measured in Mednafen's full cache
   mode against the translated code for the same calls, and later on the
   console.

## Order of work

1. Second game, sprite cluster (`0x020BDC`–`0x021FD2`, about 43% of
   executed instructions): hook, replay candidate, whole-route check,
   SH-2 cost. This is the test of the direction: if native routines are
   not several times cheaper than translated ones, stop and say so.
2. The rest of the second game's top twelve routines (to 70%).
3. Decide from the measured cost how far the list must go, then the
   third game and the first by the same method.

Open and not part of step 1: where the 2 MiB and 3 MiB cartridges live
(4 MiB RAM cartridge or loading from disc), the Z80 sound driver, drawing
straight to VDP1 instead of through the Mega Drive sprite table, and a
Saturn build of the second game.

## Calls made without asking

- The rewrite is incremental (approach 3), not a from-scratch port.
- Work starts with the second game, the heaviest measured.
- The existing interpreter and translator are kept for unrewritten code.
- Registers are reproduced exactly; the first review showed that
  leaving scratch registers alone was not safe.
