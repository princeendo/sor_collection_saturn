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

#include "sat_crc32.h"
#include "sor2_game.h"
#include "sor2_vdp_port.h"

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
static uint8_t s_phase, s_stage;              /* the last update's phase and stage word */
static int8_t s_loading = -1;                 /* the pack being read over frames, then checked */
static bool s_reading;                        /* s_loading is still being read (else its CRC is checked) */
static int8_t s_load_area = -1;               /* its player area, or -1: the region at s_off */
static uint32_t s_crc, s_crc_at;              /* its data's CRC so far, and how far */
static bool s_force;                          /* a miss: load now, dark or not */
enum { CRC_STEP = 2048u };                    /* data bytes checked an update (about a sector's read) */
static sor2_res_stats_t s_stats;

static uint32_t sectors(unsigned p) { return sat_pak_sector_round(s_size[p]); }

/* The map-block slot. Each area change unpacks the area's map block
 * ($00970E: per stage, per area, a stream to $FF0000, 16-32 KiB) and
 * redraws the plane in one tick; from the Low WRAM stage region the copy
 * alone is a third of the frame. The slot holds the next area's block in
 * High WRAM, filled ahead a step a frame. The bytes are the stream's either
 * way: a wrong guess costs only the copy the game makes now. */
#define SLOT_BYTES 32768u
#define SLOT_STEP 4096u
static uint8_t s_slot[SLOT_BYTES] __attribute__((aligned(16)));
static uint32_t s_slot_addr, s_slot_size, s_slot_packed, s_slot_at;
static bool s_slot_on;

const uint8_t *sor2_slot(uint32_t addr, uint32_t *size, uint32_t *packed) {
    if (!s_slot_on || addr != s_slot_addr || s_slot_size == 0u || s_slot_at != s_slot_size) return 0;
    *size = s_slot_size;
    *packed = s_slot_packed;
    s_stats.slot_hits++;
    return s_slot;
}

static uint32_t follow(uint32_t at) {
    const uint8_t *const p = sor2_data_or_null(at, 2u);
    return p == 0 ? 0u : at + (uint32_t)(int32_t)(int16_t)sor2_be16(p);
}

/* The stream of the area after this one ($FFFC44 + 2), 0 if none. */
static uint32_t next_map_block(void) {
    const uint32_t mode = sor2_r8(0xFFFFFC03u) & 0x7Cu;
    if (mode != 0x14u && mode != 0x08u) return 0u; /* the game or its demo */
    const uint32_t stage = follow(0x00970Eu + (uint32_t)(int32_t)(int16_t)sor2_r16(0xFFFFFC42u));
    if (stage == 0u) return 0u;
    const uint8_t *const e =
        sor2_data_or_null(stage + (uint32_t)(int32_t)(int16_t)(uint16_t)((sor2_r16(0xFFFFFC44u) + 2u) * 2u), 4u);
    return e == 0 ? 0u : sor2_be32(e) & 0x00FFFFFFu;
}

bool sor2_res_slot_step(void) {
    if (!s_slot_on) return false;
    const uint32_t want = next_map_block();
    if (want == 0u) return false;
    if (want != s_slot_addr) {
        s_slot_addr = want;
        s_slot_size = s_slot_at = 0u;
    }
    if (s_slot_size != 0u && s_slot_at == s_slot_size) return false;
    uint32_t size, packed;
    const uint8_t *const src = sor2_unpacked_resident(want, &size, &packed);
    if (src == 0 || size > SLOT_BYTES) return false; /* not loaded yet, or too big */
    s_slot_size = size;
    s_slot_packed = packed;
    const uint32_t n = size - s_slot_at < SLOT_STEP ? size - s_slot_at : SLOT_STEP;
    memcpy(s_slot + s_slot_at, src + s_slot_at, n);
    s_slot_at += n;
    return true;
}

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
    s_stage = 0;
    s_loading = -1;
    s_load_area = -1;
    s_force = false;
    memset(&s_stats, 0, sizeof(s_stats));
    s_slot_on = true;
    s_slot_addr = s_slot_size = s_slot_at = 0u;
}

const sor2_res_stats_t *sor2_res_stats(void) { return &s_stats; }

