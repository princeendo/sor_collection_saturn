/*
 * SoR2 pack residency (INV-005 contract, "The residency rule"; the Python
 * model is tools/pack/sor2_residency.py). Per state of the work RAM:
 *
 * - stage n or the attract demo: COMMON, STG<n> and the object packs of
 *   the last object-showing section at or before $FC44 and of the next;
 * - character select: MENU, P_BLAZE, P_SKATE (P_MAX and P_AXEL in the
 *   player areas); leaving it, the areas take both cursors' characters;
 * - Duel: MENU and STG<option / 2 + 1>;
 * - the ending (stage word >= 16 once Stage 8 was played): ENDING, MENU;
 * - otherwise: MENU.
 *
 * A player keeps its pack while out of play. Packs are opened (CRC
 * checked) when read; a copy moves the opened pack's pointers.
 */
#include "sor2_residency.h"

#include <string.h>

#include "sor2_game.h"

enum {
    REGION = 508u * 1024u,
    AREA = 160u * 1024u,
    OBJ_SLOT = 112640u, /* OBJ5, the largest object pack, in whole sectors */
    M_DEMO = 0x08,
    M_GAME = 0x14,
    M_SELECT = 0x18,
    M_DUEL = 0x20,
    ENDING_WORD = 16,
    OUT_OF_PLAY = 0x36,
};

enum { PH_MENUS, PH_SELECT, PH_STAGE, PH_DUEL, PH_ENDING };

const char *const g_sor2_res_names[SOR2_RES_PACKS] = {
    "MENU.PAK", "COMMON.PAK", "STG1.PAK", "STG2.PAK", "STG3.PAK", "STG4.PAK", "STG5.PAK", "STG6.PAK",
    "STG7.PAK", "STG8.PAK", "OBJ1.PAK", "OBJ2.PAK", "OBJ3.PAK", "OBJ4.PAK", "OBJ5.PAK", "OBJ6.PAK",
    "OBJ7.PAK", "P_MAX.PAK", "P_AXEL.PAK", "P_BLAZE.PAK", "P_SKATE.PAK", "ENDING.PAK",
};

/* Object packs by section word (tools/pack/sor2_layout.json "sections";
 * tests/unit/test_sor2_residency.py checks this copy): bit k is OBJ<k+1>. */
typedef struct {
    uint8_t section, objs;
} sec_t;
static const sec_t k_s1[] = {{6, 0x01}, {10, 0x02}, {12, 0x02}};
static const sec_t k_s3[] = {{10, 0x01}, {16, 0x04}};
static const sec_t k_s4[] = {{22, 0x10}};
static const sec_t k_s5[] = {{4, 0x02}, {10, 0x08}};
static const sec_t k_s6[] = {{10, 0x04}};
static const sec_t k_s7[] = {{14, 0x01}};
static const sec_t k_s8[] = {{0, 0x08}, {2, 0x02}, {4, 0x04}, {6, 0x10}, {8, 0x40}, {10, 0x60}};
static const struct {
    const sec_t *s;
    uint8_t n;
} k_sections[8] = {
    {k_s1, 3}, {0, 0}, {k_s3, 2}, {k_s4, 1}, {k_s5, 2}, {k_s6, 1}, {k_s7, 1}, {k_s8, 6},
};

static uint32_t s_size[SOR2_RES_PACKS];
static uint8_t *s_region, *s_area[2];
static int32_t s_off[SOR2_RES_PACKS];         /* offset in the region, or -1 */
static int8_t s_area_pack[2], s_cur[2];       /* each area's pack; each player's */
static sat_spak_t s_spak[SOR2_RES_PACKS];
static const uint8_t *s_base[SOR2_RES_PACKS]; /* where s_spak was opened (or moved to); NULL: closed */
static bool s_played8;
static uint8_t s_phase;
static sor2_res_stats_t s_stats;

static uint32_t sectors(unsigned p) { return sat_pak_sector_round(s_size[p]); }

void sor2_res_init(const uint32_t sizes[SOR2_RES_PACKS], uint8_t *region, uint8_t *area0, uint8_t *area1) {
    memcpy(s_size, sizes, sizeof(s_size));
    s_region = region;
    s_area[0] = area0;
    s_area[1] = area1;
    for (unsigned p = 0; p < SOR2_RES_PACKS; p++) {
        s_off[p] = -1;
        s_base[p] = 0;
    }
    s_area_pack[0] = s_area_pack[1] = s_cur[0] = s_cur[1] = -1;
    s_played8 = false;
    s_phase = PH_MENUS;
    memset(&s_stats, 0, sizeof(s_stats));
}

