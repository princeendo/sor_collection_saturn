#include "sat_bup.h"

#include <string.h>

#include <yaul.h>

#include "boot_handoff.h"
#include "sat_crc32.h"

/*
 * BIOS Backup RAM library (Sega's SBL `sega_bup.h` interface; the entry,
 * area sizes, comment length and block size are Leads that M0.2 records
 * through sat_bup_report_t). The init entry is the word at 0x06000358; it
 * copies the library into `lib` and leaves its function table's address in
 * the word at 0x06000354.
 */
#define BUP_INIT_PTR   0x06000358UL
#define BUP_VECTOR_PTR 0x06000354UL
#define BUP_DEVICE_INTERNAL 0u

typedef struct {
    uint16_t unit_id;
    uint16_t partition;
} bup_config_t;

typedef struct {
    uint32_t totalsize;
    uint32_t totalblock;
    uint32_t blocksize;
    uint32_t freesize;
    uint32_t freeblock;
    uint32_t datanum;
} bup_stat_t;

typedef struct {
    uint8_t filename[12];
    uint8_t comment[11];
    uint8_t language;
    uint32_t date;
    uint32_t datasize;
    uint16_t blocksize;
} bup_dir_t;

enum { BUP_NON = 1, BUP_UNFORMAT = 2, BUP_WRITE_PROTECT = 3, BUP_NOT_ENOUGH_MEMORY = 4,
    BUP_NOT_FOUND = 5, BUP_FOUND = 6, BUP_NO_MATCH = 7, BUP_BROKEN = 8 };

typedef void (*bup_init_t)(uint32_t *lib, uint32_t *work, bup_config_t cfg[3]);
typedef int32_t (*bup_sel_part_t)(uint32_t device, uint16_t num);
typedef int32_t (*bup_stat_fn_t)(uint32_t device, uint32_t datasize, bup_stat_t *tb);
typedef int32_t (*bup_write_t)(uint32_t device, bup_dir_t *tb, const uint8_t *data, uint8_t wmode);
typedef int32_t (*bup_read_t)(uint32_t device, const uint8_t *filename, uint8_t *data);
typedef int32_t (*bup_dir_fn_t)(uint32_t device, const uint8_t *filename, uint16_t tbsize, bup_dir_t *tb);
typedef int32_t (*bup_verify_t)(uint32_t device, const uint8_t *filename, const uint8_t *data);

static uint32_t
bup_vec(unsigned offset)
{
    const uint32_t table = *(volatile uint32_t *)BUP_VECTOR_PTR;
    return *(volatile uint32_t *)(table + offset);
}

#define BUP_STAT   ((bup_stat_fn_t)bup_vec(12))
#define BUP_WRITE  ((bup_write_t)bup_vec(16))
#define BUP_READ   ((bup_read_t)bup_vec(20))
#define BUP_DIR    ((bup_dir_fn_t)bup_vec(28))
#define BUP_VERIFY ((bup_verify_t)bup_vec(32))

#define CANARY 0xA5u
#define GUARD_SIZE 4096u

static sat_bup_status_t s_status = SAT_BUP_NO_DEVICE;
static bool s_found;
static bup_dir_t s_dirs[32];

static uint32_t
area_used(const volatile uint8_t *area, uint32_t size)
{
    uint32_t used = size;
    while (used > 0u && area[used - 1u] == CANARY) {
        used--;
    }
    return used;
}

static void
fill_dir(bup_dir_t *dir, const char *name, const char *comment, uint32_t size)
{
    memset(dir, 0, sizeof(*dir));
    strncpy((char *)dir->filename, name, sizeof(dir->filename) - 1u);
    strncpy((char *)dir->comment, comment, sizeof(dir->comment) - 1u);
    dir->language = 1u; /* English */
    dir->date = 0u;     /* reproducible images */
    dir->datasize = size;
}

void
sat_save_defaults(sat_save_t *save)
{
    memset(save, 0, sizeof(*save));
    save->magic = SAT_SAVE_MAGIC;
    save->version = SAT_SAVE_VERSION;
    save->size = (uint16_t)sizeof(*save);
    for (unsigned g = 0; g < SAT_SAVE_GAMES; g++) {
        for (unsigned p = 0; p < 2u; p++) {
            for (unsigned i = 0; i < 8u; i++) {
                save->btn_map[g][p][i] = (uint8_t)(i < 6u ? i : 6u); /* 1:1, L/R Mode */
            }
        }
    }
}

