/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* Bluetooth audio (1.10; fm1.toml bt_audio): the whole mix to headphones or a speaker, while it lasts instead of the
 * FM-1's own output, heard 0.15 to 0.3 s late (the device's own buffer): to listen by, not to play in time by. GLO's
 * BT AUDIO: K1 on or off, K2 picks a device, K3 connects it (left: lets it go; not connected, forgets it). On, the last
 * device is called at once; with none remembered, a search begins. Off at every power-on, so a set never starts silent
 * because headphones were near. The radio's stack keeps the devices, four, with their keys (ble/rec.c).
 * Its buffers, 25 KB, are the end of ECHO's line, lent while it is on (grav_fx_echo_lend): ECHO's longest times are
 * halved sooner meanwhile (a 1/2 under 146 BPM, not 108). 5 KB of them, the radio engine's table, come back only with
 * the power (nothing stops the engine): until then a 1/2 is halved under 114 BPM.
 * (A part of app.c, included there in its order: one unit with the parts before it.) */

#define PHONES_FOUND 8u                      /* (bt_audio.h BTA_DEVS) */
#define PHONES_KNOWN 4u
#define PHONES_SEARCH 100                    /* phones_row: the last row, the search */
#define PHONES_NONE 101
static struct {
    void *lent;                              /* ECHO's end, the radio's until it is done with it */
    uint8_t on, pick, was, ask;              /* K1; the row K2 is on; the state last seen; 1 FORGET asked */
    uint32_t left_at, seen;                  /* K3's last step left; what the page shows (redrawn as it changes) */
} phones;

static int phones_name_known(const char *name)
{
    char t[17];
    for (int i = 0; plat_bta_known(i, t); i++) {
        uint32_t k = 0;
        while (k < 16u && t[k] && t[k] == name[k])
            k++;
        if (k == 16u || t[k] == name[k])
            return 1;
    }
    return 0;
}

/* row i of the page: a remembered device's index, or -1 - a found one's (one remembered is not listed twice),
 * PHONES_SEARCH under them, PHONES_NONE past it; its name */
static int phones_row(uint32_t i, char name[17])
{
    uint32_t n = 0;
    name[0] = 0;
    while (n < PHONES_KNOWN && plat_bta_known((int)n, 0))
        n++;
    if (i < n)
        return plat_bta_known((int)i, name) ? (int)i : PHONES_NONE;
    i -= n;
    for (int k = 0; k < (int)PHONES_FOUND && plat_bta_found(k, name); k++)
        if (!phones_name_known(name) && !i--)
            return -1 - k;
    name[0] = 0;
    return i ? PHONES_NONE : PHONES_SEARCH;
}
static uint32_t phones_rows(void)            /* the devices' and the search's */
{
    char t[17];
    uint32_t n = 0;
    while (phones_row(n, t) < PHONES_SEARCH)
        n++;
    return n + 1u;
}

static int phones_linked(int st)             /* row 0's: called, or connected */
{
    return st >= PLAT_BTA_PAGING && st <= PLAT_BTA_STREAMING;
}

static void phones_on(int on)
{
    if (on == phones.on)
        return;
    if (on) {
        if (!phones.lent) {
            const uint32_t f = plat_lock();
            phones.lent = grav_fx_echo_lend(plat_bta_mem_bytes());
            plat_unlock(f);
        }
        if (!phones.lent || plat_bta_mem(phones.lent) < 0) {
            app_say("BT AUDIO", "NO MEMORY");
            return;
        }
        if (!app_ble_on())
            plat_ble_enable(0);              /* (the radio up for this alone: Bluetooth MIDI stays off) */
        plat_bta_on(1);
        if (plat_bta_known(0, 0))
            (void)plat_bta_reconnect(0);
        else
            plat_bta_scan(1);
    } else
        plat_bta_on(0);
    phones.on = (uint8_t)on;
    phones.pick = phones.ask = 0;
    phones.was = (uint8_t)plat_bta_state();
}

