/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* Bluetooth MIDI (0.63; fm1.toml ble, ble_stack = "own": fm1-base's own stack, nothing of JieLi's linked): a
 * computer or a phone connects to the FM-1, "Terykons XXXX", and plays it, follows its clock or gives it one, as
 * over USB: every message out goes to both (MIDI_OUT, state.c), MIDI in comes from either (midi.c). Off until GLO's
 * BT turns it on (K1; kept with the settings: SAVE), so an update changes nothing for a player who never asks. What
 * the radio keeps is in a sector of its own (ble/rec.c).
 * (A part of app.c, included there in its order: one unit with the parts before it.) */

int app_ble_on(void) { return FM1B_BLE && set.ble == BLE_SET_ON; }   /* (app.h APP_BLE_AT_BOOT: at power-on, after
                                                                     * the settings) */
int app_ble_load(struct plat_ble_rec *r) { return ble_rec_load(r); }
int app_ble_save(const struct plat_ble_rec *r) { return ble_rec_save(r); }

/* the link in a word (GLO's BT; the messages) */
enum { BT_IS_OFF, BT_IS_STARTING, BT_IS_WAITING, BT_IS_LINKED, BT_IS_CONNECTED, BT_IS_FAILED };
static uint32_t bt_link(void)
{
    const int st = plat_ble_state();
    return !app_ble_on() ? BT_IS_OFF : st == BLE_FAILED ? BT_IS_FAILED : st != BLE_READY ? BT_IS_STARTING :
           plat_ble_connected() ? BT_IS_CONNECTED : plat_ble_linked() ? BT_IS_LINKED : BT_IS_WAITING;
}

static void bt_turn(int32_t e)              /* GLO's BT, K1: on to the right, off to the left */
{
    const uint8_t on = e > 0;
    if (on != (set.ble == BLE_SET_ON)) {
        set.ble = on ? BLE_SET_ON : 0u;
        set_dirty = 1;
#if FM1B_BLE
        plat_ble_enable(on);
#endif
    }
    app_say("BLUETOOTH", on ? "ON" : "OFF");
    ui.redraw = 1;
}

static void bt_changes(void)                   /* the main loop: the link as it changes, said; its page drawn again */
{
    static uint8_t was;
    const uint8_t is = (uint8_t)bt_link();
    if (is == was)
        return;
    if (is == BT_IS_CONNECTED)
        app_say("BLUETOOTH", "CONNECTED");
    else if (was == BT_IS_CONNECTED && is != BT_IS_OFF)   /* (switched off: said so) */
        app_say("BLUETOOTH", "DISCONNECTED");
    else if (is == BT_IS_FAILED)
        app_say("BLUETOOTH", "FAILED");
    was = is;
    if (active_page == PAGE_BLE)
        ui.redraw = 1;
}
