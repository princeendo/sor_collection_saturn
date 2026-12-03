# SoR2 Saturn-native renderer — design

2026-12-02. Status: approved by Colin (2026-12-02).

## Why

After EXP-0096 the SoR2 port runs the whole `air` bot route at over 99% of
game speed in Mednafen (full cache), with 5.2 hitches a minute in play. The
average frame uses 2,478 of the 3,507 ticks a refresh allows. What remains
is crowded fights: in the worst (stage word `$0004`, section `$0008`, the
"sway fight"), a 70-second stretch averages about 3,500 ticks a frame. A
pacing model (EXP-0095) puts full speed at roughly 12% less time per frame,
less if the saving lands in the crowded frames.

Weeks of per-percent tuning got here. In a crowded frame about a quarter of
the time (video conversion 13.3%, bus and VDP emulation 12.2%; EXP-0096) is
spent pretending to be a Genesis video chip. The port emulates the Genesis
VDP's memory, its DMA and its tile formats, then converts that emulated
state into Saturn VDP1/VDP2 form every frame, finding what changed by
scanning. The Saturn's own video chips sit mostly idle. Colin chose
(2026-12-02) to stop emulating the video side for SoR2 and feed the
Saturn's chips directly, keeping the game logic and its verification. The
old path stays reachable: tag `emulated-video-final` (commit `8eac956`).

## What we know about SoR2's video output (EXP-0096, host log)

In an ordinary frame of the sway fight the game sends the VDP four DMAs,
all from fixed work RAM tables, from its vertical blank code:

| Table | Work RAM | Size | Genesis destination |
| --- | --- | ---: | --- |
| Sprite attribute table | `$FFEC80` | 640 B (80 × 8) | VRAM `$D400` |
| Line scroll | `$FFE7B0` | 1,024 B | VRAM `$D800` |
| Column scroll | `$FFEBB0` | 80 B | VSRAM |
| Palette | `$FFEC00` | 128 B (64 colors) | CRAM |

Less often:

- Character tile streams: DMAs from ROM (`$08xxxx–$09xxxx`, about 1.3 KB
  each) to VRAM `$3000` (also `$3A00`, `$AA00`), about one every 7 frames.
- HUD map writes through the data port: about 14 a frame at `$D1xx`, more
  at `$D2xx`, 64-word bursts at `$FF00`/`$FF80`.
- Bulk loads between scenes (decompression kernels, `$FFA900` DMAs), and
  plane map updates when the camera scrolls (other stages).

Where the 68000 code does it: the vertical blank interrupt handler
(`$00049A` to its register restore at `$0007C2`) does the sprite table DMA
inline (`$000680`), the object tile streams, the `$FFA900` DMA and the
`$FF00`/`$FF80` bursts; the line and column scroll DMAs are in a subroutine
(column scroll near `$000980`, line scroll ending at `$000B30`); the
palette DMA is already a native (`sor2_00191c.c`). After the sprite DMA
the game clears the first long of `$FFEC80`, so the table must be taken at
the DMA's moment.

Today, per frame, the port runs those DMAs through the emulated VDP
(`md_vdp.c`: copy with change detection, sprite table cache sync; the DMA's
time and the 68000's halt in `md_bus.c`, `md_dma_update`), then in
`saturn_video_present` (`saturn/port/saturn_video.c`) converts colors,
uploads changed tiles to VDP1 and VDP2 memory, syncs plane maps from a
shadow of guest VRAM, picks line scroll or uniform scroll, and builds the
VDP1 command list from the sprite table cache, with double-buffered stores
committed at VBlank.

## Goals

- The `air` route in Mednafen 1.32.1 full cache at full speed in play: no
  lost refreshes outside load stalls, by EXP-0091's scoreboard (target
  ≤ 0.5 hitches a minute), and the other two whole-game routes no worse.
- The game logic unchanged in behaviour, exactly: the same 68000 time for
  every transfer, so the bot routes, host preps, parity, replays and the
  work RAM checks every 60 frames all stay valid, and the scoreboard stays
  comparable with EXP-0091 to EXP-0096.
- The picture right: Saturn output matches a host-rendered Genesis frame at
  chosen checkpoints, pixel for pixel after color depth conversion, apart
  from a written list of accepted differences.
- Each step measured on the scoreboard and recorded as an experiment, as
  now.

## Non-goals

- SoR1 and SoR3. The renderer is SoR2's; the shared runtime changes only
  behind SoR2's build switch. What generalizes is decided later.
- Sound. The sound driver natives and the SCSP path stay as they are.
- Making transfers cheaper for the 68000. They keep their Genesis time;
  the saving is SH-2 work.
- The second SH-2, until the renderer is measured (below).
- Console runs: none until Mednafen shows full speed across the game
  (standing rule).

## Anti-goals (failure even if it is faster)

- The game plays differently from the original: any change in 68000 time
  or work RAM. The work RAM checks against the host are the guard.
