#ifndef SAT_CD_H
#define SAT_CD_H

/*
 * Reads of the disc, for every program (M3.3-hardware). Each command waits for the one before
 * it to take effect and is sent again while the CD block answers "wait"; libyaul's own do
 * neither, and the console's first file read failed (EXP-0102).
 */
#include <stdbool.h>
#include <stdint.h>

/* Play `sectors` sectors from `fad` into the empty buffer; only they can enter it. */
bool sat_cd_play(uint32_t fad, uint32_t sectors);
/* The next sector of the play into dst (2,048 bytes): 1 taken, 0 none has come yet,
 * -1 the CD block refused it. Never waits for the disc. */
int sat_cd_take(void *dst);
/* Drop what is in the buffer. */
void sat_cd_stop(void);
/* End what another program left; every filter and partition as after power on. */
bool sat_cd_reset(void);
/* Whole sectors, waiting for them: a fault or a silent disc starts the rest again, a few times. */
bool sat_cd_read(uint32_t fad, uint32_t sectors, void *dst);

typedef enum {
    SAT_CD_NO_STEP = 0,
    SAT_CD_RANGE,   /* 1: the filter's range */
    SAT_CD_MODE,    /* 2: the filter's mode */
    SAT_CD_EMPTY,   /* 3: emptying the buffer */
    SAT_CD_CONNECT, /* 4: the drive to the filter */
    SAT_CD_PLAY,    /* 5 */
    SAT_CD_GET,     /* 6: asking for a sector */
    SAT_CD_SILENT,  /* 7: no sector came */
    SAT_CD_RESET,   /* 8 */
} sat_cd_step_t;

/* What went wrong last, for the emergency screen: a photo of it must be enough. */
typedef struct {
    uint32_t faults;   /* steps that failed since the program started */
    uint32_t waits;    /* commands sent again */
    sat_cd_step_t step;
    uint32_t fad;      /* of the play */
    uint16_t cr1, hirq; /* its last answer, and the flags then */
} sat_cd_fault_t;
const sat_cd_fault_t *sat_cd_fault(void);
/* The same as two lines of text; an n after the step: the plays go without the filter's range. */
const char *sat_cd_fault_text(void);

#endif
