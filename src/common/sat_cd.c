#include "sat_cd.h"

#include <stdio.h>

#include <yaul.h>

#include "sat_hw.h"

#define CD_DATA 0x25890000UL
#define CD_HIRQ 0x25890008UL
#define CD_CR1  0x25890018UL /* CR2 to CR4 at +4, +8, +12 */

enum {
    HIRQ_CMOK = 0x0001,
    HIRQ_DRDY = 0x0002, /* a sector's data can be read */
    HIRQ_ESEL = 0x0040, /* a filter or buffer command took effect */
    STATUS_WAIT = 0x80, /* in the answer's status byte; 0xFF, refused, has it too */
    SECTOR_WORDS = 1024,
    SECOND = 210000,        /* in FRT/128 ticks */
    STEP_TICKS = SECOND / 2,
    SILENT_TICKS = 8 * SECOND, /* a stopped drive spins up and seeks in less */
    READ_TRIES = 4,
};

#ifdef SAT_CD_NOTE_PLAY
void SAT_CD_NOTE_PLAY(uint32_t fad); /* a game counts its reads */
#endif

static sat_cd_fault_t s_fault;
static uint32_t s_fad;
static bool s_no_range; /* plays go without the filter's range: the last way tried */

const sat_cd_fault_t *
sat_cd_fault(void)
{
    return &s_fault;
}

typedef struct {
    uint32_t ticks;
    uint16_t last;
} wait_t;

static wait_t
wait_start(void)
{
    return (wait_t){ 0u, sat_hw_frt() };
}

static bool
wait_over(wait_t *w, uint32_t limit)
{
    const uint16_t now = sat_hw_frt();
    w->ticks += (uint16_t)(now - w->last);
    w->last = now;
    return w->ticks > limit;
}

static bool
hirq_wait(uint16_t flag)
{
    wait_t w = wait_start();
    while ((MEMORY_READ(16, CD_HIRQ) & flag) == 0u) {
        if (wait_over(&w, STEP_TICKS)) {
            return false;
        }
    }
    return true;
}

/*
 * One command, sent until the block takes it. `done` is the flag that says it took effect
 * (0: none): cleared before and waited for after, because the block answers WAIT to the next
 * command while it still works on this one. `cr4` gets the answer's last word.
 */
static bool
command(sat_cd_step_t step, uint16_t done, const uint16_t cr[4], uint16_t *cr4)
{
    wait_t w = wait_start();
    for (;;) {
        if (!hirq_wait(HIRQ_CMOK)) {
            s_fault.cr1 = MEMORY_READ(16, CD_CR1);
            break;
        }
        MEMORY_WRITE(16, CD_HIRQ, (uint16_t)~(HIRQ_CMOK | done));
        for (unsigned i = 0; i < 4u; i++) {
            MEMORY_WRITE(16, CD_CR1 + 4u * i, cr[i]);
        }
        const bool answered = hirq_wait(HIRQ_CMOK);
        s_fault.cr1 = MEMORY_READ(16, CD_CR1);
        const uint16_t last = MEMORY_READ(16, CD_CR1 + 12u);
        if (answered && ((s_fault.cr1 >> 8) & STATUS_WAIT) == 0u) {
            if (done != 0u && !hirq_wait(done)) {
                break;
            }
            if (cr4 != NULL) {
                *cr4 = last;
            }
            return true;
        }
        s_fault.waits++;
        if (wait_over(&w, STEP_TICKS)) {
            break;
        }
    }
    s_fault.faults++;
    s_fault.step = step;
    s_fault.fad = s_fad;
    s_fault.hirq = MEMORY_READ(16, CD_HIRQ);
    return false;
}

#define COMMAND(step, done, ...) command((step), (done), (const uint16_t[4]){ __VA_ARGS__ }, NULL)

