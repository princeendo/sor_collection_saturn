/*
 * Host tests for card_write_new's logic against a fake of the Satiator
 * library's calls (EXP-0035, Task 12). The real library is not compiled here.
 */
#include <assert.h>
#include <stdint.h>
#include <string.h>

#include "../../saturn/card/card_write.h"
#include "../../saturn/vendor/libsatiator/satiator.h"

/* ---- the fake library ---- */

enum { MAX_PIECES = 64, MAX_EXIST = 16 };

static struct {
    int mode_result;
    int mode_calls;
    int open_calls;
    char last_open_name[32];
    int last_open_flags;
    int exist_count;                /* names SORBnnnn.TXT for n <= exist_count exist */
    int always_exist;               /* every name exists */
    int open_error;                 /* returned for a name that does not exist, if < 0 */
    int handle;
    int write_calls;
    int piece_len[MAX_PIECES];
    uint8_t written[200000];
    uint32_t written_size;
    int fail_write_at;              /* 1-based index of the write that misbehaves, 0 = none */
    int fail_write_result;
    int sync_result;
    int sync_calls;
    int close_result;
    int close_calls;
    int fd_closed_with;
    int fw_result;
    const char *fw_text;
    int order_ok;                   /* mode, open, writes, sync, close in order */
    int stage;
} fake;

static void fake_reset(void) {
    memset(&fake, 0, sizeof(fake));
    fake.handle = 3;
    fake.fw_result = -1;
    fake.sync_result = 4242; /* the real call returns the file offset */
    fake.order_ok = 1;
}

int s_mode(enum satiator_mode mode) {
    assert(mode == s_api);
    fake.mode_calls++;
    if (fake.stage != 0) {
        fake.order_ok = 0;
    }
    fake.stage = 1;
    return fake.mode_result;
}

int s_open(const char *filename, int flags) {
    fake.open_calls++;
    assert(((uintptr_t)filename & 3u) == 0u); /* the library reads words */
    assert(strlen(filename) < sizeof(fake.last_open_name));
    strcpy(fake.last_open_name, filename);
    fake.last_open_flags = flags;
    if (fake.stage < 1) {
        fake.order_ok = 0;
    }
    int n = 0;
    if (strlen(filename) == 12u) {
        for (int i = 4; i < 8; i++) {
            n = n * 10 + (filename[i] - '0');
        }
    }
    if (fake.always_exist || n <= fake.exist_count) {
        return -FR_EXIST;
    }
    if (fake.open_error < 0) {
        return fake.open_error;
    }
    fake.stage = 2;
    return fake.handle;
}

int s_write(int fd, const void *buf, int len) {
    assert(fd == fake.handle);
    assert(len >= 0 && len <= S_MAXBUF);
    assert(((uintptr_t)buf & 3u) == 0u);
    if (fake.stage != 2) {
        fake.order_ok = 0;
    }
    assert(fake.write_calls < MAX_PIECES);
    fake.piece_len[fake.write_calls] = len;
    fake.write_calls++;
    if (fake.fail_write_at == fake.write_calls) {
        return fake.fail_write_result;
    }
    assert(fake.written_size + (uint32_t)len <= sizeof(fake.written));
    memcpy(fake.written + fake.written_size, buf, (size_t)len);
    fake.written_size += (uint32_t)len;
    return len;
}

int s_sync(int fd) {
    assert(fd == fake.handle);
    fake.sync_calls++;
    if (fake.stage != 2) {
        fake.order_ok = 0;
    }
    fake.stage = 3;
    return fake.sync_result;
}

int s_close(int fd) {
    fake.close_calls++;
    fake.fd_closed_with = fd;
    if (fake.stage < 2) {
        fake.order_ok = 0;
    }
    fake.stage = 4;
    return fake.close_result;
}

int s_get_fw_version(char *buf, int buflen) {
    if (fake.fw_result < 0) {
        return fake.fw_result;
    }
    /* The real call stores whole words: ceil(min(buflen - 1, length) / 4). */
    assert(((uintptr_t)buf & 3u) == 0u && buflen % 4 == 0);
    assert((((int)strlen(fake.fw_text) + 3) / 4) * 4 <= buflen);
    assert((int)strlen(fake.fw_text) < buflen);
    strcpy(buf, fake.fw_text);
    return fake.fw_result;
}

/* ---- tests ---- */

static _Alignas(4) uint8_t data[6000];

static void fill_data(void) {
    for (unsigned i = 0; i < sizeof(data); i++) {
        data[i] = (uint8_t)(i * 13u + 5u);
    }
}

static void test_no_card(void) {
    fake_reset();
    fake.mode_result = -1;
    char name[13] = "untouched";
    int detail = 99;
    assert(card_write_new("SORB", data, 100, name, &detail) == CARD_NONE);
    assert(detail == -1);
    assert(fake.open_calls == 0 && fake.write_calls == 0 && fake.close_calls == 0);
    assert(strcmp(name, "untouched") == 0);
}

