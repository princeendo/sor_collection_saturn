# EXP-0036 — Function replay harness

Host track H1, 2026-11-26. Confirmed on host.

## Hypothesis

A routine's calls can be captured on the route and replayed in isolation.
The interpreter and the translated code then end each call with the same
registers, SR, work RAM, cycle count and bus writes. A one-byte error in a
candidate shows up in every capture.

## Harness

- `tools/mdrt/replay.h` holds the capture record and the interface.
- `tools/mdrt/replay_capture.c` is the route runner (`run_mdrt.c`) with
  `--capture ADDR:EVERY:MAX FILE`. It runs the interpreter only, built with
  `-DMDRT_TRACE_HOOK`, so every instruction start passes the hook. An entry
  is an instruction start at ADDR.
- `tools/mdrt/replay_run.c` replays each capture on the interpreter and on
  a candidate (`aot` or `fault`) and compares the results.
- `tools/mdrt/replay.sh ADDR OUT_DIR` generates the translated code, builds
  both tools, captures and replays.

Replay rules:

- The reference stops when PC equals the return address on the entry stack
  and A7 equals entry A7 + 4. Otherwise the call is unsupported.
- Each replay has its own CPU and bus over a copy of the state.
- Writes outside work RAM are logged and ignored.
- A read outside ROM and work RAM returns 0 and makes the call unsupported.
- No interrupts. Refresh period 128 cycles, first refresh 128 cycles after
  entry. The capture does not hold the refresh phase.
- Candidate `aot` returns to a sentinel address ($FFFFFE) in place of the
  real return address. Translated code keeps running across an RTS into the
  caller's block when both are in one region. At the sentinel the harness
  restores PC and the stack slot. Blocks the translated code leaves run on
  the interpreter, as in the runtime, and are counted.
- Candidate `fault` is `aot` with work RAM byte $FF0000 flipped at the end.

## Choosing the routine

Step 5 prefers a routine that contains a batch kernel of
`tools/m68k/aot_kernels.py`. A scan of the cartridge for `JSR`/`BSR` targets
found the nearest call entry before each kernel entry.

- $85A2 has 10 call sites. It holds the `token` ($85AE) and `backref`
  ($8622) kernels. It starts `SUBQ.L #2,A7` and ends `ADDQ.L #2,A7; RTS` at
  $863E. It reads its input with A0 and writes with A1.
- On the route its input is in ROM and its output in work RAM. No replay was
  unsupported, so it read no memory-mapped register.
- `saturn/port/sor1_aot_profile.txt` ranks $8622 and $85AE 6th and 11th.

## Setup

- Commit `0fdfe3b` plus this change. Apple clang 21.0.0
  (clang-2100.3.34.2), macOS, arm64.
- Cartridge `local/inputs/streets-of-rage-world.gen`, SHA-256
  `dd44f120446654bb91c448762f3e0cd0d9b034f35d0e3266a4dc34402ada95c0`.
- NTSC-U, cold reset, the 2,580-frame USA route of
  `tools/mdrt/route_parity.sh --combat`. Translator options as there
  (`--max-insns 6000`, the AOT profile).
- Exact timing (the runtime default).

## Commands

From the repository root:

```sh
./invenv.sh pytest tests/unit/test_mdrt_c_suite.py -q
tools/mdrt/replay.sh 85A2 local/mdrt/exp36/run1
tools/mdrt/replay.sh 85A2 local/mdrt/exp36/run2
```

Kernel check: a copy of `run1/aot_gen.c` with the last byte write of the
`backref` kernel changed to `value ^ 1u`, built as `replay_run_mutant` with
the `replay.sh` flags and run as `replay_run_mutant ROM captures.bin aot`.

## Observations

- Synthetic tests: `ADDQ.W #1,(A0); RTS` returns in 28 cycles (12 + 16)
  with no writes logged. `MOVE.W D0,$C00000` logs one 2-byte write at
  $C00000. A read of $C00004 and `ADDQ.L #4,A7; JMP (A1)` are unsupported.
  `replay_compare` gives 0, 1, 2, 4, 8 and 16 for the single changes.
- The capture run ended as the route reference: 29,947,588 instructions,
  330,144,588 cycles, `vdp=0CC2B1CC`.
- 21 entries to $85A2, all written, frames 57 to 1329.
- `aot`: `captures 21 unsupported 0 different 0`, exit 0. All 781,354
  instructions ran as translated code (0 interpreted).
- `fault`: all 21 captures `mask 4`, `different 21`, exit 1.
- Run 2 gave the same capture file (SHA-256 `4f172f21…4053022`) and the
  same output.
- Mutant `backref`: all 21 captures `mask 4`, exit 1.

## Interpretation

- **Confirmed (Host):** for $85A2 on this route, the translated code with
  its `token` and `backref` kernels ends every captured call exactly like
  the interpreter, under the replay's fixed refresh phase.
- **Confirmed (Host):** the harness detects a one-byte work RAM error, and
  a wrong byte inside the `backref` kernel. So that kernel runs in every
  capture.
- **Unknown:** results under other refresh phases. The capture does not
  record the phase; the full-route parity gate still covers it.
- **Unknown:** other routines. An entry that is also a loop target counts
  loop passes as calls. A routine that reads its own return address sees
  the sentinel in candidate `aot`, and would show a false difference.

Raw outputs are in the ignored `local/mdrt/exp36/`.
