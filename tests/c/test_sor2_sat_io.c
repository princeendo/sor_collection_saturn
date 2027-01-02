/*
 * SoR2's Saturn I/O shim (src/sor2/saturn/sor2_sat_io.c) against the
 * reference bus (tools/host_ref/mdrt/md_bus.c), synthetic data only.
 *
 * The lifted pad readers ($0019AE -> $0019CC -> $0019DC, src/sor2/game/
 * sor2_io_pads.c; their parity with the 68000 code is checked by
 * tests/parity) run twice a frame on the same work RAM: once with their
 * device accesses on md_bus (pads set with md_system_set_pad), once on the
 * shim (pads from SMPC-style Saturn button words through sat_pad's Classic
 * profile and sor2_sat_pad_from_actions). After every frame the whole work
 * RAM must be equal, and the device reads in the same order with the same
 * answers. Both pad kinds are checked: a six-button pad must read as the
 * reference's three-button pad to a reader that makes one TH cycle a frame.
 *
 * Also: the six-button protocol over several TH cycles, the version
 * register, the Z80 bus, the VDP status read (which cancels a waiting
 * first command word), and the fault on an address the shim does not
 * answer.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "md_bus.h"
#include "sat_bup.h"
#include "sat_pad.h"
#include "sor2_game.h"
#include "sor2_sat.h"

#define CHECK(cond)                                                                                \
    do {                                                                                           \
        if (!(cond)) {                                                                             \
            fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #cond);              \
            exit(1);                                                                               \
        }                                                                                          \
    } while (0)

uint8_t g_wram[SOR_GAME_WRAM_SIZE];

static uint8_t s_md_wram[MD_WRAM_SIZE];
static uint8_t s_md_vram[MD_VRAM_SIZE];
static uint8_t s_md_rom[0x400];
static md_system_t *s_md;

/* Which side answers sor2_dev_*: the reference bus or the shim. */
static bool s_use_ref;

/* The device reads of one run, in order: address, size, answer. */
enum { LOG_MAX = 64 };
typedef struct {
    uint32_t n;
    uint32_t addr[LOG_MAX], size[LOG_MAX], value[LOG_MAX];
} read_log_t;
static read_log_t *s_log;

static uint32_t s_faults;
static uint32_t s_fault_addr;

const uint8_t *sor2_fault(uint32_t addr, uint32_t len) {
    (void)len;
    s_faults++;
    s_fault_addr = addr;
    static const uint8_t zeros[16];
    return zeros;
}

const uint8_t *sor2_vdp_port_source(uint32_t m68k_addr, uint32_t len) {
    (void)m68k_addr;
    (void)len;
    static const uint8_t zeros[0x10000];
    return zeros;
}

/* A sink that drops every event. */
static void n_regs(void *c, uint8_t r, uint8_t v) { (void)c; (void)r; (void)v; }
static void n_bytes(void *c, uint16_t d, const uint8_t *b, uint32_t n) { (void)c; (void)d; (void)b; (void)n; }
static void n_words(void *c, uint8_t i, const uint8_t *w, uint32_t n) { (void)c; (void)i; (void)w; (void)n; }
static void n_fill(void *c, uint16_t d, uint8_t b, uint32_t n, uint8_t inc) {
    (void)c; (void)d; (void)b; (void)n; (void)inc;
}
static void n_copy(void *c, uint16_t d, uint16_t s, uint32_t n, uint8_t inc) {
    (void)c; (void)d; (void)s; (void)n; (void)inc;
}
static const sor2_vdp_sink_t k_null_sink = { n_regs, n_bytes, n_words, n_words, n_fill, n_copy, NULL };

static uint32_t ref_read(uint32_t addr, uint8_t size) {
    m68k_bus_t *bus = &s_md->cpu.bus;
    if (size == 1u) return bus->read8(bus->bus_ctx, addr);
    if (size == 4u) return bus->read32(bus->bus_ctx, addr);
    return bus->read16(bus->bus_ctx, addr);
}

static void ref_write(uint32_t addr, uint32_t value, uint8_t size) {
    m68k_bus_t *bus = &s_md->cpu.bus;
    if (size == 1u) {
        bus->write8(bus->bus_ctx, addr, (uint8_t)value);
    } else {
        bus->write16(bus->bus_ctx, addr, (uint16_t)value);
    }
}

