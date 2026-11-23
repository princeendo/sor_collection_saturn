# Technical Direction

## Starting point

The Sonic CD reference runs native SH-2 code, pins its dependencies, and builds
locally with user-supplied media. It runs repeatable controller sequences on a
source-system emulator and the Saturn build, then records console checks
separately. That makes it a useful model for build and validation. Its source
inputs and game-specific implementation belong to Sonic CD. [Sonic CD Saturn
README](https://github.com/t3chnaztea/sonic-cd-saturn/blob/eabde006e6837359fbe05f6b5491e50077571458/README.md)

Evaluate Yaul for a native Saturn test image. Start with a fixed frame count,
a visible build ID and pad feedback. Add a synthetic scrolling background,
sprite overlap, a second controller and an audio tone one at a time. Use those
measurements to decide how to assign work to VDP1, VDP2, SCSP and the SH-2s,
and whether streaming or expansion RAM warrants further testing.

## What carries over from the sibling projects

| Reference | Practice to reuse |
| --- | --- |
| `msh_vs_sf_saturn_en_translation` | Controlled experiments, read-only source images, stock Mednafen first, deterministic checkpoints and traceable findings. |
| `xmen_vs_sf_saturn_en_translation` | Exact source identities, repeatable tools, isolated emulator homes and an explicit record of regression coverage. |
| `cyberbots_saturn_en_translation` | Revalidate game-neutral tools on new inputs and record which cases a test covers. |
| `night_warriors_deluxe` | Treat regional editions independently and document what a comparison actually demonstrates. |

The four projects work with existing Saturn releases. Their disc patch formats,
addresses, asset formats, and cartridge requirements are specific to those
projects. This repository needs a source-platform baseline and its own Saturn
build and budget.

## What carries over from cps2saturn

- Pin the source emulator, inputs and initial state. Repeat a short reference run
  before comparing platforms. Record whether events are indexed by video frame
  or application update and keep the first observed divergence.
- Keep host tests independent of Saturn builds where possible. Measure memory
  and timing on the target and label estimates as modelled. Boot a diagnostic
  image on real hardware early.
- Evaluate `tools/align_gate.py`, `tools/vdp2_cycle_check.py` and
  `tools/iso_verify.py` once this project's build emits the inputs they expect.
  Use `tools/lookdiff.py` for controlled captures if their output can be aligned.
  Review assumptions and test each tool with synthetic data before relying on it.
- The CPS capture Lua, object and tile formats, register layout, and opcode
  handling are board-specific. A shared 68000 instruction set does not
  establish compatible memory maps, peripheral behavior or timing. The Saturn
  destination is where the platform tooling has the clearest potential to transfer.

See the pinned [playbook, tool catalog and source references](references.md).
