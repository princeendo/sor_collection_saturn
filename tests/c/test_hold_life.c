/* --hold-life per cartridge (M3.1b-ref, tools/host_ref/mdrt/md_pad_script.h). */
#include <assert.h>
#include <string.h>

#include "md_pad_script.h"

static uint8_t wram[0x10000];

static void put16(uint32_t a, unsigned v) {
    wram[a] = (uint8_t)(v >> 8);
    wram[a + 1u] = (uint8_t)v;
}

static unsigned get16(uint32_t a) { return ((unsigned)wram[a] << 8) | wram[a + 1u]; }

static md_hold_life_fn for_code(const char *code) {
    uint8_t rom[0x200] = { 0 };
    memcpy(rom + 0x180, code, strlen(code));
    return md_hold_life_for(rom, sizeof rom);
}

int main(void) {
    assert(for_code("MK 00001019-00") == md_sor1_hold_life);
    assert(for_code("GM MK-1054 -00") == md_sor2_hold_life);
    assert(for_code("GM MK-1539 -00") == NULL); /* SoR3 */
    uint8_t tiny[0x181] = { 0 };
    tiny[0x180] = 'M';
    assert(md_hold_life_for(tiny, sizeof tiny) == NULL); /* no read past the end */

    /* SoR1: both players, in play only, never a dead or full player. */
    static const struct { unsigned mode, id, life, want; } cases[] = {
        { 0x16u, 0x0100u, 1u, 80u },  { 0x16u, 0x0100u, 79u, 80u }, { 0x16u, 0x0100u, 80u, 80u },
        { 0x16u, 0x0100u, 0u, 0u },   { 0x16u, 0x0000u, 5u, 5u },   { 0x14u, 0x0100u, 5u, 5u },
        { 0x16u, 0x0100u, 0xFFFCu, 0xFFFCu },
    };
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        for (uint32_t obj = 0xB800u; obj <= 0xB880u; obj += 0x80u) {
            memset(wram, 0, sizeof wram);
            put16(0xFF00u, cases[i].mode);
            put16(obj, cases[i].id);
            put16(obj + 0x32u, cases[i].life);
            uint8_t before[0x10000];
            memcpy(before, wram, sizeof wram);
            md_sor1_hold_life(wram);
            assert(get16(obj + 0x32u) == cases[i].want);
            put16(obj + 0x32u, cases[i].life);
            assert(memcmp(before, wram, sizeof wram) == 0); /* nothing else written */
        }
    }
    /* SoR1: the players' fight against each other must be able to end. */
    memset(wram, 0, sizeof wram);
    put16(0xFF00u, 0x16u);
    put16(0xB800u, 0x0100u);
    put16(0xB832u, 5u);
    wram[0xFA43u] = 1u;
    md_sor1_hold_life(wram);
    assert(get16(0xB832u) == 5u);
    return 0;
}
