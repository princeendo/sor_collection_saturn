# EXP-0039 — How Mednafen and Ymir time the SH-2 cache

Host track H4, 2026-11-26. A source-reading study. No emulator ran, and
nothing was built or downloaded.

## Question

On the console, the master SH-2 takes 1.4–1.7 times as long per frame as
stock Mednafen 1.32.1 predicts
([EXP-0034, "Result: `SOR1-PROF` on the console"](../EXP-0034/README.md#result-sor1-prof-on-the-console)).
Large code that runs once per frame is 1.6–1.7 times slower. Small hot
routines are 1.2–1.3 times slower. The suspicion is that Mednafen's default
timing does not charge for instruction cache misses.

For Mednafen 1.32.1 and for the Ymir core in Emir 0.4.0, this record
answers four questions:

1. How is an instruction fetch timed, for a cached and a cache-through
   address?
2. Are instruction cache misses modelled, and under what condition?
3. How are data read misses and stores timed for High WRAM, Low WRAM and
   the B-bus?
4. Are the CCR bits for instruction and data replacement disable (ID, OD)
   and two-way mode (TW) honoured?

## Evidence and limits

- **Evidence:** all findings are **Supported** at most. They come from
  reading source. No run confirms them yet.
- **Tier:** none of the protocol's run tiers applies. One observation comes
  from an existing Mednafen log (EXP-0034); it is marked as such.
- Cycle figures are SH-2 clock cycles as the source counts them. Bus
  arbitration with the slave SH-2, SCU DMA and refresh adds to them in ways
  this record does not follow.

## Sources read

### Mednafen 1.32.1

- Repository: [libretro-mirrors/mednafen-git](https://github.com/libretro-mirrors/mednafen-git),
  GPL-2.0, described as an untouched mirror of Mednafen releases.
- Revision: `f0ee9d595db68ad5247ba5ac6a8367fdced9c3fc` (2024-07-03). It
  merges commit `abd5d335af13e4b29b0ce05e1bb205f34b971f47`, titled
  "Mednafen 1.32.1 - April 5, 2024".
- [`configure.ac` line 9](https://github.com/libretro-mirrors/mednafen-git/blob/f0ee9d595db68ad5247ba5ac6a8367fdced9c3fc/configure.ac#L9)
  sets `MEDNAFEN_VERSION='1.32.1'`, and the `ChangeLog` begins with
  `-- 1.32.1: --`.
- **Unknown:** whether this tree is byte-identical to the official
  `mednafen-1.32.1.tar.xz`, or to the source of the Homebrew bottle the
  project runs. The tarball was not downloaded.

Links below use the prefix
`https://github.com/libretro-mirrors/mednafen-git/blob/f0ee9d595db68ad5247ba5ac6a8367fdced9c3fc/`,
shortened to **M:**.

### Ymir in Emir 0.4.0

- [EXP-0015](../EXP-0015/README.md) identifies the core as Emir 0.4.0 and
  cites [warmenhoven/Emir](https://github.com/warmenhoven/Emir) at
  `8174cbbeea4070654841cdd4604361b3eee8fdd1`. Emir is a GitHub fork of
  [ymir-emu/Ymir](https://github.com/ymir-emu/Ymir), GPL-3.0.
- That commit is the tip of Emir's `libretro` branch (committed
  2026-10-08). [`CMakeLists.txt` line 2](https://github.com/warmenhoven/Emir/blob/8174cbbeea4070654841cdd4604361b3eee8fdd1/CMakeLists.txt#L2)
  sets `project(Ymir VERSION 0.4.0)`.
  [`libretro.cpp` lines 1160–1161](https://github.com/warmenhoven/Emir/blob/8174cbbeea4070654841cdd4604361b3eee8fdd1/apps/ymir-libretro/src/libretro.cpp#L1160-L1161)
  report the name "Emir" and that version.
- Its merge base with upstream Ymir is
  `9a237ea6642912ae0833f691809aa47dc27f908d` (2026-10-06). Emir's own
  changes touch the libretro app, media loaders, and the byte order of
  array storage in `bus.hpp`. They do not touch SH-2 timing, the cache, or
  the access-cycle table (GitHub compare of the two commits).
- The `libretro-dev` branch (`ea96d6910415d1de44ce7552ec9b5128a8380c0f`)
  differs from `libretro` in no SH-2, bus, Saturn system or CMake file.
- **Unknown:** which commit the buildbot binary was built from. The
  `libretro` tip predates the binary's Last-Modified date
  (2026-11-25), so it is the likely source. This is **Supported**, not
  confirmed.

Links below use the prefix
`https://github.com/warmenhoven/Emir/blob/8174cbbeea4070654841cdd4604361b3eee8fdd1/`,
shortened to **Y:**.

## Mednafen 1.32.1

### Cache modes and how one is chosen

- There are three modes: `DATA_CB` (data only, with a high-level bypass),
  `DATA` (data only) and `FULL`
  ([M: `src/ss/db.h` L28–36](https://github.com/libretro-mirrors/mednafen-git/blob/f0ee9d595db68ad5247ba5ac6a8367fdced9c3fc/src/ss/db.h#L28-L36)).
- For a CD, `LoadCD()` starts from `DATA` and lets the game database
  change it
  ([M: `src/ss/ss.cpp` L1811–1849](https://github.com/libretro-mirrors/mednafen-git/blob/f0ee9d595db68ad5247ba5ac6a8367fdced9c3fc/src/ss/ss.cpp#L1811-L1849)).
- The database is the `cemdb` table. It matches the disc's product ID and,
  where an entry gives them, its name and area strings
  ([M: `src/ss/db.cpp` L233–372](https://github.com/libretro-mirrors/mednafen-git/blob/f0ee9d595db68ad5247ba5ac6a8367fdced9c3fc/src/ss/db.cpp#L233-L372),
  lookup at [L376–431](https://github.com/libretro-mirrors/mednafen-git/blob/f0ee9d595db68ad5247ba5ac6a8367fdced9c3fc/src/ss/db.cpp#L376-L431)).
  ST-V and cart-ROM boots always use `FULL`
  ([M: `src/ss/ss.cpp` L1680, L1719](https://github.com/libretro-mirrors/mednafen-git/blob/f0ee9d595db68ad5247ba5ac6a8367fdced9c3fc/src/ss/ss.cpp#L1680)).
- The documentation says the default is data only. It says full cache
  emulation is not global "primarily due to the large increase in host CPU
  usage"
  ([M: `Documentation/ss.html` L262–268](https://github.com/libretro-mirrors/mednafen-git/blob/f0ee9d595db68ad5247ba5ac6a8367fdced9c3fc/Documentation/ss.html#L262-L268)).
- A setting overrides the database: `ss.dbg_cem`, with values `auto`
  (default), `data_cb`, `data` and `full`
  ([M: `src/ss/ss.cpp` L2411–2420, L2508](https://github.com/libretro-mirrors/mednafen-git/blob/f0ee9d595db68ad5247ba5ac6a8367fdced9c3fc/src/ss/ss.cpp#L2411-L2420);
  read at [L1258–1268](https://github.com/libretro-mirrors/mednafen-git/blob/f0ee9d595db68ad5247ba5ac6a8367fdced9c3fc/src/ss/ss.cpp#L1258-L1268)).
  - It is flagged `MDFNSF_SUPPRESS_DOC | MDFNSF_NONPERSISTENT`. It is
    absent from the documentation and is not saved to `mednafen.cfg`
    ([M: `src/settings.cpp` L513](https://github.com/libretro-mirrors/mednafen-git/blob/f0ee9d595db68ad5247ba5ac6a8367fdced9c3fc/src/settings.cpp#L513)).
  - It is not inside `#ifdef MDFN_ENABLE_DEV_BUILD`; only `ss.dbg_mask` is
    ([M: `src/ss/ss.cpp` L2502–2509](https://github.com/libretro-mirrors/mednafen-git/blob/f0ee9d595db68ad5247ba5ac6a8367fdced9c3fc/src/ss/ss.cpp#L2502-L2509)).
  - Every registered setting becomes a `-name value` command-line option
    ([M: `src/drivers/main.cpp` L857–872](https://github.com/libretro-mirrors/mednafen-git/blob/f0ee9d595db68ad5247ba5ac6a8367fdced9c3fc/src/drivers/main.cpp#L857-L872);
    [M: `Documentation/mednafen.html` L271–277](https://github.com/libretro-mirrors/mednafen-git/blob/f0ee9d595db68ad5247ba5ac6a8367fdced9c3fc/Documentation/mednafen.html#L271-L277)).
- `InitCommon()` prints the mode chosen, sets `NeedEmuICache` for `FULL`,
  and calls `CPU[c].Init(EmulateICache, CacheBypassHack)` for both CPUs
  ([M: `src/ss/ss.cpp` L1291–1312, L1355–1359](https://github.com/libretro-mirrors/mednafen-git/blob/f0ee9d595db68ad5247ba5ac6a8367fdced9c3fc/src/ss/ss.cpp#L1355-L1359)).
  The frame loop picks `RunLoop<true>` or `RunLoop<false>` from
  `NeedEmuICache`
  ([M: `src/ss/ss.cpp` L876–888](https://github.com/libretro-mirrors/mednafen-git/blob/f0ee9d595db68ad5247ba5ac6a8367fdced9c3fc/src/ss/ss.cpp#L876-L888)).
- **Observed, existing log.** The `SOR1-PROF` run in EXP-0034
  (`local/mdrt/exp34/raw/prof.V3P8XY/mednafen.log`, untracked) printed
  `SGID: T-99901G`, `SGNAME: STREETS OF RAGE ROUTE BENCHMARK` and
  `CPU Cache Emulation Mode: Data only`.
  - `T-99901G` is also the ID of "Real Bout Garou Densetsu Demo (Japan)",
    which `cemdb` sets to `FULL`. That entry also requires the name
    `REAL BOUT`, so the port's image does not match it
    ([M: `src/ss/db.cpp` L326](https://github.com/libretro-mirrors/mednafen-git/blob/f0ee9d595db68ad5247ba5ac6a8367fdced9c3fc/src/ss/db.cpp#L326)).

### 1. Instruction fetch

**Default (`DATA`) mode:**

- `FetchIF()` reads the next instruction straight from host memory through
  `SH7095_FastMap`. It does not look in the cache and does not use the bus.
  It waits for any outstanding memory access (`MA_until`) and adds one
  cycle
  ([M: `src/ss/sh7095.inc` L3139–3165](https://github.com/libretro-mirrors/mednafen-git/blob/f0ee9d595db68ad5247ba5ac6a8367fdced9c3fc/src/ss/sh7095.inc#L3139-L3165)).
  Branch refills use the same path
  ([L3167–3191](https://github.com/libretro-mirrors/mednafen-git/blob/f0ee9d595db68ad5247ba5ac6a8367fdced9c3fc/src/ss/sh7095.inc#L3167-L3191)).
- So every fetch costs one cycle. This holds for a cached address
  (`0x0xxxxxxx`) and a cache-through address (`0x2xxxxxxx`) alike, in High
  WRAM, Low WRAM or anywhere else.
- Code never enters the cache. It cannot evict data lines.

**`FULL` mode:**

- `FetchIF()` calls `MemReadInstr()` for each 32-bit pair of instructions,
  through the `MRFPI` function table
  ([M: `src/ss/sh7095.inc` L3144–3153, L3393](https://github.com/libretro-mirrors/mednafen-git/blob/f0ee9d595db68ad5247ba5ac6a8367fdced9c3fc/src/ss/sh7095.inc#L3144-L3153)).
- Cached address, cache enabled: the `MemRead` macro looks up the line
  ([L2585–2713](https://github.com/libretro-mirrors/mednafen-git/blob/f0ee9d595db68ad5247ba5ac6a8367fdced9c3fc/src/ss/sh7095.inc#L2585-L2713)).
  - On a hit there is no added cost beyond the fetch cycle.
  - On a miss it fills the 16-byte line with four 32-bit bus reads. The
    first is a normal read; the other three pass `BurstHax = true`
    (L2634–2642). The CPU then waits for the whole fill:
    `timestamp = SH7095_mem_timestamp` (L2645–2646).
- Cache-through address, or cache disabled: one 32-bit bus read per pair of
  instructions, and the CPU waits for it (L2662–2676). A kludge
  (`UCRead_IF_Kludge`) trims one cycle after some branches
  (L3247–3254, L3275–3282).
- The fill's cost is the bus cost in the next section.

### 2. Are instruction cache misses modelled?

- **Only in `FULL` mode.** The default `DATA` mode has no instruction cache
  and charges no fetch misses.
- `FULL` is chosen by the `cemdb` database for listed games, always for
  ST-V, or by `-ss.dbg_cem full`. There is no build option involved.
- The function tables are chosen in `RecalcMRWFP_0()` and
  `RecalcMRWFP_1_7()` from the `EIC_Setting` (full) and `CBH_Setting`
  (bypass) flags, and the CCR CE bit
  ([M: `src/ss/sh7095.inc` L117–175, L177–227, L255–260](https://github.com/libretro-mirrors/mednafen-git/blob/f0ee9d595db68ad5247ba5ac6a8367fdced9c3fc/src/ss/sh7095.inc#L117-L175)).
- In `FULL` mode, the master runs the slave up to its own time before each
  bus access (`CHECK_EXIT_RESUME`, L2778, L3403). The file's notes say the
  SCU DMA ExtHalt kludge "doesn't work totally as intended" in this mode
  (L57–59).

### 3. Data reads and stores

The data cache is modelled in **every** mode whenever CCR.CE is set:
data reads go through the same `MemRead` lookup with `CacheEnabled = true`
([M: `src/ss/sh7095.inc` L120–127](https://github.com/libretro-mirrors/mednafen-git/blob/f0ee9d595db68ad5247ba5ac6a8367fdced9c3fc/src/ss/sh7095.inc#L120-L127)).

- A data read sets `MA_until`, the time the access ends. The CPU stalls on
  it at the next memory access or 32-bit-aligned fetch (L2600–2603, L3155).
- A data read hit adds nothing beyond that.
- A data read miss fills the line exactly as an instruction miss does, and
  sets `MA_until` to the fill's end (L2643–2644).
- In `DATA_CB` mode only, a read from writable RAM returns the RAM's value,
  not the cached copy, but still costs the fill (L2654–2658).

Bus costs, in `BSC_BusRead()`, `BSC_BusWrite()` and `ExtBusRead/Write_INLINE()`
([M: `src/ss/sh7095.inc` L2157–2373](https://github.com/libretro-mirrors/mednafen-git/blob/f0ee9d595db68ad5247ba5ac6a8367fdced9c3fc/src/ss/sh7095.inc#L2157-L2373))
and the region handlers in `ss.cpp`
([M: `src/ss/ss.cpp` L186–377](https://github.com/libretro-mirrors/mednafen-git/blob/f0ee9d595db68ad5247ba5ac6a8367fdced9c3fc/src/ss/ss.cpp#L186-L377))
and `scu.inc`
([M: `src/ss/scu.inc` L818–1007, L1185–1276](https://github.com/libretro-mirrors/mednafen-git/blob/f0ee9d595db68ad5247ba5ac6a8367fdced9c3fc/src/ss/scu.inc#L818-L1007)):

| Region | Read (uncached, or the first word of a fill) | Rest of a 16-byte fill | Store |
| --- | --- | --- | --- |
| High WRAM (CS3, SDRAM) | +7 after the previous SDRAM access finishes (`sdram_finish_time`) | +0 per burst word | +2, and the SDRAM is busy 2 more |
| Low WRAM (CS0, 16-bit) | +7 per 16-bit half; 14 for 32 bits | +14 per 32-bit word (burst is not honoured on CS0) | +7 per 16-bit half |
| B-bus, VDP2 | +20 per 16-bit half | Not normally cached | +2; next B-bus access waits 3 more |
| B-bus, VDP1 VRAM/registers | +14 per 16-bit half | Not normally cached | +2; next B-bus access waits 9 more |
| B-bus, SCSP | +24 per 16-bit half | Not normally cached | +2; next B-bus access waits 17 more |

- So a line fill costs about 7 cycles from High WRAM and about 56 from Low
  WRAM. A cache-through 32-bit read costs 7 and 14.
- A read after a write, or a read on a different chip select than the last
  access, can add 1 cycle (`BSC_BusRead`/`BSC_BusWrite`, L2163, L2242).
- 32-bit B-bus reads and writes are two 16-bit accesses. For the second
  half of a 32-bit write, the extra wait is smaller (`SH32`, scu.inc
  L873, L925, L973).
- Stores are write-through. A store updates a cached line only if it hits;
  it never allocates one (`Cache_WriteUpdate`, sh7095.inc L2516–2529;
  `MemWrite` L2715–2776).
- A store does not stall the CPU for its own bus write. It moves the CPU's
  next memory access past the end of the previous store's bus write
  (`MA_until` from `write_finish_timestamp`, L2739). Back-to-back stores
  therefore wait for each other.
- The slave SH-2 pays 1–2 extra cycles per bus access (`SlavePenalty`,
  L2320–2340, L2357–2370).

### 4. CCR ID, OD and TW

**Supported: honoured.** `SetCCR()` sets the replacement masks
([M: `src/ss/sh7095.inc` L2824–2851](https://github.com/libretro-mirrors/mednafen-git/blob/f0ee9d595db68ad5247ba5ac6a8367fdced9c3fc/src/ss/sh7095.inc#L2824-L2851)).

- OD and ID force the way index to −1 on a data or instruction miss. The
  read then goes to the bus without filling a line (L2624–2627).
- TW masks the LRU so that only ways 2 and 3 are replaced
  (`LRU_Replace_Tab`, L2451–2457). Ways 0 and 1 stay usable as on-chip RAM
  through the data array area (regions 4 and 6, L2700–2706).
- CP purges all lines. A CCR write also reselects the CE-dependent function
  tables.
- In the default `DATA` mode, ID has no effect, because fetches never use
  the cache.

## Ymir (Emir 0.4.0)

### Option and libretro exposure

- The core configuration has one switch, `system.emulateSH2Cache`, default
  `false`
  ([Y: `libs/ymir-core/include/ymir/core/configuration.hpp` L60–65](https://github.com/warmenhoven/Emir/blob/8174cbbeea4070654841cdd4604361b3eee8fdd1/libs/ymir-core/include/ymir/core/configuration.hpp#L60-L65)).
- The libretro core exposes it as the option `ymir_sh2_cache`, "SH-2 Cache
  Emulation", values `disabled` (default) and `enabled`
  ([Y: `apps/ymir-libretro/src/libretro.cpp` L69–82](https://github.com/warmenhoven/Emir/blob/8174cbbeea4070654841cdd4604361b3eee8fdd1/apps/ymir-libretro/src/libretro.cpp#L69-L82),
  applied at [L529](https://github.com/warmenhoven/Emir/blob/8174cbbeea4070654841cdd4604361b3eee8fdd1/apps/ymir-libretro/src/libretro.cpp#L529)).
  EXP-0015's frontend set it to enabled.
- The game database can force the cache on (`ForceSH2Cache`) or select 1-cycle
  bus timing for everything (`FastBusTimings`)
  ([Y: `libs/ymir-core/src/ymir/sys/saturn.cpp` L849–853](https://github.com/warmenhoven/Emir/blob/8174cbbeea4070654841cdd4604361b3eee8fdd1/libs/ymir-core/src/ymir/sys/saturn.cpp#L849-L853),
  [L800–808](https://github.com/warmenhoven/Emir/blob/8174cbbeea4070654841cdd4604361b3eee8fdd1/libs/ymir-core/src/ymir/sys/saturn.cpp#L800-L808)).
- The database matches on product code alone. `T-99901G`, the port's ID,
  has the flag `Cart_DRAM8Mbit` only. It sets neither timing flag
  ([Y: `libs/ymir-core/src/ymir/db/game_db.cpp` L36, L121–129](https://github.com/warmenhoven/Emir/blob/8174cbbeea4070654841cdd4604361b3eee8fdd1/libs/ymir-core/src/ymir/db/game_db.cpp#L36)).
  With the libretro cartridge option on `auto`, it would get a 1 MB DRAM
  cartridge; `none` removes it
  ([Y: `libretro.cpp` L763–775](https://github.com/warmenhoven/Emir/blob/8174cbbeea4070654841cdd4604361b3eee8fdd1/apps/ymir-libretro/src/libretro.cpp#L763-L775)).

### 1. Instruction fetch

- `InterpretNext()` fetches with `FetchInstruction()`, which reads a 32-bit
  pair through `MemRead<uint32, instrFetch = true>`
  ([Y: `libs/ymir-core/src/ymir/hw/sh2/sh2.cpp` L2198–2233, L862–875](https://github.com/warmenhoven/Emir/blob/8174cbbeea4070654841cdd4604361b3eee8fdd1/libs/ymir-core/src/ymir/hw/sh2/sh2.cpp#L2198-L2233)).
- **The fetch adds no cycles, in either mode.** An instruction's time is
  the constant or `AccessCycles()` value its handler returns, for example
  `NOP` returns 1, `BT` taken returns 3
  ([Y: `sh2.cpp` L2606–2611, L4452–4465](https://github.com/warmenhoven/Emir/blob/8174cbbeea4070654841cdd4604361b3eee8fdd1/libs/ymir-core/src/ymir/hw/sh2/sh2.cpp#L2606-L2611)).
  Nothing charges the fetch address. A source comment says the pipeline is
  not emulated (L2227).
- With the cache on, fetches from a cached address do look up the line and
  fill it on a miss (`MemRead`, L636–757). The fill changes cache contents,
  so code evicts data lines. It costs no time.
- A cache-through fetch also costs nothing.

### 2. Are instruction cache misses modelled?

- **Their effect on cache contents, yes, when `ymir_sh2_cache` is
  enabled. Their time, no, in either setting.**
- There is no option to charge fetch time.

### 3. Data reads and stores

`AccessCycles()` gives the cost of each data access
([Y: `sh2.cpp` L955–988](https://github.com/warmenhoven/Emir/blob/8174cbbeea4070654841cdd4604361b3eee8fdd1/libs/ymir-core/src/ymir/hw/sh2/sh2.cpp#L955-L988)):

- Cached address, cache off: always 1 cycle, read or write. The comment
  reads "assume cache hits on all accesses to cached area".
- Cached address, cache on, read hit: 1 cycle.
- Cached address, cache on, read miss: one bus access of the read's size.
  A comment says "TODO: stall bus for 4 accesses". The 16-byte fill is
  not charged.
- Cached address, cache on, write: the bus write cost.
- Cache-through: the bus cost.

The bus cost table, `ConfigureAccessCycles(false)`
([Y: `libs/ymir-core/src/ymir/sys/saturn.cpp` L700–758](https://github.com/warmenhoven/Emir/blob/8174cbbeea4070654841cdd4604361b3eee8fdd1/libs/ymir-core/src/ymir/sys/saturn.cpp#L700-L758);
set by `Bus::SetAccessCycles`, [Y: `libs/ymir-core/include/ymir/sys/bus.hpp` L388–420](https://github.com/warmenhoven/Emir/blob/8174cbbeea4070654841cdd4604361b3eee8fdd1/libs/ymir-core/include/ymir/sys/bus.hpp#L388-L420)):

| Region | Read 8/16/32 | Write 8/16/32 |
| --- | --- | --- |
| High WRAM | 2 / 2 / 2 | 2 / 2 / 2 |
| Low WRAM | 2 / 2 / 4 | 2 / 2 / 4 |
| VDP2 | 20 / 20 / 20 | 2 / 2 / 2 |
| VDP1 VRAM, framebuffer | 22 / 22 / 22 | 2 / 2 / 2 |
| VDP1 registers | 14 / 14 / 14 | 2 / 2 / 2 |
| SCSP | 40 / 40 / 40 | 2 / 2 / 2 |

- Stores are write-through and update a line only on a hit (`MemWrite`,
  L759–860). There is no write buffer or busy-time model.
- The same file keeps a commented-out slower table that "pass[es]
  misctest, but [is] too slow in practice" (L735–756). It gives 8 cycles
  for High WRAM and 16 for a 32-bit Low WRAM access. That is a lead on the
  console's real costs, not a measurement in this project.

### 4. CCR ID, OD and TW

**Supported: honoured when the cache is on.** `WriteCCR()` sets the same
kind of masks as Mednafen
([Y: `libs/ymir-core/include/ymir/hw/sh2/sh2_cache.hpp` L298–309](https://github.com/warmenhoven/Emir/blob/8174cbbeea4070654841cdd4604361b3eee8fdd1/libs/ymir-core/include/ymir/hw/sh2/sh2_cache.hpp#L298-L309)).
OD and ID give an invalid way, so the miss reads the bus without a fill.
TW limits replacement to ways 2 and 3 (`kCacheLRUWaySelect`, L143–153;
`SelectWay`, L179–196).

## Predictions

These are **Hypotheses**. The ratios are console time over Mednafen's
default (`DATA`) time, as in EXP-0034.

| Emulator setup | Large once-per-frame code (console 1.6–1.7×) | Small hot routines (console 1.2–1.3×) |
| --- | --- | --- |
| Mednafen, default `DATA` | No: it is the baseline (1.0×) | No: 1.0× |
| Mednafen, `-ss.dbg_cem full` | Should move toward it. Magnitude Unknown. | Should move a little. Magnitude Unknown. |
| Ymir, cache disabled | No. Likely faster than Mednafen. | No |
| Ymir, cache enabled | No. Small rise at most. | No |

- **Mednafen `FULL`.**
  - The port's code is in High WRAM ([saturn-build](../../../docs/saturn-build.md)).
    A fetch miss there costs about 7 cycles per 16-byte line, or about
    1 cycle per 8 instructions, plus up to 1 cycle of stall.
    736 KiB of code cannot stay in a 4 KiB cache, so long code runs miss
    on most lines.
  - Code lines now evict data lines. The port's CPU and VDP state and the
    cartridge image are in Low WRAM, where Mednafen charges about 56
    cycles to refill a line. This is the second mechanism EXP-0034 could
    not separate, and `FULL` models both.
  - Small hot routines that stay in the cache pay little for their own
    code. They still lose data lines to the large code between calls.
  - Whether the result reaches 1.6–1.7× and 1.2–1.3× is Unknown. It
    depends on hit rates and on whether Mednafen's 7-cycle High WRAM fill
    matches the console.
- **Ymir.** It never charges fetch time. With the cache on, a data miss
  costs one 2-cycle (High WRAM) or 2–4-cycle (Low WRAM) access, not a
  line. EXP-0015 already measured Emir running faster than Mednafen (3
  refreshes per guest frame against 4). Neither setting should reproduce
  the console's penalty.

## Recipe: Mednafen 1.32.1 with full cache emulation

This is the most promising candidate. It needs a setting only: no source
change, build or download.

1. Use the installed `/opt/homebrew/bin/mednafen` (1.32.1, as in
   [EXP-0001](../EXP-0001/README.md)) and the quiet profile
   ([docs/mednafen.md](../../../docs/mednafen.md#unattended-runs)).
2. Add `-ss.dbg_cem full` to the launch. For a single run of the existing
   bench, this is the `run_bench.sh` command with the one extra option,
   from the repository root, with `build_dir` set to the `SOR1-PROF` build
   folder and `run` to a fresh copy of the quiet profile made as the
   script does:

   ```sh
   MEDNAFEN_HOME="$run" /opt/homebrew/bin/mednafen \
       -force_module ss -sound 1 -sound.volume 0 \
       -ss.region_autodetect 0 -ss.region_default na \
       -ss.dbg_cem full \
       -video.glvsync 0 -video.blit_timesync 0 \
       -qtrecord "$run/capture.mov" "$build_dir/satiator/saturn-sor1-bench.cue" \
       > "$run/mednafen.log" 2>&1
   ```

   `tools/saturn/run_bench.sh` takes no extra options today. Running the
   command by hand, or giving the script a way to pass options, is a
   choice for the coordinating session.
3. Check `mednafen.log` for `CPU Cache Emulation Mode: Full`. This
   confirms the setting took effect.
4. The bench is timed in wall-clock seconds. The documentation warns of a
   large rise in host CPU use in this mode. If Mednafen falls below full
   speed, fewer guest frames run in the same seconds. Check that the final
   frame shows the complete report; raise `SECONDS` if not.
5. Compare the combat-window slots with the console column of EXP-0034.
   Repeat the run once to check it is stable.

The setting is not persistent, so it does not change the quiet profile's
`mednafen.cfg`. Leave the database route (renaming the image to match a
`FULL` entry) alone: it would also change the cartridge and region lookups.

No Ymir recipe is given. Charging fetch time there would need a source
change in `InterpretNext()` or `MemRead()`, and its line-fill and bus
costs would still be lower than Mednafen's.

## Unknown

- Byte identity of the mirror with the official 1.32.1 tarball and the
  Homebrew build.
- The exact Emir commit of the buildbot binary.
- Whether Mednafen's High WRAM burst cost (7 cycles for 16 bytes) and Low
  WRAM cost (7 per 16-bit access) match the console.
- How much of the console's extra time is code fetch and how much is data
  eviction. A `FULL` run gives one more data point, not the split.
- Upstream Ymir after the merge base (196 commits), and Emir's
  `feat/sh2-pipeline` branch, were not read.
