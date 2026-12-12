# Project checks and handoff

Run from the checkout root. On Windows use Git Bash with `bash invenv.sh`
in place of `./invenv.sh`. Each command is read-only on its inputs.
A nonzero exit means investigation is required.

```sh
./invenv.sh python -m tools.project_check doctor
./invenv.sh python -m tools.project_check board
./invenv.sh pytest -q tests/unit/test_project_check.py
```

**ENV-002 and TOOL-001.** Record host, tool versions, missing programs and
pytest skip reasons. Restore Clang and the platform C toolchain before
claiming the host harness passes. Optional Saturn commands may live in a
separate build environment. Run the full README checks on a clean runner.
Keep synthetic tests independent of private inputs. Separate mechanical
formatting from behavioral fixes. Retain the full release gates.

**DOC-001.** TASKS owns status. The board command reads the foundation
and active tables, prints Ready work, and detects unknown IDs, cycles,
duplicates, premature readiness or closure, stale blocked roll-ups and
broken local file links. It does not check anchors or assess evidence quality.
Keep the existing table structure. Run after editing task rows.

## QA-001 and QA-002

```sh
kit=build/hardware-m23-sor2
./invenv.sh python -m tools.project_check kit "$kit" --base-only
./invenv.sh python -m tools.project_check kit "$kit"
# After copying the full kit, supply the actual destination directory.
./invenv.sh python -m tools.project_check kit "$kit" --destination "${DEST:?set DEST}"
```

The [frozen inventory](../research/m23-kit.sha256) pins the December 11
archive. It was taken from its SHA256SUMS. The ten media hashes match
the [sign-off record](../research/m2.3-hardware-signoff.md). Keep the
original README and PDF with this version. Additional files are ignored.
Partial mode verifies only the base pair and cannot certify a transfer.
For full handoff require matching manifests plus 12/12 at each location.

Smoke-test each exact staged CUE in muted Mednafen with the recorded
profile. Log the image digest, emulator build, cart, reset and outcome.
Check boot, USA default, Japanese title, synthesized music, Original
display and an actual SWITCH transition on the respective variants.
Keep emulator and physical results separate. Record console setup and
preservation of existing saves. Only Colin closes physical acceptance.

## QA-003

```sh
./invenv.sh python -m tools.project_check footprint "$kit/SOR2-M23/footprint.txt"
```

Use a freshly generated footprint for each clean build. The command checks
two independent limits and reports deltas from the base build. It does
not prove the file belongs to an image. Inspect build flags and map to
reject test-only allowances. Retain route digest, ticks, mode, cart,
late lit commits, drops, consecutive holds, starvation and load misses.
Compare the first 11,100 ticks and repeat the full 141,300-tick run
before promotion. Compare like configurations against [D-137 results](../research/m2.3-sor2-verification.md).
Investigate reproducible increases. Preserve the scope of Colin's exception.

## QA-004 and QA-005

Exercise a normal-life join, Duel, Continue, Game Over, ending to menu,
save and launch again on the merged build. Check input, audio recovery,
and persistence. For each of eight deliberate audio changes record
restart duration, missing effects, clicks and hangs. Include pause and fade.
The earlier emulator restarts of 0.571 and 0.565 seconds are observations.
Until Colin sets a restart limit, record the worst interval and leave
duration pending. Seamless loop playback remains a separate requirement.
Apply this clarification to the archived form without changing frozen files.

Compare an independent PAL source trace against the current lost-tick
rule. Separately log sampled input, game ticks and displayed frames for
USA and Japan on fixed 50 Hz Saturn output. Preserve uncertainty if a
reference is unavailable.

## COV-001 and PORT-001

Require an independently reviewed route inventory and digests for manifest,
target files and all three ownership ledgers. Reject absent, empty,
unexpected or changed inputs and test removal of each class. Run strict
static accounting without deferral. Report observed execution separately.
Keep local raw data outside Git.

After M2.3 closes, apply the same sequence to M3.1. Inventory editions,
measure the largest asset group and one representative stage, record
memory and cumulative disc costs, establish parity, then verify on
emulator and hardware. Repeat for M4.1 with the most divergent edition.
Keep candidate identifiers and exceptions specific to each title.