uint32_t sor2_dev_read(uint32_t addr, uint8_t size) {
    const uint32_t v = s_use_ref ? ref_read(addr, size) : sor2_sat_io_read(addr, size);
    if (s_log != NULL && s_log->n < LOG_MAX) {
        s_log->addr[s_log->n] = addr;
        s_log->size[s_log->n] = size;
        s_log->value[s_log->n] = v;
        s_log->n++;
    }
    return v;
}

void sor2_dev_write(uint32_t addr, uint32_t value, uint8_t size) {
    if (s_use_ref) {
        ref_write(addr, value, size);
    } else {
        sor2_sat_io_write(addr, value, size);
    }
}

/* Saturn digital pad word (SMPC, active high) -> the reference's MD_BTN_*
 * mask, written out independently of the shim: A, B, C, Start, D-pad. */
static uint16_t md_from_saturn(uint16_t raw) {
    uint16_t m = 0u;
    if (raw & SAT_BTN_UP) m |= MD_BTN_UP;
    if (raw & SAT_BTN_DOWN) m |= MD_BTN_DOWN;
    if (raw & SAT_BTN_LEFT) m |= MD_BTN_LEFT;
    if (raw & SAT_BTN_RIGHT) m |= MD_BTN_RIGHT;
    if (raw & SAT_BTN_A) m |= MD_BTN_A;
    if (raw & SAT_BTN_B) m |= MD_BTN_B;
    if (raw & SAT_BTN_C) m |= MD_BTN_C;
    if (raw & SAT_BTN_START) m |= MD_BTN_START;
    return m;
}

static uint32_t s_rng = 0x2545F491u;
static uint32_t rnd(void) {
    s_rng ^= s_rng << 13;
    s_rng ^= s_rng >> 17;
    s_rng ^= s_rng << 5;
    return s_rng;
}

/* A Saturn pad word: random buttons, often none or a held run. */
static uint16_t random_raw(uint16_t prev) {
    switch (rnd() % 4u) {
    case 0: return 0u;
    case 1: return prev;
    default: return (uint16_t)(rnd() & 0xFFF8u); /* every button, X/Y/Z/L/R and both of a D-pad axis included */
    }
}

static void boot_both(uint8_t *ref_wram, uint8_t *sat_wram) {
    memset(s_md, 0, sizeof(*s_md));
    md_system_init(s_md, s_md_wram, s_md_vram, s_md_rom, sizeof(s_md_rom), false);
    sor2_sat_io_reset();
    memset(g_wram, 0, sizeof(g_wram));
    s_use_ref = true;
    sor2_init_io_ports(); /* $001998: the three control ports to $40 */
    memcpy(ref_wram, g_wram, SOR_GAME_WRAM_SIZE);
    s_use_ref = false;
    sor2_init_io_ports();
    memcpy(sat_wram, g_wram, SOR_GAME_WRAM_SIZE);
}

