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
    MDRT_PROF_NATIVE,  /* native routines called from 68000 code, inside AOT or STEP (EXP-0050) */
    MDRT_PROF_VDPD,    /* the part of VDPW in data port writes (EXP-0050) */
    MDRT_PROF_DMA,     /* the part of VDPW in control port writes that run a DMA */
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

/* Native routines timed one by one: the first entries of the CPU's table. */
enum { MDRT_PROF_NATIVES = 64 };

typedef struct {
    uint32_t ticks[MDRT_PROF_SLOTS];
    uint32_t count[MDRT_PROF_SLOTS];
    uint32_t events[MDRT_EV_SLOTS];
    /* Per table entry, as MDRT_PROF_NATIVE: a native routine reached again
     * through 68000 code it calls is counted in both. */
    uint32_t native_ticks[MDRT_PROF_NATIVES];
    uint32_t native_calls[MDRT_PROF_NATIVES];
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
/* End of a call to native routine `fn` of `cpu`'s table (an m68k_t). */
#define MDRT_PROF_NATIVE_END(var, cpu, fn_)                                       \
    do {                                                                          \
        const uint16_t prof_d_ = (uint16_t)(mdrt_profile_now() - (var));          \
        mdrt_profile.ticks[MDRT_PROF_NATIVE] += prof_d_;                          \
        mdrt_profile.count[MDRT_PROF_NATIVE]++;                                   \
        for (uint32_t prof_i_ = 0u;                                               \
             prof_i_ < (cpu)->native_count && prof_i_ < MDRT_PROF_NATIVES; prof_i_++) { \
            if ((cpu)->natives[prof_i_].fn == (fn_)) {                            \
                mdrt_profile.native_ticks[prof_i_] += prof_d_;                    \
                mdrt_profile.native_calls[prof_i_]++;                             \
                break;                                                            \
            }                                                                     \
        }                                                                         \
    } while (0)
#else
#define MDRT_PROF_BEGIN(var) ((void)0)
#define MDRT_PROF_END(var, slot) ((void)0)
#define MDRT_PROF_EVENT(ev, n) ((void)0)
#define MDRT_PROF_NATIVE_END(var, cpu, fn_) ((void)0)
#endif

#endif /* MDRT_PROFILE_H */
