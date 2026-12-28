/* sat_cd.c against a CD block that is busy after its answer (Mednafen's is too, but it holds the
 * next command and carries it out later): a filter or buffer
 * command works on after its answer, any command sent meanwhile is answered WAIT and lost, and
 * ESEL stays set from the command before until someone clears it. */
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static uint16_t bus_read(uint32_t at);
static void bus_write(uint32_t at, uint16_t value);
#define HOST_YAUL_H
#define MEMORY_READ(size, at)     bus_read((uint32_t)(at))
#define MEMORY_WRITE(size, at, v) bus_write((uint32_t)(at), (uint16_t)(v))
#define SAT_CD_NOTE_PLAY          note_play
#include "../../src/common/sat_cd.c"

enum { WORK = 40, SEEK = 300, BLOCKS = 200 }; /* in register reads */
static struct {
    uint16_t hirq, cr[4], answer[4], words;
    uint32_t now, busy_until, seek_until, from, to, at, range_from, range_to, taken_fad;
    bool range_on, connected, transfer;
    unsigned waits, plays, refuse_gets, silent_plays, dead, ranged, no_ranges, no_connect_flag, paused, good_gets, stuck, no_length, late_gets, no_counts, still, no_data, no_resets;
    uint32_t time, pace, answer_at; /* FRT ticks; between sectors; of a late answer */
    uint32_t head, head_at, foreign; /* the play before still runs: its next sector, when that comes; one that came in */
    uint32_t runs; /* a play runs on after the buffer was emptied, its next sector so many ticks later, less one */
} b;
static uint16_t g_frt;

uint16_t sat_hw_frt(void) { b.time += 50u; return g_frt += 50u; }
void note_play(uint32_t fad) { (void)fad; b.plays++; }

static uint16_t ready(void) {
    uint32_t n = b.now > b.seek_until && b.connected ? (b.now - b.seek_until) / 20u : 0u;
    if (b.pace != 0u) n = b.time / b.pace;
    if (n > b.to - b.from) n = b.to - b.from;
    n -= b.at - b.from < n ? b.at - b.from : n;
    n += b.foreign != 0u;
    return (uint16_t)(n > BLOCKS ? BLOCKS : n);
}

static void run(void) {
    const uint16_t *const c = b.cr;
    const uint8_t code = (uint8_t)(c[0] >> 8);
    memset(b.answer, 0, sizeof b.answer);
    b.answer[0] = b.still != 0u ? 0x0100u : 0x0300u; /* paused; playing */
    if (code == 0x63 && b.late_gets != 0u) b.late_gets--, b.answer_at = b.time + SECOND / 100u;
    else b.hirq |= 1u;
    if (b.dead || (b.no_counts != 0u && code == 0x51) || (b.no_ranges != 0u && code == 0x40) || (b.no_resets != 0u && b.cr[0] == 0x48FCu)) { b.answer[0] = 0xFF00u; return; }
    if (b.now < b.busy_until) { b.answer[0] |= 0x8000u; b.waits++; return; }
    const uint32_t fad = (uint32_t)(c[0] & 0x7Fu) << 16 | c[1], count = (uint32_t)(c[2] & 0x7Fu) << 16 | c[3];
    bool selector = true;
    switch (code) {
    case 0x40: b.range_from = fad; b.range_to = fad + count; break;
    case 0x44: b.range_on = (c[0] & 0x40u) != 0u; break;
    case 0x48:
        if (b.runs != 0u && b.to != 0u && b.paused == 0u && b.now > b.seek_until) b.head = b.at + 1u, b.head_at = b.time + b.runs - 1u;
        b.foreign = 0u; b.at = b.from = b.to = 0u; if ((c[0] & 0xFFu) != 0u) b.range_on = b.connected = false, b.stuck = 0u; break;
    case 0x30: b.connected = true; break;
    case 0x60: b.no_length = 0u; break;
    default: selector = false; break;
    }
    if (selector) b.busy_until = b.now + WORK;
    if (code == 0x10) {
        assert(b.paused != 0u); /* never over a play that may still run */
        b.paused = 0u;
        assert(!b.range_on || (b.range_from == fad && b.range_to == fad + count));
        b.ranged += b.range_on;
        b.head = 0u;
        b.from = b.at = fad;
        b.to = fad + count;
        b.seek_until = b.now + SEEK;
        if (b.silent_plays != 0u) b.silent_plays--, b.seek_until = 0xFFFFFFFFu;
    }
    if (code == 0x11) { assert(c[0] == 0x11FFu && c[1] == 0xFFFFu); b.paused = 1u; b.head = 0u; }
    if (code == 0x51) b.answer[3] = ready();
    if (code == 0x63) {
        assert(ready() != 0u && !b.transfer && c[3] == 1u);
        if (b.good_gets != 0u) b.good_gets--;
        else if (b.stuck != 0u || b.no_length != 0u) { b.answer[0] = 0xFF00u; return; }
        else if (b.refuse_gets != 0u) { b.refuse_gets--; b.answer[0] = 0xFF00u; return; }
        b.transfer = true;
        b.words = 0u;
        b.taken_fad = b.foreign != 0u ? b.foreign : b.at++;
        b.foreign = 0u;
        if (b.no_data != 0u) b.no_data--;
        else b.hirq |= 2u;
    }
    if (code == 0x06) b.transfer = false;
}