/* `frames` frames of the VBlank handler's pad read on both sides. */
static void pads_against_reference(bool six, unsigned frames) {
    static uint8_t ref_wram[SOR_GAME_WRAM_SIZE];
    static uint8_t sat_wram[SOR_GAME_WRAM_SIZE];
    boot_both(ref_wram, sat_wram);
    sor2_sat_io_set_six_button(six);
    sat_pad_state_t pad;
    memset(&pad, 0, sizeof(pad));
    const uint8_t profile[2] = { SAT_PAD_PROFILE_CLASSIC, SAT_PAD_PROFILE_CLASSIC };
    uint16_t raw[2] = { 0u, 0u };
    unsigned pressed_seen = 0u;
    unsigned same_seen = 0u;
    for (unsigned f = 0; f < frames; f++) {
        for (unsigned p = 0; p < 2u; p++) raw[p] = random_raw(raw[p]);
        /* The reference: Genesis buttons straight from the Saturn word. */
        md_system_set_pad(s_md, 0u, md_from_saturn(raw[0]));
        md_system_set_pad(s_md, 1u, md_from_saturn(raw[1]));
        read_log_t ref_log = { 0 }, sat_log = { 0 };
        memcpy(g_wram, ref_wram, sizeof(g_wram));
        s_use_ref = true;
        s_log = &ref_log;
        sor2_read_pads_z80_off();
        memcpy(ref_wram, g_wram, sizeof(g_wram));
        /* The Saturn: SMPC word -> sat_pad (Classic) -> the shim. */
        static const uint8_t no_map[2][8];
        sat_pad_update(&pad, raw, false, profile, no_map);
        const uint16_t buttons[2] = { sor2_sat_pad_from_actions(pad.actions[0]),
                                      sor2_sat_pad_from_actions(pad.actions[1]) };
        sor2_sat_io_set_pads(buttons);
        memcpy(g_wram, sat_wram, sizeof(g_wram));
        s_use_ref = false;
        s_log = &sat_log;
        sor2_read_pads_z80_off();
        memcpy(sat_wram, g_wram, sizeof(g_wram));
        s_log = NULL;

        CHECK(ref_log.n == sat_log.n);
        for (uint32_t i = 0; i < ref_log.n; i++) {
            CHECK(ref_log.addr[i] == sat_log.addr[i]);
            CHECK(ref_log.size[i] == sat_log.size[i]);
            if (ref_log.value[i] != sat_log.value[i]) {
                fprintf(stderr, "frame %u read %u at $%06X: reference $%02X, shim $%02X (raw %04X %04X)\n", f,
                        (unsigned)i, (unsigned)ref_log.addr[i], (unsigned)ref_log.value[i],
                        (unsigned)sat_log.value[i], raw[0], raw[1]);
                exit(1);
            }
        }
        if (memcmp(ref_wram, sat_wram, sizeof(ref_wram)) != 0) {
            for (uint32_t a = 0; a < SOR_GAME_WRAM_SIZE; a++) {
                if (ref_wram[a] != sat_wram[a]) {
                    fprintf(stderr, "frame %u: $FF%04X reference %02X shim %02X\n", f, (unsigned)a, ref_wram[a],
                            sat_wram[a]);
                }
            }
            exit(1);
        }
        pressed_seen += ref_wram[0xFC09u] != 0u;
        same_seen += ref_wram[0xFC6Du] == 0xFFu;
    }
    CHECK(s_faults == 0u);
    CHECK(pressed_seen > frames / 4u); /* the comparison saw new presses */
    CHECK(same_seen > 0u);             /* and the readers' equal-halves byte set */
}

/* The six-button protocol over four TH cycles in one frame. */
static void six_button_protocol(void) {
    sor2_sat_io_reset();
    /* TH an input (control port 0): pulled high whatever the data register
     * holds, and output bits read back the data register (bit 7 here). */
    const uint16_t none[2] = { 0u, 0u };
    sor2_sat_io_set_pads(none);
    sor2_sat_io_write(0xA10003u, 0x80u, 1u);
    CHECK(sor2_sat_io_read(0xA10003u, 1u) == 0x7Fu);
    sor2_sat_io_write(0xA10009u, 0xC0u, 1u);
    CHECK(sor2_sat_io_read(0xA10003u, 1u) == 0xB3u); /* 1 0 S A 0 0 D U, none pressed */
    sor2_sat_io_reset();
    sor2_sat_io_write(0xA10009u, 0x40u, 1u);
    const uint16_t b[2] = { SOR2_PAD_START | SOR2_PAD_C | SOR2_PAD_X | SOR2_PAD_Z | SOR2_PAD_UP, 0u };
    sor2_sat_io_set_pads(b);
    uint8_t low[4], high[4];
    for (unsigned c = 0; c < 4u; c++) {
        sor2_sat_io_write(0xA10003u, 0x00u, 1u);
        low[c] = (uint8_t)sor2_sat_io_read(0xA10003u, 1u);
        sor2_sat_io_write(0xA10003u, 0x40u, 1u);
        high[c] = (uint8_t)sor2_sat_io_read(0xA10003u, 1u);
    }
    /* TH low: 0 0 S A 0 0 D U; cycle 3 S A 0 0 0 0; cycle 4 S A 1 1 1 1. */
    CHECK(low[0] == 0x12u && low[1] == 0x12u && low[2] == 0x10u && low[3] == 0x1Fu);
    /* TH high: 0 1 C B R L D U; after the third rising edge C B M X Y Z
     * (Genesis Plus GX's gamepad steps 3, 5, 7); after the fourth as before. */
    CHECK(high[0] == 0x5Eu && high[1] == 0x5Eu && high[3] == 0x5Eu);
    CHECK(high[2] == 0x5Au); /* C 0, B 1, M 1, X 0, Y 1, Z 0 */
    /* A new frame restarts the count. */
    sor2_sat_io_set_pads(b);
    sor2_sat_io_write(0xA10003u, 0x00u, 1u);
    CHECK(sor2_sat_io_read(0xA10003u, 1u) == 0x12u);
    /* Three-button pads never answer the extra cycles. */
    sor2_sat_io_set_six_button(false);
    for (unsigned c = 0; c < 4u; c++) {
        sor2_sat_io_write(0xA10003u, 0x00u, 1u);
        CHECK(sor2_sat_io_read(0xA10003u, 1u) == 0x12u);
        sor2_sat_io_write(0xA10003u, 0x40u, 1u);
        CHECK(sor2_sat_io_read(0xA10003u, 1u) == 0x5Eu);
    }
}

