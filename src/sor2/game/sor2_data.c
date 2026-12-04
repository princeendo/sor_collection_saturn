/*
 * Data at a 68000 address (sor2_game.h): work RAM, or the cartridge bytes
 * CORE_US.PAK holds. Shared by the Saturn build and the host parity tests,
 * which open the same pack.
 */
#include "sat_pak.h"
#include "sor2_game.h"

/* CORE_US.PAK, opened in g_core_pak by the loader (or the host test). */
sat_spak_t g_sor2_core;

/* The platform's fault report for an address no pack holds: the Saturn
 * build halts on its diagnostic screen; the host tests record the fault and
 * get a pointer to zeros back so the run can finish and be reported. */
const uint8_t *sor2_fault(uint32_t addr, uint32_t len);

const uint8_t *sor2_data(uint32_t addr, uint32_t len) {
    addr &= 0x00FFFFFFu;
    if (addr >= 0xFF0000u) {
        if ((addr & 0xFFFFu) + len <= SOR_GAME_WRAM_SIZE) {
            return &g_wram[addr & 0xFFFFu];
        }
    } else {
        uint32_t size;
        const uint8_t *p = sat_spak_lookup(&g_sor2_core, addr, &size);
        if (p != 0 && len <= size) {
            return p;
        }
    }
    return sor2_fault(addr, len);
}
