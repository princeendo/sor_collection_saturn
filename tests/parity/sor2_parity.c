/*
 * Host parity of lifted SoR2 routines against the original 68000 code
 * (M2.2b; master plan §5.2 item 4). Host only: links the 68000 interpreter
 * as the reference, never the Saturn build.
 *
 * Usage: sor2_parity ROM CORE_US.PAK CAPTURES [--sweep OFFSET FROM TO [--step N]] [--poke OFFSET DELTA]... [--set8|--or8 OFFSET VALUE]... [--setreg Dn|An VALUE]... [--max N]
 *
 * CAPTURES is a file of replay_state_t records (tools/host_ref/mdrt/
 * replay_capture.c): the CPU state and work RAM at the entry of one call to
 * a routine on a route. Each record is replayed twice:
 *   reference  the cartridge's routine on the interpreter, from entry to the
 *              return to its caller (replay_reference)
 *   candidate  the lifted C function on g_wram, called with what its 68000
 *              callers pass (the adapters in tests/parity/sor2/, one file
 *              an entry), reading cartridge data from
 *              CORE_US.PAK through sor2_data()
 * and must give the same work RAM (all of it but the reference's own stack
 * below the entry A7, dead after the return) and the same bus writes
 * outside work RAM (none so far: no lifted routine here writes a device),
 * with no read outside CORE_US.PAK's index. Registers, condition codes and
 * cycles are not compared: the lifted code has none (rule 1); callers read
 * none of them (each adapter says why).
 *
 * A routine that returns values its callers read (a flag in a data
 * register) has them compared with the reference's registers at the return
 * as well (its adapter).
 *
 * --sweep replays each capture once per DELTA in FROM..TO (decimal) with
 * DELTA added to the word at the object (the entry's object register, A5
 * or A2) + OFFSET (hex) in the captured work RAM, or at OFFSET itself when
 * it is a work RAM address ($FF0000 and up), so paths the route seldom takes (a sprite exactly on a culling
 * edge) are compared too; --step N takes every Nth delta (256 changes only
 * the word's high byte). --poke OFFSET DELTA (up to 32 pokes, --set8 and --or8 included) adds a fixed DELTA to
 * another object word first, so two conditions can hold at once; --set8 and
 * --or8 OFFSET VALUE (hex) set or OR an object byte first. --setreg Dn|An
 * VALUE (hex, up to 8) sets a register the caller passes, for a value the
 * route never passes. --max uses only the first N captures, --spread N
 * (SoR1) at most N taken evenly across the file.
 * --through-waits (a spec's @through-waits) runs both sides past each
 * frame wait (sor2_wait_vblank) to the routine's return, as if VBlank did
 * nothing but end the wait, and compares the number of waits too.
 * --device-reads (a spec's @device-reads) answers device reads with the
 * replay's synthetic values, the same for the candidate's sor2_dev_read,
 * so pad, version and bus reads replay; the reads are compared in order
 * with the writes. --export-console (a spec's @export-console) gives the
 * version register's synthetic reads bit 7 set, an export console as the
 * US build answers, for routines whose Japanese-console path is outside
 * the slice.
 * --interrupt (a spec's @interrupt): the entry is an interrupt handler,
 * entered with SR and the return address above A7, ending in RTE.
 * --dead FROM TO (a spec's @dead FROM TO, work RAM addresses $FFxxxx, both
 * ends included) leaves those bytes out of the compare: bytes nothing reads
 * (the area flow's saved D6/D7/A6 at $FFFC32-$FFFC39, D-121). At most four.
 * --as ENTRY (a spec's @capture-at): the captures were taken at another
 * routine's entry (a sibling state handler with the same object in A2 and
 * the same caller); each is replayed from ENTRY instead, on both sides,
 * for a handler no route runs (M2.2c-coverage). Sweeps then set the state
 * the handler expects.
 * --allow-unreplayable (a spec's @unreplayable) passes a run whose
 * captures the reference cannot replay are skipped, when the rest pass and
 * are at least half.
 *
 * Prints one line per failing capture (the first five) and a summary;
 * exits 0 only when every capture passes.
 */
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "replay.h"
#include "sat_pak.h"
#include "sor2_parity_entry.h"

