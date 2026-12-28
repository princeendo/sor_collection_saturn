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
    STATUS_PAUSE = 1, /* its low four bits: the drive stands still */
    SECTOR_WORDS = 1024,
    SECOND = SAT_CD_SECOND,
    STEP_TICKS = SECOND / 2,
    TAKE_TICKS = SECOND / 200, /* one command of the music: it asks again in another frame */
    TAKE_REFUSALS = 3, /* frames in a row in which a sector is refused: then the play is lost */
    ESEL_TICKS = SECOND / 20,
    READ_TRIES = 4,
};

#ifdef SAT_CD_NOTE_PLAY
void SAT_CD_NOTE_PLAY(uint32_t fad); /* a game counts its reads */
#endif

/*
 * Verification builds only (EXTRA_CFLAGS_ALL; research/experiments/EXP-0103).
 * SAT_CD_LOG=n: the first n plays and faults, each the VBlank count, the place, the sectors (a fault: 0, and
 * its step at the top of the place), read from a save state. SAT_CD_TEST: `times` of the music's plays from
 * the `play`-th on are refused (kind 1), or the drive is paused (2), in the first after `sectors` sectors and in
 * the others at once, or no more than that are asked for (3); EXP-0103's fault.py writes the four numbers into the disc image.
 */
#ifdef SAT_CD_LOG
#include "sat_video.h"
__attribute__((used)) uint32_t g_sat_cd_log[SAT_CD_LOG][3], g_sat_cd_logged;
static void
note(uint32_t place, uint32_t sectors)
{
    if (g_sat_cd_logged < SAT_CD_LOG) {
        uint32_t *const e = g_sat_cd_log[g_sat_cd_logged++];
        e[0] = sat_video_stats()->vblank_in;
        e[1] = place;
        e[2] = sectors;
    }
}
/* Per status: the takes that found no sector, those that found some, and the changes into it; then the
 * VBlank count and the sectors at the first "paused" with sectors there (the buffer was full), and the
 * longest run of takes, in VBlanks, that found "paused" and none. */
__attribute__((used)) uint32_t g_sat_cd_status[16][3], g_sat_cd_full[2], g_sat_cd_still;
static uint8_t s_status;
static void
count_status(uint32_t ready)
{
    static uint32_t last = 16u, since;
    const uint32_t now = sat_video_stats()->vblank_in;
    g_sat_cd_status[s_status][ready != 0u]++;
    g_sat_cd_status[s_status][2] += s_status != last;
    last = s_status;
    if (s_status == 1u && ready != 0u && g_sat_cd_full[1] == 0u) {
        g_sat_cd_full[0] = now;
        g_sat_cd_full[1] = ready;
    }
    if (s_status != 1u || ready != 0u) {
        since = now;
    } else if (now - since > g_sat_cd_still) {
        g_sat_cd_still = now - since;
    }
}
#else
#define note(place, sectors) ((void)0)
#define count_status(ready) ((void)0)
#endif
#ifdef SAT_CD_TEST
static const volatile struct {
    char magic[8];
    uint32_t kind, play, times, sectors;
} k_test = { "CDTEST!", 0u, 0u, 0u, 0u };
static uint32_t s_test_plays, s_test_left;
#endif

