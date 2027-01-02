#ifndef SOR3_B028_H
#define SOR3_B028_H

/* Batch 28: states of the kinds that $018DD2, $01CCD8, $01D7C2 and $01E280 handle. */
#include "sor3_b012.h"

/* $018CD8: true if his colours changed. The caller at $0187DE goes on with what this leaves in
 * `way` and `x` where $0219F4 then finds nobody. */
bool sor3_foe_colours_18cd8(uint32_t object, sor3_seen_t *seen);
void sor3_noise_19584(void);                                /* $019584 */
void sor3_foe_1a5c6(uint32_t object);                       /* $01A5C6 */
void sor3_part_sway_1ba18(uint32_t object);                 /* $01BA18 */
void sor3_foe_1cd92(uint32_t object);                       /* $01CD92 */
void sor3_foe_1d2a2(uint32_t object);                       /* $01D2A2 */
void sor3_foe_1d3b2(uint32_t object);                       /* $01D3B2 */
void sor3_foe_1d45a(uint32_t object);                       /* $01D45A */
void sor3_foe_1d4c2(uint32_t object);                       /* $01D4C2 */
void sor3_object_last_frame(uint32_t object);               /* $01D574, $01D900 */
void sor3_part_held_1d880(uint32_t object);                 /* $01D880 */
void sor3_object_time_1dbec(uint32_t object);               /* $01DBEC */
/* $01DD24: true if whom he is after is near and he is well inside the picture. `seen` holds what
 * the registers did: $0219F4 may find nobody, and its D0 is tested all the same. */
bool sor3_near_1dd24(uint32_t object, sor3_seen_t *seen);
uint16_t sor3_way_1de88(uint32_t object, sor3_seen_t *seen); /* $01DE88: one of eight ways, or 4 */
void sor3_foe_1e624(uint32_t object);                       /* $01E624 */
void sor3_foe_1f6ac(uint32_t object);                       /* $01F6AC */

#endif
