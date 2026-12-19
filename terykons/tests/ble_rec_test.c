/* What Bluetooth keeps in its sector (ble/rec.c): none, kept, the newest, the same again unwritten, a write cut
 * short, the sector full, something else's in it, a failed erase. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "ble/rec.h"

static uint8_t flash[0x1000];
static unsigned erases, writes;
static int budget = -1, erase_fails;
const uint8_t *plat_data(uint32_t off) { return off >= BLE_REC_AT && off < BLE_REC_AT + sizeof flash ? flash + (off - BLE_REC_AT) : 0; }
int plat_data_write(uint32_t off, const void *data, uint32_t n) {
    assert(off >= BLE_REC_AT && off + n <= BLE_REC_AT + sizeof flash);
    assert((off & 0xFFFu) + n <= 0xF00u);                     /* the sector's last page: never written */
    const unsigned take = budget < 0 || (unsigned)budget >= n ? n : (unsigned)budget;
    for (unsigned i = 0; i < take; i++) flash[off - BLE_REC_AT + i] &= ((const uint8_t *)data)[i];
    if (budget >= 0) budget -= (int)take;
    writes++;
    return take == n ? 0 : -1;
}
int plat_data_erase(uint32_t off) {
    assert(off == BLE_REC_AT);
    erases++;
    if (erase_fails) return -1;
    memset(flash, 255, sizeof flash);
    return 0;
}
static struct plat_ble_rec rec(unsigned k) {
    struct plat_ble_rec r;
    memset(&r, 0, sizeof r);
    for (unsigned i = 0; i < 6; i++) r.addr[i] = (uint8_t)(k * 7u + i);
    r.addr[5] |= 0xC0u;
    r.bonded = (uint8_t)(k & 1u);
    r.bond_ediv = (uint16_t)(k * 257u);
    return r;
}
int main(void) {
    struct plat_ble_rec r, g;
    memset(flash, 255, sizeof flash);
    assert(!ble_rec_load(&g));                                /* an erased sector: none */
    r = rec(1);
    assert(ble_rec_save(&r) == 0 && writes == 1 && erases == 0);
    assert(ble_rec_load(&g) && !memcmp(&g, &r, sizeof r));
    assert(ble_rec_save(&r) == 0 && writes == 1);             /* the same again: nothing written */
    r = rec(2);
    assert(ble_rec_save(&r) == 0 && writes == 2 && erases == 0);
    assert(ble_rec_load(&g) && !memcmp(&g, &r, sizeof r));    /* the newest */
    budget = 40;                                              /* a write cut short: the one before it still kept, */
    g = rec(3);
    assert(ble_rec_save(&g) == -1);
    budget = -1;
    assert(ble_rec_load(&g) && !memcmp(&g, &r, sizeof r));
    r = rec(4);                                               /* and the next goes after the torn page */
    assert(ble_rec_save(&r) == 0 && erases == 0);
    assert(ble_rec_load(&g) && !memcmp(&g, &r, sizeof r));
    assert(!memcmp(flash + 3 * BLE_REC_PAGE, "BLE1", 4));
    for (unsigned k = 5; k < 5 + BLE_REC_PAGES - 4; k++) {    /* up to the sector's fifteenth page: no erase */
        r = rec(k);
        assert(ble_rec_save(&r) == 0);
    }
    assert(erases == 0 && !memcmp(flash + (BLE_REC_PAGES - 1) * BLE_REC_PAGE, "BLE1", 4));
    for (unsigned i = 0xF00; i < 0x1000; i++) assert(flash[i] == 255);
    r = rec(40);                                              /* full: erased, the record its first page */
    assert(ble_rec_save(&r) == 0 && erases == 1);
    assert(ble_rec_load(&g) && !memcmp(&g, &r, sizeof r));
    assert(!memcmp(flash, "BLE1", 4) && flash[BLE_REC_PAGE] == 255);
    memset(flash, 0x5A, sizeof flash);                        /* something else's in the sector: none; saved: erased first */
    assert(!ble_rec_load(&g));
    erase_fails = 1;
    assert(ble_rec_save(&r) == -1 && erases == 2);            /* (an erase that failed: not kept, said) */
    erase_fails = 0;
    assert(ble_rec_save(&r) == 0 && erases == 3);
    assert(ble_rec_load(&g) && !memcmp(&g, &r, sizeof r));
    flash[12] ^= 1u;                                          /* a record damaged: not taken */
    assert(!ble_rec_load(&g));
    printf("PASS: Bluetooth's record (none, kept, newest, unchanged, cut short, full, not ours, failed erase, damage)\n");
    return 0;
}