static void test_success_chunks(void) {
    fake_reset();
    fake.fw_result = 3;
    fake.fw_text = "v71";
    char name[13];
    int detail = 0;
    assert(card_write_new("SORB", data, 5000, name, &detail) == CARD_OK);
    assert(strcmp(name, "SORB0001.TXT") == 0);
    assert(strcmp(fake.last_open_name, "SORB0001.TXT") == 0);
    assert(fake.last_open_flags == (FA_WRITE | FA_CREATE_NEW));
    assert(fake.write_calls == 3);
    assert(fake.piece_len[0] == 2048 && fake.piece_len[1] == 2048 && fake.piece_len[2] == 904);
    assert(fake.written_size == 5000u && memcmp(fake.written, data, 5000) == 0);
    assert(fake.sync_calls == 1 && fake.close_calls == 1 && fake.fd_closed_with == fake.handle);
    assert(fake.sync_result > 0); /* a positive offset from s_sync is success */
    assert(fake.order_ok);
    assert(detail == 71);
}

static void test_exact_multiple_and_empty(void) {
    fake_reset();
    char name[13];
    int detail = -1;
    assert(card_write_new("SORP", data, 4096, name, &detail) == CARD_OK);
    assert(strcmp(name, "SORP0001.TXT") == 0);
    assert(fake.write_calls == 2 && fake.piece_len[0] == 2048 && fake.piece_len[1] == 2048);
    assert(detail == 0); /* the firmware version could not be read */

    fake_reset();
    assert(card_write_new("SORB", data, 0, name, &detail) == CARD_OK);
    assert(fake.write_calls == 0 && fake.close_calls == 1);
}

static void test_fw_version_parsing(void) {
    char name[13];
    int detail;

    fake_reset();
    fake.fw_result = 12;
    fake.fw_text = "Satiator v71";
    assert(card_write_new("SORB", data, 10, name, &detail) == CARD_OK);
    assert(detail == 71);

    fake_reset();
    fake.fw_result = 4;
    fake.fw_text = "none";
    assert(card_write_new("SORB", data, 10, name, &detail) == CARD_OK);
    assert(detail == 0);

    fake_reset();
    fake.fw_result = 0;
    fake.fw_text = "";
    assert(card_write_new("SORB", data, 10, name, &detail) == CARD_OK);
    assert(detail == 0);

    /* A huge number does not overflow into garbage. */
    fake_reset();
    fake.fw_result = 20;
    fake.fw_text = "99999999999999999999";
    assert(card_write_new("SORB", data, 10, name, &detail) == CARD_OK);
    assert(detail >= 0);
}

static void test_name_stepping(void) {
    fake_reset();
    fake.exist_count = 3;
    char name[13];
    int detail = 0;
    assert(card_write_new("SORB", data, 10, name, &detail) == CARD_OK);
    assert(strcmp(name, "SORB0004.TXT") == 0);
    assert(fake.open_calls == 4);
    assert(fake.mode_calls == 1);
}

static void test_all_names_exist(void) {
    fake_reset();
    fake.always_exist = 1;
    char name[13];
    int detail = 0;
    assert(card_write_new("SORB", data, 10, name, &detail) == CARD_OPEN);
    assert(detail == -FR_EXIST);
    assert(fake.open_calls == 9999);
    assert(strcmp(fake.last_open_name, "SORB9999.TXT") == 0);
    assert(fake.write_calls == 0 && fake.close_calls == 0);
}

static void test_last_free_name(void) {
    fake_reset();
    fake.exist_count = 9998;
    char name[13];
    int detail = 0;
    assert(card_write_new("SORB", data, 10, name, &detail) == CARD_OK);
    assert(strcmp(name, "SORB9999.TXT") == 0);
    assert(fake.open_calls == 9999);
}

static void test_open_error_stops(void) {
    fake_reset();
    fake.open_error = -FR_DENIED;
    char name[13];
    int detail = 0;
    assert(card_write_new("SORB", data, 10, name, &detail) == CARD_OPEN);
    assert(detail == -FR_DENIED);
    assert(fake.open_calls == 1);
    assert(fake.write_calls == 0);

    /* A timeout code from the library is passed through. */
    fake_reset();
    fake.open_error = -100;
    assert(card_write_new("SORB", data, 10, name, &detail) == CARD_OPEN);
    assert(detail == -100);
}

static void test_short_write_stops(void) {
    fake_reset();
    fake.fail_write_at = 2;
    fake.fail_write_result = 1000;
    char name[13];
    int detail = 0;
    assert(card_write_new("SORB", data, 6000, name, &detail) == CARD_WRITE);
    assert(detail == 1000);
    assert(fake.write_calls == 2);
    assert(fake.close_calls == 1); /* the handle is released */
}

static void test_failed_write_stops(void) {
    fake_reset();
    fake.fail_write_at = 1;
    fake.fail_write_result = -FR_DISK_ERR;
    char name[13];
    int detail = 0;
    assert(card_write_new("SORB", data, 6000, name, &detail) == CARD_WRITE);
    assert(detail == -FR_DISK_ERR);
    assert(fake.write_calls == 1);
    assert(fake.sync_calls == 0);
    assert(fake.close_calls == 1);
}

