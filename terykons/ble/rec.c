/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
#include "rec.h"
#include <string.h>
#include "../seq/bank.h"

typedef struct {
    uint32_t magic, crc;                 /* (crc: bank_crc32 of the record after it) */
} ble_rec_head_t;

_Static_assert(BLE_REC_AT >= BANK_HI && BLE_REC_AT + 0x1000u <= 0xD8000u, "the record's sector: after the bank, before the store's objects");
_Static_assert(sizeof(ble_rec_head_t) + sizeof(struct plat_ble_rec) <= BLE_REC_PAGE, "a record: a page");

static int page_blank(const uint8_t *p)
{
    for (uint32_t i = 0; i < BLE_REC_PAGE; i++)
        if (p[i] != 0xFFu)
            return 0;
    return 1;
}

static int page_get(const uint8_t *p, struct plat_ble_rec *r)   /* 1: the page holds a record, whole */
{
    ble_rec_head_t h;
    memcpy(&h, p, sizeof h);
    if (h.magic != BLE_REC_MAGIC || h.crc != bank_crc32(p + sizeof h, sizeof *r, 0))
        return 0;
    memcpy(r, p + sizeof h, sizeof *r);
    return 1;
}

int ble_rec_load(struct plat_ble_rec *r)
{
    const uint8_t *s = plat_data(BLE_REC_AT);
    if (!s)
        return 0;
    for (uint32_t i = BLE_REC_PAGES; i-- > 0u;)
        if (page_get(s + i * BLE_REC_PAGE, r))
            return 1;
    return 0;
}

int ble_rec_save(const struct plat_ble_rec *r)
{
    const uint8_t *s = plat_data(BLE_REC_AT);
    uint8_t page[BLE_REC_PAGE];
    struct plat_ble_rec now;
    ble_rec_head_t h;
    uint32_t at = 0;
    if (!s)
        return -1;
    if (ble_rec_load(&now) && !memcmp(&now, r, sizeof now))
        return 0;                        /* (as it is: no write, no wear) */
    for (uint32_t i = 0; i < 16u; i++)   /* the page after the last one used (the sixteenth too: something else's) */
        if (!page_blank(s + i * BLE_REC_PAGE))
            at = i + 1u;
    if (at >= BLE_REC_PAGES) {           /* full, or not ours: erased, the record its first */
        if (plat_data_erase(BLE_REC_AT))
            return -1;
        at = 0;
    }
    h.magic = BLE_REC_MAGIC;
    h.crc = bank_crc32(r, sizeof *r, 0);
    memset(page, 0xFF, sizeof page);
    memcpy(page, &h, sizeof h);
    memcpy(page + sizeof h, r, sizeof *r);
    if (plat_data_write(BLE_REC_AT + at * BLE_REC_PAGE, page, sizeof h + sizeof *r))
        return -1;
    return ble_rec_load(&now) && !memcmp(&now, r, sizeof now) ? 0 : -1;
}
