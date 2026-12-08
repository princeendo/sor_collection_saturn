# Explaining a domain, concept, rule, or calculation

Contents: Clarify only what changes the answer · Match the reader's question · Audience, verdicts, and controlled evidence · GitHub PRs and Markdown · Chat mode with Mermaid · HTML domain walkthroughs · Transfer-test rubric

Read this when explaining an unfamiliar field, concept, term, distinction, rule, process, calculation, or PR—as a PR description, a quick chat answer, or a standalone HTML walkthrough.

## Clarify only what changes the answer

Use the request, conversation, and supplied sources first. A clear topic is enough—start explaining immediately without a confirmation round.

Only pause to clarify when a missing detail would materially change the answer (an ambiguous term like "bonds", or a missing fact required to apply a rule):

1. **Ask the single gap that determines what comes next** using the `question` tool (or in chat if unavailable). Provide concrete choices with short descriptions and allow free-text answers.
2. **Carry each answer forward.** Ask at most one follow-up at a time, and only if a material gap remains. If the reader does not know a fact, explain what follows under each plausible condition instead of guessing or asking again.
3. **Proceed as soon as the question is answerable.**

## Match the reader's question

| Reader's question | How to answer it |
|---|---|
| "What is this field about?" | Name the questions the field helps answer. Introduce 3–5 central ideas through one concrete situation that connects them. |
| "What does this term mean?" | Define it in plain words. Give one concrete example and one **near miss** showing where the definition stops. |
| "How do these differ?" | Apply both terms to the **same situation**. Name the exact boundary and why it matters in practice. |
| "How or why does this happen?" | Follow one case through the mechanism. State what changes and why; distinguish what happens *next* (sequence) from what was *caused by* the first step. |
| "When does this rule apply?" | State the condition, show the decision, then **change one fact** that flips the outcome. |
| "How is this calculated?" | Trace inputs, operations, units, and result as an equation chain. Check multi-step arithmetic with a script, and show a **contrast case** whenever equal values could hide a wrong dependency. |

## Audience, verdicts, and controlled evidence

- **Lead with the verdict:** Every analysis, review, or comparison section states plainly what worked, what did not, for which population, and what remains untouched—never leave the reader inferring "is this good or bad?" from raw stats.
- **Calibrate vocabulary to the reader:** Teach general meaning before local specifics. Skip basics the audience already knows, and define unfamiliar terms or variants *before* summary charts reference them by shorthand. For external or client audiences, replace internal jargon (flag names, table names, "this factor") with reader-facing concepts while keeping exact IDs/provenance in companion notes or clearly separated sections.
- **Label operations by process, not raw algebra:** Name edges by what conceptually changes (`scale`, `6-minute sum above baseline`) rather than coincidental arithmetic (`÷ 1`). Put merge-operation labels on the shared line *after* converging inputs meet.
- **Control confounders for causal claims:** Match comparator, reference term, cohort, time window, and unit when attributing a cause. Separate benchmark comparisons from hard runtime constraints (e.g., data unavailable after cutover), and separate normal non-deterministic sampling noise from real regressions.
- **Map multi-PR or multi-fix changes explicitly:** Connect each issue → old failure mechanism / user impact → fix or PR → verification → unchanged consumers / blast radius.
- **Honesty & inline qualification:** Mark invented scenarios as *illustrative*, cite primary sources for proprietary rules, and place limitations beside the claim they qualify. Use `<details>` only for tangents, near misses, or raw appendices—never to hide primary figures or answers.

## GitHub PRs and Markdown

When the target surface is a GitHub PR description or Markdown document, write inline Mermaid directly in Markdown—never create an HTML file or invoke Plannotator unless separately requested:

- **Use color-coded Mermaid (`classDef`)** with restrained tinted fills and explicit `color:` and `stroke:` values so before/after states, removed paths, and safe fallbacks read clearly in both GitHub light and dark themes.
- **Separate diagrams from runtime evidence:** Diagrams explain the mechanism; screenshots, end-to-end videos (input → visible wait → final answer), and CI checks prove live behavior.
- **Validate in the target renderer:** GitHub renders with Mermaid 10+, which rejects syntax that Pele or older parsers sometimes accept. Check non-trivial diagrams with `npx -y @mermaid-js/mermaid-cli -i d.mmd -o d.svg` or GitHub's preview, and inspect edge readability.

## Chat mode with Mermaid

When `SKILL.md`'s chat-mode rule applies, answer directly in chat and create **no deliverable files** (a temporary scratch script to verify arithmetic is fine; it is not a deliverable):

1. Lead with the direct answer in 1–2 sentences.
2. Include one small Mermaid diagram of the relationship that matters (introduce its takeaway before the block).
3. Walk through one concrete example in words so the answer still works if Mermaid does not render.
4. End with the single qualification most likely to change the reader's understanding.

| Relationship to show | Mermaid diagram |
|---|---|
| Concept parts, comparison, or decision | `flowchart` with labelled relationships or conditions (arrows need not mean time) |
| Handoff between actors or systems | `sequenceDiagram` naming participants and what passes between them |
| Lifecycle or status transitions | `stateDiagram-v2` naming states and the triggering event |
| How a quantity is derived | `flowchart` with values + units on nodes and operations on edges |
| Trend over time | `xychart-beta` with labelled axes plus a small value table fallback |

Mermaid syntax guardrails: use simple alphanumeric IDs, avoid reserved IDs like `end`, quote node and edge labels, put one edge per line, use `<br/>` for line breaks, and draw independent branches separately rather than chaining consecutively mentioned ideas.

## HTML domain walkthroughs

When building a full HTML page for a concept, rule, or calculation:

- Put the reader's question and short answer on the first viewport, anchored by one real worked example that recurs across sections. Omit decorative KPI tiles and self-explanatory captions that merely repeat the visual.
- Pair domain figures with visual primitives from `SKILL.md`: stacked vertical before/after panels for wide sequences, line/area plots for raw time series (with independent zoom for dense comparisons), box-and-whiskers for distributions, equation chains (`input → operation → output` with units) for math, and `.ve-sim` continuous simulation stages for processes where speed, volume, or cause-and-effect moves.
- Verify any multi-step calculation in a scratch script once and reuse the exact outputs across copy, labels, and tables.

## Transfer-test rubric

Check the finished explanation before delivering:

1. Can a newcomer find the verdict/answer on the first screen and restate it in their own words?
2. Could the reader use it to recognize a *different* example or predict what changes when one fact flips?
3. Are confounders controlled, and do definitions, examples, diagram labels, captions, and checked arithmetic all support the exact same answer—without relying on color, hover, or animation alone?
