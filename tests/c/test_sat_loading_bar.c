/* The loading screen's bar (M1.3-polish): it never passes the read under way, never goes
 * back, catches up when a read ends early, and is full after the last one. */
#include <assert.h>
#include <stdio.h>

#include "../../src/common/sat_loading_bar.h"

int main(void) {
    sat_bar_t b;
    sat_bar_begin(&b, 32u, 128u, 960u << 10);
    assert(sat_bar_step(&b) == 32u); /* nothing is read yet */
    sat_bar_read(&b, 480u << 10);
    uint32_t last = 32u;
    for (unsigned i = 0; i < 90u; i++) {
        const uint32_t now = sat_bar_step(&b);
        assert(now >= last && now <= 80u);
        last = now;
    }
    assert(last > 60u && last < 80u); /* 90 of its 96 frames at the drive's speed, or less */
    for (unsigned i = 0; i < 100u; i++) last = sat_bar_step(&b);
    assert(last >= 79u && last <= 80u); /* waits at the read's end */
    sat_bar_read(&b, 240u << 10);
    assert(sat_bar_step(&b) < 82u);
    sat_bar_read(&b, 240u << 10); /* the read ended early */
    for (unsigned i = 0; i < 12u; i++) last = sat_bar_step(&b);
    assert(last >= 103u);
    sat_bar_read(&b, 900u << 10); /* more than was announced: not past the end */
    for (unsigned i = 0; i < 400u; i++) last = sat_bar_step(&b);
    assert(last == 128u);
    volatile uint32_t none = 0u; /* else the compiler sees a division by 0 and may drop the check */
    sat_bar_begin(&b, 0u, 32u, none); /* no size known: no division by it, which gives 0 on some hosts */
    assert(b.kib == 32u << 16);
    sat_bar_read(&b, 0u);
    assert(sat_bar_step(&b) == 0u);
    puts("sat_loading_bar OK");
    return 0;
}
