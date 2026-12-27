/* The options' difficulty line (sor2_options_screen.c): the cartridge passes
 * over VERY EASY and MANIA; with g_sor2_all_levels or its button code it does not. */
#include "../../src/sor2/game/sor2_options_screen.c"

#include <assert.h>

uint8_t g_wram[SOR_GAME_WRAM_SIZE];
void sor2_options_draw(void) {}
void sor2_wait_frames(uint16_t n) { (void)n; }
void sor2_sound_request(uint16_t id) { (void)id; }
void sor2_fade_in(uint32_t a, uint16_t b, uint16_t c, uint16_t d) { (void)a; (void)b; (void)c; (void)d; }
void sor2_fade_out(uint32_t a, uint16_t b, uint16_t c, uint16_t d) { (void)a; (void)b; (void)c; (void)d; }
void sor2_dev_write(uint32_t a, uint32_t v, uint8_t n) { (void)a; (void)v; (void)n; }
void sor2_vdp_init_regs(void) {}
void sor2_clear_vram(void) {}
void sor2_load_font(void) {}
void sor2_outside_slice(uint32_t pc) { (void)pc; }
const uint8_t *sor2_data(uint32_t a, uint32_t n) { (void)a; (void)n; return 0; }

static void walk(bool up, const uint16_t *want, unsigned count) {
    sor2_w16(LEVEL, 4u);
    for (unsigned i = 0; i < count; i++) {
        level_step(up);
        assert(sor2_r16(LEVEL) == want[i]);
    }
}

int main(void) {
    static const uint16_t up_all[] = { 6u, 8u, 10u, 0u, 2u, 4u }, down_all[] = { 2u, 0u, 10u, 8u, 6u, 4u };
    sor2_w16(EXTRA, 0u);
    walk(true, (const uint16_t[]){ 6u, 8u, 2u, 4u }, 4u);
    walk(false, (const uint16_t[]){ 2u, 8u, 6u, 4u }, 4u);
    g_sor2_all_levels = true;
    walk(true, up_all, 6u);
    walk(false, down_all, 6u);
    g_sor2_all_levels = false;
    sor2_w16(EXTRA, 1u); /* the button code */
    walk(true, up_all, 6u);
    return 0;
}