static void test_sync_and_close_failures(void) {
    char name[13];
    int detail = 0;

    fake_reset();
    fake.sync_result = -FR_DISK_ERR;
    assert(card_write_new("SORB", data, 10, name, &detail) == CARD_CLOSE);
    assert(detail == -FR_DISK_ERR);
    assert(fake.close_calls == 1); /* still closed */

    fake_reset();
    fake.close_result = -FR_INVALID_OBJECT;
    assert(card_write_new("SORB", data, 10, name, &detail) == CARD_CLOSE);
    assert(detail == -FR_INVALID_OBJECT);
}

static void test_misaligned_data_is_refused(void) {
    fake_reset();
    char name[13] = "untouched";
    int detail = 0;
    assert(card_write_new("SORB", data + 1, 100, name, &detail) == CARD_ALIGN);
    assert(detail == 1);
    assert(card_write_new("SORB", data + 2, 100, name, &detail) == CARD_ALIGN);
    assert(detail == 2);
    assert(card_write_new("SORB", data + 3, 100, name, NULL) == CARD_ALIGN);
    /* No card command is sent. */
    assert(fake.mode_calls == 0 && fake.open_calls == 0 && fake.close_calls == 0);
    assert(strcmp(name, "untouched") == 0);
    /* An aligned address at an odd offset of pieces is fine. */
    assert(card_write_new("SORB", data + 4, 100, name, &detail) == CARD_OK);
}

static void test_timed_out_version_read_is_unknown(void) {
    char name[13];
    int detail = -1;
    /* A timed-out read returns -100: unknown. */
    fake_reset();
    fake.fw_result = -100;
    assert(card_write_new("SORB", data, 10, name, &detail) == CARD_OK);
    assert(detail == 0);
    /* A length that does not fit the buffer is implausible: unknown. */
    fake_reset();
    fake.fw_result = 32;
    fake.fw_text = "7";
    assert(card_write_new("SORB", data, 10, name, &detail) == CARD_OK);
    assert(detail == 0);
}

static void test_null_detail(void) {
    fake_reset();
    char name[13];
    assert(card_write_new("SORB", data, 10, name, NULL) == CARD_OK);
    fake_reset();
    fake.mode_result = -1;
    assert(card_write_new("SORB", data, 10, name, NULL) == CARD_NONE);
}

/* The progress hook: the steps in order, between library calls. */
enum { MAX_EVENTS = 32 };
static struct {
    int count;
    int step[MAX_EVENTS];
    uint32_t bytes[MAX_EVENTS];
    char name[MAX_EVENTS][13];
    int writes_before[MAX_EVENTS];
} events;

static void record_progress(int step, const char *name, uint32_t bytes) {
    assert(events.count < MAX_EVENTS);
    events.step[events.count] = step;
    events.bytes[events.count] = bytes;
    strcpy(events.name[events.count], name != NULL ? name : "");
    events.writes_before[events.count] = fake.write_calls;
    events.count++;
}

static void test_progress_hook(void) {
    char name[13];
    int detail = 0;
    memset(&events, 0, sizeof(events));
    fake_reset();
    fake.exist_count = 1;
    card_write_progress = record_progress;
    assert(card_write_new("SORP", data, 5000, name, &detail) == CARD_OK);
    static const int k_steps[] = { CARD_NONE, CARD_OPEN, CARD_OPEN, CARD_WRITE, CARD_WRITE,
        CARD_WRITE, CARD_WRITE, CARD_CLOSE };
    static const uint32_t k_bytes[] = { 0, 0, 0, 0, 2048, 4096, 5000, 5000 };
    assert(events.count == 8);
    for (int i = 0; i < 8; i++) {
        assert(events.step[i] == k_steps[i]);
        assert(events.bytes[i] == k_bytes[i]);
    }
    assert(strcmp(events.name[0], "") == 0);
    assert(strcmp(events.name[1], "SORP0001.TXT") == 0);
    assert(strcmp(events.name[2], "SORP0002.TXT") == 0);
    assert(strcmp(events.name[7], "SORP0002.TXT") == 0);
    assert(events.writes_before[3] == 0 && events.writes_before[6] == 3);

    /* No card: only the mode step. */
    memset(&events, 0, sizeof(events));
    fake_reset();
    fake.mode_result = -1;
    assert(card_write_new("SORP", data, 5000, name, &detail) == CARD_NONE);
    assert(events.count == 1 && events.step[0] == CARD_NONE);
    card_write_progress = NULL;
}

int main(void) {
    fill_data();
    test_no_card();
    test_success_chunks();
    test_exact_multiple_and_empty();
    test_fw_version_parsing();
    test_name_stepping();
    test_all_names_exist();
    test_last_free_name();
    test_open_error_stops();
    test_short_write_stops();
    test_failed_write_stops();
    test_sync_and_close_failures();
    test_misaligned_data_is_refused();
    test_timed_out_version_read_is_unknown();
    test_null_detail();
    test_progress_hook();
    return 0;
}
