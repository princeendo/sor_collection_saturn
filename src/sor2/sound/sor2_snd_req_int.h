/*
 * The request side of SoR2's sound driver (sor2_snd_req.c, $040008-$040D7F)
 * as the rest of the driver sees it.
 */
#ifndef SOR2_SND_REQ_INT_H
#define SOR2_SND_REQ_INT_H

#include "sor2_snd.h"

void sor2_snd_silence(void);  /* $0409F6: key off every YM channel, then silence the PSG */

#endif
