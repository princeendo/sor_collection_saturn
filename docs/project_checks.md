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
pytest skip reasons. Git Bash uses Clang on PATH first, then tries MSYS2 CLANG64
and UCRT64 under C:/msys64. Only the wrapper's PATH changes.
For sanitized Windows checks use MSYS2 packages
`mingw-w64-clang-x86_64-clang`, `mingw-w64-clang-x86_64-compiler-rt`
and `mingw-w64-clang-x86_64-lld`. The UCRT64 build here lacks ASan.
The doctor compiles, links and runs a temporary C11 probe twice, once
plain and once with address and undefined behavior sanitizers.
Optional Saturn commands may live in a
separate build environment. Run the full README checks on a clean runner.
Keep synthetic tests independent of private inputs. Separate mechanical
formatting from behavioral fixes. Retain the full release gates.
Repo-wide `ruff check .`, `ruff format --check .`, and `mypy` are clean
(`TOOL-001` Done); historical `EXP-0001` through `EXP-0100` scripts remain
excluded from Ruff under the `TOOL-001` contract.

### macOS sanitizer startup timeout

On macOS 26.5.2 arm64 with Apple Clang 17, the plain doctor probe passed
while the sanitized empty program stalled before `main`. Sampling showed
ASan re-entering initialization during a dyld allocation. If you reproduce
this symptom, test a separate LLVM installation first. Homebrew LLVM 23.1.8
passed with the same flags and 15-second limit.

After `./setup_venv.sh`, install `llvm` with Homebrew if needed. Try the
alternate compiler for one command before selecting it for this checkout:

```sh
PATH="$(brew --prefix llvm)/bin:$PATH" ./invenv.sh python -m tools.project_check doctor
```

Check that doctor reports the expected compiler and both probes pass. If
`.venv/bin/clang` is unused, make the selection persist for wrapper commands:

```sh
ln -s "$(brew --prefix llvm)/bin/clang" .venv/bin/clang
./invenv.sh python -m tools.project_check doctor
./invenv.sh pytest -ra
```

The link is local to this virtual environment. Recreate it after rebuilding
the environment if still needed. To undo, verify its target with
`readlink .venv/bin/clang` and unlink only the link you created. Shells
outside the environment still use their normal compiler.

**DOC-001.** TASKS owns status. The board command reads the foundation
and active tables, prints Ready work, and detects unknown IDs, cycles,
duplicates, premature readiness or closure, stale blocked roll-ups and
broken local file links. It does not check anchors or assess evidence quality.
Keep the existing table structure. Run after editing task rows.

For new or revised hardware sign-off kits, generate the printable HTML
checklist, plain-text `README.txt` run sheet, and Markdown sign-off tables
from one validated JSON specification and verify zero drift:

```sh
./invenv.sh python -m tools.saturn.signoff_forms render SPEC.json \
  --html OUT/checklist.html --readme OUT/README.txt --markdown OUT/signoff.md
./invenv.sh python -m tools.saturn.signoff_forms check SPEC.json \
  --html OUT/checklist.html --readme OUT/README.txt --markdown OUT/signoff.md
```

## Resume the process audit work

Start with [TASKS.md](../TASKS.md) and the December 12 entries in
[research_log.md](../research_log.md). `ENV-002` (Windows CLANG64 23.1.5
probes and full `pytest -q -ra` suite), `TOOL-001` (zero Ruff/mypy findings
across active `tools/` and `tests/`, temporary baseline retired), and
`DOC-001` (board graph check and single-source sign-off form generator) are
Done at the Host tier.

The outstanding evidence is matched emulator performance captures (`QA-003`),
merged transition/PAL emulator runs (`QA-004`, `QA-005`), and independently
reviewed full coverage captures (`COV-001`). The physical playtest remains
with Colin (`M2.3-hardware`, `M3.3-hardware`). The Windows checkout has the verified base
BIN/CUE pair. Generated media and local captures stay outside Git.

## QA-001 and QA-002

**2026-12-26: this kit is overtaken** ([why](../research/m2.3-hardware-signoff.md)); do not spend a smoke test on it. The commands stay as the way to check a kit.

