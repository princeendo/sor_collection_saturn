/*
 * Host parity of lifted SoR2 routines against the original 68000 code
 * (M2.2b; master plan §5.2 item 4). Host only: links the 68000 interpreter
 * as the reference, never the Saturn build.
 *
 * Usage: sor2_parity ROM CORE_US.PAK CAPTURES [--sweep OFFSET FROM TO [--step N]] [--poke OFFSET DELTA]... [--set8|--or8 OFFSET VALUE]... [--max N]
 *
 * CAPTURES is a file of replay_state_t records (tools/host_ref/mdrt/
 * replay_capture.c): the CPU state and work RAM at the entry of one call to
 * a routine on a route. Each record is replayed twice:
 *   reference  the cartridge's routine on the interpreter, from entry to the
 *              return to its caller (replay_reference)
 *   candidate  the lifted C function on g_wram, called with what its 68000
 *              callers pass (the adapters below), reading cartridge data from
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
 * as well (its adapter below).
 *
 * --sweep replays each capture once per DELTA in FROM..TO (decimal) with
 * DELTA added to the word at the object (the entry's object register, A5
 * or A2) + OFFSET (hex) in the captured work RAM, or at OFFSET itself when
 * it is a work RAM address ($FF0000 and up), so paths the route seldom takes (a sprite exactly on a culling
 * edge) are compared too; --step N takes every Nth delta (256 changes only
 * the word's high byte). --poke OFFSET DELTA (up to 4) adds a fixed DELTA to
 * another object word first, so two conditions can hold at once; --set8 and
 * --or8 OFFSET VALUE (hex) set or OR an object byte first. --max uses only the first N captures.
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
#include "sor2_game.h"


static unsigned long g_faults;
static uint32_t g_fault_addr;
static uint8_t g_zeros[0x10000];

const uint8_t *sor2_fault(uint32_t addr, uint32_t len) {
    (void)len;
    if (g_faults++ == 0u) g_fault_addr = addr;
    return g_zeros;
}

/* Runs the lifted routine on g_wram; false when a value it returns differs
 * from the reference's register at the return. */
typedef bool (*adapter_fn)(const replay_state_t *in, const replay_result_t *ref);

/* $020D0E: the object in A5; its callers reuse only A5 and D6, which the
 * routine leaves alone (callers at $020C08-$020CCA, $022F6E). */
static bool call_020d0e(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_build_sprites(in->a[5]);
    return true;
}

/* $021F6A: no input; its caller ($020C86 in $020BDC) sets D6 and A4 next. */
static bool call_021f6a(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_sort_draw_order();
    return true;
}

/* $020DF4: the object in A5; callers ($020BDC) reuse only A5 and D6, and
 * $01101A after it reads only A5. */
static bool call_020df4(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_animate(in->a[5]);
    return true;
}

/* $021E98 and $021DD8: the object in A5; their caller ($020BDC) reuses
 * only A5 and D6. */
static bool call_021e98(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_effect_sprite(in->a[5]);
    return true;
}
static bool call_021dd8(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_marker_sprite(in->a[5]);
    return true;
}

/* $010F0C: the object in A2. Its D0 result is returned; work RAM is what
 * this harness compares. */
static bool call_010f0c(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)sor2_move_by_speed(in->a[2]);
    return true;
}

/* $0053EA: objects in A2 and A3; its callers test C, compared here. */
static bool call_0053ea(const replay_state_t *in, const replay_result_t *ref) {
    return sor2_depth_overlap(in->a[2], in->a[3]) == ((ref->end.sr & 1u) != 0u);
}

/* $004B18: the object in A2. Its callers test C and, when it is set, use
 * the touched object in A3; both are compared here. */
static bool call_004b18(const replay_state_t *in, const replay_result_t *ref) {
    const uint32_t other = sor2_find_touching(in->a[2]);
    if ((ref->end.sr & 1u) == 0u) return other == 0u;
    return other != 0u && other == ref->end.a[3];
}

/* $0052B4: the object in A2. Returns the object grabbed, compared with
 * the reference's A3 (which is $FFFFF700, past the last object, when none
 * is found). */
static bool call_0052b4(const replay_state_t *in, const replay_result_t *ref) {
    const uint32_t grabbed = sor2_find_grab(in->a[2]);
    return ref->end.a[3] == 0xFFFFF700u ? grabbed == 0u : grabbed == ref->end.a[3];
}

