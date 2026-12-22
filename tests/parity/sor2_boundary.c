/*
 * The platform boundary of the lifted SoR2 code (sor2_game.h), host parity
 * side: a lifted routine's call into the 68000 sound driver runs the
 * cartridge's driver on the interpreter over g_wram, so work RAM matches
 * the reference's. The Saturn build answers the same calls with sat_audio.
 *
 * The driver runs as a nested call: its entry A7 is 4 below the lifted
 * routine's entry A7 (its return address slot), so every push it makes
 * lands where the reference's own nested call pushed, in the stack below
 * the entry A7 that the comparison skips.
 */
#include <stdio.h>
#include <string.h>

#include "replay.h"
#include "sor2_parity_entry.h"

/* Device writes, logged in the reference's format for check(). */
static replay_write_t g_dev_log[REPLAY_MAX_WRITES];
static uint32_t g_dev_count;
static bool g_dev_overflow;
static uint32_t g_dev_reads; /* the candidate's device reads so far */

static const uint8_t *g_rom;
static uint32_t g_rom_size;
static uint32_t g_entry_a7;
static unsigned long g_boundary_failures;

jmp_buf g_sor2_vblank_jmp;
bool g_sor2_vblank_armed;

bool g_sor2_wait_through;
bool g_sor2_wait_dma;
bool g_sor2_wait_tiles;
uint32_t g_sor2_waits;

/* --through-tiles: what VBlank's $0004B2-$00052C, $000554, $0005D4 and
 * $00072C-$00075E do to work RAM when $FFFC4B is clear (each wait of
 * $001A18 clears it): the tiles of $FFEF00, $FFF000 and $FFF100 sent
 * (bit 5 of +$1E cleared) and the colours of the first two (bit 6). The
 * reference's side is sor2_parity.c's wait hook; both use this. */
void sor2_parity_tiles_sent(uint8_t *wram) {
    if (wram[0xFC4Bu] != 0u) return;
    wram[0xEF1Eu] &= (uint8_t)~0x20u;
    wram[0xF01Eu] &= (uint8_t)~0x20u;
    wram[0xF11Eu] &= (uint8_t)~0x20u;
    wram[0xEF1Eu] &= (uint8_t)~0x40u;
    wram[0xF01Eu] &= (uint8_t)~0x40u;
}

void sor2_wait_vblank(void) {
    if (g_sor2_wait_through) {
        sor2_w8(PARITY_WAIT_FLAG, 0u);
        if (g_sor2_wait_dma) sor2_w8(0xFFFFFC54u, (uint8_t)(sor2_r8(0xFFFFFC54u) & ~0x01u));
        if (g_sor2_wait_tiles) sor2_parity_tiles_sent(g_wram);
        g_sor2_waits++;
        return;
    }
    if (!g_sor2_vblank_armed) {
        g_boundary_failures++;
        return;
    }
    g_sor2_vblank_armed = false;
    longjmp(g_sor2_vblank_jmp, 1);
}

void sor2_outside_slice(uint32_t pc) {
    fprintf(stderr, "sor2: $%06X is outside the lifted slice\n", (unsigned)pc);
    g_boundary_failures++;
}

void sor2_parity_boundary_set(const uint8_t *rom, uint32_t rom_size, uint32_t entry_a7) {
    g_rom = rom;
    g_rom_size = rom_size;
    g_entry_a7 = entry_a7;
    g_dev_count = 0u;
    g_dev_overflow = false;
    g_dev_reads = 0u;
}

unsigned long sor2_parity_boundary_failures(void) { return g_boundary_failures; }

/* The boundary's own check (tests/parity/sor2/040008.c) calls the driver
 * at the reference's entry A7, not as a nested call. */
void sor2_parity_boundary_at(uint32_t driver_a7) { g_entry_a7 = driver_a7 + 4u; }

/* The 68000 routine at `pc` with D0 = d0, on g_wram; its device writes
 * are logged as the caller's. */
