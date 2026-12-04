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
#include "sor2_game.h"
#include "sor2_parity_entry.h"

static const uint8_t *g_rom;
static uint32_t g_rom_size;
static uint32_t g_entry_a7;
static unsigned long g_boundary_failures;

void sor2_parity_boundary_set(const uint8_t *rom, uint32_t rom_size, uint32_t entry_a7) {
    g_rom = rom;
    g_rom_size = rom_size;
    g_entry_a7 = entry_a7;
}

unsigned long sor2_parity_boundary_failures(void) { return g_boundary_failures; }

/* The boundary's own check (tests/parity/sor2/040008.c) calls the driver
 * at the reference's entry A7, not as a nested call. */
void sor2_parity_boundary_at(uint32_t driver_a7) { g_entry_a7 = driver_a7 + 4u; }

/* The 68000 routine at `pc` with D0 = d0, on g_wram. */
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
    replay_reference(g_rom, g_rom_size, &st, 1000000u, &res);
    if (!res.supported || res.write_count != 0u) {
        g_boundary_failures++;
        return;
    }
    memcpy(g_wram, res.end.wram, sizeof res.end.wram);
}

void sor2_sound_request(uint16_t request) { run68k(0x040008u, request); }
