#ifndef SAT_CD_H
#define SAT_CD_H

/*
 * Reads of the disc, for every program (M3.3-hardware). A command to a filter or the buffer is
 * waited for, and every command is sent again while the CD block answers "wait"; libyaul's own
 * do neither, and the console's first file read failed (EXP-0102).
 */
#include <stdbool.h>
#include <stdint.h>

/* Pause the drive, then play `sectors` sectors from `fad` into the empty buffer; false: a command was refused, the
 * pause too, and nothing plays that may be taken. The filter's range lets only them in, unless reads work only
 * without it (sat_cd_read, sat_cd_again). */
bool sat_cd_play(uint32_t fad, uint32_t sectors);
/* The same for a caller that will try again and has a frame to keep: a command refused for 5 ms fails. */
bool sat_cd_play_brief(uint32_t fad, uint32_t sectors);
/* The next sector of the play into dst (2,048 bytes): 1 taken, 0 none has come yet, the CD
 * block is busy or refused the sector (ask again in the next frame), -1 it refused it three times in a row, its
 * data never came, or no sector came for `silent` FRT/128 ticks, or for `still` ticks with the block saying
 * all the time that the drive is paused. Never waits for the disc, and hardly for a block that refuses. */
int sat_cd_take(void *dst, uint32_t silent, uint32_t still);
/* Before a play is tried again, as briefly: every filter and partition as after power on, and
 * `other_way`: from here on plays with the range if they went without, or without. */
void sat_cd_again(bool other_way);
/* Drop what is in the buffer; the drive runs on until the next play pauses it. */
void sat_cd_stop(void);
/* End what another program left; every filter and partition as after power on. */
void sat_cd_reset(void);
/* Whole sectors, waiting for them. After a fault or a silence the rest is played again, 4 tries in
 * all; the last two go the other way about the filter's range, and the program's later plays too if that works. */
bool sat_cd_read(uint32_t fad, uint32_t sectors, void *dst);

#define SAT_CD_SECOND 210000u /* in FRT/128 ticks */
#define SAT_CD_SILENCE (5u * SAT_CD_SECOND) /* a stopped drive spins up and seeks in less */

typedef enum {
    SAT_CD_PAUSE = 0, /* 0: stopping the drive before a play */
    SAT_CD_RANGE,     /* 1: the filter's range */
    SAT_CD_MODE,      /* 2: the filter's mode */
    SAT_CD_EMPTY,     /* 3: emptying the buffer */
    SAT_CD_CONNECT,   /* 4: the drive to the filter */
    SAT_CD_PLAY,      /* 5 */
    SAT_CD_COUNT,     /* 6: how many sectors have come */
    SAT_CD_GET,       /* 7: asking for one: refused, or (a good answer) its data never came */
    SAT_CD_SILENT,    /* 8: none came */
    SAT_CD_RESET,     /* 9 */
    SAT_CD_QUIET,     /* a failure of this command is not recorded (the pause menu has room for one digit) */
} sat_cd_step_t;

/* What went wrong, first and last, for the error screens: a photo must be enough. */
typedef struct {
    sat_cd_step_t step;
    bool no_range;
    uint16_t cr1, hirq; /* the CD block's answer (status, flags) and its interrupt flags */
    uint32_t fad;       /* of the play */
} sat_cd_fault_t;

typedef struct {
    uint32_t faults; /* steps that failed since the program started */
    uint32_t waits;  /* commands sent again */
    uint32_t late;   /* commands taken whose flag did not come in time: not a fault */
    sat_cd_fault_t first, last;
} sat_cd_faults_t;
const sat_cd_faults_t *sat_cd_faults(void);
/* The same as three lines of text; and the first fault alone in one, at most 40 characters, for a read that failed. */
const char *sat_cd_fault_text(void);
const char *sat_cd_fault_line(void);

#endif