sat_bup_status_t
sat_bup_init(sat_bup_report_t *r)
{
    memset(r, 0, sizeof(*r));
    volatile uint8_t *const lib = (volatile uint8_t *)SAT_LOW_BUP_LIB_ADDR;
    volatile uint8_t *const work = (volatile uint8_t *)SAT_LOW_BUP_WORK_ADDR;
    volatile uint8_t *const guard = work + SAT_LOW_BUP_WORK_SIZE;
    for (uint32_t i = 0; i < SAT_LOW_BUP_LIB_SIZE + SAT_LOW_BUP_WORK_SIZE + GUARD_SIZE; i++) {
        lib[i] = CANARY; /* lib, work and guard are contiguous (§3.2) */
    }

    r->init_vector = *(volatile uint32_t *)BUP_INIT_PTR;
    s_status = SAT_BUP_NO_DEVICE;
    if (r->init_vector == 0u || r->init_vector >= 0x00080000u) {
        return s_status; /* not a BIOS ROM address: do not call it */
    }
    bup_config_t cfg[3];
    memset(cfg, 0, sizeof(cfg));
    ((bup_init_t)r->init_vector)((uint32_t *)SAT_LOW_BUP_LIB_ADDR,
        (uint32_t *)SAT_LOW_BUP_WORK_ADDR, cfg);
    r->vector_table = *(volatile uint32_t *)BUP_VECTOR_PTR;

    bup_stat_t st;
    memset(&st, 0, sizeof(st));
    r->stat_rc = BUP_STAT(BUP_DEVICE_INTERNAL, sizeof(sat_save_t), &st);
    r->total_size = st.totalsize;
    r->total_blocks = st.totalblock;
    r->block_size = st.blocksize;
    r->free_size = st.freesize;
    r->free_blocks = st.freeblock;
    r->fit_count = st.datanum;

    if (r->stat_rc == 0) {
        const int32_t n = BUP_DIR(BUP_DEVICE_INTERNAL, (const uint8_t *)"", 32u, s_dirs);
        r->files = n < 0 ? (uint32_t)-n : (uint32_t)n;
        bup_dir_t mine;
        s_found = BUP_DIR(BUP_DEVICE_INTERNAL, (const uint8_t *)SAT_BUP_FILENAME, 1u, &mine) >= 1 &&
            strcmp((const char *)mine.filename, SAT_BUP_FILENAME) == 0;
        r->found = s_found;
        if (s_found) {
            r->record_blocks = mine.blocksize;
            r->record_size = mine.datasize;
            r->comment_ok = strcmp((const char *)mine.comment, SAT_BUP_COMMENT) == 0;
        }
        s_status = s_found || st.datanum >= 1u ? SAT_BUP_OK : SAT_BUP_FULL;
    } else {
        s_status = r->stat_rc == BUP_UNFORMAT ? SAT_BUP_UNFORMATTED : SAT_BUP_NO_DEVICE;
    }

    r->lib_used = area_used(lib, SAT_LOW_BUP_LIB_SIZE);
    r->work_used = area_used(work, SAT_LOW_BUP_WORK_SIZE);
    for (uint32_t i = 0; i < GUARD_SIZE; i++) {
        r->guard_changed += guard[i] != CANARY;
    }
    return s_status;
}

sat_bup_status_t
sat_bup_status(void)
{
    return s_status;
}

int32_t
sat_bup_load(sat_save_t *save)
{
    static sat_save_t buf; /* the BIOS writes datasize bytes */
    if (s_status != SAT_BUP_OK || !s_found) {
        sat_save_defaults(save);
        return -1;
    }
    const int32_t rc = BUP_READ(BUP_DEVICE_INTERNAL, (const uint8_t *)SAT_BUP_FILENAME,
        (uint8_t *)&buf);
    if (rc != 0 || buf.magic != SAT_SAVE_MAGIC || buf.version != SAT_SAVE_VERSION ||
        buf.size != sizeof(buf) || buf.crc32 != sat_crc32(&buf, offsetof(sat_save_t, crc32))) {
        sat_save_defaults(save);
        return rc != 0 ? -rc : -2;
    }
    *save = buf;
    return 0;
}

int32_t
sat_bup_save(sat_save_t *save, int32_t *verify_rc)
{
    *verify_rc = -1;
    if (s_status != SAT_BUP_OK) {
        return -1;
    }
    save->magic = SAT_SAVE_MAGIC;
    save->version = SAT_SAVE_VERSION;
    save->size = (uint16_t)sizeof(*save);
    save->crc32 = sat_crc32(save, offsetof(sat_save_t, crc32));
    bup_dir_t dir;
    fill_dir(&dir, SAT_BUP_FILENAME, SAT_BUP_COMMENT, sizeof(*save));
    /* wmode 0 overwrites (only ever our own file, once found); wmode 1
     * creates only, and returns BUP_FOUND if the name exists (M0.2). */
    const int32_t rc = BUP_WRITE(BUP_DEVICE_INTERNAL, &dir, (const uint8_t *)save, s_found ? 0u : 1u);
    if (rc != 0) {
        if (rc == BUP_NOT_ENOUGH_MEMORY) {
            s_status = SAT_BUP_FULL;
        }
        return rc;
    }
    s_found = true;
    *verify_rc = BUP_VERIFY(BUP_DEVICE_INTERNAL, (const uint8_t *)SAT_BUP_FILENAME,
        (const uint8_t *)save);
    if (*verify_rc != 0) {
        s_status = SAT_BUP_IO_ERROR;
    }
    return rc;
}

bool
sat_bup_record_info(uint32_t *blocks, uint32_t *size, uint32_t *files)
{
    *blocks = 0u;
    *size = 0u;
    *files = 0u;
    if (s_status == SAT_BUP_NO_DEVICE || s_status == SAT_BUP_UNFORMATTED) {
        return false;
    }
    const int32_t n = BUP_DIR(BUP_DEVICE_INTERNAL, (const uint8_t *)"", 32u, s_dirs);
    *files = n < 0 ? (uint32_t)-n : (uint32_t)n;
    bup_dir_t mine;
    if (BUP_DIR(BUP_DEVICE_INTERNAL, (const uint8_t *)SAT_BUP_FILENAME, 1u, &mine) < 1) {
        return false;
    }
    *blocks = mine.blocksize;
    *size = mine.datasize;
    return true;
}

#ifdef SAT_BUP_SEED
int32_t
sat_bup_seed_write(const char *name, const char *comment, const void *data, uint32_t size)
{
    bup_dir_t dir;
    fill_dir(&dir, name, comment, size);
    return BUP_WRITE(BUP_DEVICE_INTERNAL, &dir, (const uint8_t *)data, 1u); /* create only */
}
#endif
