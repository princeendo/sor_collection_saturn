# Agent Operating Contract

Read [TASKS.md](TASKS.md) and the authoritative blueprint
[docs/sonic_jam_master_plan.md](docs/sonic_jam_master_plan.md) first for current
state, architecture, memory maps, and milestone gates. Read
`local_agent_guidance.md` if present. Preserve original input files and work
from separate output paths under `local/` or `build/`.

## Architectural Guardrails (True *Sonic Jam* Model)

- **Zero runtime 68000 emulation in Saturn builds:** Shipping Saturn binaries
  (`LAUNCHER.BIN`, `SOR1.BIN`, `SOR2.BIN`, `SOR3.BIN`) are standalone native
  SH-2 C executables. Never link `m68k.c`, `aot_recomp.py` output, `md_vdp.c`,
  or `md_bus.c` into Saturn targets, and never count virtual 68000 cycles,
  reconstruct unused `CCR` flags, or simulate Genesis VDP DMA stalls. Keep
  `mdrt` and Genesis Plus GX strictly under `tools/host_ref/` for host-side
  subroutine equivalence and side-by-side acceptance checks. One exception
  (Colin's decision, 2026-12-05): *SoR2* loses a logic tick after a long
  display-on stage graphics DMA in its VBlank handler (D-107). The native
  game reproduces that lost tick as a data rule on the DMA's word count and
  the display flag. It counts no cycles and does not time the DMA.
- **Stock 2 MiB Saturn baseline:** Every retail game and edition must boot and
  hold 60.0 fps on an unmodified 2 MiB Saturn via build-time `.PAK` stage/player
  packs. Support the 4 MiB Extended RAM cartridge strictly as an optional
  fast-cache upgrade, never as a hard requirement for retail games.
- **Zero added input/display latency:** Never add multi-frame output queues to
  hide slow frames. Deliver playable vertical slices (`M0`–`M5`) validated with
  two-player input paths and Dual-Mode Audio (`Streamed` gapless ADPCM +
  `Synthesized` toggle) rather than synthetic solo-bot scoreboards.
- **Preserve proven Saturn hardware invariants:** Always wrap BIOS SCU interrupt
  vectors with `scu_ihr_guard` (`MACH`/`MACL` save/restore), start the 68EC000
  sound CPU (`SNDOFF` → clear SCSP DSP → `SNDON` handshake) before enabling
  VBlank-out SMPC `INTBACK`, keep Slave SH-2 stopped (`SSHOFF`) in `Streamed`
  audio mode, and commit VDP1/VDP2 updates atomically across VBlank.

## Engineering & Repository Rules

- Debug one step at a time. Test one hypothesis per experiment where practical.
  Record exact inputs, tool versions, command, expected and observed results,
  and any remaining uncertainty.
- Use the evidence labels and verification tiers in the
  [research protocol](docs/research_protocol.md). Check each claim against the
  exact title, release, emulator, or Saturn configuration tested.
- Treat published references, public disassemblies (`gsaurus/sor-disassemblies`,
  `Dandaman955/Streets-of-Rage-1-Disassembly-Redux`, `RuiNelson`,
  `OriginalSwayze`), and sibling findings as read-only leads. Verify licenses,
  revalidate any adapted logic against the user's retail ROMs, and record
  provenance in [docs/references.md](docs/references.md). Keep sibling
  repositories read-only during this project's work.
- Start with stock emulators and an isolated project configuration. Add
  instrumentation when a specific verification needs it.
- Run Mednafen with speaker output muted whenever the user does not need
  to participate. Use the [quiet profile](docs/mednafen.md#unattended-runs)
  and pass `-sound.volume 0` on every unattended launch, including audio
  captures. Keep sound enabled and analyze the recording offline.
  A timing run that captures no audio may instead run with sound off and
  unthrottled (`FAST=1` in `tools/saturn/run_bench.sh`); several such runs
  may go at once.
- Use `./invenv.sh` for Python tooling. Keep ordinary tests independent of
  proprietary inputs, firmware, and emulator installation.
- Keep source media, BIOS files, extracted assets (`.PAK`, `.ADP`), local cover
  or manual scans, raw screenshots, captures, and generated playable builds out of
  version control. Curated, web-optimized showcase media (web-sized box covers,
  native Saturn screenshots, and compressed gameplay clips) under `site/media/`
  for the GitHub Pages showcase is tracked intentionally (keep raw high-res
  scans under `local/art/` untracked). Track non-sensitive metadata, clean-room
  assets, documented verification records, and synthetic fixtures.
- For private inputs consult ignored `local_agent_guidance.md` and the private
  remote_server_maintenance AGENTS.md. If unavailable, never guess access.
  Pull shared-local with rsync --ignore-existing and verify SHA256SUMS.
  Only refresh it from Colin's complete authoritative Mac inputs after changes,
  renewing and verifying sums. Never overwrite it with a partial checkout.
- Never copy anything to the homelab from outside its local network unless
  Colin explicitly overrides this for that copy (Colin, 2027-01-02). If only the
  public endpoint answers, you are outside: keep the files, record the copy as
  waiting and tell Colin.
- Follow the storage rules below. Remove an agent worktree and its branch
  once its work is on main and no unmerged or local work remains.
- Visual explanations are local HTML files only. Use the vendored
  [visual-explainer skill](.claude/skills/visual-explainer/SKILL.md): write
  `build/explainers/<name>.src.html` and render it with
  `node .claude/skills/visual-explainer/kit/render.mjs <name>.src.html --open`
  (`bun` also runs it). A page may load fonts and libraries from a CDN. Never
  publish a page to Claude artifacts, Plannotator, or any other hosted service.
  Make a page when Colin asks for one, not after each milestone.
- Update [TASKS.md](TASKS.md) and [research_log.md](research_log.md) after
  substantial work. Put confirmed findings in [docs/discoveries.md](docs/discoveries.md)
  and unresolved questions in [docs/known_unknowns.md](docs/known_unknowns.md).
- Commit and push each completed task. Commit and push intermediate checkpoints
  when they capture useful, verified progress.

## Storage review is part of done

Review significant leftovers at session start, after each experiment or substantial
task, after producing builds, captures, video or other large outputs, when a build
or release is superseded, and at closeout. Clean as you go. Standing authority
covers private archival and removal of unnecessary generated files and verified
duplicates here and on the homelab without routine confirmation. Ask only about
genuinely unclear ownership, value, dependencies or recovery.

1. Inventory with `git status --short --ignored`, `git worktree list` and
   `du -sk build/* local/*` where present. Check producers, running jobs,
   consumers, logs, sign-off records and site links before deciding.
   Run `./invenv.sh python -m tools.storage_review` for a read-only build
   summary and SHA-256 candidates. It skips nested repositories and mounts.
   A match alone does not establish redundancy.
2. Keep current and known-good comparisons, active packs, host references,
   frequent inputs and tools. Preserve originals, ROMs, BIOS, saves, user work,
   independent backups, releases, distribution sets, referenced files, tracked
   showcase media and anything uncertain. Keep small evidence, final screens,
   logs, console photos/videos and staged build/hardware-* card images.
3. Archive valuable superseded builds, costly inactive inputs and significant
   captures or unique diagnostics under the private project root by UTC date
   and purpose. Use a new directory, relative manifest, SHA256SUMS and restore
   notes. Verify destination bytes against local sums and check archive members
   against sources before removing local copies. Keep private details out of Git.
4. After recording results remove obsolete reproducible build scratch (including
   build/<program>.XXXXXX), caches, spent traces, intermediate packs and redundant
   emulator recordings without research or presentation value. Never infer
   disposability from age, name, size or ignore status.
5. Remove redundant copies automatically only after fresh size and SHA-256
   matches on both sides. Compare complete directory inventories including hidden
   entries, relative paths, types and link targets. Resolve mounts and Nextcloud
   aliases on the backing host and check device/inode identities. Skip aliases,
   hard links and required copies within kits. Recheck before removal and retain
   an accessible verified copy plus required backups.
6. Prefer recoverable deletion. Never empty Trash, rewrite history, touch other
   projects or change shared services. On outage or failed verification preserve
   affected files and report it. Follow private maintenance health checks, run
   relevant project checks and record significant actions, totals and recovery
   in TASKS.md and research_log.md before committing and pushing.
