/* sat_cd.c against a CD block that, unlike the emulators', takes time: a filter or buffer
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
    unsigned waits, plays, refuse_gets, silent_plays, dead, ranged, no_ranges, no_connect_flag, paused;
} b;
static uint16_t g_frt;

uint16_t sat_hw_frt(void) { return g_frt += 50u; }
void note_play(uint32_t fad) { (void)fad; b.plays++; }

static uint16_t ready(void) {
    uint32_t n = b.now > b.seek_until && b.connected ? (b.now - b.seek_until) / 20u : 0u;
    if (n > b.to - b.from) n = b.to - b.from;
    n -= b.at - b.from < n ? b.at - b.from : n;
    return (uint16_t)(n > BLOCKS ? BLOCKS : n);
}

static void run(void) {
    const uint16_t *const c = b.cr;
    const uint8_t code = (uint8_t)(c[0] >> 8);
    memset(b.answer, 0, sizeof b.answer);
    b.answer[0] = 0x0100u; /* paused */
    b.hirq |= 1u;
    if (b.dead || (b.no_ranges != 0u && code == 0x40)) { b.answer[0] = 0xFF00u; return; }
    if (b.now < b.busy_until) { b.answer[0] |= 0x8000u; b.waits++; return; }
    const uint32_t fad = (uint32_t)(c[0] & 0x7Fu) << 16 | c[1], count = (uint32_t)(c[2] & 0x7Fu) << 16 | c[3];
    bool selector = true;
    switch (code) {
    case 0x40: b.range_from = fad; b.range_to = fad + count; break;
    case 0x44: b.range_on = (c[0] & 0x40u) != 0u; break;
    case 0x48: b.at = b.from = b.to = 0u; if ((c[0] & 0xFFu) != 0u) b.range_on = b.connected = false; break;
    case 0x30: b.connected = true; break;
    case 0x60: break;
    default: selector = false; break;
    }
    if (selector) b.busy_until = b.now + WORK;
    if (code == 0x10) {
        assert(b.range_on || b.paused != 0u);
        b.paused = 0u;
        assert(!b.range_on || (b.range_from == fad && b.range_to == fad + count));
        b.ranged += b.range_on;
        b.from = b.at = fad;
        b.to = fad + count;
        b.seek_until = b.now + SEEK;
        if (b.silent_plays != 0u) b.silent_plays--, b.seek_until = 0xFFFFFFFFu;
    }
    if (code == 0x11) { assert(c[0] == 0x11FFu && c[1] == 0xFFFFu); b.paused = 1u; }
    if (code == 0x51) b.answer[3] = ready();
    if (code == 0x63) {
        assert(ready() != 0u && !b.transfer && c[3] == 1u);
        if (b.refuse_gets != 0u) { b.refuse_gets--; b.answer[0] = 0xFF00u; return; }
        b.transfer = true;
        b.words = 0u;
        b.taken_fad = b.at++;
        b.hirq |= 2u;
    }
    if (code == 0x06) b.transfer = false;
}

static uint16_t bus_read(uint32_t at) {
    b.now++;
    if (b.busy_until != 0u && b.now >= b.busy_until) {
        b.busy_until = 0u;
        if (b.no_connect_flag == 0u || b.cr[0] != 0x3000u) b.hirq |= 0x40u;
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
    static uint16_t to[5u * 1024u];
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
    assert(strncmp(sat_cd_fault_text(), "  cd first 1 FF00 0001 at 91953\n  cd last 8n 0100 0041 at 91953\n  faults 4 ", 74u) == 0);

    power_on(); /* nothing yet is not a fault */
    assert(sat_cd_play(300u, 1u) && sat_cd_take(to) == 0 && f->faults == 0u);

    power_on(); /* a block that refuses everything */
    b.dead = 1u;
    assert(!sat_cd_read(400u, 1u, to) && sat_cd_take(to) == -1 && f->last.step == SAT_CD_COUNT);
    puts("sat_cd: ok");
    return 0;
}