static void phones_connect(void)             /* K3 right: the row picked */
{
    char name[17];
    const int st = plat_bta_state(), row = phones_row(phones.pick, name);
    if (row == PHONES_SEARCH) {
        if (st != PLAT_BTA_SCANNING && !phones_linked(st)) {
            plat_bta_scan(1);
            app_say("BT AUDIO", "SEARCHING");
        } else if (phones_linked(st))
            app_say("BT AUDIO", "DISCONNECT FIRST");
        return;
    }
    if (row >= PHONES_NONE || (row == 0 && phones_linked(st)))
        return;
    if (row >= 0)
        (void)plat_bta_reconnect(row);
    else
        plat_bta_pick(-1 - row);
    phones.pick = 0;                         /* (it is the last one now: the first row) */
    app_say("CONNECTING", name);
}

static void phones_leave(void)               /* K3 left: let go; one not connected forgotten, asked first */
{
    char name[17];
    const uint32_t now = plat_ms();
    const int again = now - phones.left_at > 400u;   /* (a turn's steps are one) */
    const int row = phones_row(phones.pick, name), asked = phones.ask;
    phones.left_at = now;
    if (!again || row >= (int)PHONES_KNOWN)
        return;
    if (row == 0 && phones_linked(plat_bta_state())) {
        plat_bta_hangup();
        app_say("DISCONNECTED", name);
    } else if (row < 0)
        app_say(name, "NOT CONNECTED");
    else if (!asked) {
        phones.ask = 1;
        app_say("FORGET? LEFT AGAIN", name);
    } else {
        plat_bta_forget(row);
        phones.ask = 0;
        app_say("FORGOTTEN", name);
    }
}

static void phones_turn(uint32_t i, int32_t e)
{
    ui.redraw = 1;
    if (i == 0u) {
        phones_on(e > 0);
        if (phones.on == (e > 0))
            app_say("BT AUDIO", phones.on ? "ON" : "OFF");
        return;
    }
    if (!phones.on) {
        app_say("BT AUDIO", "K1 RIGHT FIRST");
        return;
    }
    if (i == 1u) {
        char name[17], t[16] = "";
        const uint32_t n = phones_rows();
        phones.pick = (uint8_t)clamp((int32_t)phones.pick + (e > 0 ? 1 : -1), 0, (int32_t)n - 1);
        phones.ask = 0;
        const int row = phones_row(phones.pick, name);
        text_num(t, "", (int32_t)phones.pick + 1);
        text_num(t, " OF ", (int32_t)n);
        app_say(row == PHONES_SEARCH ? "SEARCH" : name, t);
    } else if (e > 0) {
        phones.ask = 0;
        phones_connect();
    } else
        phones_leave();
}

static void phones_changes(void)             /* the main loop: what the link does, said; ECHO's line back once it is off */
{
    if (!phones.on) {
        if (phones.lent && plat_bta_mem(0) == 0) {   /* (-1: the radio still lets the link go) */
            const uint32_t f = plat_lock();
            (void)grav_fx_echo_lend(plat_bta_mem_kept());   /* (5 KB stay the radio engine's until the power goes) */
            plat_unlock(f);
            phones.lent = 0;
        }
        return;
    }
    const uint8_t st = (uint8_t)plat_bta_state();
    const int lost = plat_bta_lost();
    char name[17];
    if (lost == PLAT_BTA_LOST_REFUSED || (st == PLAT_BTA_REFUSED && phones.was != st))
        app_say("BT AUDIO", "REFUSED");
    else if (lost)
        app_say("BT AUDIO", lost == PLAT_BTA_LOST_STREAMING ? "DISCONNECTED" : "NOT CONNECTED");
    else if (st != phones.was) {
        if (st == PLAT_BTA_STREAMING)
            app_say("PLAYS", plat_bta_known(0, name) ? name : "BT AUDIO");
        else if (st == PLAT_BTA_FAILED && phones.was == PLAT_BTA_PAGING)
            app_say("BT AUDIO", "NO ANSWER");
        else if (phones.was == PLAT_BTA_SCANNING && !phones_linked(st)) {
            char t[16] = "";
            uint32_t n = 0;
            while (plat_bta_found((int)n, 0))
                n++;
            if (n)
                text_num(t, "", (int32_t)n);
            text_cat(t, n ? " FOUND" : "NONE FOUND");
            app_say("BT AUDIO", t);
        }
    }
    const uint32_t n = phones_rows();
    if (phones.pick >= n)
        phones.pick = (uint8_t)(n - 1u);
    const uint32_t seen = (uint32_t)st | n << 8;
    if ((seen != phones.seen || lost) && active_page == PAGE_BT_AUDIO)
        ui.redraw = 1;
    phones.seen = seen;
    phones.was = st;
}

