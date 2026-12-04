/* The two-port input script parser (M2.2a, tools/host_ref/mdrt/pad_script.h). */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

#include "pad_script.h"

int main(int argc, char **argv) {
    pad_span_t s;
    assert(pad_span_parse("60:-", &s) && s.ticks == 60u && s.pad[0] == 0u && s.pad[1] == 0u);
    assert(pad_span_parse("2:RB", &s) && s.pad[0] == (PAD_R | PAD_B) && s.pad[1] == 0u);
    assert(pad_span_parse("12:R/S", &s) && s.pad[0] == PAD_R && s.pad[1] == PAD_S);
    assert(pad_span_parse("5:-/UL", &s) && s.pad[0] == 0u && s.pad[1] == (PAD_U | PAD_L));
    assert(pad_span_parse("1:SABCXYZMUDLR", &s) && s.pad[0] == 0x0FFFu);
    assert(!pad_span_parse("0:-", &s));
    assert(!pad_span_parse("3:", &s));
    assert(!pad_span_parse("3:Q", &s));
    assert(!pad_span_parse("3:AA", &s));
    assert(!pad_span_parse("3:A/", &s));
    assert(!pad_span_parse("x:A", &s));
    /* A file: spans on one line or several, comments to the end of a line. */
    assert(argc == 2);
    FILE *fp = fopen(argv[1], "w");
    assert(fp != NULL);
    fputs("# boot\n300:- 12:S  # start\n\n6:R/L 4:-/B\n7:C", fp);
    fclose(fp);
    pad_span_t *spans = NULL;
    size_t n = 0u, cap = 0u;
    assert(pad_script_load(argv[1], &spans, &n, &cap));
    assert(n == 5u);
    assert(spans[0].ticks == 300u && spans[1].pad[0] == PAD_S && spans[2].pad[1] == PAD_L);
    assert(spans[3].pad[0] == 0u && spans[3].pad[1] == PAD_B && spans[4].ticks == 7u);
    free(spans);
    remove(argv[1]);
    return 0;
}