static void run68k(uint32_t pc, uint32_t d0) {
    static replay_state_t st;
    static replay_result_t res;
    memset(&st, 0, sizeof st);
    st.pc = pc;
    st.d[0] = d0;
    st.sr = 0x2000u;
    st.a[7] = (g_entry_a7 - 4u) | 0xFF000000u;
    memcpy(st.wram, g_wram, sizeof st.wram);
    /* The return address slot: whatever the stack held there, as when the
     * routine's own JSR pushed it; replay_reference stops on the return. */
    memset(&res, 0, sizeof res);
    /* The driver's own device reads (the Z80 bus grant for some requests)
     * continue the caller's answers, as in the reference's one run. */
    replay_read_base = g_dev_reads;
    /* The driver is a JSR'd routine even under an interrupt handler's
     * spec (--interrupt): its return frame is 4 bytes. */
    const uint32_t frame = replay_frame;
    replay_frame = 4u;
    replay_reference(g_rom, g_rom_size, &st, 1000000u, &res);
    replay_frame = frame;
    replay_read_base = 0u;
    if (!res.supported || (res.read_count != 0u && !replay_device_reads)) {
        g_boundary_failures++;
        return;
    }
    /* The driver's own pushes below its entry A7 are dead after it returns
     * (the Saturn build has no 68000 stack): keep what was there. A caller
     * that jumps to the driver (JMP $040008 at the end of a path) runs it
     * 4 bytes higher in the reference, so these bytes can fall below the
     * reference's dead stack. */
    const uint32_t dead_lo = res.stack_low & 0xFFFFu, dead_hi = st.a[7] & 0xFFFFu;
    for (uint32_t i = dead_lo; i < dead_hi; i++) res.end.wram[i] = g_wram[i];
    memcpy(g_wram, res.end.wram, sizeof res.end.wram);
    /* The driver's own device writes and reads are part of the caller's. */
    for (uint32_t i = 0; i < res.write_count; i++) {
        const replay_write_t *w = &res.writes[i];
        if (!w->read) {
            sor2_dev_write(w->addr, w->value, w->size);
        } else if (g_dev_count == sizeof g_dev_log / sizeof g_dev_log[0]) {
            g_dev_overflow = true;
        } else {
            g_dev_reads++;
            g_dev_log[g_dev_count++] = *w;
        }
    }
}

#ifndef PARITY_SOR1 /* SoR1's request entry only writes a queue, and is lifted */
void sor2_sound_request(uint16_t request) { run68k(0x040008u, request); }
#endif

void sor2_sound_driver(uint32_t entry) {
    if (!PARITY_SOUND_FRAME(entry)) {
        fprintf(stderr, "sor2_sound_driver: $%06X is not a driver frame entry\n", (unsigned)entry);
        g_boundary_failures++;
        return;
    }
    run68k(entry, 0u);
}


void sor2_dev_write(uint32_t addr, uint32_t value, uint8_t size) {
    if (g_dev_count == sizeof g_dev_log / sizeof g_dev_log[0]) {
        g_dev_overflow = true;
        return;
    }
    g_dev_log[g_dev_count++] = (replay_write_t){ addr & 0x00FFFFFFu, value, size, 0u };
}

uint32_t sor2_dev_read(uint32_t addr, uint8_t size) {
    if (!replay_device_reads) {
        g_boundary_failures++; /* the spec has no @device-reads */
        return 0u;
    }
    const uint32_t value = replay_device_value(addr, size, g_dev_reads++);
    if (g_dev_count == sizeof g_dev_log / sizeof g_dev_log[0]) {
        g_dev_overflow = true;
        return value;
    }
    g_dev_log[g_dev_count++] = (replay_write_t){ addr & 0x00FFFFFFu, value, size, 1u };
    return value;
}

bool sor2_parity_dev_matches(const replay_result_t *ref) {
    if (g_dev_overflow || ref->read_count != g_dev_reads || ref->write_count != g_dev_count) return false;
    for (uint32_t i = 0; i < g_dev_count; i++) {
        const replay_write_t *x = &ref->writes[i], *y = &g_dev_log[i];
        if (x->addr != y->addr || x->value != y->value || x->size != y->size || x->read != y->read) {
            return false;
        }
    }
    return true;
}