bool
sat_cd_play(uint32_t fad, uint32_t sectors)
{
    const uint16_t fad_high = (uint16_t)(fad >> 16), count_high = (uint16_t)(sectors >> 16);
    s_fad = fad;
#ifdef SAT_CD_NOTE_PLAY
    SAT_CD_NOTE_PLAY(fad);
#endif
    /* The range: a sector of the last play may still arrive after the buffer was emptied (D-128). */
    return (s_no_range ||
            (COMMAND(SAT_CD_RANGE, HIRQ_ESEL, 0x4000u | fad_high, (uint16_t)fad, count_high, (uint16_t)sectors) &&
             COMMAND(SAT_CD_MODE, HIRQ_ESEL, 0x4440u, 0u, 0u, 0u))) &&
        COMMAND(SAT_CD_EMPTY, HIRQ_ESEL, 0x4800u, 0u, 0u, 0u) &&
        COMMAND(SAT_CD_CONNECT, HIRQ_ESEL, 0x3000u, 0u, 0u, 0u) &&
        COMMAND(SAT_CD_PLAY, 0u, 0x1080u | fad_high, (uint16_t)fad, 0x0080u | count_high, (uint16_t)sectors);
}

int
sat_cd_take(void *dst)
{
    uint16_t ready = 0u;
    if (!command(SAT_CD_GET, 0u, (const uint16_t[4]){ 0x5100u, 0u, 0u, 0u }, &ready)) {
        return -1;
    }
    if (ready == 0u) {
        return 0;
    }
    const bool got = COMMAND(SAT_CD_GET, HIRQ_DRDY, 0x6300u, 0u, 0u, 1u); /* get and delete one */
    if (got) {
        uint16_t *to = dst;
        for (unsigned i = 0; i < SECTOR_WORDS; i++) {
            *to++ = MEMORY_READ(16, CD_DATA);
        }
    }
    (void)COMMAND(SAT_CD_GET, 0u, 0x0600u, 0u, 0u, 0u); /* a sector taken is taken: the next get fails if this did */
    return got ? 1 : -1;
}

void
sat_cd_stop(void)
{
    (void)COMMAND(SAT_CD_EMPTY, HIRQ_ESEL, 0x4800u, 0u, 0u, 0u);
}

bool
sat_cd_reset(void)
{
    return COMMAND(SAT_CD_RESET, 0u, 0x0600u, 0u, 0u, 0u) &&           /* end a transfer */
        COMMAND(SAT_CD_RESET, HIRQ_ESEL, 0x48FCu, 0u, 0u, 0u) &&       /* every filter and partition */
        COMMAND(SAT_CD_RESET, HIRQ_ESEL, 0x6000u, 0u, 0u, 0u);         /* 2,048-byte sectors */
}

const char *
sat_cd_fault_text(void)
{
    static char text[96];
    snprintf(text, sizeof text, "  cd step %u%s cr1 %04X hirq %04X\n  fad %lu faults %lu waits %lu\n", (unsigned)s_fault.step,
        s_no_range ? "n" : "", s_fault.cr1, s_fault.hirq, (unsigned long)s_fault.fad,
        (unsigned long)s_fault.faults, (unsigned long)s_fault.waits);
    return text;
}

bool
sat_cd_read(uint32_t fad, uint32_t sectors, void *dst)
{
    uint32_t done = 0u;
    for (unsigned tries = 0; done < sectors && tries < READ_TRIES; tries++) {
        /* The range is the one thing no read that worked on the console has used, so the last
         * tries go without it, and the program's later plays too. */
        s_no_range = s_no_range || tries >= READ_TRIES / 2u;
        if ((tries != 0u && !sat_cd_reset()) || !sat_cd_play(fad + done, sectors - done)) {
            continue;
        }
        wait_t w = wait_start();
        while (done < sectors) {
            const int got = sat_cd_take((uint8_t *)dst + 2048u * done);
            if (got < 0) {
                break;
            }
            if (got > 0) {
                done++;
                w = wait_start();
            } else if (wait_over(&w, SILENT_TICKS)) {
                s_fault.faults++;
                s_fault.step = SAT_CD_SILENT;
                s_fault.fad = s_fad;
                s_fault.hirq = MEMORY_READ(16, CD_HIRQ);
                break;
            }
        }
    }
    return done == sectors;
}