static sat_cd_faults_t s_f;
static uint32_t s_fad;
static uint32_t s_patience = STEP_TICKS; /* how long a refused command is sent again */
static bool s_no_range; /* plays go without the filter's range */
static bool s_ranged; /* the filter may still have an old play's range */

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
    note((uint32_t)step << 24 | s_fad, 0u);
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
static wait_t s_paused; /* since the block last said anything else than "paused, and no sector here" */
static uint8_t s_status; /* the block's, with its last answer */
static uint8_t s_refused; /* takes in a row */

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
            s_status = (cr1 >> 8) & 0x0Fu;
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
            if (done != 0u && !hirq_wait(done, s_patience < ESEL_TICKS ? s_patience : ESEL_TICKS)) {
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

/* Every filter and partition as after power on. */
static bool
clear_filters(void)
{
    if (!COMMAND(SAT_CD_RESET, HIRQ_ESEL, 0x48FCu, 0u, 0u, 0u)) {
        return false;
    }
    s_ranged = false;
    return true;
}

bool
sat_cd_play(uint32_t fad, uint32_t sectors)
{
    const uint16_t fad_high = (uint16_t)(fad >> 16), count_high = (uint16_t)(sectors >> 16);
    s_fad = fad;
#ifdef SAT_CD_NOTE_PLAY
    SAT_CD_NOTE_PLAY(fad);
#endif
    note(fad, sectors);
    s_refused = 0u;
    s_silent = s_paused = wait_start();
    /* A sector of the last play may still arrive after the buffer was emptied (D-128), and the range lets it in
     * when it is the same file's (D-167): so the drive is paused first. */
    if (!COMMAND(SAT_CD_PAUSE, 0u, 0x11FFu, 0xFFFFu, 0u, 0u)) {
        return false;
    }
    if (s_no_range) {
        if (s_ranged && !clear_filters()) { /* the reset before this play was refused */
            return false;
        }
    } else {
        s_ranged = true;
        if (!COMMAND(SAT_CD_RANGE, HIRQ_ESEL, 0x4000u | fad_high, (uint16_t)fad, count_high, (uint16_t)sectors) ||
            !COMMAND(SAT_CD_MODE, HIRQ_ESEL, 0x4440u, 0u, 0u, 0u)) {
            return false;
        }
    }
    return COMMAND(SAT_CD_EMPTY, HIRQ_ESEL, 0x4800u, 0u, 0u, 0u) &&
        COMMAND(SAT_CD_CONNECT, HIRQ_ESEL, 0x3000u, 0u, 0u, 0u) &&
        COMMAND(SAT_CD_PLAY, 0u, 0x1080u | fad_high, (uint16_t)fad, 0x0080u | count_high, (uint16_t)sectors);
}

bool
sat_cd_play_brief(uint32_t fad, uint32_t sectors)
{
#ifdef SAT_CD_TEST
    s_test_left = 0u;
    if (++s_test_plays >= k_test.play && s_test_plays < k_test.play + k_test.times) {
        if (k_test.kind == 1u) {
            s_fad = fad;
            fault(SAT_CD_PLAY, 0xFF00u);
            return false;
        }
        if (k_test.kind == 2u) {
            s_test_left = k_test.sectors;
        } else if (sectors > k_test.sectors) {
            sectors = k_test.sectors;
        }
    }
#endif
    s_patience = TAKE_TICKS;
    const bool ok = sat_cd_play(fad, sectors);
#ifdef SAT_CD_TEST
    if (k_test.kind == 2u && s_test_plays > k_test.play && s_test_plays < k_test.play + k_test.times) {
        s_test_left = 0u;
        (void)COMMAND(SAT_CD_QUIET, 0u, 0x11FFu, 0xFFFFu, 0u, 0u);
    }
#endif
    s_patience = STEP_TICKS;
    return ok;
}

/* `ask_again`: the caller will, so a count that the block does not give yet is no sector yet. */
static int
take(void *dst, uint32_t silent, uint32_t still, bool ask_again)
{
    uint16_t ready = 0u;
    const bool counted =
        command(ask_again ? SAT_CD_QUIET : SAT_CD_COUNT, 0u, (const uint16_t[4]){ 0x5100u, 0u, 0u, 0u }, &ready);
    if (!counted && !ask_again) {
        return -1;
    }
    count_status(ready);
    if (ready == 0u) {
        /* With its buffer full the drive pauses too, but then there are sectors to take. */
        if (!counted || s_status != STATUS_PAUSE) {
            s_paused = wait_start();
        }
        const bool stopped = wait_over(&s_paused, still);
        if (!wait_over(&s_silent, silent) && !stopped) {
            return 0;
        }
        fault(SAT_CD_SILENT, MEMORY_READ(16, CD_CR1));
        s_silent = s_paused = wait_start();
        return -1;
    }
    s_silent = s_paused = wait_start();
    const bool got = COMMAND(SAT_CD_GET, HIRQ_DRDY, 0x6300u, 0u, 0u, 1u); /* get and delete one */
    if (got) {
        uint16_t *to = dst;
        for (unsigned i = 0; i < SECTOR_WORDS; i++) {
            *to++ = MEMORY_READ(16, CD_DATA);
        }
    }
    /* An answer that is not a refusal: the sector left the buffer without its data, and only a new play brings it. */
    const bool again = !got && ask_again && (s_f.last.cr1 >> 8 & STATUS_WAIT) != 0u && ++s_refused < TAKE_REFUSALS;
    s_refused = got ? 0u : s_refused;
    /* A sector taken is taken: if this fails, so does the next get. */
    (void)COMMAND(SAT_CD_QUIET, 0u, 0x0600u, 0u, 0u, 0u);
#ifdef SAT_CD_TEST
    if (s_test_left != 0u && --s_test_left == 0u) {
        (void)COMMAND(SAT_CD_QUIET, 0u, 0x11FFu, 0xFFFFu, 0u, 0u);
        (void)COMMAND(SAT_CD_QUIET, HIRQ_ESEL, 0x4800u, 0u, 0u, 0u);
    }
#endif
    return got ? 1 : again ? 0 : -1;
}

int
sat_cd_take(void *dst, uint32_t silent, uint32_t still)
{
    s_patience = TAKE_TICKS;
    const int got = take(dst, silent, still, true);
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
    (void)clear_filters();
    (void)COMMAND(SAT_CD_RESET, HIRQ_ESEL, 0x6000u, 0u, 0u, 0u); /* 2,048-byte sectors */
}

void
sat_cd_again(bool other_way)
{
    s_no_range = s_no_range != other_way;
    s_patience = TAKE_TICKS; /* no transfer to end: a take ends its own */
    (void)(clear_filters() && COMMAND(SAT_CD_RESET, HIRQ_ESEL, 0x6000u, 0u, 0u, 0u));
    s_patience = STEP_TICKS;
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
        s_no_range = was != (tries >= READ_TRIES / 2u);
        if (!sat_cd_play(fad + done, sectors - done)) {
            continue;
        }
        while (done < sectors) {
            const int got = take((uint8_t *)dst + 2048u * done, SAT_CD_SILENCE, SAT_CD_SILENCE, false);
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