static uint16_t bus_read(uint32_t at) {
    b.now++;
    if (b.answer_at != 0u && b.time >= b.answer_at) b.answer_at = 0u, b.hirq |= 1u;
    if (b.busy_until != 0u && b.now >= b.busy_until) {
        b.busy_until = 0u;
        if (b.no_connect_flag == 0u || b.cr[0] != 0x3000u) b.hirq |= 0x40u;
    }
    if (b.head != 0u && b.time >= b.head_at) {
        if (b.connected && (!b.range_on || (b.head >= b.range_from && b.head < b.range_to))) b.foreign = b.head;
        b.head++;
        b.head_at += SECOND / 150u;
    }
    if (at == 0x25890008u) return b.hirq;
    if (at == 0x25890000u) { assert(b.transfer && b.words < 1024u); return (uint16_t)(b.taken_fad * 7u + b.words++); }
    return b.answer[(at - 0x25890018u) / 4u];
}

static void bus_write(uint32_t at, uint16_t value) {
    if (at == 0x25890008u) { b.hirq &= value; return; }
    b.cr[(at - 0x25890018u) / 4u] = value;
    if (at == 0x25890024u) run();
}

static void power_on(void) {
    memset(&b, 0, sizeof b);
    memset(&s_f, 0, sizeof s_f);
    s_no_range = false;
    b.hirq = 0x41u; /* ESEL left set */
}

static void check(const uint16_t *got, uint32_t fad, uint32_t sectors) {
    for (uint32_t i = 0; i < sectors * 1024u; i++) assert(got[i] == (uint16_t)((fad + i / 1024u) * 7u + i % 1024u));
}

