# Figures that move

Contents: Choose the primitive · Animated simulation stage · Stepper and scene player · Replay: states and events · Live figure · 3D with three.js

Read this whenever a figure should change on the page: a continuous simulation stage (`.ve-sim`), a stepper, a replay, a live figure, or 3D. The drawing follows `diagrams.md`; the kit (`kit.md`) runs steppers, replays, and flow dots, while continuous simulation stages use custom SVG + `requestAnimationFrame`.

## Choose the primitive

| What the motion proves | Primitive |
|---|---|
| Any moving system: request flows, outages/failure cascades, worker/queue saturation, retries, pipelines, payload mass, wasted work, or before/after contrast | **Animated simulation stage** (`<figure class="ve-sim">`, continuous `requestAnimationFrame` SVG) — default hero display; multiple `.ve-sim` stages are welcome when a page covers distinct moving mechanisms (each pauses offscreen via `IntersectionObserver`) |
| Static ordered walkthrough where nothing flows continuously (e.g., rule tree or document build) | **Stepper** (`.ve-steps`) |
| State machine read from the user's code | **Walked `<ve-flow>` model** (`machines.md`) |
| How a numeric setting or policy toggle shifts an outcome | **Live figure** (slider/toggle feeding `model(settings)`) |

## Animated simulation stage

### 1. Check hooks (required) vs. stage chrome (yours to design)

Only three DOM hooks are required for `look.mjs` to test every mode at `0%`, `50%`, and `100%` and crop every state onto the contact sheet:

1. A `<figure class="ve-sim">` holding a `.frame` and `<svg class="ve-svg" viewBox="…" role="img" aria-label="…">`.
2. One `button[data-mode]` per mode (`Before` / `After`, `Outage` / `With fix`, etc.) that re-renders on click.
3. One `input[type=range]` that renders that timeline position on `input`.

The markup below is starter chrome the kit styles (`kit.css`). Restyle it, replace it, or add a legend, thin cycle progress bar, phase ticks under the scrubber, or an in-stage ledger/timer whenever it clarifies the machine:

```html
<figure class="ve-sim">
  <div class="frame">
    <div class="sim-bar">
      <div class="sim-seg" role="group" aria-label="Simulation mode">
        <button type="button" data-mode="before" aria-pressed="true">Before</button>
        <button type="button" data-mode="after" aria-pressed="false">After</button>
      </div>
      <div class="sim-ctl">
        <button type="button" data-sim-play aria-pressed="false">Pause</button>
        <button type="button" data-sim-reset>Replay</button>
        <input type="range" min="0" max="1000" value="500" aria-label="Simulation timeline">
      </div>
    </div>
    <div class="sim-readout">
      <div class="sim-metric"><span class="ve-label">Workers held</span><span class="sim-val risk">0 / 16</span></div>
      <div class="sim-metric"><span class="ve-label">Queued</span><span class="sim-val">0</span></div>
      <span class="sim-status risk" aria-live="polite"></span>
    </div>
    <div class="sim-stage">
      <svg class="ve-svg" viewBox="0 0 1040 440" role="img" aria-label="What the simulation proves">
        <g class="tok-under"></g>
        <g class="sim-nodes"></g>
        <g class="tok-over"></g>
      </svg>
    </div>
  </div>
  <figcaption><span class="fig-n"></span><span class="sim-cap">One-sentence claim.</span></figcaption>
</figure>
```

- **Always include at least two modes when a fix or contrast exists** (`Before` / `After`, `Outage` / `nginx 503` / `With index`) so flipping a button visibly rebuilds the machine on the same workload.
- **Let the renderer size the SVG:** Put `class="ve-svg"` on `<svg>` without a manual `min-width`; the renderer computes `--ve-min` (`viewBox width × 12 / 14`) so 14-unit labels stay ≥ 12 px and `.sim-stage` scrolls sideways on phones.
- **Preserve `.fig-n` & live counters:** Write mode caption changes to `.sim-cap` (never overwrite `<figcaption>.textContent`), and never put `data-count` on live readout counters (kit count-up overwrites `renderFrame`).