- Visible picture errors players would notice: wrong priority between
  sprites and planes, wrong palettes, missing HUD, torn scroll.
- Losing the ability to compare against the emulated path while the
  renderer is unproven.

## Approaches (decided)

1. **Read the game's own tables.** The game keeps writing its tables and
   making its transfers as now. The renderer takes the transfers' contents
   and writes Saturn VDP1 commands, VDP2 scroll tables and colors directly,
   and converts tile streams once when they arrive. Work RAM still matches
   the original's, so every existing check applies.
2. **Natives emit Saturn output directly.** The sprite builder and scroll
   routines write Saturn formats instead of Genesis ones. Cheapest per
   frame; but work RAM no longer matches the original's, which breaks the
   checks, and game logic and rendering get tangled.
3. **Start with 1; move a producer to 2 only where a profile shows the
   table-reading step still costs real time.**

Colin chose 3. This design builds approach 1; any move to approach 2 is a
later, measured decision per producer, with its own verification story.

## Design

### The transfer boundary: inside the emulated VDP, timing untouched

The handover happens where the emulated VDP starts a DMA or takes a data
port write, not in the game code. The 68000 code (interpreted, translated
or native) runs exactly as now and writes the same VDP registers; the
emulated VDP keeps its register file and all of its timing: the DMA's
length, the 68000's halt, FIFO waits, the status bits the game can read.
What changes, in SoR2's Saturn build only, is where the bytes go.

When a 68000-to-VRAM/CRAM/VSRAM DMA starts (`vdp_run_dma_68k`) or a data
port write lands, and its destination is one of the renderer's ranges, the
emulated VDP calls the renderer with the source bytes instead of copying
them into its own memory:

- `rnd_sprite_table(const uint8_t *src, uint32_t bytes)` — destination the
  sprite table (register 5's base, here `$D400`).
- `rnd_line_scroll(const uint8_t *src, uint32_t bytes)` — the line scroll
  table (register 13, here `$D800`).
- `rnd_column_scroll(const uint8_t *src, uint32_t bytes)` — VSRAM.
- `rnd_palette(const uint8_t *src, uint32_t first, uint32_t count)` — CRAM.
- `rnd_tiles(uint32_t vram_dest, const uint8_t *src, uint32_t bytes)` —
  tile pattern ranges (sprite characters and plane tiles).
- `rnd_map_words(uint32_t vram_dest, const uint16_t *words, uint32_t n)` —
  plane and window name tables (the HUD and map updates).

Anything the renderer does not claim (an unrecognized destination, VRAM
fills and copies, reads of VRAM back by the game) goes through the
emulated VDP as today. The host runtime is not changed: it keeps the full
emulated VDP and stays the reference for pictures and work RAM.

Why here and not in natives: the sprite table DMA is inline in the
interrupt handler, and natives can take over only at call targets today;
a native interrupt handler would need new interpreter, translator and
replay harness support. At the VDP boundary nothing about the game's
execution changes, so no new game-logic verification is needed. Moving the
vertical blank code to natives stays possible later (approach 2 for that
producer) if a profile shows the register writes still cost real time.

### The renderer (Saturn)

One module, `saturn/port/sor2_render.c`, replaces `saturn_video_present`'s
per-frame conversion for SoR2:

- **Sprites.** From a snapshot of the sprite table taken in
  `rnd_sprite_table`: walk the link order, emit VDP1 normal-sprite
  commands (today's `build_vdp1_sprites` logic, including EXP-0094's
  head-word table), with characters already in VDP1 memory in converted
  form. No sprite table cache sync, no guest VRAM reads.
- **Characters.** `rnd_tiles` writes converted characters into VDP1 memory
  (sprite ranges) or VDP2 character memory (plane ranges) when they
  arrive, double-buffered as the VDP1 stores are now. No per-frame dirty
  scanning.
- **Scroll.** Line and column scroll snapshots go straight into the VDP2
  line scroll table copy not shown, or into the scroll registers when
  uniform, committed at VBlank as today.
- **Palette.** The snapshot converts to Saturn CRAM at VBlank.
- **Planes and HUD.** `rnd_map_words` writes Saturn pattern name words for
  the changed entries, queued for VBlank as today. Plane layout comes from
  the emulated register file (set at scene start; rare).

The VBlank commit, double-buffered VDP1 character stores and map copies,
and display-off handling stay as they are.

### What the emulated VDP still does on the Saturn

Registers and all timing, always. Memory traffic the renderer does not
claim yet, during the transition. The goal of the last phase is that no
per-frame memory traffic goes through the emulated VDP's memory; whether
line-by-line stepping can go depends on phase 0's interrupt check, since
the halt timing must stay exact.

### Picture checks (new)

A picture comparison tool: the host renders the Genesis frame at chosen
frames of a route (PPM, `md_render.c`), the Saturn image is captured in
Mednafen at the same guest frames (autosave resume, `EXP-0083/step.sh`;
no whole-route captures), and the tool compares them after mapping 3-bit
Genesis channels to the Saturn's 5-bit ones (`k_3to5` in
`saturn_video.c`). Output: pixel mismatch count and a diff image per
checkpoint. Checkpoints: one frame in each stage area of the `air` route
plus the sway fight's crowded stretch, about 30 frames. Before the
renderer, the same tool measures today's emulated path, so known
differences are listed up front.