/* The mapping: Saturn A/B/C/X/Y/Z/Start to Genesis, L and R to Mode. */
static void mapping(void) {
    const struct {
        uint16_t sat, pad;
    } k[] = {
        { SAT_BTN_A, SOR2_PAD_A },         { SAT_BTN_B, SOR2_PAD_B },       { SAT_BTN_C, SOR2_PAD_C },
        { SAT_BTN_X, SOR2_PAD_X },         { SAT_BTN_Y, SOR2_PAD_Y },       { SAT_BTN_Z, SOR2_PAD_Z },
        { SAT_BTN_START, SOR2_PAD_START }, { SAT_BTN_UP, SOR2_PAD_UP },     { SAT_BTN_DOWN, SOR2_PAD_DOWN },
        { SAT_BTN_LEFT, SOR2_PAD_LEFT },   { SAT_BTN_RIGHT, SOR2_PAD_RIGHT }, { SAT_BTN_L, SOR2_PAD_MODE },
        { SAT_BTN_R, SOR2_PAD_MODE },
    };
    for (size_t i = 0; i < sizeof(k) / sizeof(k[0]); i++) {
        CHECK(sor2_sat_pad_from_actions(sat_pad_map(k[i].sat, SAT_PAD_PROFILE_CLASSIC, NULL)) == k[i].pad);
    }
    /* 6-button QoL (M2.3-user): X is SoR2's B + C together; Classic X is
     * the Genesis X, which SoR2 does not read. */
    CHECK(sor2_sat_pad_from_actions(sat_pad_map(SAT_BTN_X, SAT_PAD_PROFILE_QOL, NULL)) == (SOR2_PAD_B | SOR2_PAD_C));
    CHECK(sor2_sat_pad_from_actions(sat_pad_map(SAT_BTN_X, SAT_PAD_PROFILE_CLASSIC, NULL)) == SOR2_PAD_X);
    CHECK(sor2_sat_pad_from_actions(sat_pad_map(SAT_BTN_A | SAT_BTN_B | SAT_BTN_C, SAT_PAD_PROFILE_QOL, NULL)) ==
          (SOR2_PAD_A | SOR2_PAD_B | SOR2_PAD_C));
}

