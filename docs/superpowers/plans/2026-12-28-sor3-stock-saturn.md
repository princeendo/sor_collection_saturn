# SoR3 on a stock Saturn — agent execution plan

**Planning only, 2026-12-28.** The [board](../../../TASKS.md) owns the pause and statuses. Resume implementation when Colin reopens it. This is a checklist inside the [M4.1 split](2026-12-26-m4.1-sor3-split.md) and subsequent milestones. It closes no review round. Read AGENTS.md, the [blueprint](../../sonic_jam_master_plan.md), the [execution cards](../../agent_execution_plan.md) and the [review gate](2026-12-22-m3-review-gate.md) first.

## Pick up the right work

Fetch the branches and compare their current records with these planning snapshots. Use separate worktrees and ignored build outputs. Preserve ongoing reviews, local files and the latest main's streaming recovery and loading screen changes. Resolve outdated card text when merging the reviewed layout.

| Branch at planning | Next action | Handoff |
| --- | --- | --- |
| [m41-budget at 3ce332e8](https://github.com/princeendo/sor_collection_saturn/blob/3ce332e872e16a34917fc954fde96d14aa31356f/research/m4.1e-sor3-budget.md) | Finish the tests below, then review round 28 | Merge first after review |
| [m41-packs at 295feda1](https://github.com/princeendo/sor_collection_saturn/blob/295feda17f691395b442153edee02e7236c58684/research/m4.1e-sor3-packs.md) | Rebuild from the accepted layout, run full disc and emulator checks, resume round 4 | Record final hashes and fit before disc integration |
| m41-songs at a8fbf842 | Resume round 2 and recheck the 34 streams | Follow the board's two-file replacement and archive verification at merge |
| m41-disc at e25a951c | Retain reviewed changes and rerun the final manifest check | Merge after packs |

Start with these read-only checks. The budget record on its branch specifies the commands, input versions and rerun order.

```sh
git status --short --branch
git fetch origin 'refs/heads/m41-*:refs/remotes/origin/m41-*'
git worktree list
git show origin/m41-budget:research/m4.1e-sor3-budget.md
git show origin/m41-packs:research/m4.1e-sor3-packs.md
```

## 1. Reproduce and challenge the budget before changing the runtime

- [x] **B1 — Host baseline.** Verify local cartridges against the inventory. Record commit IDs, SDK/compiler/linker versions, optimization flags, region, input hashes and output paths. Reproduce the budget JSON and layout on the branch with its documented tools through `./invenv.sh`. Diff against versioned outputs and explain every size change. Repeat all 22 routes with faults, end hashes and section coverage. Keep missing editions explicitly open.
- [ ] **B2 — Negative tests before round 28.** In disposable copies, independently disable graph propagation in `sor3_code.spread`, clear `MAYBE`, then omit the name tiles at `$23CCE2` from `listed`. Run the report against the same captures each time. Require each intended check to fail, restore the original and require a clean pass. Add the 5.7 TALKS case for `$10C` and `$10E`, excluding `$110` through `$116`. Record outcomes and unresolved ranges in the branch record. Review the resulting commit with the established reviewers.
- [ ] **B3 — SDK comparison.** Use the current Yaul build as control. Build the same SoR1/2 units, link scripts, scene inputs and diagnostics with each viable alternative. Change one variable per run. Compare stripped image bytes, map sections, work areas, stack and heap peaks, span lookup time, frame overruns, sprite drops, audio underruns and CD recovery. Include stage 3 dispatch and overlapping-span microtests. Separate compiler changes from SDK changes. Reject any configuration that breaks equivalence or the hardware invariants in AGENTS.md. Keep a versioned table in the budget record, including unsuccessful builds.
- [ ] **B4 — Reconcile the layouts.** Start with branch design D, one native SH-2 image, program tables in Low WRAM, lookup spans in High WRAM and two 214 KiB player slots. Colin approved the table placement and shorter SoR3 noise. Exact addresses and fallback choices still need verification. Account for loads rounded to sectors, staging, temporary overlap, stack, heap, both sound modes, and first load versus steady state. Reconcile the 160 KiB slots and 400 KiB gate still on main with the reviewed branch before changing any limit.

## 2. Check the specific failure cases

| Test | Required observation |
| --- | --- |
| 3.0 → 3.1 → 3.2, solo and co-op | Compare stage, section, score, player state and active objects against the project reference. Retain the shared handler across 3.0 and 3.1. Test continues, joins, weapons and character changes. |
| 2.2, worst branch case | Trace both load phases, prove setup transfers complete before reuse and log the peak before and after release. Reproduce or explain 827,392 of 847,872 Low WRAM bytes and 20,480 free with the largest pair. |
| 4.6 → 4.7 and all four branches | Trace the last use of every outgoing span, fence DMA, preserve live objects, invalidate or rebind pointers, then load incoming data. Verify audio prefetch and frame timing across the boundary. Exercise early ending and continuation. |
| Rare and shared content | Check 5.0 floors, doors, 5.3, missing 6.0/7.0 paths, Japan-only actors, names, all battle arenas, demos and endings. Keep unreachable or unproved cases distinct from replayed ones. Test late reads, disc faults and retries. |
| Lookup index | Sort equal starts longest first, remove contained spans and preserve partial overlaps. Compare indexed and exhaustive lookups including Shiva, enemy art, end addresses and multi-span transfers. Measure the branch estimate of 1,002 spans × 12 bytes plus the page index. |

### How to use the independent US pilot

The local toolkit's `study/stage/README.md` and `results/` describe an experiment on eb931c49 with nine US recordings. Its proposed sprite banks repurpose player slots. Its 4 KiB Low and 8,264 B projected High margins belong to that different model. Never combine them with D. Use these findings as regression cases even if the toolkit is unavailable.

- Recheck the 613-instruction group at `$03A30C`. The observed calls were `$03916A → $0395FC` in 3.0 and `$039232 → $039EB8` in 3.1 on five routes. Of 30 external sites, 22 ran only in stage 3, seven used shared dispatch and one was unseen. Test the `$0220F0` and `$02212A` paths, selectors `$40` and `$92`, and unseen `$017330`. Keep shared dispatch resident. Require static reachability, lifetime and negative tests before crediting any savings.
- The pilot compared 386 streams, opened 379 alternative SPAKs with the host C reader and simulated 140 ordered swaps over 34 sections. It did not test live pointers, CD timing or every roster. Its 4.6 → 4.7 swap released outgoing data before reading 243,712 bytes. Recheck those risks against D's actual files.
- Use the project reference for acceptance. The adjusted mdref run matched 280 initial play samples on selected fields, then diverged on score. Record the first mismatch before attributing differences to code. Cross-check with mdref only on supported inputs.

## 3. Close packs, link and validate in order

- [ ] **M4.1e-packs and disc.** Use the existing packer. Test all seven nonempty subsets of US, JP and EU with absent files genuinely unavailable. Compare each entry to native unpacker output or raw input. Test CRC and index corruption, all late-read files, 352 KiB sound bank accounting, the shorter noise including effect `$4A4`, and streamed/synthesized mode changes. Measure the whole collection against the 700 MiB limit and directory limits. Record pack manifests, per-phase residency and cold/warm emulator results. Run the existing review process and merge in the board's order.
- [ ] **M4.2 sizing and link.** After M4.1 closes, follow the gate in the `M4.2` card: speed before the bulk lift, size along with it. The first real release link comes in `M4.3-emulator`'s first slice. D's projected image and margin are in the budget record, section 6. Verify the actual map including all work areas, alignment, diagnostics and `__end <= 0x060F8000`. Preserve 32 KiB heap. A synthetic image can test loading only. Require real link and allocation evidence before declaring fit.
- [x] **Launcher integration.** (Done in Mednafen by [`M4.2a-image`](../../../research/m4.2a-image.md), 2026-12-31.) Prototype D's staging start at `0x00200000` with a maximum 847,872-byte window. Prove no live player data, launcher state, DMA, music buffer, handoff, stack or stub is overwritten. Keep the existing limits until the prototype passes. Update linker, build, manifest, handoff, switch code and tests together. Exercise exact limit and one byte over, truncated reads, wrong image, retries, cache coherency, return to shelf and repeated launches of all titles. Keep the smaller games protected.
- [ ] **M4.3 emulator then hardware.** Exercise every edition, first without a cartridge, then with 4 MiB caching. Verify both audio modes, pause, co-op, transitions, endings, saves and return to shelf. Use isolated, quiet Mednafen per AGENTS.md. Optional Chevoz runs can locate discrepancies. Record peak allocations, late frames, sprite drops, CD timings and audio continuity. Require the project's performance gates and Colin's physical console sign-off.

**Decision rule.** If the gate in the `M4.2` card finds a miss of size or speed, report the exact failing bank, phase, bytes or frame cost to Colin before continuing. Price the branch reserves in order, shorter diagnostic logs, per-edition executables, then screen overlays. A post-boot module is a separate fallback requiring its own approval and tests. Never relax a gate silently, count unverified savings or require a cartridge. Update TASKS.md, research_log.md and the relevant evidence and review ledger at each handoff.