Sprite limits (Colin, 2026-12-02: "Show every sprite"): the Genesis shows
at most 20 sprites on a line and drops the rest, and a sprite at x = 0
masks lower ones on its lines; the host renderer (`md_render.c`) does
both, today's Saturn conversion neither. The renderer shows every sprite:
the line limit is an accepted difference, and the comparison tool renders
the host frame without it (an option of the host renderer) so the rest
still compares exactly. The x = 0 masking is reproduced only if phase 0
finds SoR2 using it on purpose.

Accepted differences: Claude adds each to a list in the experiment that
finds it, with its diff image; Colin reviews the list in each phase's
report.

Known differences at the start (EXP-0097, emulated path, 17 checkpoints of
`air`): 11 match pixel for pixel. Not drawn by the conversion today, so
not accepted but to be fixed by the renderer: the sway fight's band
scrolled by 2-cell columns (VSRAM per column; 96,000, 97,500, 99,000), the
floor strip in `0004/000C` (118,784), and one region each in `0004/000E`
(127,586) and `0004/0010` (135,953), not yet explained. Comparison page:
https://claude.ai/artifact/MuSTT9Ss77eH19aD2ygRWr (private).

### Phases

Each phase is an experiment: measured on the scoreboard, pictures checked,
work RAM checks and parity green, committed.

0. **Harness.** The picture comparison tool and checkpoints; baseline of
   the emulated path. Count, on the three routes, whether SoR2 ever enables
   horizontal interrupts (register 0 bit 4), whether it reads VRAM, VSRAM
   or CRAM back or reads sprite overflow/collision status bits (each
   decides whether that state must stay emulated), and whether it places
   sprites at x = 0 to mask others.
1. **The four per-frame tables.** The emulated VDP hands sprite table,
   line scroll, column scroll and palette DMAs to the renderer; today's
   conversion takes them from the snapshots instead of guest VRAM.
   Expected: most of `vdp_start_dma`, `vdp_sync_sat_range` and the
   change-detecting copies, about 5–8% of a crowded frame.
2. **Renderer module.** Sprites, scroll and palette in `sor2_render.c`;
   column scroll drawn; `RENDER=native` the default (EXP-0099). Characters
   on arrival moved to phase 3: since phase 1 the tile uploads are only
   the ROM streams and scene loads (under 0.65% of a crowded frame), and
   they share their source (the guest VRAM) with the maps.
3. **HUD, plane maps, characters and scene loads** through
   `rnd_map_words` and `rnd_tiles`; plane A on NBG0 alone with
   per-character priority, as plane B (its high-priority cells get line
   scroll, EXP-0099).
4. **Per-frame memory emulation off.** Measure all three routes.
5. **Decide the rest from a profile:** approach 2 for a producer (the
   vertical blank code as natives, the sprite builder writing VDP1
   commands), the second SH-2 (it must take a job worth more than the
   11–13% it costs the master, D-073/D-075), or neither.

### Keeping history

- Tag `emulated-video-final` marks the last state drawn through the
  emulated VDP. Experiments, tools and discoveries stay.
- Until phase 4, the emulated path stays buildable beside the renderer
  (`RENDER=emulated|native`, default `native` once phase 2 passes its
  picture checks), so every phase compares both on the same route. After
  phase 4 the switch goes; the tag keeps the path.

## Constraints

- High WRAM is tight (translated hot code, natives, the renderer); Low
  WRAM holds cold translated code to `0x002F9800` of `0x00300000`
  (EXP-0096); VDP1 memory holds two 64 KiB character stores.
- The 4 MiB RAM cartridge holds the 2 MiB game image at `0x02400000`; the
  upper 2 MiB is unused.
- The shared runtime (`src/mdrt`) serves SoR1 and SoR3 builds too: the
  renderer's hooks are compiled in only for SoR2's Saturn build.
- Mednafen runs muted (`-sound.volume 0`), build folders and captures
  deleted after recording, sibling repositories read-only.

## Calls made in review (Claude's, for Colin to check)

- Transfers keep exactly their Genesis 68000 time (the reviewer showed that
  dropping the halt would change how the fixed bot routes play out, and
  invalidate every baseline).
- The handover is inside the emulated VDP, not in natives for the
  interrupt handler (no new interpreter, translator or harness work; game
  execution unchanged).
- Phase 0 checks VRAM read-back and status bits before any state leaves
  the emulated VDP.

## Left to the builder

- The converted character format and VDP1/VDP2 memory allocation.
- How the renderer claims ranges from the VDP registers (sprite table and
  scroll bases, name tables) and what happens when the game moves them.
- Picture checkpoint choice and the capture script.