```sh
kit=build/hardware-m23-sor2
./invenv.sh python -m tools.project_check kit "$kit" --base-only
./invenv.sh python -m tools.project_check kit "$kit"
# After copying the full kit, supply the actual destination directory.
./invenv.sh python -m tools.project_check kit "$kit" --destination "${DEST:?set DEST}"
```

The [frozen inventory](../research/m23-kit.sha256) pins the kit staged on
2026-12-23. It was taken from its SHA256SUMS. The ten media hashes match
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
./invenv.sh python -m tools.project_check footprint build/hardware-m33e-sor1/SOR1-M33E/footprint.txt
```

Use a freshly generated footprint for each clean build. The command checks, for *SoR1* and *SoR2*,
two independent limits and reports deltas from the base build. It does
not prove the file belongs to an image. Inspect build flags and map to
reject test-only allowances. Retain route digest, ticks, mode, cart,
late lit commits, drops, consecutive holds, starvation and load misses.
Compare the first 11,100 ticks and repeat the full 141,300-tick run
before promotion. Compare like configurations against [D-137 results](../research/m2.3-sor2-verification.md).
Investigate reproducible increases. Preserve the scope of Colin's exception.

### Compare instrumented runs

Use the save state, actual image and exact route input for each run.
Supply the edition and settings from the run log. These labels cannot be
recovered reliably from the probe. Include emulator version, timing flags,
input overrides and reset condition in the profile. Keep the same profile
for both runs. Give each record a new path.

```sh
./invenv.sh python -m tools.saturn.performance_check record "$STATE" "$IMAGE" "$ROUTE" build/new.json \
  --ticks 141300 --cart none --audio streamed --display smooth --edition USA \
  --profile "Mednafen 1.32.1 full FAST=1 hold-life cold"
./invenv.sh python -m tools.saturn.performance_check compare build/baseline.json build/new.json
```

The v8 reader hashes each input and records probe counters. For comparison,
exit 2 indicates invalid or incompatible evidence. Exit 1 requests a repeat
after a counter rises, a nonzero stream starvation, CD error or residency
miss/failure, or heap use above 32 KiB. Exit 0 means no flagged increase
for available counters. For over 64 dropped lists, the longest consecutive
hold is unknown. Use a separate trace to investigate that case.
A comparison is specific to the tested pair. Do not turn the rounded
Original figure into a numeric limit or extend an exception to other modes.
Keep images and states local.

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

For the M2.2c baseline, use a clean scope directory from
`tools/decomp/sor2_m22c.sh`. The acceptance wrapper pins the 24 route
names from that capture procedure, 2,300 unique manifest starts and
the three tracked ledgers. It normalizes CRLF to LF before hashing.

```sh
./invenv.sh python -m tools.decomp.coverage_gate build/m22c/scope --draft build/scope-review.sha256
# After independent review, compare to the retained, approved inventory.
./invenv.sh python -m tools.decomp.coverage_gate build/m22c/scope --approved "${APPROVED:?set APPROVED}"
```

Draft mode refuses overwrites and cannot establish acceptance. Compare
the draft with a second clean capture, verify the input ROM and route
hashes, and record revision and reviewer alongside the approved inventory.

The approved *SoR1* inventory is
[m3.2b-coverage-inventory.sha256](../research/m3.2b-coverage-inventory.sha256)
(revision `f434ad3a`, 2026-12-23; reviewers: the two of `M3.2b-check`, rounds 7 and 8 of the
[review ledger](../research/m3-review-ledger.md); a second clean capture
of all 19 routes was byte-equal). `M3.3-audio` made it again on 2026-12-25 with three lines changed;
[its record](../research/m3.3-audio.md#coverage) says which and why, and its two reviewers check them.
Check with `--game sor1`.

Never regenerate a baseline to clear a mismatch. Investigate differences
before explicitly replacing it. Approval is a review step outside the tool.
The second command requires identical evidence before and after running
the existing static checker with explicit inputs and no deferrals.
Report observed execution separately.
Keep local raw data outside Git.

After M2.3 closes, apply the same sequence to M3.1. Inventory editions,
measure the largest asset group and one representative stage, record
memory and cumulative disc costs, establish parity, then verify on
emulator and hardware. Repeat for M4.1 with the most divergent edition.
Keep candidate identifiers and exceptions specific to each title.