/* replay_run.c: called at each wait a --through-waits replay passes (declared
 * here, not in replay.h, which is part of the capture cache's key). */
extern void (*replay_wait_hook)(uint8_t *wram);

static unsigned long g_faults;
static uint32_t g_fault_addr;
static uint8_t g_zeros[0x10000];

const uint8_t *sor2_fault(uint32_t addr, uint32_t len) {
    (void)len;
    if (g_faults++ == 0u) g_fault_addr = addr;
    return g_zeros;
}

/* The adapters (tests/parity/sor2/, one file an entry), registered before main runs. */
enum { MAX_ROUTINES = 2048 };
static struct {
    uint32_t entry;
    sor2_adapter_fn fn;
    const char *name;
    unsigned obj_reg; /* the address register holding the object (sweeps) */
} k_routines[MAX_ROUTINES];
static size_t g_routine_count;

void sor2_parity_register(uint32_t entry, sor2_adapter_fn fn, const char *name, unsigned obj_reg) {
    if (g_routine_count == MAX_ROUTINES) {
        fprintf(stderr, "too many parity entries\n");
        exit(2);
    }
    k_routines[g_routine_count].entry = entry;
    k_routines[g_routine_count].fn = fn;
    k_routines[g_routine_count].name = name;
    k_routines[g_routine_count].obj_reg = obj_reg;
    g_routine_count++;
}

static unsigned obj_reg_of(uint32_t pc) {
    for (size_t i = 0; i < g_routine_count; i++) {
        if (k_routines[i].entry == (pc & 0x00FFFFFFu)) return k_routines[i].obj_reg;
    }
    return 5u;
}

static bool g_allow_unreplayable;
static unsigned g_dead_n;
static uint32_t g_dead_lo[4], g_dead_hi[4];
static bool is_dead(uint32_t i) {
    for (unsigned k = 0; k < g_dead_n; k++) {
        if (i >= g_dead_lo[k] && i <= g_dead_hi[k]) return true;
    }
    return false;
}
static unsigned long total, passed, unsupported, unmapped, wram_diff, result_diff, device, faults, shown;
static replay_result_t ref;