/* $00E508: no register inputs; its callers read the count from D0. */
static bool call_00e508(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    return sor2_count_enemies() == (uint16_t)ref->end.d[0];
}

/* $007B20: no register inputs, none read after. */
static bool call_007b20(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_type6c_timer();
    return true;
}

/* $00F234 / $00F342: the enemy in A2. Compared: C (none found) and, when
 * a player is found, A0, D0.W, D1, D2.W and D3.W, as its callers read them. */
static bool same_target(sor2_target_t t, const replay_result_t *ref) {
    if ((ref->end.sr & 1u) != 0u) return !t.found;
    return t.found && t.target == ref->end.a[0] && t.dist == (uint16_t)ref->end.d[0] &&
           t.dirs == ref->end.d[1] && t.dx == (uint16_t)ref->end.d[2] && t.dy == (uint16_t)ref->end.d[3];
}

static bool call_00f234(const replay_state_t *in, const replay_result_t *ref) {
    return same_target(sor2_pick_target(in->a[2]), ref);
}

static bool call_00f342(const replay_state_t *in, const replay_result_t *ref) {
    return same_target(sor2_pick_target_strict(in->a[2]), ref);
}

/* $01101A: the object in A5; its one caller, $020BDC, reads no register
 * it leaves. */
static bool call_01101a(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_place_linked(in->a[5]);
    return true;
}

/* $020BDC: no register inputs, and its caller reads none it leaves. */
static bool call_020bdc(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_object_pass();
    return true;
}

/* $00EFA0: the enemy in A2, its walking animation in D3.W; returns what
 * $00EDDC returns (D5.B, D3.B), compared as there. */
static bool call_00efa0(const replay_state_t *in, const replay_result_t *ref) {
    const sor2_area_t r = sor2_enemy_walk_step(in->a[2], (uint16_t)in->d[3]);
    return r.clamped == (uint8_t)ref->end.d[5] && r.on_edge == (uint8_t)ref->end.d[3];
}

/* $00EDDC: the object in A2. Its callers test D5.B (X clamped) and D3.B
 * (an edge set X), which it returns; they are compared here. */
static bool call_00eddc(const replay_state_t *in, const replay_result_t *ref) {
    const sor2_area_t r = sor2_move_in_area(in->a[2]);
    return r.clamped == (uint8_t)ref->end.d[5] && r.on_edge == (uint8_t)ref->end.d[3];
}

static const struct {
    uint32_t entry;
    adapter_fn fn;
    const char *name;
    unsigned obj_reg; /* the address register holding the object (sweeps) */
} k_routines[] = {
    {0x020D0Eu, call_020d0e, "sor2_build_sprites", 5u},
    {0x021F6Au, call_021f6a, "sor2_sort_draw_order", 5u},
    {0x020DF4u, call_020df4, "sor2_animate", 5u},
    {0x021E98u, call_021e98, "sor2_effect_sprite", 5u},
    {0x021DD8u, call_021dd8, "sor2_marker_sprite", 5u},
    {0x010F0Cu, call_010f0c, "sor2_move_by_speed", 2u},
    {0x00EDDCu, call_00eddc, "sor2_move_in_area", 2u},
    {0x00EFA0u, call_00efa0, "sor2_enemy_walk_step", 2u},
    {0x0053EAu, call_0053ea, "sor2_depth_overlap", 2u},
    {0x004B18u, call_004b18, "sor2_find_touching", 2u},
    {0x0052B4u, call_0052b4, "sor2_find_grab", 2u},
    {0x00E508u, call_00e508, "sor2_count_enemies", 5u},
    {0x007B20u, call_007b20, "sor2_type6c_timer", 5u},
    {0x00F234u, call_00f234, "sor2_pick_target", 2u},
    {0x00F342u, call_00f342, "sor2_pick_target_strict", 2u},
    {0x01101Au, call_01101a, "sor2_place_linked", 5u},
    {0x020BDCu, call_020bdc, "sor2_object_pass", 5u},
};

static unsigned obj_reg_of(uint32_t pc) {
    for (size_t i = 0; i < sizeof k_routines / sizeof k_routines[0]; i++) {
        if (k_routines[i].entry == (pc & 0x00FFFFFFu)) return k_routines[i].obj_reg;
    }
    return 5u;
}

