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
    TAKE_TICKS = SECOND / 200, /* a refused take: the music asks again in the next frame */
    ESEL_TICKS = SECOND / 20,
    SILENT_TICKS = (int)SAT_CD_SILENT_S * SECOND,
    READ_TRIES = 4,
};

#ifdef SAT_CD_NOTE_PLAY
void SAT_CD_NOTE_PLAY(uint32_t fad); /* a game counts its reads */
#endif

static sat_cd_faults_t s_f;
static uint32_t s_fad;
static uint32_t s_patience = STEP_TICKS; /* how long a refused command is sent again */
static bool s_no_range; /* plays go without the filter's range: the last way tried */

const sat_cd_faults_t *
sat_cd_faults(void)
{
    return &s_f;
}

static void
fault(sat_cd_step_t step, uint16_t cr1)
{
    if (step == SAT_CD_QUIET) {
        return;
    }
    s_f.last = (sat_cd_fault_t){ step, s_no_range, cr1, MEMORY_READ(16, CD_HIRQ), s_fad };
    if (s_f.faults++ == 0u) {
        s_f.first = s_f.last;
    }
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

static wait_t s_silent; /* since the last sector, or the play's start */

static bool
hirq_wait(uint16_t flag, uint32_t limit)
{
    wait_t w = wait_start();
    while ((MEMORY_READ(16, CD_HIRQ) & flag) == 0u) {
        if (wait_over(&w, limit)) {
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
    uint16_t cr1;
    do {
        if (!hirq_wait(HIRQ_CMOK, s_patience)) {
            cr1 = MEMORY_READ(16, CD_CR1);
            break;
        }
        MEMORY_WRITE(16, CD_HIRQ, (uint16_t)~(HIRQ_CMOK | done));
        for (unsigned i = 0; i < 4u; i++) {
            MEMORY_WRITE(16, CD_CR1 + 4u * i, cr[i]);
        }
        const bool answered = hirq_wait(HIRQ_CMOK, STEP_TICKS); /* it was sent: giving up could lose a sector */
        cr1 = MEMORY_READ(16, CD_CR1);
        const uint16_t last = MEMORY_READ(16, CD_CR1 + 12u);
        if (answered && ((cr1 >> 8) & STATUS_WAIT) == 0u) {
            if (cr4 != NULL) {
                *cr4 = last;
            }
            if (done == HIRQ_DRDY) {
                if (hirq_wait(done, STEP_TICKS)) {
                    return true;
                }
                break;
            }
            /* No console read has shown that every such command raises the flag. If one does not and
             * is still at work, the next is answered WAIT and sent again. */
            if (done != 0u && !hirq_wait(done, ESEL_TICKS)) {
                s_f.late++;
            }
            return true;
        }
        s_f.waits++;
    } while (!wait_over(&w, s_patience));
    fault(step, cr1);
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
    s_silent = wait_start();
    /* A sector of the last play may still arrive after the buffer was emptied (D-128): the range
     * keeps it out; without one, the drive is paused first. */
    if (s_no_range) {
        (void)COMMAND(SAT_CD_QUIET, 0u, 0x11FFu, 0xFFFFu, 0u, 0u);
    } else if (!COMMAND(SAT_CD_RANGE, HIRQ_ESEL, 0x4000u | fad_high, (uint16_t)fad, count_high, (uint16_t)sectors) ||
        !COMMAND(SAT_CD_MODE, HIRQ_ESEL, 0x4440u, 0u, 0u, 0u)) {
        return false;
    }
    return COMMAND(SAT_CD_EMPTY, HIRQ_ESEL, 0x4800u, 0u, 0u, 0u) &&
        COMMAND(SAT_CD_CONNECT, HIRQ_ESEL, 0x3000u, 0u, 0u, 0u) &&
        COMMAND(SAT_CD_PLAY, 0u, 0x1080u | fad_high, (uint16_t)fad, 0x0080u | count_high, (uint16_t)sectors);
}

/* `ask_again`: the caller will, so a count that the block does not give yet is no sector yet. */
static int
take(void *dst, bool ask_again)
{
    uint16_t ready = 0u;
    if (!command(ask_again ? SAT_CD_QUIET : SAT_CD_COUNT, 0u, (const uint16_t[4]){ 0x5100u, 0u, 0u, 0u }, &ready) &&
        !ask_again) {
        return -1;
    }
    if (ready == 0u) {
        if (!wait_over(&s_silent, SILENT_TICKS)) {
            return 0;
        }
        fault(SAT_CD_SILENT, MEMORY_READ(16, CD_CR1));
        s_silent = wait_start();
        return -1;
    }
    s_silent = wait_start();
    const bool got = COMMAND(SAT_CD_GET, HIRQ_DRDY, 0x6300u, 0u, 0u, 1u); /* get and delete one */
    if (got) {
        uint16_t *to = dst;
        for (unsigned i = 0; i < SECTOR_WORDS; i++) {
            *to++ = MEMORY_READ(16, CD_DATA);
        }
    }
    /* A sector taken is taken: if this fails, so does the next get. */
    (void)COMMAND(SAT_CD_QUIET, 0u, 0x0600u, 0u, 0u, 0u);
    return got ? 1 : -1;
}

int
sat_cd_take(void *dst)
{
    s_patience = TAKE_TICKS;
    const int got = take(dst, true);
    s_patience = STEP_TICKS;
    return got;
}

void
sat_cd_stop(void)
{
    (void)COMMAND(SAT_CD_EMPTY, HIRQ_ESEL, 0x4800u, 0u, 0u, 0u);
}

void
sat_cd_reset(void)
{
    (void)COMMAND(SAT_CD_QUIET, 0u, 0x0600u, 0u, 0u, 0u);         /* end a transfer */
    (void)COMMAND(SAT_CD_RESET, HIRQ_ESEL, 0x48FCu, 0u, 0u, 0u); /* every filter and partition */
    (void)COMMAND(SAT_CD_RESET, HIRQ_ESEL, 0x6000u, 0u, 0u, 0u); /* 2,048-byte sectors */
}

static int
fault_line(char *to, size_t room, const char *name, const sat_cd_fault_t *f)
{
    return snprintf(to, room, "  cd %s %u%s %04X %04X at %lu\n", name, (unsigned)f->step, f->no_range ? "n" : "",
        f->cr1, f->hirq, (unsigned long)f->fad);
}

const char *
sat_cd_fault_text(void)
{
    static char text[144];
    int n = fault_line(text, sizeof text, "first", &s_f.first);
    n += fault_line(text + n, sizeof text - (size_t)n, "last", &s_f.last);
    snprintf(text + n, sizeof text - (size_t)n, "  faults %lu waits %lu late %lu\n", (unsigned long)s_f.faults,
        (unsigned long)s_f.waits, (unsigned long)s_f.late);
    return text;
}

const char *
sat_cd_fault_line(void)
{
    static char text[41];
    const sat_cd_fault_t *const f = &s_f.first;
    snprintf(text, sizeof text, "CD read failed: %u %04X %04X at %lu", (unsigned)f->step, f->cr1, f->hirq,
        (unsigned long)f->fad);
    return text;
}

bool
sat_cd_read(uint32_t fad, uint32_t sectors, void *dst)
{
    const bool was = s_no_range;
    uint32_t done = 0u;
    for (unsigned tries = 0; done < sectors && tries < READ_TRIES; tries++) {
        if (tries != 0u) {
            sat_cd_reset();
        }
        /* The first console run failed right after the range was set (EXP-0102). */
        s_no_range = was || tries >= READ_TRIES / 2u;
        if (!sat_cd_play(fad + done, sectors - done)) {
            continue;
        }
        while (done < sectors) {
            const int got = take((uint8_t *)dst + 2048u * done, false);
            if (got < 0) {
                break;
            }
            done += (uint32_t)got;
        }
    }
    if (done < sectors) {
        s_no_range = was;
    }
    return done == sectors;
}