int main(void) {
    static uint16_t to[40u * 1024u];
    const sat_cd_faults_t *const f = sat_cd_faults();

    power_on(); /* the console's case: MANIFEST.BIN, far down the disc, right after the listing */
    sat_cd_reset();
    assert(sat_cd_read(172u, 1u, to) && sat_cd_read(91953u, 3u, to));
    check(to, 91953u, 3u);
    assert(b.waits == 0u && b.plays == 2u && b.ranged == 2u && f->faults == 0u && f->late == 0u);

    power_on(); /* something was still at work: the command is sent again */
    b.busy_until = 500u;
    assert(sat_cd_read(200u, 2u, to) && b.waits != 0u && f->waits == b.waits && f->faults == 0u);
    check(to, 200u, 2u);

    power_on(); /* a command that never raises the flag: no fault */
    b.no_connect_flag = 1u;
    assert(sat_cd_read(200u, 2u, to) && f->faults == 0u && f->late == 1u);
    check(to, 200u, 2u);

    power_on(); /* a sector refused for a while: asked for again */
    b.refuse_gets = 200u;
    assert(sat_cd_read(0x12345u, 5u, to) && f->faults == 0u && b.plays == 1u);
    check(to, 0x12345u, 5u);

    power_on(); /* refused for longer: played again */
    b.refuse_gets = 1000u;
    assert(sat_cd_read(600u, 5u, to) && f->faults == 1u && b.plays == 2u);
    check(to, 600u, 5u);

    power_on(); /* refused after two sectors, through more than one play: goes on from the third */
    b.good_gets = 2u;
    b.refuse_gets = 2500u;
    memset(to, 0, sizeof to);
    assert(sat_cd_read(600u, 5u, to) && f->faults > 1u && b.plays == f->faults + 1u && f->last.fad == 602u);
    assert(f->first.fad == 600u && f->first.step == SAT_CD_GET);
    check(to, 600u, 5u);

    power_on(); /* refused until the filters are reset and the sector length is set */
    b.stuck = b.no_length = 1u;
    assert(sat_cd_read(600u, 5u, to) && f->faults == 1u && b.plays == 2u);
    check(to, 600u, 5u);

    power_on(); /* slow, 3 seconds a sector: the silence is counted from the last one */
    b.pace = 3u * SECOND;
    assert(sat_cd_read(600u, 4u, to) && f->faults == 0u && b.plays == 1u);
    check(to, 600u, 4u);

    power_on(); /* refused for ever: the answer shown is the refusal, not the clean-up's after it */
    b.refuse_gets = 0xFFFFFFFFu;
    assert(!sat_cd_read(400u, 5u, to) && f->first.step == SAT_CD_GET && f->last.step == SAT_CD_GET);
    assert(f->first.cr1 == 0xFF00u && f->last.cr1 == 0xFF00u && !s_no_range);

    power_on(); /* a play that brings nothing: played again */
    b.silent_plays = 1u;
    assert(sat_cd_read(400u, 5u, to) && b.plays == 2u);
    check(to, 400u, 5u);
    assert(f->faults == 1u && f->first.step == SAT_CD_SILENT && f->first.fad == 400u);

    power_on(); /* no sector ever: it ends, and says so */
    b.silent_plays = 99u;
    assert(!sat_cd_read(400u, 1u, to) && b.plays == READ_TRIES && !s_no_range);

    power_on(); /* a block that refuses the range: read without it, and so from then on */
    b.no_ranges = 1u;
    assert(sat_cd_read(400u, 5u, to) && b.ranged == 0u && f->first.step == SAT_CD_RANGE);
    check(to, 400u, 5u);
    const uint32_t faults = f->faults;
    assert(sat_cd_read(700u, 2u, to) && sat_cd_play(900u, 9u) && f->faults == faults);

    power_on(); /* the same and then silence: the text has both, the range first */
    b.no_ranges = 1u;
    b.silent_plays = 99u;
    assert(!sat_cd_read(91953u, 3u, to));
    assert(strncmp(sat_cd_fault_text(), "  cd first 1 FF00 0001 at 91953\n  cd last 8n 0300 0041 at 91953\n  faults 4 ", 74u) == 0);

    s_f.faults = 12u;
    s_f.waits = 34u;
    s_f.late = 56u;
    assert(strstr(sat_cd_fault_text(), "\n  faults 12 waits 34 late 56\n") != NULL);

    power_on(); /* nothing yet is not a fault */
    assert(sat_cd_play(300u, 1u) && sat_cd_take(to, SAT_CD_SILENCE, SAT_CD_SILENCE) == 0 && f->faults == 0u);

    power_on(); /* the music's take: a refusal costs little of the frame */
    assert(sat_cd_play(300u, 9u));
    b.seek_until = 0u;
    b.stuck = 1u;
    for (unsigned i = 1; i < TAKE_REFUSALS; i++) assert(sat_cd_take(to, SAT_CD_SILENCE, SAT_CD_SILENCE) == 0);
    uint32_t since = b.time;
    assert(sat_cd_take(to, SAT_CD_SILENCE, SAT_CD_SILENCE) == -1 && b.plays == 1u && f->last.step == SAT_CD_GET && b.time - since < SECOND / 60u);
    assert(strcmp(sat_cd_fault_line(), "CD read failed: 7 FF00 0041 at 300") == 0);

    power_on(); /* a block that refuses everything */
    b.dead = 1u;
    assert(!sat_cd_read(400u, 1u, to) && f->first.step == SAT_CD_PAUSE);
    assert(strcmp(sat_cd_fault_line(), "CD read failed: 0 FF00 0041 at 400") == 0);

    power_on(); /* a block that never says how many have come: a whole read fails and names it */
    b.no_counts = 1u;
    assert(!sat_cd_read(400u, 1u, to) && f->faults == READ_TRIES && f->first.step == SAT_CD_COUNT && f->first.cr1 == 0xFF00u);

    power_on(); /* a late answer to the taking of a sector: the sector is not lost */
    assert(sat_cd_play(300u, 2u));
    b.late_gets = 1u;
    int got;
    while ((got = sat_cd_take(to, SAT_CD_SILENCE, SAT_CD_SILENCE)) == 0) {}
    assert(got == 1 && f->faults == 0u);
    check(to, 300u, 1u);

    power_on(); /* busy after a play, as the music's take meets it: nothing yet, and it costs little */
    assert(sat_cd_play(300u, 9u));
    b.busy_until = b.now + 100000u;
    since = b.time;
    assert(sat_cd_take(to, SAT_CD_SILENCE, SAT_CD_SILENCE) == 0 && f->faults == 0u && f->waits != 0u && b.time - since < SECOND / 60u);
    b.busy_until = 1u;
    while ((got = sat_cd_take(to, SAT_CD_SILENCE, SAT_CD_SILENCE)) == 0) {}
    assert(got == 1 && f->faults == 0u);
    check(to, 300u, 1u);
    b.busy_until = b.now + 1000u; /* a play still waits longer than a take */
    since = b.time;
    assert(sat_cd_play(300u, 9u) && b.time - since > SECOND / 60u);
    b.dead = 1u; /* and then for ever: the silence ends it */
    while ((got = sat_cd_take(to, SAT_CD_SILENCE, SAT_CD_SILENCE)) == 0) {}
    assert(got == -1 && f->faults == 1u && f->first.step == SAT_CD_SILENT && f->first.cr1 == 0xFF00u);

    power_on(); /* the music's play is as brief as its take, on a busy block and on a dead one */
    b.busy_until = b.now + 1000u;
    since = b.time;
    assert(!sat_cd_play_brief(300u, 9u) && f->faults == 1u && b.time - since < SECOND / 60u);
    b.busy_until = 1u;
    assert(sat_cd_play_brief(300u, 9u) && f->faults == 1u);
    while ((got = sat_cd_take(to, SAT_CD_SILENCE, SAT_CD_SILENCE)) == 0) {}
    assert(got == 1);
    check(to, 300u, 1u);
    b.dead = 1u;
    since = b.time;
    sat_cd_again(false);
    assert(!s_no_range && b.time - since < SECOND / 60u);
    since = b.time;
    assert(!sat_cd_play_brief(300u, 9u) && b.time - since < SECOND / 60u);

    power_on(); /* it chooses its own silence */
    b.silent_plays = 1u;
    since = b.time;
    assert(sat_cd_play_brief(300u, 9u));
    while ((got = sat_cd_take(to, SECOND, SECOND)) == 0) {}
    assert(got == -1 && f->first.step == SAT_CD_SILENT && b.time - since > SECOND && b.time - since < SECOND + SECOND / 60u);

    for (unsigned stops = 0; stops < 2u; stops++) { /* a shorter one when the block says all the while that the drive stands still */
        power_on();
        b.silent_plays = 1u;
        b.still = 1u;
        since = b.time;
        assert(sat_cd_play_brief(300u, 9u));
        while ((got = sat_cd_take(to, 3u * SECOND, SECOND)) == 0) {
            if (stops == 0u && b.time - since > SECOND / 2u && b.time - since < SECOND) b.still = 0u; /* it moved meanwhile */
            else b.still = 1u;
        }
        const uint32_t took = b.time - since, want = stops == 0u ? 2u * SECOND : SECOND;
        assert(got == -1 && f->first.step == SAT_CD_SILENT && f->first.cr1 >> 8 == 1u);
        assert(took >= want && took < want + SECOND / 60u);
    }
    power_on(); /* but a drive that pauses because the buffer is full is no fault, nor one that waits for a whole read */
    b.still = 1u;
    assert(sat_cd_play_brief(300u, 9u));
    for (unsigned i = 0; i < 9u; i++) {
        since = b.time;
        while (b.time - since < SECOND) (void)sat_hw_frt(); /* the ring had no room */
        while ((got = sat_cd_take(to, 3u * SECOND, SECOND)) == 0) {}
        assert(got == 1);
        check(to, 300u + i, 1u);
    }
    assert(f->faults == 0u);

    power_on(); /* "paused" was the last good answer, and now the block gives none: that is not "paused" */
    b.silent_plays = b.still = 1u;
    assert(sat_cd_play_brief(300u, 9u) && sat_cd_take(to, 3u * SECOND, SECOND / 2u) == 0);
    b.no_counts = 1u;
    since = b.time;
    while ((got = sat_cd_take(to, 3u * SECOND, SECOND / 2u)) == 0) {}
    assert(got == -1 && b.time - since > 2u * SECOND);

    power_on(); /* a sector refused in one frame is asked for again in the next: no play lost */
    assert(sat_cd_play_brief(300u, 9u));
    b.seek_until = 0u;
    b.stuck = 1u;
    assert(sat_cd_take(to, SAT_CD_SILENCE, SAT_CD_SILENCE) == 0 && f->first.step == SAT_CD_GET);
    b.stuck = 0u;
    while ((got = sat_cd_take(to, SAT_CD_SILENCE, SAT_CD_SILENCE)) == 0) {}
    assert(got == 1 && b.plays == 1u);
    check(to, 300u, 1u);

    power_on(); /* two refusals, a good sector and two more: never three in a row */
    assert(sat_cd_play_brief(300u, 9u));
    b.seek_until = 0u;
    for (unsigned i = 0; i < 6u; i++) {
        b.stuck = i % 3u != 2u;
        while ((got = sat_cd_take(to, SAT_CD_SILENCE, SAT_CD_SILENCE)) == 0 && b.stuck == 0u) {}
        assert(got == (b.stuck == 0u ? 1 : 0));
    }
    check(to, 301u, 1u);

    power_on(); /* nor do the refusals of the play before count */
    for (unsigned play = 0; play < 2u; play++) {
        assert(sat_cd_play_brief(300u, 9u));
        b.seek_until = 0u;
        b.stuck = 1u;
        for (unsigned i = 1; i < TAKE_REFUSALS; i++) assert(sat_cd_take(to, SAT_CD_SILENCE, SAT_CD_SILENCE) == 0);
    }
    assert(f->faults == 2u * (TAKE_REFUSALS - 1u));

    power_on(); /* a sector taken whose data never comes is gone: the next is not taken for it */
    assert(sat_cd_play_brief(300u, 9u));
    b.no_data = 1u;
    while ((got = sat_cd_take(to, SAT_CD_SILENCE, SAT_CD_SILENCE)) == 0) {}
    assert(got == -1 && f->last.step == SAT_CD_GET);

    /* The block refuses commands for a while from the start of a play over one that still runs: the play fails, or
     * comes over a drive that stands still (the model asserts it). */
    unsigned refused = 0u;
    for (unsigned wait = 1; wait < 100u; wait++) {
        power_on();
        assert(sat_cd_play_brief(1000u, 500u));
        b.busy_until = b.now + wait * 10u;
        since = b.time;
        const bool ok = sat_cd_play_brief(1009u, 491u);
        assert(ok ? f->faults == 0u : f->first.step == SAT_CD_PAUSE && b.time - since < SECOND / 150u);
        refused += !ok;
    }
    assert(refused > 0u && refused < 99u);

    power_on(); /* the reset before a try without the range refused: the old play's range must not cut the new one */
    assert(sat_cd_play_brief(1500u, 100u));
    b.dead = 1u;
    sat_cd_again(true);
    b.dead = 0u;
    b.no_resets = 1u; /* and refused again in the play: no play */
    assert(!sat_cd_play_brief(968u, 632u) && f->last.step == SAT_CD_RESET && b.range_on);
    b.no_resets = 0u;
    assert(sat_cd_play_brief(968u, 632u) && !b.range_on);

    /* The old play still runs, some sectors ahead: whenever its next sector comes, none of them enters the new
     * play. Before a second try, with the range and without; after a stop, when the same song starts again; and
     * with nothing between, as a pack is asked for again. */
    for (unsigned phase = 0; phase < 4u * 140u; phase++) {
        power_on();
        assert(sat_cd_play_brief(1000u, 500u));
        b.head = 1017u;
        b.head_at = b.time + phase % 140u * 10u;
        if (phase < 280u) sat_cd_again(phase >= 140u);
        else if (phase < 420u) sat_cd_stop();
        for (since = b.time; phase < 280u && b.time - since < SECOND / 60u;) (void)sat_hw_frt(), (void)bus_read(0x25890008u);
        assert(sat_cd_play_brief(1009u, 491u));
        while ((got = sat_cd_take(to, SAT_CD_SILENCE, SAT_CD_SILENCE)) == 0) {}
        assert(got == 1);
        check(to, 1009u, 1u);
    }
    for (unsigned phase = 0; phase < 140u; phase++) { /* nor when a whole read tries again */
        power_on();
        b.runs = phase * 10u + 1u;
        b.good_gets = 2u;
        b.refuse_gets = 1000u;
        assert(sat_cd_read(600u, 40u, to) && f->faults == 1u && b.plays == 2u);
        check(to, 600u, 40u);
    }

    power_on(); /* tried again after a reset, and then without the range; the next whole read goes that way first */
    b.stuck = b.no_length = 1u;
    assert(sat_cd_play_brief(300u, 9u));
    while ((got = sat_cd_take(to, SAT_CD_SILENCE, SAT_CD_SILENCE)) == 0) {}
    assert(got == -1);
    sat_cd_again(false);
    assert(!s_no_range && sat_cd_play_brief(300u, 9u) && b.ranged == 2u);
    while ((got = sat_cd_take(to, SAT_CD_SILENCE, SAT_CD_SILENCE)) == 0) {}
    assert(got == 1);
    sat_cd_again(true);
    assert(s_no_range && sat_cd_play_brief(301u, 9u) && b.ranged == 2u);
    while ((got = sat_cd_take(to, SAT_CD_SILENCE, SAT_CD_SILENCE)) == 0) {}
    assert(got == 1);
    check(to, 301u, 1u);
    assert(sat_cd_read(400u, 2u, to) && s_no_range && b.ranged == 2u);
    b.silent_plays = 2u; /* and tries the range as well when that brings nothing */
    assert(sat_cd_read(400u, 2u, to) && !s_no_range && b.ranged == 3u);
    puts("sat_cd: ok");
    return 0;
}