const sor2_res_stats_t *sor2_res_stats(void) { return &s_stats; }

const uint8_t *sor2_res_where(unsigned pack) {
    for (unsigned a = 0; a < 2u; a++) {
        if (s_area_pack[a] == (int8_t)pack) return s_area[a];
    }
    return s_off[pack] >= 0 ? s_region + s_off[pack] : 0;
}

static void fail(unsigned p, unsigned why) {
    s_stats.failures++;
    s_stats.last_fail = p << 8 | why;
}

/* Put pack p at dst: copied from where it is resident, else read. */
static bool fill(unsigned p, uint8_t *dst) {
    const uint8_t *const src = sor2_res_where(p);
    if (src != 0) {
        memcpy(dst, src, sectors(p));
        s_stats.copies++;
        return true; /* s_spak[p] moves at the end (rebase) */
    }
    if (s_size[p] == 0u || !sor2_res_platform_read(p, dst, s_size[p])) {
        fail(p, 1u);
        return false;
    }
    s_stats.loads++;
    s_stats.bytes += s_size[p];
    sor2_res_platform_sync();
    if (sat_spak_open(&s_spak[p], dst, s_size[p]) != SAT_SPAK_OK) {
        fail(p, 2u);
        s_base[p] = 0;
        return false;
    }
    s_base[p] = dst;
    return true;
}

/* First fit from the region's bottom, below the object slots' tops when
 * they are in use; object packs take one of two fixed slots at the top. */
static bool place(unsigned p) {
    const uint32_t n = sectors(p);
    const bool obj = p >= SOR2_RES_OBJ1 && p < SOR2_RES_OBJ1 + 7u;
    if (obj) {
        if (n > OBJ_SLOT) return false;
        for (uint32_t k = 1; k <= 2u; k++) {
            const uint32_t o = REGION - k * OBJ_SLOT;
            bool clear = true;
            for (unsigned q = 0; q < SOR2_RES_PACKS; q++) {
                if (s_off[q] >= 0 && !((uint32_t)s_off[q] >= o + OBJ_SLOT || (uint32_t)s_off[q] + sectors(q) <= o)) {
                    clear = false;
                }
            }
            if (clear) {
                s_off[p] = (int32_t)o;
                return true;
            }
        }
        return false;
    }
    uint32_t start = 0;
    for (;;) {
        /* the lowest resident span that overlaps [start, start + n) */
        int32_t hit = -1;
        for (unsigned q = 0; q < SOR2_RES_PACKS; q++) {
            if (s_off[q] < 0) continue;
            const uint32_t o = (uint32_t)s_off[q];
            if (o < start + n && o + sectors(q) > start && (hit < 0 || o < (uint32_t)s_off[hit])) hit = (int32_t)q;
        }
        if (hit < 0) break;
        start = (uint32_t)s_off[hit] + sectors((unsigned)hit);
    }
    if (start + n > REGION) return false;
    s_off[p] = (int32_t)start;
    return true;
}

static int8_t kind_pack(uint16_t kind) { return kind <= 6u && (kind & 1u) == 0u ? (int8_t)(SOR2_RES_P_MAX + kind / 2u) : -1; }