### 2. Simulation engine: prefer discrete-event (`snaps[]`), or choreographed cycle

Pick the simulation architecture that fits the mechanism:

- **Discrete-event simulation (preferred whenever requests/jobs queue, contend for workers/permits, time out, retry, or arrive in waves):** Write a compact deterministic `simulate(config)` (~30–50 lines) that steps real system rules (arrivals, FIFO queues, slot pools, timeout eviction, health-check thresholds, release & refill) over `DT` ticks and precomputes `snaps[]` once on load. Run the **exact same arrival stream** through `simulate` for every mode, changing only the real system parameter (e.g., `const sims = { unindexed: simulate(600), indexed: simulate(2) }`). Because `snaps[]` is precomputed, `renderFrame(p)` stays pure and scrubbable forward/backward while every queue pileup, countdown, 504 return, and health-check flip emerges truthfully from the rules.
- **Choreographed cycle (for single-pass pipelines, payload/column transformations, or short fixed sequences):** Drive every actor, counter, status badge, and node reaction directly from normalized progress `p ∈ [0, 1]` plus `mode`.

```js
// Piecewise time-warp for multi-minute/bursty sims: slow-mo on bursts & kills, fast-forward across long waits
const SEGS = [[60, 170, 6], [170, 260, 16], [260, 770, 12], [770, 840, 14]]; // [simStart, simEnd, realSeconds]
const TOTAL = SEGS.reduce((a, s) => a + s[2], 0);
function warp(p) {
  let r = p * TOTAL;
  for (const [a, b, d] of SEGS) { if (r <= d) return { t: a + (b - a) * (r / d), speed: (b - a) / d }; r -= d; }
  const l = SEGS[SEGS.length - 1]; return { t: l[1], speed: (l[1] - l[0]) / l[2] };
}
function mkPath(pts) {
  const segs = []; let total = 0;
  for (let i = 0; i < pts.length - 1; i++) {
    const a = pts[i], b = pts[i + 1], len = Math.hypot(b[0] - a[0], b[1] - a[1]);
    segs.push({ a, b, len, start: total }); total += len;
  }
  return { segs, total };
}
function at(path, t) {
  const d = Math.max(0, Math.min(1, t)) * path.total;
  for (const s of path.segs) {
    if (d <= s.start + s.len) {
      const f = s.len ? (d - s.start) / s.len : 0;
      return [s.a[0] + (s.b[0] - s.a[0]) * f, s.a[1] + (s.b[1] - s.a[1]) * f];
    }
  }
  return path.segs[path.segs.length - 1].b;
}
```

- **Discrete-event signature features (what turns a good animation into a 10/10 simulation):**
  - **Pre-allocated reusable SVG token pool:** Create one `<g>` per simulated request once on load (`sims[m].R.map(mkTok)`) and toggle `display`, `transform`, and `.is-fail` inside `renderFrame`—zero per-frame DOM churn even with hundreds of actors.
  - **Full per-actor spatial lifecycle:** Each actor glides from its source into its exact FIFO queue slot (`qx(qi)`, showing `+N more waiting` beyond visible capacity), moves into its exact worker slot (which lights up, fills an inner progress bar, and counts live elapsed seconds inside the box), and either lifts out cleanly on completion or turns `--risk` and **flies back along the reverse path** on timeout/failure (returning `504` to users or failing ALB health checks).
  - **Piecewise time-warp readout:** Display live playback speed (`5× slow motion` / `42× fast`) alongside the simulated UTC/elapsed clock so readers feel both 10-minute holds and millisecond refills.
  - **In-diagram leader callout (`#co` + `.co-lead`):** Place a clean 2-line callout box in open stage space with a dashed leader path that dynamically points at whichever component is currently driving the phase (DB scan → listen queue → ALB → worker kill).
  - **Cross-figure synchronized playhead (`#playhead`):** When the page includes a companion real-data timeline/telemetry chart, slide a vertical dashed playhead across that chart in lockstep with the simulation clock `t`.
  - **Transparent calibration note:** State in 2–3 sentences right below the figure which inputs are measured from logs/data and which (e.g. `1 dot ≈ 8 requests`, arrival jitter) are illustrative.