/* GLO's BT AUDIO: on or off and what the link does; the devices, the remembered ones first, then the search; what to do */
static void draw_phones_page(void)
{
    static const char *const WORD[] = {"", "SEARCHING", "READY", "NONE FOUND", "CONNECTING", "CONNECTING", "CONNECTING",
                                       "PLAYS", "REFUSED", "READY", "NO ANSWER", "READY"};   /* (PLAT_BTA_*) */
    static const char *const NEXT[] = {"", "PUT THE HEADPHONES IN PAIRING MODE", "K3 RIGHT CONNECTS, LEFT FORGETS",
                                       "PAIRING MODE ON? THEN K3 RIGHT: AGAIN", "A FEW SECONDS", "A FEW SECONDS", "A FEW SECONDS",
                                       "0.15-0.3 S LATE. THE FM-1 ITSELF: SILENT", "FORGET IT (K3 LEFT), THEN SEARCH ANEW",
                                       "K3 RIGHT CONNECTS, LEFT FORGETS", "IS IT ON, AND NOT WITH A PHONE?",
                                       "K3 RIGHT CONNECTS, LEFT FORGETS"};
    const uint32_t st = phones.on ? (uint32_t)plat_bta_state() % 12u : 0u;
    char name[17];
    cv_text(8, 28, &FONT_XS, "K1 ON    K2 PICK    K3 CONNECT", C_GRAY);
    cv_text(10, 41, &FONT_B, phones.on ? "ON" : "OFF", phones.on ? C_HI : C_WHITE);
    cv_text(10 + text_w(&FONT_B, "OFF") + 10, 45, &FONT_S, WORD[st],
            st == PLAT_BTA_REFUSED || st == PLAT_BTA_FAILED ? C_RED : st == PLAT_BTA_STREAMING ? C_HI : C_GRAY);
    if (!phones.on) {
        cv_text(8, 74, &FONT_XS, "THE MIX TO HEADPHONES OR A SPEAKER", C_WHITE);
        cv_text(8, 90, &FONT_XS, "0.15-0.3 S LATE: TO LISTEN BY, NOT TO PLAY", C_GRAY);
        cv_text(8, 106, &FONT_XS, "OFF AGAIN AFTER A RESTART", C_GRAY);
        return;
    }
    const uint32_t n = phones_rows(), top = phones.pick > 3u ? phones.pick - 3u : 0u;
    for (uint32_t i = top; i < n && i < top + 4u; i++) {
        const int32_t y = 68 + (int32_t)(i - top) * 14;
        const int row = phones_row(i, name);
        const char *const t = row == PHONES_SEARCH ? "" : row < 0 ? "NEW" : row || !phones_linked((int)st) ? "KNOWN" :
                              st == PLAT_BTA_STREAMING ? "PLAYS" : "CONNECTING";
        if (i == phones.pick)
            cv_rect(4, y - 1, 2, 12, C_HI);
        cv_text(10, y, &FONT_S, row == PHONES_SEARCH ? st == PLAT_BTA_SCANNING ? "SEARCHING" : "SEARCH" : name, C_WHITE);
        cv_text(230 - text_w(&FONT_XS, t), y + 2, &FONT_XS, t, row == 0 && phones_linked((int)st) ? C_HI : C_GRAY);
    }
    cv_text(8, 129, &FONT_XS, NEXT[st], C_WHITE);
}
