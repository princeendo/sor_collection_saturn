# Agent Operating Contract

Read [TASKS.md](TASKS.md) for current state and dependencies. Read
`local_agent_guidance.md` if present. Preserve original input files and work
from separate output paths under `local/` or `build/`.

- Debug one step at a time. Test one hypothesis per experiment where practical.
  Record the exact inputs, tool versions, command, expected and observed
  results, and any remaining uncertainty.
- Use the evidence labels and verification tiers in the
  [research protocol](docs/research_protocol.md). Check each claim against the
  exact title, release, emulator, or Saturn configuration tested.
- Treat published references and sibling findings as leads. Revalidate any
  reused code in this repository and record its source path, revision, license,
  and local changes in [docs/references.md](docs/references.md). Keep sibling
  repositories read-only during this project's work.
- Start with stock emulators and an isolated project configuration. Add
  instrumentation when a specific experiment needs it.
- Run Mednafen with speaker output muted whenever the user does not need
  to participate. Use the [quiet profile](docs/mednafen.md#unattended-runs)
  and pass `-sound.volume 0` on every unattended launch, including audio
  captures. Keep sound enabled and analyze the recording offline.
  A timing run that captures no audio may instead run with sound off and
  unthrottled (`FAST=1` in `tools/saturn/run_bench.sh`); several such runs
  may go at once.
- Use `./invenv.sh` for Python tooling. Keep ordinary tests independent of
  proprietary inputs, firmware, and emulator installation.
- Keep source media, BIOS files, extracted assets, screenshots, captures, and
  generated playable builds out of version control. Track non-sensitive
  metadata, documented experiments, and synthetic fixtures.
- Keep the working folder small. When a task's figures are recorded, delete
  its build folders (`build/<program>.XXXXXX`), emulator captures (`.mov`,
  `.wav`) and traces. Keep only small evidence: final-screen images, logs,
  console photos and videos, and the card images under `build/hardware-*`.
  Remove an agent worktree and its branch once its work is on `main`.
- Update the task ledger and research log after substantial work. Put confirmed
  findings in [docs/discoveries.md](docs/discoveries.md) and unresolved questions
  in [docs/known_unknowns.md](docs/known_unknowns.md).
- Commit and push each completed task. Commit and push intermediate checkpoints
  when they capture useful, verified progress.