static void check(const uint8_t *rom, size_t rom_size, const replay_state_t *in,
                  unsigned long capture, long delta) {
    total++;
    sor2_adapter_fn fn = NULL;
    const char *name = "?";
    for (size_t i = 0; i < g_routine_count; i++) {
        if (k_routines[i].entry == (in->pc & 0x00FFFFFFu)) {
            fn = k_routines[i].fn;
            name = k_routines[i].name;
        }
    }
    if (fn == NULL) {
        unmapped++;
        return;
    }
    memset(&ref, 0, sizeof ref);
    replay_stop_pc = SOR2_VBLANK_WAIT_PC;
    replay_stop_pc2 = SOR2_VBLANK_WAIT2_PC;
    replay_read_seed = (uint32_t)capture; /* device reads (--device-reads): the same for both runs */
    /* Through the frame waits a replay runs many frames: allow more. */
    replay_reference(rom, (uint32_t)rom_size, in, g_sor2_wait_through ? 50000000u : 1000000u, &ref);
    const uint32_t ref_waits = replay_waits; /* a driver run resets it */
    if (!ref.supported) {
        unsupported++;
        return;
    }
    g_sor2_waits = 0u;
    memcpy(g_wram, in->wram, sizeof in->wram);
    g_faults = 0u;
    sor2_parity_boundary_set(rom, (uint32_t)rom_size, in->a[7]);
    const unsigned long boundary_before = sor2_parity_boundary_failures();
    /* A wait for VBlank ends both runs: the reference stopped at the poll,
     * and the candidate's sor2_wait_vblank jumps back here. Registers are
     * not compared then (the routine has not returned). */
    const bool ref_waited = replay_stopped;
    bool result_ok;
    g_sor2_vblank_armed = true;
    if (setjmp(g_sor2_vblank_jmp) == 0) {
        result_ok = fn(in, &ref) && !ref_waited;
        g_sor2_vblank_armed = false;
    } else {
        result_ok = ref_waited;
    }
    if (sor2_parity_boundary_failures() != boundary_before) {
        result_ok = false; /* a sound driver call failed on the interpreter */
    }
    if (g_sor2_wait_through && g_sor2_waits != ref_waits) {
        result_ok = false; /* a different number of frame waits */
    }
    /* The reference's pushes below the entry A7 are dead after it returns. */
    const uint32_t dead_lo = ref.stack_low & 0xFFFFu;
    const uint32_t dead_hi = in->a[7] & 0xFFFFu;
    uint32_t first = 0x10000u, ndiff = 0u;
    for (uint32_t i = 0; i < 0x10000u; i++) {
        if (i >= dead_lo && i < dead_hi) continue;
        if (is_dead(i)) continue;
        if (g_wram[i] != ref.end.wram[i]) {
            if (first == 0x10000u) first = i;
            ndiff++;
        }
    }
    const bool dev_ok = sor2_parity_dev_matches(&ref);
    if (ndiff == 0u && result_ok && dev_ok && g_faults == 0u) {
        passed++;
        return;
    }
    wram_diff += ndiff != 0u;
    result_diff += !result_ok;
    device += !dev_ok;
    faults += g_faults != 0u;
    if (shown++ < 5u) {
        printf("capture %lu delta %ld %s frame %u: ", capture, delta, name, in->frame);
        if (ndiff != 0u) {
            printf("%u work RAM bytes differ, first $FF%04X ref %02X got %02X; ", ndiff,
                   (unsigned)first, ref.end.wram[first], g_wram[first]);
        }
        if (!result_ok) printf("returned value differs from the reference's register; ");
        if (!dev_ok) printf("device writes differ (reference %u); ", ref.write_count);
        if (g_faults != 0u) printf("%lu reads outside the packs, first $%06X; ", g_faults,
                                   (unsigned)g_fault_addr);
        printf("\n");
    }
}

static uint8_t *read_file(const char *path, size_t *size) {
    FILE *f = fopen(path, "rb");
    if (f == NULL) {
        perror(path);
        exit(2);
    }
    fseek(f, 0, SEEK_END);
    const long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    uint8_t *buf = malloc((size_t)n + 1u);
    if (buf == NULL || fread(buf, 1u, (size_t)n, f) != (size_t)n) {
        fprintf(stderr, "%s: read failed\n", path);
        exit(2);
    }
    fclose(f);
    *size = (size_t)n;
    return buf;
}