const uint8_t *sor2_res_where(unsigned pack) {
    if ((int8_t)pack == s_loading) return 0;
    for (unsigned a = 0; a < 2u; a++) {
        if (s_area_pack[a] == (int8_t)pack) return s_area[a];
    }
    return s_off[pack] >= 0 ? s_region + s_off[pack] : 0;
}

static void fail(unsigned p, unsigned why) {
    s_stats.failures++;
    s_stats.last_fail = p << 8 | why;
}

/* Pack p's bytes are at dst: open it (the CRC check). */
static bool opened(unsigned p, uint8_t *dst) {
    sor2_res_platform_sync();
    if (sat_spak_open(&s_spak[p], dst, s_size[p]) != SAT_SPAK_OK) {
        fail(p, 2u);
        s_base[p] = 0;
        return false;
    }
    s_base[p] = dst;
    return true;
}

/* The read over frames has ended (ok) or failed: open the index; the data
 * CRC is checked CRC_STEP bytes an update (all of it on `now`). */
static uint8_t *load_dst(void) { return s_load_area >= 0 ? s_area[s_load_area] : s_region + s_off[s_loading]; }

/* The read over frames is dropped, or failed: its place is free again. */
static void unload(void) {
    if (s_load_area < 0) s_off[s_loading] = -1;
    s_loading = s_load_area = -1;
    s_reading = false;
}

static void loaded(bool ok) {
    const unsigned p = (unsigned)s_loading;
    s_reading = false;
    sor2_res_platform_sync();
    if (!ok || sat_spak_open_index(&s_spak[p], load_dst(), s_size[p]) != SAT_SPAK_OK) {
        fail(p, ok ? 2u : 5u);
        unload();
        return;
    }
    s_crc = 0u;
    s_crc_at = 0u;
}

/* Check CRC_STEP more bytes (or the rest); true when p's check ended
 * (resident or failed). */
