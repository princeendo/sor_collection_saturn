/*
 * The section's scripts, once a frame (M2.2b): a new section's header
 * commands, then its object and enemy scripts, and the check for the
 * section's end.
 */
#include "sor2_game.h"

enum {
    SCRIPTS_PAUSED = 0xFFFFFC4Au, /* byte: nonzero, no scripts (the section ends) */
    STAGE = 0xFFFFFC42u,          /* word: the stage, an offset in twos */
    SECTION = 0xFFFFFC44u,        /* word: the section, an offset in twos */
    LAST_SECTION = 0xFFFFFCCEu,   /* word: the section whose header has run */
    PLACE_AT = 0xFFFFFCCAu,       /* long: the object script's position */
    ENEMY_A_AT = 0xFFFFFCD2u,     /* long: the first enemy script's position */
    ENEMY_B_AT = 0xFFFFFCD6u,     /* long: the second enemy script's position */
    CAMERA_X = 0xFFFFFC22u,       /* word */
    CAMERA_Y = 0xFFFFFC26u,       /* word */
    BOSS_X = 0xFFFFFC1Eu,         /* word: checked in stage $0C section $10 */
    HEADERS = 0x1EF49Cu,          /* per stage, per section: a word offset to its header */
    SECTION_ENDS = 0x003996u,     /* per stage: a word offset to eight-byte records a section */
};

static uint32_t sext_add(uint32_t at, uint16_t off) { return (uint32_t)((int32_t)at + (int16_t)off); }
static uint16_t rom16(uint32_t at) { return sor2_be16(sor2_data(at, 2u)); }
static uint32_t rom32(uint32_t at) { return sor2_be32(sor2_data(at, 4u)); }

/* $00DE7E: a new section's header, from HEADERS by stage and section:
 * words, each a command, to a 0: 1 reset the objects ($010A4E); 2 load
 * graphics ($00F6D0: the stream, then the VRAM command, two longs); 3
 * load colours ($001808: a long); 4 the three script positions (longs:
 * the first enemy script, the second, the object script); others are
 * skipped. */
static void section_header(void) {
    uint32_t at = sext_add(HEADERS, sor2_r16(STAGE));
    at = sext_add(at, rom16(at));
    at = sext_add(at, sor2_r16(SECTION));
    at = sext_add(at, rom16(at));
    for (;;) {
        const uint16_t cmd = rom16(at);
        at += 2u;
        if (cmd == 0u) return;
        if (cmd == 1u) {
            sor2_reset_objects();
        } else if (cmd == 2u) {
            const uint32_t src = rom32(at);
            const uint32_t vram = rom32(at + 4u);
            at += 8u;
            sor2_load_graphics(src, vram);
        } else if (cmd == 3u) {
            const uint32_t colours = rom32(at);
            at += 4u;
            sor2_load_palette(colours);
        } else if (cmd == 4u) {
            sor2_w32(ENEMY_A_AT, rom32(at));
            sor2_w32(ENEMY_B_AT, rom32(at + 4u));
            sor2_w32(PLACE_AT, rom32(at + 8u));
            at += 12u;
        }
    }
}

/*
 * @routine $00DE6A
 *
 * The section's scripts for one frame, unless $FFFC4A is set. When the
 * section $FFFC44 is not $FFFCCE, it becomes $FFFCCE and the new
 * section's header runs (section_header). Then the object script
 * ($00E21A) from $FFFCCA and the two enemy scripts ($00DF6E) from
 * $FFFCD2 and $FFFCD6, each position stored back. With none of the six
 * enemies in use ($00E508), and neither enemy script's byte +1 equal to
 * the section's low byte, the section's end is checked: its record at
 * SECTION_ENDS by stage, + section * 4 (a word). Unless its first word
 * is below the camera X $FFFC22 (signed), it sets $FFFC4A (the section
 * is over) when: in stage $0C section $10, $FFFC1E is $0100;
 * elsewhere, the record's word +6 is not 1, or the camera Y $FFFC26 is
 * its word +4. It returns the D3.B it leaves (`d3`, or what the enemy
 * scripts leave), which its callers ($00DD7C in $00DD76, $00DD9A in
 * $00DD8A) hand to the first enemy handler (M2.2c-host, 2p-ms-air tick
 * 21452); they read no other register it leaves. What the header's
 * graphics load ($00F6D0, through its frame waits) leaves is not modelled.
 */
uint8_t sor2_section_scripts(uint8_t d3) {
    if (sor2_r8(SCRIPTS_PAUSED) != 0u) return d3;
    const uint16_t section = sor2_r16(SECTION);
    if (section != sor2_r16(LAST_SECTION)) {
        sor2_w16(LAST_SECTION, section);
        section_header();
    }
    sor2_w32(PLACE_AT, sor2_place_script(sor2_r32(PLACE_AT)));
    sor2_w32(ENEMY_A_AT, sor2_enemy_script(sor2_r32(ENEMY_A_AT), &d3));
    sor2_w32(ENEMY_B_AT, sor2_enemy_script(sor2_r32(ENEMY_B_AT), &d3));
    if (sor2_count_enemies() != 0u) return d3;
    const uint8_t low = (uint8_t)sor2_r16(SECTION);
    if (low == *sor2_data(sor2_r32(ENEMY_B_AT) + 1u, 1u)) return d3;
    if (low == *sor2_data(sor2_r32(ENEMY_A_AT) + 1u, 1u)) return d3;
    uint32_t rec = sext_add(SECTION_ENDS, sor2_r16(STAGE));
    rec = sext_add(rec, rom16(rec));
    rec = sext_add(rec, (uint16_t)(sor2_r16(SECTION) << 2));
    if ((int16_t)rom16(rec) < (int16_t)sor2_r16(CAMERA_X)) return d3;
    if (sor2_r16(STAGE) == 0x0Cu && sor2_r16(SECTION) == 0x10u) {
        if (sor2_r16(BOSS_X) != 0x0100u) return d3;
    } else if (rom16(rec + 6u) == 1u && rom16(rec + 4u) != sor2_r16(CAMERA_Y)) {
        return d3;
    }
    sor2_w8(SCRIPTS_PAUSED, 0xFFu);
    return d3;
}
