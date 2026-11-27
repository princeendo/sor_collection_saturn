/* Write a results file to the Satiator's SD card (EXP-0035, Task 12). */
#include "card_write.h"

#include <stddef.h>

#include "../vendor/libsatiator/satiator.h"
#include "card_text.h"

enum { MAX_NAMES = 9999, FW_TEXT = 32 };

/* The first run of decimal digits in a version text, 0 if there is none. */
static int
first_number(const char *text, int length)
{
    int value = 0;
    int i = 0;
    while (i < length && (text[i] < '0' || text[i] > '9')) {
        i++;
    }
    for (; i < length && text[i] >= '0' && text[i] <= '9'; i++) {
        value = value * 10 + (text[i] - '0');
        if (value > 99999999) {
            return 99999999;
        }
    }
    return value;
}

static int
firmware_version(void)
{
    char text[FW_TEXT];
    const int length = s_get_fw_version(text, (int)sizeof(text));
    return length > 0 ? first_number(text, length) : 0;
}

int
card_write_new(const char prefix[4], const void *data, uint32_t size, char out_name[13],
               int *detail)
{
    int unused;
    if (detail == NULL) {
        detail = &unused;
    }
    *detail = 0;

    const int mode = s_mode(s_api);
    if (mode != 0) {
        *detail = mode;
        return CARD_NONE;
    }

    char name[13];
    int fd = -FR_EXIST;
    for (unsigned n = 1; n <= MAX_NAMES && fd == -FR_EXIST; n++) {
        card_name(prefix, n, name);
        fd = s_open(name, FA_WRITE | FA_CREATE_NEW);
    }
    if (fd < 0) {
        *detail = fd;
        return CARD_OPEN;
    }
    for (int i = 0; i < 13; i++) {
        out_name[i] = name[i];
    }

    const uint8_t *bytes = data;
    for (uint32_t done = 0; done < size;) {
        const uint32_t left = size - done;
        const int piece = (int)(left < S_MAXBUF ? left : S_MAXBUF);
        const int written = s_write(fd, bytes + done, piece);
        if (written != piece) {
            *detail = written;
            (void)s_close(fd);
            return CARD_WRITE;
        }
        done += (uint32_t)piece;
    }

    const int synced = s_sync(fd);
    const int closed = s_close(fd);
    if (synced < 0 || closed < 0) {
        *detail = synced < 0 ? synced : closed;
        return CARD_CLOSE;
    }
    *detail = firmware_version();
    return CARD_OK;
}
