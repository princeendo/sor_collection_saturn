# M3 — how *SoR1* subtasks are run and closed

Colin's directive, 2026-12-22: get *SoR1* working by going through its
subtasks one after another, each closed by the review gate below. The
subtasks are those planned on 2026-12-19: [TASKS.md](../../../TASKS.md) owns
statuses and dependencies, and the
[execution cards](../../agent_execution_plan.md#later-title-planning-gates)
own scope and acceptance. This page adds the gate and splits `M3.1b`. Review
of this plan added one subtask, `M3.3-slice`, the first native `SOR1.BIN`.

`M3.1a` was Done before this directive and keeps its status. Its Nemesis
decoder is checked against the cartridge in `M3.1b-census` and `M3.1c`.

*SoR1* is "working" when `M3.3-emulator` is Done and `M3.3-hardware` is
Ready for sign-off. The console run stays Colin's. The `M3.3-audio` card
plays *SoR1* in the launcher's Sound Room, so `M1.1`, `M1.2` and `M1.3-sound`
must close first; they pass the same gate.

## Closing a subtask

1. Implement, run the card's checks, and commit. Record the commit.
2. **Round:** two subagents review the same commit at the same time. The same
   two do every round of a subtask, and each time review the whole change
   again, not only the last fix. Neither sees the other's reports. Replace
   one only if it can no longer be continued, and note that in the ledger.
   - Reviewer A checks correctness: logic, edge cases, tests that could pass
     while the code is wrong, and effects on the shared *SoR2* code.
   - Reviewer B checks the evidence: re-runs the commands, compares every
     claim and figure in the docs with the output, and checks scope against the
     card and `AGENTS.md`.
3. Any issue from either reviewer, of any severity, makes the round *not
   clean*. Fix it, or record why it is not a fault; the round is still not
   clean. Commit, then start the next round on the new commit.
4. A subtask is Done when at least three rounds in all were clean **and** the
   last two rounds were both clean, on the subtask's final files. A commit
   that changes those files after a clean round keeps that round in the total
   but starts the run of successive clean rounds again. The commit that only
   records review results and status does not.
5. Record each round in the [review ledger](../../../research/m3-review-ledger.md):
   commit, each reviewer's result, and what was fixed. A reviewer that
   stops early or cannot run its checks has given no result: run it again.

A subtask that is too large for one review (`M3.2b` above all) is split into
rows of its own in TASKS.md, and each row passes the gate.

**Usage.** A subtask costs at least six reviews. Check plan usage before
every round. Start no agent once the weekly window is at 97% (Colin,
2026-12-22) or when a round could take the 5-hour window past 95%. Past 95% of the 5-hour
window, stop until Colin resumes by hand (Colin, 2026-12-23). Never use paid extra usage. At a
limit: commit, write the next step in TASKS.md, and stop.

## `M3.2b`, split for review

`M3.2b` was lifted as one task, and all its checks passed on one commit (`3ba86ee5`). It is too large for one review, so
it is reviewed in five rows, each with its own two reviewers and its own rounds. `M3.2b` is their roll-up: Done
when all five are.

| Row | What it covers | Size |
| --- | --- | --- |
| `M3.2b-check` | the coverage gate, the sites ledger, the whole-game run and the parity script | tools and ledgers |
| `M3.2b-base` | batches 1 to 29 | 38 files, 5,876 lines |
| `M3.2b-play` | players, menus, story, endings and the stage's script; `sor1_game.h`, `sor1_data.c`, `sor1_sound.c`, `sor1_unpack.c` (batches 30-36, 41-43, 45, 47, 67-68, 71, 80-83, 90) | 26 files, 5,911 lines |
| `M3.2b-foes` | enemies and bosses; `sor1_enemy.h` (batches 44, 46, 49, 52-54, 70, 72-75) | 13 files, 6,823 lines |
| `M3.2b-things` | objects, weapons, containers, scrolling and the panel (batches 40, 48, 50-51, 55-56, 60-66, 69) | 19 files, 4,656 lines |

A batch's number is in its file names (`src/sor1/game/sor1_b<number>.c` and `_cold.c`). The spec in
`tests/parity/sor1/` of an entry goes with the C file that has its `@routine` tag. A commit restarts the
successive clean rounds only of the rows whose files it changes. A change to `sor1_game.h` counts for `play`, and
for another row when it changes something that row's code uses.

## `M3.1b`, split

This is why the card was split, as things stood on 2026-12-22 before
`M3.1b-ref`. The card's census, residency and lost-tick checks replay
whole-game routes, and no whole-game *SoR1* route or bot existed. (`route_parity.sh` had three
scripted Stage 1 routes, of 1,920, 2,580 and 5,400 frames; the last includes the
police special.) The host tools also assumed *SoR2*:
`run_mdrt` (`--hold-life`, `--start-stage`, `--natives`) and `bot_server`
(`--hold-life`, `--natives`) wrote or replaced *SoR2* state whatever the
cartridge. On *SoR1*, `--hold-life` changed the run and reported nothing.

| ID | Work | Done when |
| --- | --- | --- |
| `M3.1b-ref` | Per-game life holding in the host reference; the *SoR2*-only options refused on another cartridge. A work RAM map (mode, stage, players, lives, objects) read from the code | *SoR2* runs give the same result as before; *SoR1* Stage 1 runs with each character in both regions with life held, 0 faults, 0 giveups |
| `M3.1b-routes` | *SoR1* bot and recorded routes: 1P and 2P whole game, each character, police special, team throws, continue and game over, options, attract, both endings | Every route replays to the same final state. Together they reach all 8 stages, every boss, both endings and each other item in this row, in 1P and in 2P where it applies; a table lists what each route reaches |
| `M3.1b-census` | The rest of the `M3.1b` card | The card's acceptance criteria |
