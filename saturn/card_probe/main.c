/*
 * Satiator card probe (EXP-0035, Task 12b; design in EXP-0040 "Proposed test
 * image"). It writes one file, SORPnnnn.TXT, to the Satiator's SD card with
 * saturn/card/card_write.c over the vendored libsatiator, and shows each step
 * on screen as it goes:
 *
 *   MODE                  the switch to the card's file API
 *   OPEN SORP0001.TXT     each name tried
 *   WRITE <bytes>         before each 2048-byte piece and after the last
 *   CLOSE                 sync and close
 *   OK SORP0001.TXT FW 71 or the failing step, its CARD_ code and detail
 *
 * The file: "SORP1 card-probe <build id>\n", the 20 blocks of
 * card_probe_fill (40,960 bytes), then card_seal's end line. On the host,
 * `python -m tools.saturn.card_result --probe FILE` checks every byte.
 * No cartridge data. After the result the screen stays as it is.
 */
#include <yaul.h>

#include <stdint.h>

#include "card/card_text.h"
#include "card/card_write.h"

#ifndef PROBE_BUILD_ID
#define PROBE_BUILD_ID "unknown"
#endif

enum {
    PIECES = 20,
    HEADER_MAX = 64,
    SEAL_LINE = 13,
    /* Room for the header, the pattern, the end line and 4 bytes of slack
     * (card_write.h: the library may read up to 3 bytes past the data). */
    FILE_CAP = HEADER_MAX + PIECES * CARD_PROBE_BLOCK + SEAL_LINE,
    /* Screen rows (1-based) of each step. */
    ROW_MODE = 6,
    ROW_OPEN = 7,
    ROW_WRITE = 8,
    ROW_CLOSE = 9,
    ROW_RESULT = 11
};

static _Alignas(4) char s_file[FILE_CAP + 4];

static const char k_header[] = "SORP1 card-probe " PROBE_BUILD_ID "\n";
_Static_assert(sizeof(k_header) - 1u <= HEADER_MAX, "probe header too long");

/* Show what is printed: at least one VBlank passes with it on screen. */
static void
show(void)
{
    dbgio_flush();
    vdp2_sync();
    vdp2_sync_wait();
}

static void
on_progress(int step, const char *name, uint32_t bytes)
{
    switch (step) {
    case CARD_NONE:
        dbgio_printf("\x1B[%u;1H  MODE\n", (unsigned)ROW_MODE);
        break;
    case CARD_OPEN:
        dbgio_printf("\x1B[%u;1H  OPEN %s\n", (unsigned)ROW_OPEN, name);
        break;
    case CARD_WRITE:
        dbgio_printf("\x1B[%u;1H  WRITE %lu\n", (unsigned)ROW_WRITE, (unsigned long)bytes);
        break;
    case CARD_CLOSE:
        dbgio_printf("\x1B[%u;1H  CLOSE\n", (unsigned)ROW_CLOSE);
        break;
    default:
        break;
    }
    show();
}

static const char *
step_name(int code)
{
    switch (code) {
    case CARD_NONE:
        return "NONE";
    case CARD_OPEN:
        return "OPEN";
    case CARD_WRITE:
        return "WRITE";
    case CARD_CLOSE:
        return "CLOSE";
    case CARD_ALIGN:
        return "ALIGN";
    default:
        return "CODE";
    }
}

/* The header, the pattern and the end line; returns the file's size. */
static uint32_t
build_file(void)
{
    uint32_t size = 0;
    for (; k_header[size] != '\0'; size++) {
        s_file[size] = k_header[size];
    }
    for (unsigned n = 0; n < PIECES; n++) {
        card_probe_fill((uint8_t *)s_file + size, n);
        size += CARD_PROBE_BLOCK;
    }
    return card_seal(s_file, size, FILE_CAP);
}

void
user_init(void)
{
    /* As the port at boot (saturn/port/main.c user_init). */
    cd_block_init();
    vdp2_tvmd_display_res_set(VDP2_TVMD_INTERLACE_NONE, VDP2_TVMD_HORZ_NORMAL_A,
        VDP2_TVMD_VERT_224);
}

int
main(void)
{
    dbgio_init();
    dbgio_dev_default_init(DBGIO_DEV_VDP2_ASYNC);
    dbgio_dev_font_load();
    vdp2_scrn_back_color_set(VDP2_VRAM_ADDR(VDP2_VRAM_BANK_B1, 0x1FFFEUL),
        COLOR_RGB1555(1, 0, 4, 16));
    vdp2_tvmd_display_set();

    const uint32_t size = build_file();
    dbgio_printf("\x1B[H\x1B[2J\n  SATURN CARD PROBE EXP-0035\n  BUILD %s\n  FILE %lu BYTES\n",
        PROBE_BUILD_ID, (unsigned long)size);
    show();
    show();

    card_write_progress = on_progress;
    char name[13] = "";
    int detail = 0;
    const int code = size != 0u ? card_write_new("SORP", s_file, size, name, &detail) : CARD_ALIGN;
    card_write_progress = NULL;

    if (code == CARD_OK) {
        dbgio_printf("\x1B[%u;1H  OK %s FW %d\n", (unsigned)ROW_RESULT, name, detail);
    } else {
        dbgio_printf("\x1B[%u;1H  %s %d %d\n", (unsigned)ROW_RESULT, step_name(code), code,
            detail);
    }
    dbgio_printf("  DONE\n");
    for (;;) {
        show();
    }
}