int main(int argc, char **argv) {
    if (argc < 4) {
        fprintf(stderr, "Usage: %s ROM CORE_US.PAK CAPTURES [--sweep OFFSET FROM TO [--step N]] [--poke OFFSET DELTA]... [--set8|--or8 OFFSET VALUE]... [--setreg Dn|An VALUE]... [--max N]\n", argv[0]);
        return 2;
    }
    size_t rom_size, pak_size;
    uint8_t *rom = read_file(argv[1], &rom_size);
    uint8_t *pak = read_file(argv[2], &pak_size);
    if (pak_size > SOR_GAME_CORE_PAK_SIZE) {
        fprintf(stderr, "%s: %zu bytes, more than g_core_pak\n", argv[2], pak_size);
        return 2;
    }
    memcpy(g_core_pak, pak, pak_size);
    free(pak);
    if (sor2_open_core(g_core_pak, (uint32_t)pak_size) != SAT_SPAK_OK) {
        fprintf(stderr, "%s: not a valid SPAK\n", argv[2]);
        return 2;
    }
    /* The other packs, from the core's folder. The Saturn loader opens only
     * the current stage's; these hold the same cartridge streams. */
    static const char *const k_stage_packs[] = { PARITY_PACKS };
    const char *slash = strrchr(argv[2], '/');
    const size_t dir_len = slash != NULL ? (size_t)(slash - argv[2]) + 1u : 0u;
    for (size_t i = 0; i < sizeof k_stage_packs / sizeof k_stage_packs[0]; i++) {
        char path[4096];
        snprintf(path, sizeof path, "%.*s%s", (int)dir_len, argv[2], k_stage_packs[i]);
        size_t size;
        uint8_t *blob = read_file(path, &size); /* kept: the pack is read in place */
        if (sor2_open_pack(blob, (uint32_t)size) != SAT_SPAK_OK) {
            fprintf(stderr, "%s: not a valid SPAK\n", path);
            return 2;
        }
    }
    FILE *caps = fopen(argv[3], "rb");
    if (caps == NULL) {
        perror(argv[3]);
        return 2;
    }
    static replay_state_t in, run;
    unsigned long max = (unsigned long)-1, spread = 0u;
    long sweep_off = -1, sweep_from = 0, sweep_to = 0, sweep_step = 1;
    long poke_off[32], poke_delta[32];
    int poke_kind[32]; /* 0 add to word, 1 set byte, 2 OR byte */
    int pokes = 0;
    int reg_num[8]; /* 0-7 D0-D7, 8-15 A0-A7 */
    uint32_t reg_val[8];
    int regs = 0;
    uint32_t as_entry = 0u; /* --as ENTRY: replay each capture from ENTRY instead */
    for (int i = 4; i < argc; i++) {
        if (strcmp(argv[i], "--sweep") == 0 && i + 3 < argc) {
            sweep_off = strtol(argv[i + 1], NULL, 16);
            sweep_from = strtol(argv[i + 2], NULL, 10);
            sweep_to = strtol(argv[i + 3], NULL, 10);
            i += 3;
        } else if (strcmp(argv[i], "--setreg") == 0 && i + 2 < argc && regs < 8 &&
                   (argv[i + 1][0] == 'D' || argv[i + 1][0] == 'A') && argv[i + 1][1] >= '0' &&
                   argv[i + 1][1] <= '7' && argv[i + 1][2] == '\0') {
            reg_num[regs] = (argv[i + 1][0] == 'A' ? 8 : 0) + (argv[i + 1][1] - '0');
            reg_val[regs] = (uint32_t)strtoul(argv[i + 2], NULL, 16);
            regs++;
            i += 2;
        } else if ((strcmp(argv[i], "--poke") == 0 || strcmp(argv[i], "--set8") == 0 ||
                    strcmp(argv[i], "--or8") == 0) && i + 2 < argc && pokes < 32) {
            poke_kind[pokes] = argv[i][2] == 'p' ? 0 : argv[i][2] == 's' ? 1 : 2;
            poke_off[pokes] = strtol(argv[i + 1], NULL, 16);
            poke_delta[pokes] = strtol(argv[i + 2], NULL, poke_kind[pokes] == 0 ? 10 : 16);
            pokes++;
            i += 2;
        } else if (strcmp(argv[i], "--step") == 0 && i + 1 < argc) {
            sweep_step = strtol(argv[++i], NULL, 10);
            if (sweep_step < 1) sweep_step = 1;
        } else if (strcmp(argv[i], "--max") == 0 && i + 1 < argc) {
            max = strtoul(argv[++i], NULL, 10);
        } else if (strcmp(argv[i], "--spread") == 0 && i + 1 < argc) {
            spread = strtoul(argv[++i], NULL, 10);
        } else if (strcmp(argv[i], "--through-waits") == 0) {
            replay_wait_through = true;
            replay_wait_flag = PARITY_WAIT_FLAG;
            g_sor2_wait_through = true;
        } else if (strcmp(argv[i], "--through-dma") == 0) {
            replay_wait_clear = 0xFFFC54u;
            replay_wait_clear_mask = 0x01u;
            g_sor2_wait_dma = true;
        } else if (strcmp(argv[i], "--through-tiles") == 0) {
            replay_wait_hook = sor2_parity_tiles_sent;
            g_sor2_wait_tiles = true;
        } else if (strcmp(argv[i], "--interrupt") == 0) {
            replay_frame = 6u;
        } else if (strcmp(argv[i], "--device-reads") == 0) {
            replay_device_reads = true;
        } else if (strcmp(argv[i], "--export-console") == 0) {
            replay_export_console = true;
        } else if (strcmp(argv[i], "--dead") == 0 && i + 2 < argc && g_dead_n < 4u) {
            g_dead_lo[g_dead_n] = (uint32_t)strtoul(argv[i + 1], NULL, 16) & 0xFFFFu;
            g_dead_hi[g_dead_n] = (uint32_t)strtoul(argv[i + 2], NULL, 16) & 0xFFFFu;
            g_dead_n++;
            i += 2;
        } else if (strcmp(argv[i], "--as") == 0 && i + 1 < argc) {
            as_entry = (uint32_t)strtoul(argv[++i], NULL, 16) & 0x00FFFFFFu;
        } else if (strcmp(argv[i], "--allow-unreplayable") == 0) {
            g_allow_unreplayable = true;
        } else {
            fprintf(stderr, "unknown option %s\n", argv[i]);
            return 2;
        }
    }
    unsigned long captures = 0u, held = 0u;
    if (spread != 0u && fseek(caps, 0L, SEEK_END) == 0) {
        held = (unsigned long)ftell(caps) / sizeof in;
        rewind(caps);
    }
    for (unsigned long at = 0u; captures < max && fread(&in, sizeof in, 1u, caps) == 1u; at++) {
        if (held > spread && at != 0u && at * spread / held == (at - 1u) * spread / held) continue;
        captures++;
        if (as_entry != 0u) in.pc = as_entry;
        for (long delta = sweep_from; delta <= sweep_to; delta += sweep_step) {
            run = in;
            for (int k = 0; k <= pokes; k++) {
                const long off = k < pokes ? poke_off[k] : sweep_off;
                const long add = k < pokes ? poke_delta[k] : delta;
                if (off < 0) continue;
                const uint32_t at = ((uint32_t)off >= 0xFF0000u ? (uint32_t)off
                                                                : in.a[obj_reg_of(in.pc)] + (uint32_t)off) & 0xFFFFu;
                if (k < pokes && poke_kind[k] != 0) {
                    run.wram[at] = poke_kind[k] == 1 ? (uint8_t)add : (uint8_t)(run.wram[at] | add);
                    continue;
                }
                if (at == 0xFFFFu) continue;
                const uint16_t v = (uint16_t)((run.wram[at] << 8 | run.wram[at + 1u]) + add);
                run.wram[at] = (uint8_t)(v >> 8);
                run.wram[at + 1u] = (uint8_t)v;
            }
            for (int k = 0; k < regs; k++) {
                if (reg_num[k] < 8) run.d[reg_num[k]] = reg_val[k];
                else run.a[reg_num[k] - 8] = reg_val[k];
            }
            check(rom, rom_size, &run, captures - 1u, delta);
        }
    }
    fclose(caps);
    free(rom);
    printf("sor2_parity: %lu captures, %lu replays, %lu pass, %lu work RAM differ, %lu results differ, "
           "%lu device writes, %lu unmapped reads, %lu reference unsupported, %lu not lifted\n",
           captures, total, passed, wram_diff, result_diff, device, faults, unsupported, unmapped);
    if (g_allow_unreplayable) {
        /* Calls the reference cannot replay (a device read inside the sound
         * driver) are skipped, but at least half must replay and pass. */
        return passed > 0u && passed + unsupported == total && 2u * passed >= total ? 0 : 1;
    }
    return total > 0u && passed == total ? 0 : 1;
}