static void other_devices(void) {
    sor2_sat_io_reset();
    CHECK(sor2_sat_io_read(0xA10001u, 1u) == 0xA0u);
    /* The reference answers the same for a US cartridge. */
    memset(s_md, 0, sizeof(*s_md));
    md_system_init(s_md, s_md_wram, s_md_vram, s_md_rom, sizeof(s_md_rom), false);
    CHECK(ref_read(0xA10001u, 1u) == SOR2_SAT_VERSION);
    /* A Japanese console: the edition picks the byte, and a reset keeps it. */
    CHECK(sor2_sat_version_for(ED_SOR2_JP) == 0x20u && sor2_sat_version_for(ED_SOR2_EU) == 0xA0u &&
          sor2_sat_version_for(ED_SOR2_USA) == 0xA0u);
    sor2_sat_io_set_version(sor2_sat_version_for(ED_SOR2_JP));
    sor2_sat_io_reset();
    CHECK(sor2_sat_io_read(0xA10001u, 1u) == 0x20u);
    memset(s_md, 0, sizeof(*s_md));
    md_system_init(s_md, s_md_wram, s_md_vram, s_md_rom, sizeof(s_md_rom), true);
    CHECK(ref_read(0xA10001u, 1u) == SOR2_SAT_VERSION_JP);
    sor2_sat_io_set_version(SOR2_SAT_VERSION);
    /* The Z80 bus: granted at once. */
    sor2_sat_io_write(0xA11100u, 0x0100u, 2u);
    CHECK((sor2_sat_io_read(0xA11100u, 1u) & 1u) == 0u);
    CHECK((sor2_sat_io_read(0xA11100u, 2u) & 0x100u) == 0u);
    sor2_sat_io_write(0xA11200u, 0x0100u, 2u);
    CHECK(sor2_sat_io_stats()->z80_requests == 1u && sor2_sat_io_stats()->z80_resets == 1u);
    /* The control port read cancels a waiting first command word. */
    sor2_vdp_port_init(&k_null_sink);
    sor2_sat_io_write(0xC00004u, 0x4000u, 2u);
    CHECK(sor2_vdp_port_state()->pending);
    CHECK(sor2_sat_io_read(0xC00004u, 2u) == 0x3600u);
    CHECK(!sor2_vdp_port_state()->pending);
    CHECK(sor2_sat_io_read(0xC00005u, 1u) == 0x00u && sor2_sat_io_read(0xC00004u, 1u) == 0x36u);
    /* Register writes reach the decoder through any mirror. */
    sor2_sat_io_write(0xC80304u, 0x8104u, 2u); /* mode 5: every register writable */
    sor2_sat_io_write(0xC80304u, 0x8F02u, 2u);
    CHECK(sor2_vdp_port_state()->reg[15] == 0x02u);
    /* The reset's I/O ($000208): the control ports read back what was
     * written (0 at power on), a long read at $A10008 is two word reads,
     * each with the byte low, as the reference answers. */
    s_faults = 0u;
    sor2_sat_io_reset();
    CHECK(sor2_sat_io_read(0xA10008u, 4u) == 0u && sor2_sat_io_read(0xA1000Cu, 2u) == 0u &&
          sor2_sat_io_read(0xA1000Du, 1u) == 0u);
    CHECK(ref_read(0xA10008u, 4u) == 0u && ref_read(0xA1000Cu, 2u) == 0u && ref_read(0xA1000Du, 1u) == 0u);
    sor2_sat_io_write(0xA10009u, 0x40u, 1u);
    sor2_sat_io_write(0xA1000Bu, 0x40u, 1u);
    sor2_sat_io_write(0xA1000Du, 0x40u, 1u);
    ref_write(0xA10009u, 0x40u, 1u);
    ref_write(0xA1000Bu, 0x40u, 1u);
    ref_write(0xA1000Du, 0x40u, 1u);
    CHECK(sor2_sat_io_read(0xA10008u, 4u) == 0x00400040u && ref_read(0xA10008u, 4u) == 0x00400040u);
    CHECK(sor2_sat_io_read(0xA1000Cu, 2u) == 0x40u && ref_read(0xA1000Cu, 2u) == 0x40u);
    CHECK(sor2_sat_io_read(0xA1000Du, 1u) == 0x40u && ref_read(0xA1000Du, 1u) == 0x40u);
    /* TMSS and the PSG: accepted and counted, nothing reaches the decoder. */
    sor2_vdp_port_init(&k_null_sink);
    const uint32_t data_writes = sor2_vdp_port_stats()->data_writes;
    sor2_sat_io_write(0xA14000u, 0x53454741u, 4u);
    sor2_sat_io_write(0xC00011u, 0x9Fu, 1u);
    sor2_sat_io_write(0xC00011u, 0xFFu, 1u);
    CHECK(sor2_sat_io_stats()->tmss_writes == 1u && sor2_sat_io_stats()->psg_writes == 2u);
    CHECK(sor2_vdp_port_stats()->data_writes == data_writes && s_faults == 0u);
    /* Anything else is a fault with its address. */
    (void)sor2_sat_io_read(0xA00000u, 1u);
    CHECK(s_faults == 1u && s_fault_addr == 0xA00000u);
    sor2_sat_io_write(0xA13000u, 0u, 2u);
    CHECK(s_faults == 2u && s_fault_addr == 0xA13000u);
    (void)sor2_sat_io_read(0xC00000u, 2u); /* the data port: no VRAM kept */
    CHECK(s_faults == 3u && s_fault_addr == 0xC00000u);
    (void)sor2_sat_io_read(0xC00008u, 2u); /* the HV counter */
    CHECK(s_faults == 4u && sor2_sat_io_stats()->faults == 4u);
    s_faults = 0u;
}

