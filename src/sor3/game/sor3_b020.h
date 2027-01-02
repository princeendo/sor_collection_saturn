#ifndef SOR3_B020_H
#define SOR3_B020_H

/* Batch 20: more colours that change in a stage, and objects that a stage sets up. */
#include "sor3_b019.h"

void sor3_stage_colour_03FFFC(void);
void sor3_stage_colour_040046(void);
void sor3_stage_colour_04009E(void);
void sor3_stage_colour_04015E(void);
void sor3_stage_colour_0401C6(void);
void sor3_scenery_0404B4(uint32_t object);
void sor3_scenery_04069A(uint32_t object);
void sor3_scenery_040710(uint32_t object);
void sor3_scenery_0407B2(uint32_t object);
void sor3_scenery_0408BE(uint32_t object);
void sor3_scenery_0409D4(uint32_t object);
void sor3_scenery_040A2A(uint32_t object);
void sor3_scenery_0411EA(uint32_t object);
void sor3_scenery_04125A(uint32_t object);
void sor3_scenery_0412BE(uint32_t object);
void sor3_scenery_041334(uint32_t object);
void sor3_scenery_0413AA(uint32_t object);
void sor3_scenery_041478(uint32_t object);
void sor3_scenery_041598(uint32_t object, uint32_t from);
void sor3_scenery_04167A(uint32_t object);
void sor3_scenery_041B08(uint32_t object);
uint32_t sor3_scenery_041C32(uint32_t object, uint32_t list); /* the list's next entry */
void sor3_cells_front_043236(void);
void sor3_scenery_0432EA(uint32_t object);
void sor3_scenery_043352(uint32_t object);
void sor3_scenery_0433A8(uint32_t object);
void sor3_scenery_04348C(uint32_t object);
void sor3_scenery_043734(uint32_t object);
void sor3_layer_043D60(void);

#endif
