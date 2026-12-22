# INV-002 — Edition, timing and save contract

Date 2026-12-10. Tier: Host (static reading of the six retail cartridges;
no emulator run). Inputs: `local/inputs/` cartridges matched by SHA-256
in `tools/pack/rom_catalog.py`; `src/common/{boot_handoff.h,sat_bup.h}`;
the M2.2a routine manifest (`build/m22b/gate/sor2_manifest.json`, 2,232
USA routines). Tools: `tools.host_ref.m68k.aot_recomp.decode_insn` and
`tools.host_ref.m68k.listing` (instruction decode), and
`tools.pack.pack_sor2.address_map` (USA → JP/EU anchors, 64-byte step,
24-byte windows). Scratch scripts are not tracked. Nothing in `src/` was
changed (the contract's stopping rule).

Outcome: **Inconclusive** in the contract's terms. The technical facts are
settled, and the plan now waits on Colin's answers to Q-001 and Q-002
below.

## 1. How each cartridge reads the version register (`$A10001`)

Every absolute `$00A10001` operand in each cartridge was decoded. Bit 7
is 1 on an overseas console and 0 on a Japanese one. Bit 6 is 1 on a PAL
(50 Hz) console. **Confirmed** (Host).

| Cartridge | Region lock | Bit 7 tests (overseas / Japan) | Bit 6 tests (PAL) |
|---|---|---|---|
| SoR1 World (`dd44f120…`) | none (`$308` is the TMSS check: version & `$0F`, then `"SEGA"` to `$A14000`) | 6 (`$B4B0`, `$B610`, `$B62A`, `$B682`, `$C378`, `$CC40`) | 0; 2 of the copy in `$FFFF44` (below) |
| SoR2 USA (`4a314edb…`) | `$57A6`/`$57B0`: only an export NTSC console (`$80` in bits 7–6) passes; corrected 2026-12-10, see below | 29 | 4: `$7A0`, `$1612`, `$1928`, `$57A6` |
| SoR2 JP/EU (`edeb8a10…`) | `$57AA`/`$57B4`: Japan or export PAL passes, export NTSC (`$80`) is locked out; corrected 2026-12-10 | 30 (one more, at `$5950`) | 4: `$7A0`, `$1616`, `$192C`, `$57B4` |
| SoR3 USA (`c29f54a1…`) | `$89A`: version & `$C0` must be `$80` | 1 (`$2288`) | 10 |
| SoR3 Europe (`e9ab569b…`) | the same code, wanting `$C0` (bytes `$8A7`, `$8BF`) | 1 | 10 |
| Bare Knuckle III (`70d40c55…`) | `$6D0`: locks out version & `$C0` = `$80` | 0 | 10 |

What the SoR2 PAL bit does (USA addresses; JP/EU is the same code moved
by 4 bytes):

- `$7A0`, the VBlank handler: the sound driver runs twice every 5th
  frame, which keeps the music at the right tempo on 50 Hz. This is
  already native (`sor2_vblank_handler.c:170-175`).
- `$1612`: writes VDP register 1 = `$2C` (V30, a 240-line display).
- `$1928`: a busy-wait (`$6EE` loops) before the Z80 handshake.
- `$57A6`: the region lock. On the USA cartridge a PAL or Japanese console
  gets the "developed for use in North and South America" screen; on the
  JP/EU cartridge an export NTSC console gets "outside North and South
  America".

**Correction (2026-12-10, M2.3-region step 2, Host).** This record first
said SoR2 has no region lock. Running the reference showed the screens
above (USA cartridge on `ntsc-j`; JP/EU cartridge on `ntsc-u`), and the
JP/EU listing at `$57AA`–`$57BC` confirms it: bit 7 clear passes, bit 7
set passes only with bit 6 set. So `SOR2_EU` cannot use `$A0`: it needs
`$E0` (PAL, with SoR2's 50 Hz behaviour) or a native lock bypass; that
goes back to Colin.

SoR2 changes no gameplay speed on PAL, so a PAL Mega Drive plays it 1/6
slower. **Confirmed** (Host): the USA and JP/EU cartridges have no PAL
speed tables.

**SoR3 Europe is a different game build tuned for 50 Hz.** It differs
from SoR3 USA in 175 bytes:

- the header (name, checksum, region `E`);
- the region-lock value;
- in most of the other 52 differing runs, speed constants scaled by 6/5: `$4000` → `$4CCC`, `$3800` →
  `$4333`, `$3000` → `$3999`, `$C000` → `$B334`, and so on;
- some per-frame step tables (`$8409`, `$8727`, `$8A97`, `$8C3B`).

So SoR3 Europe played at 60 ticks/s runs 20% fast. **Confirmed** (Host:
byte diff); the mapping of each constant to an object speed is **Supported**.

The native ports set the version byte per edition. That byte must pass
the region locks above, and bit 6 must match the timing chosen:

| Edition | Cartridge | Version byte, 60 Hz | Version byte, 50 Hz | Note |
|---|---|---|---|---|
| `SOR1_USA` | SoR1 World | `$A0` | 60 Hz (PAL code: below) | |
| `SOR1_JP` | SoR1 World | `$20` | — | |
| `SOR2_USA` | SoR2 USA | `$A0` (today's `SOR2_SAT_VERSION`) | `$E0` | |
| `SOR2_JP` | SoR2 JP/EU | `$20` | `$60` | Japanese text and Kanji paths (`M2.3-region`) |
| `SOR2_EU` | SoR2 JP/EU | `$A0` with the native lock bypass (D-132, Colin 2026-12-10) | `$E0` | overseas paths of the JP/EU cartridge |
| `SOR3_USA` | SoR3 USA | `$A0` | — (the lock wants `$80`) | |
| `SOR3_JP` | Bare Knuckle III | `$20` | `$60` | |
| `SOR3_EU` | SoR3 Europe | — (the lock wants `$C0`) | `$E0` | tuned for 50 ticks/s |

**Correction (2026-12-22).** This table counts reads of the port. *SoR1* also stores
the byte at boot in `$FFFF44` (`$00035A`) and tests the copy: 22 times bit 7 and
twice bit 6, the PAL bit. `$007F8A` picks VDP register 1's pair for a 240-line
display (`$817C`/`$813C` for `$8174`/`$8134`); `$01A088` calls the sound driver
twice on every sixth VBlank, which keeps the music's tempo at 50 Hz. No game speed
is scaled.

## 2. SoR2 JP/EU code against USA

Each instruction of the 2,232 USA routines was compared with the JP/EU
cartridge at the address the anchor map gives. An instruction counts as
"moved only" when its opcode word matches and every differing operand is
an address that moved by that address's own shift (absolute long) or by
the difference of two shifts (PC-relative). **Confirmed** (Host).

| | Count |
|---|---|
| Instructions identical | 28,864 |
| Instructions that differ only by moved addresses | 1,567 |
| Instructions with a different opcode or operand | 38, in 5 routines |
| Routines identical / moved only / changed | 1,919 / 308 / 5 |

The code's shift from USA to JP/EU rises in four steps: +4 from `$7C0`,
+14 from `$59C0`, +20 from `$5A00` and +30 from `$8B00`. It falls back to
0 by `$25000`, the end of the code; data past that point has shifts of
its own. Each step is code inserted into one of three routines:

| USA routine | Inserted in JP/EU |
|---|---|
| `$00049A` (reset/VBlank vector path) | at `$7B6`: `sf $FFFCFF`, which clears the PAL frame count (+4 B) |
| `$00574C` | at `$5950`: another bit 7 test with its branch; the PAL and overseas tests at `$57A6`/`$57B0` swap order (+16 B) |
| `$008976` | at `$8AD4`: `move.w #0,d1; jsr $1A1C` (+10 B) |

The other two "changed" entries, `$009302` and `$0D08E0`, differ by one
word each. They are table entries the manifest reaches through pointers,
not code the game runs (**Supported**).

**What this means for `M2.3-region`.** This is the contract's "Failure"
case, but a small one: JP/EU code does move, so `CORE_JP.PAK` cannot be
the USA data at USA addresses. The native C needs no relocation, because
it carries no 68000 addresses for code. It needs:

1. the three insertions above, as edition branches in the lifted C;
2. JP/EU data read at its own addresses. `pack_sor2.map_ranges` already
   does this, and this anchor map confirms its shifts for the code area;
3. the 29 existing bit 7 paths taking their Japanese side for `SOR2_JP`.
   `sor2_intro_text.c` and `sor2_story_lines.c` still trap there
   (`sor2_outside_slice`).

## 3. ABI budget

| Structure | Today | Q-001 (A): split SoR2 Japan / Europe | Q-002 |
|---|---|---|---|
| `boot_handoff_t` (92 B, `reserved[6]`) | `edition_id`, `video_hz` | `edition_id` 7 = `SOR2_EU`; size unchanged | `video_hz` already there; size unchanged |
| `sat_save_t` (1,024 B, 19 blocks, `reserved[328]`) | 7 editions × (10 scores × 8 B + 8 stage bytes) = 616 B | +88 B (80 B scores + 8 B stage) from `reserved`, leaving 240 B; still 1,024 B | `video_hz` (global) already there; per-edition timing would take 8 B more |
| `MANIFEST.BIN` edition rows (8 B each) | 7 rows | 8 rows (+8 B) | none |
| `rom_catalog.EDITIONS` | 7 | 8 (`SOR2_EU`, id 7, JP/EU cartridge) | none |

Version 2 of `sat_save_t` would add `scores_ed7[10]` and
`highest_stage_ed7[8]` at the start of `reserved` and keep every version 1
offset. To migrate a version 1 save: copy it, zero the new fields, set
`version = 2`, and write a new CRC. Version 1 `ED_SOR2_JPEU` (3) records
become Japan's. **Confirmed** by arithmetic: 1,024 B and 92 B are both
unchanged.

## 4. The decisions for Colin

### Q-001: SoR2 Japan and Europe

The JP/EU cartridge is both games. With bit 7 = 0 it is *Bare Knuckle II*
(Japanese text and Kanji); with bit 7 = 1 it is the European *Streets of
Rage II*.

- **(A) Two editions**, `SOR2_JP` (3) and `SOR2_EU` (7), each with its
  own score table and stage unlocks. Costs 88 B of reserved save space and
  a version 2 save with the migration above.
- **(B) One `SOR2_JPEU` edition** with a language byte in
  `boot_handoff_t.reserved[0]`. Japan and Europe share scores and unlocks.
  No ABI change.

Recommendation: **(A)**. The two play as different presentations, the
master plan already names Japan and Europe separately, and the cost is
88 B that are already reserved.

### Q-002: what "50 Hz" means

Fact: on the Saturn the video standard is fixed by the console. VDP2's
`TVSTAT` PAL bit is read-only, and Yaul offers only
`vdp2_tvmd_tv_standard_get` (**Supported**: from Yaul's `tvmd.h`; not
tried on a console). So option (b) of the audit, "switch VDP2 into 50 Hz
PAL", cannot be offered on an NTSC Saturn. A PAL Saturn always runs at
50 Hz.

Options for an NTSC Saturn:

- **(a) 50 logic ticks/s over 60 Hz output.** One display frame in six
  repeats, a visible 10 Hz stutter in scrolling. The version byte gets
  bit 6, so SoR2's own music-tempo step runs. Streams are unaffected.
  SoR2's V30 240-line request has to be ignored (224 lines) or letterboxed.
- **(c) No toggle; the edition sets the pacing.** `SOR3_EU` runs at 50
  ticks/s because its speeds are tuned for that. Every other edition runs
  at 60, with SoR2 Europe as `$A0` (the European game at NTSC speed).
  Players who want SoR3 at 60 Hz pick `SOR3_USA`.
- **(d) A toggle as in (a), defaulting by edition:** 50 for `SOR3_EU`, 60
  for everything else.

Recommendation: **(d)**. The master plan's "60 Hz default for every EU
edition" would make SoR3 Europe 20% fast, so SoR3 Europe should default
to 50. The toggle still lets a player pick 60 for SoR2 EU, or 50 for
authenticity.

Still open after Q-002: what a PAL Saturn does with the USA and Japanese
editions (50 ticks/s, 1/6 slow, as a PAL Mega Drive would; or 60 ticks
over 50 Hz output by dropping frames). No task needs this before
`M2.3-user`.

## 5. What each answer unblocks

- Q-001 (A or B) fixes `edition_id` values, `sat_save_t` version 1 or 2,
  `MANIFEST.BIN` rows and the launcher's edition list. That unblocks
  `M1.2`, `M2.3-region` and `M2.3-user`.
- Q-002 fixes `video_hz` semantics, the version byte per edition (table
  in §1) and the frame pacer's job. That unblocks `M1.2`, `M2.3-user` and
  `M4.3-emulator`.

Not checked: any emulator or console run of a non-USA edition; the purpose
of SoR1's six bit 7 tests and SoR3's single one (not traced; SoR1 World
is the only SoR1 cartridge, so its bit 7 gives `SOR1_USA` / `SOR1_JP`);
the full list of SoR3 Europe constants by object.

## 6. Decisions (Colin, 2026-12-10)

- Q-001: **(A)**, two SoR2 editions, `SOR2_JP` (3) and `SOR2_EU` (7), each with its own scores and unlocks; `sat_save_t` version 2.
- Q-002: **(d)**, a 50/60 Hz logic-pacing toggle over 60 Hz output, defaulting to 50 for `SOR3_EU` and 60 for the rest.

The ABI changes (`sat_bup.h` version 2, `rom_catalog.EDITIONS`, `MANIFEST.BIN` rows, the version byte per edition from §1) land with `M2.3-user` / `M2.3-region`, not here.