/* The mode table's handlers, the only cartridge bytes sor2_sat_save.c reads. */
static uint8_t s_cart[0x1200];
const uint8_t *sor2_data(uint32_t addr, uint32_t len) {
    CHECK(addr + len <= sizeof(s_cart));
    return s_cart + addr;
}

static void set_mode(uint16_t mode, uint32_t handler) {
    uint8_t *p = s_cart + 0x118Cu + mode;
    p[0] = (uint8_t)(handler >> 24); p[1] = (uint8_t)(handler >> 16);
    p[2] = (uint8_t)(handler >> 8); p[3] = (uint8_t)handler;
    sor2_w16(0xFFFFFC02u, mode);
}

/* SOR_COLL_01's SoR2 part (M2.3-user). */
static void save_hooks(void) {
    memset(g_wram, 0, sizeof(g_wram));
    uint8_t rows[SAT_SAVE_SOR2_ROWS] = { 0 };
    sor2_w8(0xFFFFFD30u, 0x12u); /* the cartridge's table */
    sor2_save_rows_in(rows);     /* none saved: kept */
    CHECK(sor2_r8(0xFFFFFD30u) == 0x12u);
    CHECK(sor2_save_rows_out(rows) && rows[0] == 0x12u && !sor2_save_rows_out(rows));
    rows[159] = 0x77u;
    sor2_save_rows_in(rows);
    CHECK(sor2_r8(0xFFFFFDCFu) == 0x77u && !sor2_save_rows_out(rows));

    uint8_t high[8] = { 0 };
    set_mode(0x08u, 0x005DB4u); /* the demo: never counts */
    sor2_w16(0xFFFFFC42u, 4u);
    sor2_w16(0xFFFFEF00u, 1u);
    sor2_w16(0xFFFFEF0Cu, 6u);
    CHECK(!sor2_save_track_stage(high) && !sor2_save_in_play());
    set_mode(0x20u, 0x00762Cu); /* the stage frame, stage 3, player 1 kind 6 */
    CHECK(sor2_save_in_play() && sor2_save_track_stage(high) && high[3] == 3u && !sor2_save_track_stage(high));
    sor2_w16(0xFFFFFC42u, 2u); /* a lower stage keeps the highest */
    CHECK(!sor2_save_track_stage(high) && high[3] == 3u);
    sor2_w16(0xFFFFF000u, 0x32u); /* player 2 out of play */
    sor2_w16(0xFFFFFC42u, 0x10u); /* the ending */
    CHECK(!sor2_save_track_stage(high));
    sor2_w16(0xFFFFFC42u, 0x0Eu);
    sor2_w16(0xFFFFF000u, 0x05u); /* player 2 in play, kind 0 */
    CHECK(sor2_save_track_stage(high) && high[0] == 8u && high[3] == 8u);
}

/* The pause menu over SoR2's own pause (M2.3-user step 4). */
static const char *s_fault;
const char *sat_audio_fault_line(void) { return s_fault; }
/* The stage script's object ($FFFA40): its limit and mode. */
static void script(uint16_t limit, uint16_t mode) {
    sor2_w16(0xFFFFFA4Au, limit);
    sor2_w16(0xFFFFFA4Eu, mode);
}

/* A Start in the time over's 121 frames ($007986) sets the byte, which outlives them: the menu
 * rises with the paused frame, however many Starts came before it (M2.3-pause-timeover). */
static void pause_time_over(void) {
    sor2_pause_t p = { 0 };
    uint8_t prof[2] = { SAT_PAD_PROFILE_QOL, SAT_PAD_PROFILE_QOL };
    set_mode(0x14u, 0x00762Cu);
    script(0x0780u, 2u);
    sor2_w8(0xFFFFFC3Fu, 0u);
    for (unsigned tick = 0; tick < 121u; tick++) {
        uint16_t a[2] = { tick == 20u || tick == 40u ? SAT_ACT_START : 0u, 0u };
        const uint16_t pressed = a[0];
        CHECK(sor2_pause_input(&p, a, prof) == SOR2_PAUSE_PLAY && a[0] == pressed); /* the game gets every press */
        if (a[0] != 0u) sor2_w8(0xFFFFFC3Fu, 0xFFu); /* $00B4CC */
        sor2_pause_after(&p, sor2_pause_flag());
        CHECK(!p.up);
    }
    script(0x0780u, 0u); /* $007802 */
    sor2_pause_after(&p, sor2_pause_flag());
    CHECK(p.up);
    for (unsigned i = 0; i < 3u; i++) { /* a resume the game did not take: the menu stays with the pause */
        uint16_t a[2] = { i == 2u ? SAT_ACT_START : 0u, 0u };
        CHECK(sor2_pause_input(&p, a, prof) == (i == 2u ? SOR2_PAUSE_RESUME : SOR2_PAUSE_HOLD));
    }
    CHECK(!p.up);
    sor2_pause_after(&p, sor2_pause_flag());
    CHECK(p.up);
    sor2_w8(0xFFFFFC3Fu, 0u);
}