static unsigned long total, passed, unsupported, unmapped, wram_diff, result_diff, device, faults, shown;
static replay_result_t ref;

static void check(const uint8_t *rom, size_t rom_size, const replay_state_t *in,
                  unsigned long capture, long delta) {
    total++;
    adapter_fn fn = NULL;
    const char *name = "?";
    for (size_t i = 0; i < sizeof k_routines / sizeof k_routines[0]; i++) {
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
    replay_reference(rom, (uint32_t)rom_size, in, 1000000u, &ref);
    if (!ref.supported) {
        unsupported++;
        return;
    }
    memcpy(g_wram, in->wram, sizeof in->wram);
    g_faults = 0u;
    const bool result_ok = fn(in, &ref);
    /* The reference's pushes below the entry A7 are dead after it returns. */
    const uint32_t dead_lo = ref.stack_low & 0xFFFFu;
    const uint32_t dead_hi = in->a[7] & 0xFFFFu;
    uint32_t first = 0x10000u, ndiff = 0u;
    for (uint32_t i = 0; i < 0x10000u; i++) {
        if (i >= dead_lo && i < dead_hi) continue;
        if (g_wram[i] != ref.end.wram[i]) {
            if (first == 0x10000u) first = i;
            ndiff++;
        }
    }
    if (ndiff == 0u && result_ok && ref.write_count == 0u && g_faults == 0u) {
        passed++;
        return;
    }
    wram_diff += ndiff != 0u;
    result_diff += !result_ok;
    device += ref.write_count != 0u;
    faults += g_faults != 0u;
    if (shown++ < 5u) {
        printf("capture %lu delta %ld %s frame %u: ", capture, delta, name, in->frame);
        if (ndiff != 0u) {
            printf("%u work RAM bytes differ, first $FF%04X ref %02X got %02X; ", ndiff,
                   (unsigned)first, ref.end.wram[first], g_wram[first]);
        }
        if (!result_ok) printf("returned value differs from the reference's register; ");
        if (ref.write_count != 0u) printf("reference wrote %u device bytes; ", ref.write_count);
        if (g_faults != 0u) printf("%lu reads outside CORE_US.PAK, first $%06X; ", g_faults,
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
        fprintf(stderr, "Usage: %s ROM CORE_US.PAK CAPTURES [--sweep OFFSET FROM TO [--step N]] [--poke OFFSET DELTA]... [--set8|--or8 OFFSET VALUE]... [--max N]\n", argv[0]);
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
    FILE *caps = fopen(argv[3], "rb");
    if (caps == NULL) {
        perror(argv[3]);
        return 2;
    }
    static replay_state_t in, run;
    unsigned long max = (unsigned long)-1;
    long sweep_off = -1, sweep_from = 0, sweep_to = 0, sweep_step = 1;
    long poke_off[8], poke_delta[8];
    int poke_kind[8]; /* 0 add to word, 1 set byte, 2 OR byte */
    int pokes = 0;
    for (int i = 4; i < argc; i++) {
        if (strcmp(argv[i], "--sweep") == 0 && i + 3 < argc) {
            sweep_off = strtol(argv[i + 1], NULL, 16);
            sweep_from = strtol(argv[i + 2], NULL, 10);
            sweep_to = strtol(argv[i + 3], NULL, 10);
            i += 3;
        } else if ((strcmp(argv[i], "--poke") == 0 || strcmp(argv[i], "--set8") == 0 ||
                    strcmp(argv[i], "--or8") == 0) && i + 2 < argc && pokes < 8) {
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
        } else {
            fprintf(stderr, "unknown option %s\n", argv[i]);
            return 2;
        }
    }
    unsigned long captures = 0u;
    while (captures < max && fread(&in, sizeof in, 1u, caps) == 1u) {
        captures++;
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
            check(rom, rom_size, &run, captures - 1u, delta);
        }
    }
    fclose(caps);
    free(rom);
    printf("sor2_parity: %lu captures, %lu replays, %lu pass, %lu work RAM differ, %lu results differ, "
           "%lu device writes, %lu unmapped reads, %lu reference unsupported, %lu not lifted\n",
           captures, total, passed, wram_diff, result_diff, device, faults, unsupported, unmapped);
    return total > 0u && passed == total ? 0 : 1;
}
