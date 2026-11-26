#ifndef MDRT_PROFILE_H
#define MDRT_PROFILE_H

#include <stdint.h>

/*
 * Optional profiling (EXP-0022), compiled only with -DMDRT_PROFILE. The
 * driver supplies mdrt_profile_now() (a wrapping 16-bit counter is
 * enough: each measured section is short) and reads mdrt_profile.
 */
enum {
    MDRT_PROF_FRAME,   /* md_system_step_frame */
    MDRT_PROF_RUN,     /* m68k_run */
    MDRT_PROF_AOT,     /* translated-code dispatch calls */
    MDRT_PROF_IDLE,    /* idle-loop fast-forward */
    MDRT_PROF_STEP,    /* interpreted instructions */
    MDRT_PROF_IRQ,     /* interrupt entry */
    MDRT_PROF_VDPW,    /* VDP port writes, including DMA they start */
    MDRT_PROF_SOUND,   /* the Saturn port's per-frame sound flush (EXP-0034) */
    MDRT_PROF_SNDW,    /* the Saturn port's sound write callback, inside RUN */
    MDRT_PROF_SLOTS
};

/* Event counters for per-frame cost attribution (EXP-0025). */
enum {
    MDRT_EV_AOT_INSNS,   /* instructions run as translated code */
    MDRT_EV_IDLE_INSNS,  /* instructions covered by the idle fast-forward */
    MDRT_EV_STEP_INSNS,  /* interpreted instructions */
    MDRT_EV_VDP_DATA,    /* VDP data port writes */
    MDRT_EV_VDP_CTRL,    /* VDP control port writes */
    MDRT_EV_VDP_ACTIVE,  /* data port writes that take a FIFO slot in active display */
    MDRT_EV_SLOTS
};

typedef struct {
    uint32_t ticks[MDRT_PROF_SLOTS];
    uint32_t count[MDRT_PROF_SLOTS];
    uint32_t events[MDRT_EV_SLOTS];
} mdrt_profile_t;

#ifdef MDRT_PROFILE
extern mdrt_profile_t mdrt_profile;
uint16_t mdrt_profile_now(void);
#define MDRT_PROF_BEGIN(var) const uint16_t var = mdrt_profile_now()
#define MDRT_PROF_END(var, slot)                                                  \
    do {                                                                          \
        mdrt_profile.ticks[slot] += (uint16_t)(mdrt_profile_now() - (var));       \
        mdrt_profile.count[slot]++;                                               \
    } while (0)
#define MDRT_PROF_EVENT(ev, n) (mdrt_profile.events[ev] += (uint32_t)(n))
#else
#define MDRT_PROF_BEGIN(var) ((void)0)
#define MDRT_PROF_END(var, slot) ((void)0)
#define MDRT_PROF_EVENT(ev, n) ((void)0)
#endif

#endif /* MDRT_PROFILE_H */
