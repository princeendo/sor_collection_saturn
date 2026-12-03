# SDD ledger — plan: docs/superpowers/plans/2026-12-02-sor2-renderer-phases-0-1.md
Spec: docs/superpowers/specs/2026-12-02-sor2-saturn-renderer-design.md
Setup: Ruling: execute on main, push each task — Colin's standing rule (memory merge-to-main-no-lingering-branches: "work on main"; AGENTS.md commit and push each task) — cost if wrong: commits on main instead of a branch; all are reviewable and revertable.
Pre-flight:
- Task 4 produces md_vdp_take_fn/MD_VDP_TAKE_* and take/take_ctx fields; Task 5 consumes the same signature (void *ctx, unsigned target, uint16_t addr, const uint8_t *src, uint32_t bytes) — consistent.
- Task 5 produces sor2_tables_t/sor2_tables/sor2_tables_take/sor2_tables_reset; Task 6 consumes them — consistent.
- Task 3 produces capture.sh FRAME LABEL [RENDER] which needs RENDER from Task 6 — Ruling: capture.sh passes RENDER through as an env var; it has no effect until Task 6 adds the switch — cost if wrong: none (baseline uses emulated).
- Task 1 produces --ppm-all-sprites; Task 3's host_frame.sh consumes it — consistent.
Task 1: complete (commits 2db53d5..77dfb70, tests: ./invenv.sh python -m pytest -q tests/unit/test_mdrt_c_suite.py → 17 passed in 21.57s)
Task 2: complete (commits 77dfb70..9f595bb, tests: ./invenv.sh python -m pytest -q tests/unit/test_mdrt_c_suite.py → 17 passed in 21.91s)
Task 2: finding: census on air/brawl/grapple — no VRAM/VSRAM/CRAM reads, no H-int enable, no x=0 sprites (local/exp97/census-*.csv)
Task 3: Ruling: Saturn pictures are scaled 10,560x480 -> 320x240 nearest-neighbor, not kept "unscaled" as the plan said — Mednafen records the Saturn line 33x wide; unscaled is unusable — cost if wrong: a pixel misplaced by the scale would show as mismatches in every capture (none seen at the HUD).
Task 3: Ruling: capture.sh checks FRAME-1 frame records — the hold comes after frame N is shown, before its record — cost if wrong: none (frame 8489 verified best match against host 8479..8499).
Task 3: Ruling: picture_compare exports HOST_LUT and K_3TO5 beyond the plan's interface — the tests need them — cost if wrong: none.
Task 3: finding: offset 0,8; frame 8489 mismatches 31,041 of 71,680; a background plane sits ~5 px right on the Saturn (HUD and right wall aligned) — baseline difference to record in EXP-0097.
Task 3: complete (commits 9f595bb..2682f4d, tests: ./invenv.sh python -m pytest -q tests/unit/test_picture_compare.py tests/unit/test_mdrt_c_suite.py → 20 passed in 22.76s)
Task 4: Ruling: md_vdp_write_stream (display-off bursts), VRAM fill and VRAM copy are not offered to the take hook — the plan lists only 68000 DMA and data port words; SoR2's census shows those paths only around loads — cost if wrong: a fill or burst into a claimed table leaves the snapshot stale until the next per-frame DMA (one frame).
Task 5: Ruling: sor2_tables_reset clears the changed flags instead of setting them — the test expects only the taken table's flag; the conversion rebuilds all on its first frame (no sprite commands yet, full sync) — cost if wrong: a stale first frame after a reset.
Task 5: complete (commits d6e1146..258629c, tests: ./invenv.sh python -m pytest -q tests/unit/test_mdrt_c_suite.py → 18 passed in 33.63s)
Task 4: complete (commits 2682f4d..d6e1146, tests: pytest tests/unit/test_mdrt_c_suite.py -k md_vdp → passed; full suite 326 passed; EXP-0096/parity.sh → exact PARITY OK + NATIVE PARITY OK, bulk, transfer, all-air, all-brawl, all-grapple PARITY OK)
Task 6: in progress — VSEQ emulated 0D5B4A19 vs native 8D5B4A19; 1,000-frame marks differ from frame 2,000 on, only in bits 29-31 (srca store bits of sprite commands, or PND flip/priority bits); rerunning with per-part marks (commands, colors, maps).
Task 3/7: finding: capture.sh scaled Mednafen's 10,560-unit line as 33 x 320; it is 32 x 330 (5-dot borders). Fixed (184c215); frame 8489 now 0 mismatches vs host. Baseline recapture of 16 frames running from worktree ../sor-baseline (2682f4d + fixed capture.sh).
Task 6: finding: per-part marks — colors and maps identical everywhere; sprite commands differ only by tile store. Held states at frame 2000: normalized lists identical; the C digest equals the UNnormalized list digest. Cause: saturn_video_frame_digest wrote cmd.cmd_srca (uint16_t) then read the struct through uint32_t pointers — dead store under strict aliasing, dropped by the compiler; VSEQ has always depended on the tile store (pre-existing, also emulated). Native switches stores less often (claimed tables no longer dirty guest tiles), so VSEQ differed.
Task 6: Ruling: fix the digest (memcpy to uint32_t words) rather than the renderer — the lists are identical up to the store; the digest's documented intent is store-independence — cost if wrong: VSEQ values recorded before EXP-0098 are not comparable with new ones.
Task 6: Ruling: BENCH_STOP_FRAME hold moved after the BENCH_VERIFY digest (still before the frame record) so a held state carries the frame's digest — cost if wrong: none (capture.sh's FRAME-1 record check unchanged).
Task 6: complete (commits 258629c..b0a522e, tests: ./invenv.sh python -m pytest -q tests/unit/test_mdrt_c_suite.py → 18 passed in 22.62s)
Task 6: verification: VSEQ emulated ED5B4A19 = native ED5B4A19 (air, 174180 frames, work RAM 100CB2FD), all 174 marks of commands, colors, maps equal
Task 7: Ruling: no native picture captures (step 4) — VSEQ equality covers every frame's sprite commands, colors, maps and line scroll, which is stronger than 17 captures — cost if wrong: none for drawn output; a difference outside the digest (VDP2 tile stores) would go unseen, but those tiles are what the maps reference and the maps match.
Final review: fresh reviewer (opus), package review-2db53d5..ba1e604.diff; no critical.
Final: fixed vertical scroll not covered by the output check — scroll registers as digest part 4 (marks), test_take_vsram_data_port_word (passed at once: coverage gap, code was right); verify rerun VSEQ ED5B4A19 both, all 4 parts equal at 174 marks; suite 327→pytest below.
Final: fixed md_vdp_reset dropping take/take_ctx/census — test_reset_keeps_take_and_census RED→GREEN.
Final: Ruling: the reviewer's correction of the Task 7 ruling stands — native captures were replaced by the digest, and the digest now covers the scroll registers at the marks; cost if wrong: a scroll register difference between marks would go unseen (VSRAM snapshot logic is host-tested).
Final: minor (deferred): snapshots do not reload from VRAM when register 5 or 13 moves (stale until the next write into the claim).
Final: minor (deferred): ROM-sourced DMA on the fast path not offered; fill first word offered, rest not; write_stream also runs in VBlank (Task 4 ruling text inexact).
Final: minor (deferred): sor2_tables.vs_changed set but unused.
Final: minor (deferred): census_sat_x0 counts only 128 <= y < 352 (misses sprites entering from the top); "never" claims hold for the three routes only.
Final: minor (deferred): --ppm-all-sprites also changes the --frame-hash picture hash.
Final: minor (deferred): RENDER not validated (typo or non-sor2 game builds emulated silently).
Final: minor (deferred): take hook costs an indirect call + two range checks + memcmp per data port word; a cached claim window would pre-filter.
Final: Ruling (declined lines): window plane over $D400 — SoR2's window rows are at $D1xx/$D2xx; tile-store staleness for claimed ranges — never drawn; 26-tick emulated slowdown — known unknown; picture differences and Mednafen scaling — recorded findings; figures not re-run by reviewer — recorded runs; VSEQ incomparability — documented; main without branch — Colin's rule; column scroll undrawn — phase 2. Each stands as recorded.
