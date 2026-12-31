#ifndef SAT_EXEC_H
#define SAT_EXEC_H

/*
 * Executable switch (master plan §3.1): stage the next image at
 * SAT_LOW_STAGE_ADDR (SoR3's at SAT_SOR3_STAGE_ADDR) from the running
 * program, CRC-check it against the handoff, tear down, and jump through exec_switch_stub.
 *
 * SAT_EXEC_FAULT_CRC=n (test builds only) makes the first n CRC checks of
 * this executable fail, to exercise the recovery paths.
 */

#include <stdint.h>

#include "boot_handoff.h"

typedef enum {
    SAT_EXEC_ERR_HANDOFF = 1, /* no valid handoff or no such file */
    SAT_EXEC_ERR_SIZE,        /* 0 or more than 400 KiB (SoR3: SAT_SOR3_MAX_BYTES) */
    SAT_EXEC_ERR_READ,
    SAT_EXEC_ERR_CRC,
} sat_exec_err_t;

#define SAT_EXEC_TRIES_PER_ROUND 3u

boot_handoff_t *sat_exec_handoff(void);
const char *sat_exec_err_name(sat_exec_err_t err);

/* The game's frame counter, recorded when staging starts and at the jump. */
void sat_exec_watch_frame_counter(const volatile uint32_t *counter);

/* Launcher -> game: one staging attempt. On success it does not return; on
 * failure it returns why, and the caller stays on the shelf (§3.1). Either way
 * nothing the caller had in Low WRAM below the stream ring is left. */
sat_exec_err_t sat_exec_launch(exec_target_t next);

/* Game -> launcher: the caller has already saved (§3.1). Masks the display,
 * stages with up to SAT_EXEC_TRIES_PER_ROUND tries a round, and between
 * failed rounds shows "Cannot load LAUNCHER.BIN - A: retry" until A. Never
 * returns; gameplay never resumes. */
__attribute__((noreturn)) void sat_exec_return_to_launcher(void);

#endif