static bool checked(bool now) {
    const unsigned p = (unsigned)s_loading;
    const sat_spak_t *const k = &s_spak[p];
    const uint32_t n = now || k->data_bytes - s_crc_at < CRC_STEP ? k->data_bytes - s_crc_at : CRC_STEP;
    s_crc = sat_crc32_update(s_crc, k->data + s_crc_at, n);
    s_crc_at += n;
    if (s_crc_at < k->data_bytes) return false;
    if (s_crc != k->data_crc) {
        fail(p, 2u);
        s_base[p] = 0;
        unload();
        return true;
    }
    s_base[p] = load_dst();
    if (s_load_area >= 0) s_area_pack[s_load_area] = (int8_t)p;
    s_loading = s_load_area = -1;
    return true;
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
    return opened(p, dst);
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

/* The next picture is dark: the display is off (VDP register 1 bit 6, as
 * the game last wrote it) or every colour of the palette the game uploads
 * at the next VBlank ($FFEC00, 64 words) is black. */
static bool dark(void) {
    if ((sor2_vdp_port_state()->reg[1] & 0x40u) == 0u) return true;
    for (uint32_t k = 0; k < 64u; k++) {
        if ((sor2_r16(0xFFFFEC00u + 2u * k) & 0x0EEEu) != 0u) return false;
    }
    return true;
}

static int8_t kind_pack(uint16_t kind) { return kind <= 6u && (kind & 1u) == 0u ? (int8_t)(SOR2_RES_P_MAX + kind / 2u) : -1; }

/* Hand sor2_data every resident pack, opened where it now is. */
static void publish(void) {
    sor2_res_platform_sync();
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
}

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
    /* Packs wanted while the same stage plays are read over frames: the game
     * reads them later (INV-005 "live"). Not on a miss: it reads one now. */
    const bool live = !s_force && phase == PH_STAGE && s_phase == PH_STAGE && stage == s_stage;
    if (mode == M_GAME && stage == ENDING_WORD - 2u) s_played8 = true;

    int8_t cur[2]; /* each player's pack once these changes are made */
    for (unsigned i = 0; i < 2u; i++) cur[i] = w[i] >= 0 ? w[i] : s_cur[i];
    bool changed = false;
    if (s_loading >= 0) {
        const bool wanted = s_load_area < 0 ? (want >> s_loading & 1u) != 0u
                                             : cur[0] == s_loading || cur[1] == s_loading;
        if (!wanted) { /* not wanted any more (a join's cursor moved on) */
            if (s_reading) sor2_res_platform_cancel();
            unload();
        } else if (s_reading) {
            const int st = sor2_res_platform_poll();
            if (st <= 0) loaded(st == 0);
        } else if (checked(false)) {
            changed = true;
        }
    }
    /* Changes the game reads at once wait for a dark picture (it reads a
     * new stage's data a tick or two after the screen goes black), unless
     * a lookup missed: then everything goes now. */
    bool sync = false;
    for (unsigned i = 0; i < 2u; i++) {
        const int8_t p = cur[i];
        if (p >= 0 && s_area_pack[0] != p && s_area_pack[1] != p && !live) sync = true;
    }
    for (unsigned p = 0; p < SOR2_RES_PACKS; p++) {
        const bool obj = p >= SOR2_RES_OBJ1 && p < SOR2_RES_OBJ1 + 7u;
        if ((want >> p & 1u) && s_off[p] < 0 && !(live && obj)) sync = true;
    }
    if (sync && !s_force && !dark()) {
        if (changed) publish();
        return changed;
    }
    s_phase = phase;
    s_stage = (uint8_t)stage;

    /* Player areas first: leaving select copies from the region before it
     * changes. A player out of play keeps its pack. */
    for (unsigned i = 0; i < 2u; i++) {
        if (w[i] >= 0) s_cur[i] = w[i];
    }
    for (unsigned i = 0; i < 2u; i++) {
        const int8_t p = s_cur[i];
        if (p < 0 || s_area_pack[0] == p || s_area_pack[1] == p || p == s_loading) continue;
        if (live && s_loading >= 0) continue; /* one read over frames at a time */
        unsigned a = 0;
        while (a < 2u && (a == (unsigned)s_load_area ||
                          (s_area_pack[a] >= 0 && (s_area_pack[a] == s_cur[0] || s_area_pack[a] == s_cur[1])))) {
            a++;
        }
        if (a == 2u || sectors((unsigned)p) > AREA) {
            fail((unsigned)p, 3u);
            continue;
        }
        s_area_pack[a] = -1; /* its old pack is gone */
        changed = true;
        /* A player joining during play: read over frames (INV-005 "mid-stage
         * join"), the request following the picker's cursor. */
        if (live && sor2_res_where((unsigned)p) == 0 && sor2_res_platform_request((unsigned)p, s_area[a], s_size[p])) {
            s_loading = p;
            s_load_area = (int8_t)a;
            s_reading = true;
            s_stats.requests++;
            s_stats.loads++;
            s_stats.bytes += s_size[p];
            continue;
        }
        if (fill((unsigned)p, s_area[a])) s_area_pack[a] = p;
    }
    for (unsigned p = 0; p < SOR2_RES_PACKS; p++) {
        if (s_off[p] >= 0 && (int8_t)p != s_loading && !(want >> p & 1u)) {
            s_off[p] = -1;
            changed = true;
        }
    }
    for (unsigned p = 0; p < SOR2_RES_PACKS; p++) {
        if (!(want >> p & 1u) || s_off[p] >= 0) continue;
        const bool obj = p >= SOR2_RES_OBJ1 && p < SOR2_RES_OBJ1 + 7u;
        if (live && obj && s_loading >= 0) continue; /* one read over frames at a time */
        if (s_size[p] == 0u || !place(p)) {
            fail(p, 4u);
            continue;
        }
        const int32_t o = s_off[p];
        if (live && obj && sor2_res_platform_request(p, s_region + o, s_size[p])) {
            s_loading = (int8_t)p; /* s_off[p] holds its place */
            s_reading = true;
            s_stats.requests++;
            s_stats.loads++;
            s_stats.bytes += s_size[p];
            continue;
        }
        s_off[p] = -1; /* not resident while it is filled */
        if (fill(p, s_region + o)) s_off[p] = o;
        changed = true;
    }
    if (!changed) return false;
    publish();
    return true;
}

bool sor2_pack_miss(void) {
    if (s_region == 0) return false;
    s_stats.misses++;
    if (s_loading >= 0) { /* the game may read it now: finish the read and its check */
        s_stats.waits++;
        if (s_reading) loaded(sor2_res_platform_wait());
        if (s_loading >= 0) (void)checked(true);
    }
    s_force = true;
    (void)sor2_res_update();
    s_force = false;
    publish();
    return true;
}
