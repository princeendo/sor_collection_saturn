#ifndef SOR3_B027_H
#define SOR3_B027_H

/* Batch 27: states of the kinds that $013F86 handles, and the picture that the stage shows
 * through ($017342). */
#include "sor3_b012.h"

/* $015B4A. `seen` holds what the caller's own search ($0219F4 in $0159AC) left, for this one
 * may find nobody and still goes on with it. */
void sor3_foe_15b4a(uint32_t object, sor3_seen_t *seen);
void sor3_foe_15c60(uint32_t object);                       /* $015C60 */
void sor3_foe_15ca8(uint32_t object);                       /* $015CA8 */
void sor3_foe_15e5a(uint32_t object);                       /* $015E5A */
void sor3_foe_15eda(uint32_t object);                       /* $015EDA */
void sor3_foe_16156(uint32_t object);                       /* $016156 */
void sor3_foe_1619c(uint32_t object);                       /* $01619C */
void sor3_foe_16208(uint32_t object);                       /* $016208 */
void sor3_foe_jump_1661a(uint32_t object, uint32_t speeds); /* $01661A: `speeds` in the cartridge */
void sor3_foe_colours_16e58(uint32_t object);               /* $016E58 */
void sor3_shape_start_16e72(uint32_t object);               /* $016E72 */
/* $016F90. `left` is what the register A6 holds at the call, left there by something that ran before:
 * the clearing of the shapes puts it into every twelfth longword, and not all of them are drawn over. */
void sor3_shape_step_16f90(uint32_t object, uint32_t left);
void sor3_shape_rest_17342(uint32_t object);                /* $017342 */
/* $017DD0, $017DD4, $017DE8: sor3_part_record() of batch 10. The first and the third take the
 * object in A0, the second in A1; the third answers in A5, the others in A4. */
uint32_t sor3_part_record_17dd0(uint32_t part);

#endif