bool sor2_res_update(void) {
    if (s_region == 0) return false; /* not in use (sor2_res_init) */
    const uint8_t mode = sor2_r8(0xFFFC03u) & 0x7Cu;
    const uint16_t stage = sor2_r16(0xFFFC42u), section = sor2_r16(0xFFFC44u);
    const uint16_t kind[2] = {sor2_r16(0xFFEF0Cu), sor2_r16(0xFFF00Cu)};
    const uint16_t state[2] = {sor2_r16(0xFFEF00u), sor2_r16(0xFFF000u)};
    const bool play = mode == M_GAME || mode == M_DEMO;

    uint32_t want = 0;
    uint8_t phase;
    if (play && stage < ENDING_WORD) {
        const unsigned n = stage / 2u; /* 0..7 */
        phase = PH_STAGE;
        want = 1u << SOR2_RES_COMMON | 1u << (SOR2_RES_STG1 + n);
        const sec_t *const s = k_sections[n].s;
        unsigned i = 0;
        while (i < k_sections[n].n && s[i].section <= section) i++;
        uint32_t objs = (i > 0u ? s[i - 1u].objs : 0u) | (i < k_sections[n].n ? s[i].objs : 0u);
        want |= objs << SOR2_RES_OBJ1;
    } else if (mode == M_SELECT) {
        phase = PH_SELECT;
        want = 1u << SOR2_RES_MENU | 1u << (SOR2_RES_P_MAX + 2) | 1u << (SOR2_RES_P_MAX + 3);
    } else if (mode == M_DUEL) {
        phase = PH_DUEL;
        want = 1u << SOR2_RES_MENU | 1u << (SOR2_RES_STG1 + (section / 2u & 7u));
    } else if (stage >= ENDING_WORD && s_played8) {
        phase = PH_ENDING;
        want = 1u << SOR2_RES_ENDING | 1u << SOR2_RES_MENU;
    } else {
        phase = PH_MENUS;
        want = 1u << SOR2_RES_MENU;
    }

    int8_t w[2] = {-1, -1};
    if (mode == M_SELECT) {
        w[0] = SOR2_RES_P_MAX;
        w[1] = SOR2_RES_P_MAX + 1;
    } else if (s_phase == PH_SELECT) { /* leaving select: both cursors' characters */
        w[0] = kind_pack(kind[0]);
        w[1] = kind_pack(kind[1]);
    } else if ((play && stage < ENDING_WORD) || mode == M_DUEL) {
        for (unsigned i = 0; i < 2u; i++) w[i] = state[i] < OUT_OF_PLAY ? kind_pack(kind[i]) : -1;
    }
    s_phase = phase;
    if (mode == M_GAME && stage == ENDING_WORD - 2u) s_played8 = true;

    bool changed = false;
    /* Player areas first: leaving select copies from the region before it
     * changes. A player out of play keeps its pack. */
    for (unsigned i = 0; i < 2u; i++) {
        if (w[i] >= 0) s_cur[i] = w[i];
    }
    for (unsigned i = 0; i < 2u; i++) {
        const int8_t p = s_cur[i];
        if (p < 0 || s_area_pack[0] == p || s_area_pack[1] == p) continue;
        unsigned a = 0;
        while (a < 2u && s_area_pack[a] >= 0 && (s_area_pack[a] == s_cur[0] || s_area_pack[a] == s_cur[1])) a++;
        if (a == 2u || sectors((unsigned)p) > AREA) {
            fail((unsigned)p, 3u);
            continue;
        }
        s_area_pack[a] = -1; /* its old pack is gone */
        if (fill((unsigned)p, s_area[a])) s_area_pack[a] = p;
        changed = true;
    }
    for (unsigned p = 0; p < SOR2_RES_PACKS; p++) {
        if (s_off[p] >= 0 && !(want >> p & 1u)) {
            s_off[p] = -1;
            changed = true;
        }
    }
    for (unsigned p = 0; p < SOR2_RES_PACKS; p++) {
        if (!(want >> p & 1u) || s_off[p] >= 0) continue;
        if (s_size[p] == 0u || !place(p)) {
            fail(p, 4u);
            continue;
        }
        const int32_t o = s_off[p];
        s_off[p] = -1; /* not resident while it is filled */
        if (fill(p, s_region + o)) s_off[p] = o;
        changed = true;
    }
    if (!changed) return false;
    sor2_res_platform_sync();
    /* Every resident pack, opened where it now is. */
    const sat_spak_t *open[SOR2_RES_PACKS];
    uint32_t n = 0;
    for (unsigned p = 0; p < SOR2_RES_PACKS; p++) {
        const uint8_t *const at = sor2_res_where(p);
        if (at == 0 || s_base[p] == 0) {
            if (at == 0) s_base[p] = 0;
            continue;
        }
        if (at != s_base[p]) { /* copied: move the opened pack's pointers */
            const intptr_t d = at - s_base[p];
            s_spak[p].index += d;
            s_spak[p].data += d;
            s_base[p] = at;
        }
        open[n++] = &s_spak[p];
    }
    sor2_set_packs(open, n);
    return true;
}

bool sor2_pack_miss(void) {
    s_stats.misses++;
    return sor2_res_update();
}