- **Playback lifecycle:** Advance `p` while `playing && inView && !document.hidden` (`IntersectionObserver` at `threshold: 0.05`; clamp `dt = Math.min(64, now - lastNow)`).
- **Reduced motion & initial frame:** Under `prefers-reduced-motion: reduce`, start paused on an informative mid-incident frame (`unwarp(tKey)`); Play and the scrubber still work on click. Call `renderFrame(initialP)` synchronously before the first `requestAnimationFrame` tick (choosing a frame where moving actors sit clear of static labels), and check that the `0%` frame on the sheet looks complete rather than empty.
- **Smooth updates:** Move SVG actors via `transform="translate(x y)"` (never layout attributes), keep velocity even across connected segments (`mkPath`/`at`), and dirty-check DOM text writes (`if (node.textContent !== txt) node.textContent = txt`).

### 3. Layering, shades, and legibility

Paint in four strict layers so moving actors never obscure node labels:

1. **Ground & rails:** Blueprint grid, call-signature header, orthogonal tracks, and `<clipPath>` wire tunnels so moving blocks glide cleanly out of senders and into receivers.
2. **`.tok-under` (below nodes):** Moving actors and 2–3 trailing ghosts (`t - k * 0.028`, shrinking radius and opacity). Because opaque nodes paint above `.tok-under`, actors enter one box edge and emerge cleanly from the far side.
3. **Opaque domain shapes (`.sim-nodes`):** Shaded datastore cylinders, multi-lane queue racks filled with job tiles, numbered schema grids, worker slot banks with hold-time sweeps, lidded discard bins, and hatched padlocked gates.
4. **`.tok-over` (above nodes):** Impact sparks, `"REJECTED"` / `"504"` flashes, expanding landing rings, scan beams, and pop-in badges.

- **Detail lives in geometry, not tiny text:** Keep every SVG text label ≥ 14 units in the `viewBox` (≥ 12 px rendered) with an explicit `fill`; put dense numbers in the HTML readout, and encode visual density in tiles, column stripes, and cells.
- **Expanded stage shades (light + dark safe):** Derive extra shades once as CSS variables from kit tokens (e.g. `--risk-ink: color-mix(in oklch, var(--risk) 70%, var(--text))`, or paired light/dark vars named with `--accent`/`--risk`/`--ok` prefixes so the render captures dark mode too). Subtle token-driven gradients on cylinders or packet streaks are welcome; glow only what is moving or just landed.
- **Keep dimmed labels readable:** When dimming bypassed parts in After/Fixed mode, lower opacity only on `.dimmable` shape geometry—never on parent `<g>` text—so labels stay ≥ 4.5:1 contrast.

### 4. Craft: make the machine physical

**Mute test:** Watch one cycle with no captions. A reader should immediately tell *what* is moving, *what* is wasted or blocked, *where*, and *how much*. Plain dots on lines fail.

