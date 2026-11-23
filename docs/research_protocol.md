# Research Protocol

Observe, form one hypothesis, predict a result, change one variable where
practical, then record the actual result and revise the hypothesis.

Use **Unknown** when there is no result, **Hypothesis** for an untested
explanation, **Supported** when alternatives remain, **Confirmed** for a
reproducible controlled result, and **Disproven** when evidence contradicts
the prediction. Confirmation applies to the conditions tested.

Record the evidence tier with each result.

| Tier | Meaning |
| --- | --- |
| Host | A test ran on the development machine against code or synthetic data. |
| Source emulator | A test ran on a pinned Genesis/Mega Drive emulator with an identified source revision. |
| Saturn emulator | A test ran on a pinned Saturn emulator with an identified candidate image. |
| Saturn hardware | A test ran on a physical Saturn with an identified candidate image and hardware configuration. |
| Modelled | A result derived from an estimate or simulation of available resources. |

Before a run, record input hash, exact tool revision, emulator settings, reset
condition, region and input sequence where applicable. For frame comparisons,
record when frame counting begins and how input is sampled. Repeat the same
run first to establish that it is stable. Record exceptions such as a capture
from a save state.

Record significant experiments under `research/experiments/EXP-NNNN/` with a
tracked Markdown record and raw evidence under the ignored `raw/` subfolder.
Keep the hypothesis, predicted result, setup, exact reproduction command,
observation and interpretation together. Link confirmed results from
[discoveries.md](discoveries.md), unresolved questions from
[known_unknowns.md](known_unknowns.md), and the session from
[research_log.md](../research_log.md).
