/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* What Bluetooth keeps (0.63: plat.h struct plat_ble_rec, app.h APP_BLE_STORE): the radio's address, and a bond or
 * the remembered audio devices were they built. In a sector of its own, 0xD7000: the one left between the patterns'
 * bank (.. 0xD7000) and the store's objects (0xD8000 ..), where a store object, a pair of sectors, has no room.
 * The record is written a page (256 bytes) at a time, the next after the last one used, the newest that reads whole
 * the one kept: a write cut short loses nothing, and the sector is erased once in fifteen saves (an erase stops the
 * sound for tens of ms), or first if it holds something else. Its last page stays erased (the update loader's).
 * Main loop only. */
#pragma once
#include <stdint.h>
#include "plat.h"

#define BLE_REC_AT 0xD7000u
#define BLE_REC_PAGE 0x100u
#define BLE_REC_PAGES 15u                /* (of the sector's 16) */
#define BLE_REC_MAGIC 0x31454C42u        /* "BLE1" */

int ble_rec_load(struct plat_ble_rec *r);        /* 1: r is the record kept; 0: none */
int ble_rec_save(const struct plat_ble_rec *r);  /* 0: kept (or as it was: nothing written); -1 failed */
