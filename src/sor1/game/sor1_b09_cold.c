/* Batch 9, the entries no route runs while a stage loads or plays. */
#include "sor1_game.h"
SOR1_COLD_CODE

/* @routine $007F50
 * Start the I/O ports (pads and extension as outputs on TH) and the VDP registers. */
void sor1_ports_start(void) {
    sor1_dev_write(0xA10009u, 0x40u, 1u);
    sor1_dev_write(0xA1000Bu, 0x40u, 1u);
    sor1_dev_write(0xA1000Du, 0x40u, 1u);
    sor1_dev_write(0xA10003u, 0xC0u, 1u);
    sor1_vdp_registers();
}

/* @routine $011992
 * All the options' defaults: $FFFFCA, the difficulty ($FFFFC6), and
 * sor1_options_default(). */
void sor1_options_reset(void) {
    sor1_w16(0xFFFFCAu, 1u);
    sor1_w16(0xFFFFC6u, 1u);
    sor1_options_default();
}

/* @routine $00B6DE
 * When the time $FFFB06 is up, the next of the $FFFA31 records at $FFFC24 (number
 * $FFFA30): its group and type make an object, then the time to the next record and the
 * object's +$66. After the last record the mode $FFFF00 becomes $FFFA33. */
void sor1_script_step(void) {
    if (sor1_r16(0xFFFB06u) != 0u) return;
    const uint8_t at = sor1_r8(0xFFFA30u), next = (uint8_t)(at + 1u);
    sor1_w8(0xFFFA30u, next);
    if ((int8_t)sor1_r8(0xFFFA31u) < (int8_t)next) {
        sor1_w16(0xFFFF00u, sor1_r8(0xFFFA33u));
        return;
    }
    const uint8_t *record = sor1_data(sor1_r32(0xFFFC24u) + at * 8u, 8u);
    uint32_t object;
    (void)sor1_object_find(sor1_be16(record), 0u, &object); /* with none free, the original writes past the group */
    sor1_w8(object, record[3]);
    sor1_w16(0xFFFB06u, sor1_be16(record + 4));
    sor1_w16(object + 0x66u, sor1_be16(record + 6));
}

/* @routine $00B748
 * Unpack stream `index` of the table at $00B768 (the stream, then where to). */
void sor1_story_unpack(uint16_t index) {
    const uint8_t *row = sor1_data(0x00B768u + index * 8u, 8u);
    sor1_kosinski(sor1_be32(row), sor1_be32(row + 4));
}
