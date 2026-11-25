#ifndef SATURN_PORT_VIDEO_H
#define SATURN_PORT_VIDEO_H

#include "md_vdp.h"

void saturn_video_init(void);
void saturn_video_sync(md_vdp_t *vdp);

/* FRT count when the last sync finished converting, before display waits. */
extern volatile uint16_t saturn_video_convert_end_frt;

/* FNV-1a digest of the VDP2 maps and line-scroll tables (EXP-0022). */
uint32_t saturn_video_digest(void);

#endif /* SATURN_PORT_VIDEO_H */
