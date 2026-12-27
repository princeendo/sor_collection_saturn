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
    assert(for_code("GM MK-1539 -00") == md_sor3_hold_life);
    assert(for_code("GM   G-4116-00") == md_sor3_hold_life);
    assert(for_code("GM MK-1563 -00") == NULL); /* another game */
    uint8_t tiny[0x181] = { 0 };
    tiny[0x180] = 'M';
    assert(md_hold_life_for(tiny, sizeof tiny) == NULL); /* no read past the end */
    /* A cartridge that ends one byte before its code does is not that game. */
    uint8_t cut[0x18C] = { 0 };
    memcpy(cut + 0x180, MD_CODE_SOR1, 12u);
    assert(md_rom_is(cut, 0x18Cu, MD_CODE_SOR1) && !md_rom_is(cut, 0x18Bu, MD_CODE_SOR1));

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

    /* SoR3: both players, in play only, living players only, to their own full life. */
    static const struct { unsigned mode, state, life, full, want; } cases3[] = {
        { 0x0Eu, 0x0002u, 1u, 0x34u, 0x34u }, { 0x0Eu, 0x0058u, 7u, 0x34u, 0x34u },
        { 0x0Eu, 0x0002u, 0u, 0x34u, 0u },    { 0x0Eu, 0x0000u, 5u, 0x34u, 5u },
        { 0x0Eu, 0x005Au, 5u, 0x34u, 5u },    { 0x2Cu, 0x0002u, 5u, 0x34u, 5u },
        { 0x10Eu, 0x0002u, 5u, 0x34u, 5u },   { 0x0Eu, 0x0002u, 0xFFu, 0x34u, 0xFFu },
    };
    for (size_t i = 0; i < sizeof cases3 / sizeof cases3[0]; i++) {
        for (uint32_t obj = 0xDF00u; obj <= 0xE000u; obj += 0x100u) {
            memset(wram, 0, sizeof wram);
            put16(0xFB00u, cases3[i].mode);
            put16(obj, cases3[i].state);
            wram[obj + 0x6Cu] = (uint8_t)cases3[i].life;
            wram[obj + 0x6Du] = (uint8_t)cases3[i].full;
            uint8_t before[0x10000];
            memcpy(before, wram, sizeof wram);
            md_sor3_hold_life(wram);
            assert(wram[obj + 0x6Cu] == cases3[i].want);
            wram[obj + 0x6Cu] = (uint8_t)cases3[i].life;
            assert(memcmp(before, wram, sizeof wram) == 0);
        }
    }

    /* --start-stage on SoR3: at the menu's set-up, unless it follows the options. */
    uint8_t rom[0x200] = { 0 };
    memcpy(rom + 0x180, "GM   G-4116-00", 14u);
    static const struct { unsigned last, mode, stage, want_stage, want_section; } starts[] = {
        { 0x0Au, 0x18u, 1u, 0u, 0u }, { 0x0Au, 0x18u, 6u, 5u, 0u }, { 0x0Au, 0x18u, 7u, 6u, 1u },
        { 0x0Au, 0x18u, 8u, 7u, 1u }, { 0x0Au, 0x18u, 9u, 9u, 9u }, { 0x0Au, 0x18u, 0u, 9u, 9u },
        { 0x1Eu, 0x18u, 3u, 9u, 9u }, { 0x18u, 0x18u, 3u, 9u, 9u }, { 0x0Au, 0x0Eu, 3u, 9u, 9u },
    };
    for (size_t i = 0; i < sizeof starts / sizeof starts[0]; i++) {
        unsigned last = starts[i].last;
        memset(wram, 0, sizeof wram);
        put16(0xFB00u, starts[i].mode);
        put16(0xFB02u, 0x0909u);
        put16(0xFB04u, 0x0909u);
        md_start_stage(wram, rom, sizeof rom, 100u, starts[i].stage, &last);
        assert(get16(0xFB04u) == (starts[i].want_stage == 9u ? 0x0909u : starts[i].want_stage));
        assert(get16(0xFB02u) == (starts[i].want_section == 9u ? 0x0909u : starts[i].want_section));
        assert(starts[i].stage < 1u || starts[i].stage > 8u || last == starts[i].mode);
    }

    /* SoR1: when the menu opens (mode $10), unless it follows the options ($12). */
    memcpy(rom + 0x180, "MK 00001019-00", 14u);
    static const struct { unsigned last, mode, stage, want; } starts1[] = {
        { 0x0Au, 0x10u, 1u, 0u }, { 0x0Au, 0x10u, 8u, 7u }, { 0x0Au, 0x10u, 9u, 9u },
        { 0x12u, 0x10u, 3u, 9u }, { 0x10u, 0x10u, 3u, 9u }, { 0x0Au, 0x16u, 3u, 9u },
    };
    for (size_t i = 0; i < sizeof starts1 / sizeof starts1[0]; i++) {
        unsigned last = starts1[i].last;
        memset(wram, 0, sizeof wram);
        put16(0xFF00u, starts1[i].mode);
        put16(0xFF02u, 0x0909u);
        md_start_stage(wram, rom, sizeof rom, 1u, starts1[i].stage, &last);
        assert(get16(0xFF02u) == (starts1[i].want == 9u ? 0x0909u : starts1[i].want));
        assert(starts1[i].stage > 8u || last == starts1[i].mode);
    }

    /* SoR2: after frame 1 only. */
    memcpy(rom + 0x180, "GM MK-1054 -00", 14u);
    for (unsigned frame = 0u; frame < 4u; frame++) {
        unsigned last = 0u;
        memset(wram, 0, sizeof wram);
        put16(0xFD0Eu, 0x0909u);
        md_start_stage(wram, rom, sizeof rom, frame, 4u, &last);
        assert(get16(0xFD0Eu) == (frame == 1u ? 3u : 0x0909u));
    }

    /* The buttons of a six-button pad are refused for a three-button one. */
    uint16_t pads = 0u;
    assert(!md_pad_mask(PAD_X, false, &pads) && md_pad_mask(PAD_SIX_BUTTON, true, &pads));
    assert(pads == (MD_BTN_X | MD_BTN_Y | MD_BTN_Z | MD_BTN_MODE));
    static const struct { uint16_t letter, md; } six[] = {
        { PAD_X, MD_BTN_X }, { PAD_Y, MD_BTN_Y }, { PAD_Z, MD_BTN_Z }, { PAD_M, MD_BTN_MODE },
    };
    for (size_t i = 0; i < sizeof six / sizeof six[0]; i++) {
        assert(md_pad_mask(six[i].letter, true, &pads) && pads == six[i].md);
    }

    /* Each port gets its own buttons, and either port's X is refused without six buttons. */
    static md_system_t sys;
    const pad_span_t both = { .pad = { PAD_A, PAD_B } };
    const pad_span_t first = { .pad = { PAD_X, PAD_B } }, second = { .pad = { PAD_A, PAD_X } };
    assert(md_pad_apply(&sys, &both));
    assert(sys.pad_state[0] == MD_BTN_A && sys.pad_state[1] == MD_BTN_B);
    assert(!md_pad_apply(&sys, &first) && !md_pad_apply(&sys, &second));
    sys.six_button = true;
    assert(md_pad_apply(&sys, &second) && sys.pad_state[1] == MD_BTN_X);
    return 0;
}