- **Actors are things.** Shape = kind (query pill, striped wide-row slab, payload crate holding its 106 cells, clock-sweeping worker job), size = amount, label = the real value (`KV3`, `"Health"`, `1.06922`, `GET generate`). Actors may change color as they cross a boundary.
- **Weight shows in motion.** Heavy work lumbers (`easeInOutSine`, slight stutter or bob/rock). Light work zips (`easeOutQuad`, staggered 100–150 ms, short trailing streak). Rejected work speeds in (`easeIn`), impacts, recoils on `sin(πu)`, and falls with `u²` while fading. Scale each mode's cycle length to the real measured ratio.
- **Every arrival has a consequence:** an expanding ring grows from the store, a bin lid tilts (`rotate(-9 * lid)`), a locked gate shakes and throws sparks, a target card glows on landing, a result badge pops with `backOut` overshoot (`0 enqueued`, `503 fast-fail`, `0.025 ms`).
- **Working nodes show work:** stroke heats up, an inner progress bar or slot timer fills over its phase window, and the node sheds "exhaust" drawn as the waste itself (`"#{col}="`, `{…}`, allocation sparks). A scan is a tailed beam lighting queue or matrix tiles one by one.
- **Narrate in three channels from `p`:** live HTML counters that tick and recolor (with sub-labels updating when totals settle), a phase status line (mirrored to the scrubber's `aria-valuetext`), and an in-stage ledger or timer. Add phase ticks under the scrubber to name the beats.
- **Pace in beats:** enter (~5%) → costly phase (screen time proportional to real cost) → impact → tally → **rest ≥ 10%** on the final state (empty time in the faster mode *is* the message). Overlap 2–3 actors with staggered starts while one leads; fade smoothly at path ends (`min(1, t/0.18, (1-t)/0.18)`).
- **Mode flips rebuild the machine:** bypassed parts stay as dashed ghosts with a struck name and a zero (`0 SELECTs · never queried`); node subtitles and the call-signature banner update to the new code; dropped mass peels away with pseudo-random staggered delays.
- **Dress the stage:** grid + corner marks, real call-signature header, domain props, and a legend whose swatches match the actual actor shapes.
- Useful helpers: `win(p, a, b)`, `easeIn` / `easeOut` / `easeInOut`, `backOut`, `mkPath` / `at`.

### 5. Interactive secondary displays (keep tables and cards short)

Long tables and multi-paragraph static cards get skipped by readers. Keep every secondary display tight, visual, or interactive—and if a secondary section explains another moving mechanism (e.g., retry backoff, merge locking, or cache eviction), give it its own focused `.ve-sim` instead of static cards:

- **Interactive code-step / fault-chain explorer:** Pair a `role="tablist"` of 3–4 clickable steps (arrow-key + Home/End nav) beside a `.ve-code` card with file header, line numbers, and highlighted `.ln-hi` / `.ln-del` / `.ln-add` fault or fix lines.
- **Interactive scenario / lifecycle simulator:** Clickable scenario/day buttons (`aria-pressed`) driving side-by-side `Inputs → Outcome` cards with a small animated connector and `<s>old</s> → new` value diffs.
- **Short visual status grids:** Keep static cards to 1–2 punchy lines plus a `.chip` or mini-meter (max ~6 cards in view; turn larger sets into a tabbed/filtered view or tuck overflow into `<details>`).
- **Short tables only:** Cap visible `.ve-table` blocks to ~5–6 scannable rows with 1 short line per cell (never two tables in adjacent sections); move exhaustive reference rows into `<details>`.
- **KPIs & benchmarks:** Reuse `<ve-bars>`, `data-count`, or scroll-triggered micro-bars on one shared scale, with status-colored `.kpi .val` when a KPI carries status.

## Stepper and scene player

Use `.ve-steps` only for purely static ordered walkthroughs where nothing flows continuously. Each step brings its parts forward with a one-line caption.

```
<figure class="ve-steps">  parts: data-s="N" (appears at step N) · paths with pathLength="1" draw in
  .ve-player → ol.ve-cap > li[data-n="1/5"] · button[data-go=-1] · button[data-play] · input[type=range] · button[data-go=1]
```

Steps = the number of `li`; `data-s` counts from 1. It opens on the last step, the complete picture; Play replays from step 1. One claim per scene; something visibly changes at every step. Steppers never autoplay.

## Replay: states and events

For a state machine, a workflow, or a reducer, each step is one event. The caption says what happened and why: `miss → fetch, because the TTL expired (cache.ts:48)`. The "because" is the guard or branch that fired: cite it, never invent it. Pick 6–12 events that carry one claim; show the other branch as a second stepper or small multiples. If the events come from a real run, say so in the figcaption.

A machine that lives in the user's code is not replayed by hand: its `<ve-flow>` model is walked, and the render writes the steps (`machines.md`).

`data-s` may list steps: a part appears at the first and lights on each; `0` draws it from the start. Draw the whole machine with `0` and let the run light its path. On a step, the edges that fired and the node's border light, and each token runs once. To light a route, give every edge on it the step and run one token along the joined `d`. The last step is the full picture.

```html
<path class="ve-e" data-s="0 3 5" d="M730 90H800"/>
<g class="ve-co q" data-s="0 3 5" transform="translate(765 68)"><circle r="11"/><text>3</text></g>
<circle class="ve-tok" data-s="6" r="5" style="offset-path: path('M910 150V295H650V150'); --dur: 2200ms"/>
<circle class="ve-tok" data-s="1" r="5" style="offset-path: path('M170 90H240'); --d: 130ms"/>
<g class="ve-at job" data-s="3 4" style="--d: 850ms"><rect x="217" y="72" width="26" height="26" rx="4"/><text x="230" y="85">J3</text></g>
<g class="ve-vals"><text class="sub" data-s="0" x="236" y="52">0 / 8</text><text class="sub" data-s="2" x="236" y="52">5 / 8</text></g>
```

- **Tokens** run under the nodes, entering each box and leaving from the far side; a token that lands in or leaves a slot goes after the nodes. `--dur` lengthens a run (900 ms default); `--d` delays it, so a burst is tokens about 150 ms apart.
- **Parts that come and go** (a queued job, a busy worker, the current state's ring) are `.ve-at` groups, shown only on the steps their `data-s` lists; a plain `data-s` part stays once it appears. Draw the empty slot underneath.
- **A changing value** (a count, a TTL, a state name) is one text per step at one spot inside `.ve-vals`, in step order.
- **A shared resource** (a worker pool, permits) is a dashed boundary (`.ve-bnd`) holding its slots (`rect.ve-slot`, `.is-on` when filled) and its count.
- **Kind labels:** `<text class="ve-kind">` above a node name: `fact`, `decision`, `state`, or `effect`. Number edges with `.ve-co.q` when captions refer to them.

## Live figure

Controls that recompute the picture, so the reader feels a setting: a TTL slider moves the hit rate, the dot split, and the headline. A policy toggle can show the bad rule giving a nicer, wrong number.

- One to three controls (`input[type=range]`, `button[aria-pressed]`), each changing something the reader cares about.
- One pure `model(settings)` feeds the figure, the numbers, and the sentence.
- Default to the real current value and mark it on the scale. Insert controls from JS and hide them in print, so print and no-JS show that state.
- Show the formula in the caption or a `<details>`; label a simplified model "illustrative". Model the concept; never copy production logic.

## 3D with three.js

Only when depth carries data: embeddings, physical or spatial layouts, stacks where height is a quantity, geometry. A graph of boxes and arrows is never 3D.

```html
<script type="importmap">{"imports":{"three":"https://cdn.jsdelivr.net/npm/three@0.186/build/three.module.js","three/addons/":"https://cdn.jsdelivr.net/npm/three@0.186/examples/jsm/"}}</script>
```

- Canvas in a `.frame` with a fixed aspect ratio, `role="img"`, an `aria-label`, a `Fig. N` caption, and a one-line text fallback with the key numbers.
- Colors from the page tokens via `getComputedStyle`; labels with `CSS2DRenderer`. One directional light plus ambient; no bloom, fog, or particles.
- `OrbitControls` with damping and zoom limits, plus "Reset view". Open on an angle that shows the answer; auto-rotate only until the first interaction, never under reduced motion.
- `setPixelRatio(Math.min(devicePixelRatio, 2))`, a `ResizeObserver`, and render only while visible.