static void pause_menu(void) {
    memset(g_wram, 0, sizeof(g_wram));
    set_mode(0x20u, 0x00762Cu);
    CHECK(!sor2_pause_flag());
    sor2_w8(0xFFFFFC3Fu, 0xFFu);
    script(0x05A0u, 0u);
    CHECK(!sor2_pause_flag()); /* a fade: the byte alone */
    script(0x0780u, 4u);
    CHECK(!sor2_pause_flag()); /* the game over ($007AA4) */
    script(0x0780u, 0u);
    CHECK(sor2_pause_flag()); /* the paused frame ($007802) */
    sor2_w8(0xFFFFFC3Fu, 0u);
    CHECK(!sor2_pause_flag());
    sor2_w8(0xFFFFFC3Fu, 0xFFu);
    set_mode(0x08u, 0x005DB4u); /* the demo, and the duel's round end, which sets the object alike: never */
    CHECK(!sor2_pause_flag());

    sor2_pause_t p = { 0 };
    uint8_t around[4] = { 9u, SAT_PAD_PROFILE_QOL, SAT_PAD_PROFILE_QOL, 9u }, *const prof = around + 1; /* 9: not the menu's */
    const char *lines[SOR2_PAUSE_ROWS];
    uint16_t a[2] = { SAT_ACT_B, 0u };
    CHECK(sor2_pause_input(&p, a, prof) == SOR2_PAUSE_PLAY && a[0] == SAT_ACT_B);
    sor2_pause_after(&p, true);
    CHECK(p.up);
#define STEP(a0, a1, want) (a[0] = (a0), a[1] = (a1), sor2_pause_input(&p, a, prof) == (want))
    CHECK(STEP(SAT_ACT_START, 0u, SOR2_PAUSE_HOLD) && a[0] == 0u && p.open && p.row == 0u);
    CHECK(sor2_pause_lines(&p, prof, lines) == 4u && strcmp(lines[1], "1P PAD  QOL") == 0);
    s_fault = "R1 S0"; /* a fifth line, which the cursor never reaches (the wrap below) */
    CHECK(sor2_pause_lines(&p, prof, lines) == 5u && lines[4] == s_fault && strcmp(lines[3], "RETURN TO SHELF") == 0);
    s_fault = NULL;
    CHECK(STEP(0u, 0u, SOR2_PAUSE_HOLD));
    CHECK(STEP(SAT_ACT_LEFT, SAT_ACT_RIGHT, SOR2_PAUSE_HOLD) && around[0] == 9u); /* RESUME has no profile either */
    CHECK(STEP(SAT_ACT_DOWN, 0u, SOR2_PAUSE_HOLD) && p.row == 1u);
    CHECK(STEP(SAT_ACT_A, 0u, SOR2_PAUSE_HOLD) && prof[0] == SAT_PAD_PROFILE_CLASSIC && a[0] == 0u);
    CHECK(STEP(SAT_ACT_A, 0u, SOR2_PAUSE_HOLD) && prof[0] == SAT_PAD_PROFILE_CLASSIC); /* held: once */
    CHECK(STEP(0u, SAT_ACT_DOWN, SOR2_PAUSE_HOLD) && p.row == 2u); /* either port moves it */
    CHECK(STEP(0u, SAT_ACT_RIGHT, SOR2_PAUSE_HOLD) && prof[1] == SAT_PAD_PROFILE_CLASSIC);
    CHECK(sor2_pause_lines(&p, prof, lines) == 4u && strcmp(lines[2], "2P PAD  CLASSIC") == 0);
    CHECK(STEP(SAT_ACT_UP, 0u, SOR2_PAUSE_HOLD) && p.row == 1u);
    CHECK(STEP(SAT_ACT_START | SAT_ACT_A, 0u, SOR2_PAUSE_RESUME) && a[0] == SAT_ACT_START && a[1] == 0u);
    CHECK(!p.up && sor2_pause_lines(&p, prof, lines) == 0u);
    sor2_pause_after(&p, false); /* the game unpaused */
    CHECK(STEP(SAT_ACT_A | SAT_ACT_LEFT, 0u, SOR2_PAUSE_PLAY) && a[0] == SAT_ACT_LEFT); /* A held through */
    CHECK(STEP(0u, 0u, SOR2_PAUSE_PLAY) && STEP(SAT_ACT_A, 0u, SOR2_PAUSE_PLAY) && a[0] == SAT_ACT_A);

    sor2_pause_after(&p, true);
    CHECK(STEP(SAT_ACT_START, 0u, SOR2_PAUSE_HOLD) && p.row == 0u);
    CHECK(STEP(SAT_ACT_UP, 0u, SOR2_PAUSE_HOLD) && p.row == 3u); /* wraps */
    CHECK(STEP(SAT_ACT_LEFT, SAT_ACT_LEFT, SOR2_PAUSE_HOLD) && a[1] == 0u); /* port 2 is held at zero too */
    CHECK(prof[0] == SAT_PAD_PROFILE_CLASSIC && prof[1] == SAT_PAD_PROFILE_CLASSIC && prof[2] == 9u); /* the last row has no profile */
    CHECK(STEP(0u, SAT_ACT_C, SOR2_PAUSE_RETURN));

    CHECK(STEP(0u, SAT_ACT_UP, SOR2_PAUSE_HOLD) && p.row == 2u && STEP(0u, SAT_ACT_UP, SOR2_PAUSE_HOLD) && p.row == 2u);
    CHECK(STEP(0u, SAT_ACT_LEFT, SOR2_PAUSE_HOLD) && prof[1] == SAT_PAD_PROFILE_QOL && prof[0] == SAT_PAD_PROFILE_CLASSIC);
    prof[0] = SAT_PAD_PROFILE_CUSTOM;
    prof[1] = 3u; /* not one of the three */
    CHECK(sor2_pause_lines(&p, prof, lines) == 4u && strcmp(lines[0], "RESUME") == 0 && strcmp(lines[3], "RETURN TO SHELF") == 0);
    CHECK(strcmp(lines[1], "1P PAD  CUSTOM") == 0 && strcmp(lines[2], "2P PAD  QOL") == 0);
    prof[0] = 3u;
    prof[1] = SAT_PAD_PROFILE_CUSTOM;
    CHECK(sor2_pause_lines(&p, prof, lines) == 4u && strcmp(lines[1], "1P PAD  QOL") == 0 && strcmp(lines[2], "2P PAD  CUSTOM") == 0);
    CHECK(STEP(SAT_ACT_UP, 0u, SOR2_PAUSE_HOLD) && STEP(0u, 0u, SOR2_PAUSE_HOLD) && STEP(0u, SAT_ACT_UP, SOR2_PAUSE_HOLD) && p.row == 0u);
    CHECK(STEP(SAT_ACT_B, SAT_ACT_LEFT, SOR2_PAUSE_RESUME) && a[1] == 0u);
    CHECK(STEP(SAT_ACT_DOWN, SAT_ACT_LEFT, SOR2_PAUSE_PLAY) && a[0] == SAT_ACT_DOWN && a[1] == 0u); /* port 2's way held through */

    sor2_pause_after(&p, true);
    CHECK(p.up && STEP(0u, 0u, SOR2_PAUSE_HOLD) && p.open);
    sor2_pause_after(&p, false); /* the game unpaused by itself: the menu goes */
    CHECK(!p.up && STEP(0u, 0u, SOR2_PAUSE_PLAY) && sor2_pause_lines(&p, prof, lines) == 0u);
#undef STEP
}

int main(void) {
    save_hooks();
    pause_menu();
    pause_time_over();
    s_md = calloc(1, sizeof(*s_md));
    CHECK(s_md != NULL);
    sor2_vdp_port_init(&k_null_sink);
    mapping();
    six_button_protocol();
    pads_against_reference(false, 4000u);
    pads_against_reference(true, 4000u);
    other_devices();
    free(s_md);
    printf("sor2_sat_io OK\n");
    return 0;
}
