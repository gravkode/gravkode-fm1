/* SPDX-License-Identifier: MPL-2.0 */
/* (1.6) Ableton Link: the FM-1 in a session of Live, the phone apps and the other FM-1s, its tempo, beat and start and
 * stop shared, over one of (K2): the USB cable (the computer sees a network adapter), a router's Wi-Fi (the network
 * given from the site over USB) or the FM-1's own (an access point, for a phone). fm1-base's own Wi-Fi stack and its Link (base/link/:
 * GPL-3.0-only, so the firmware as a whole is). Off until GLO's LINK turns it on: an update changes nothing for a
 * player who never asks.
 * While Link runs, it leads the sequencer: each block the steps are put on the session's beat (link_block, the audio
 * interrupt), a step as long as the session's tempo makes it; the FM-1's tempo changes are the session's and the
 * session's the FM-1's; PLAY starts the session too, at the next bar when others are in it (alone: at once, the
 * session's bar moved there), and the session's start and stop start and stop the FM-1, at the bar.
 * What it keeps (the networks and the Wi-Fi's mode: fm1-base's record; LINK and OVER: ours) is a record in two sectors
 * of its own, LINK_REC_LO, which older versions never read.
 * (A part of app.c, included there in its order: one unit with the parts before it.) */

#define LINK_REC_LO 0xEF000u                 /* its two sectors, past the song's */
#define LINK_SLOT 512u                       /* a record a slot: seven a sector (bytes 0xF00.. stay erased: plat.h) */
#define LINK_SLOTS 7u
#define LINK_MAGIC 0x314B4E4Cu               /* "LNK1" */
#define LINK_Q 4000000                       /* the bar: four beats, in micro-beats (Link's quantum) */
#define LINK_OUT_US 11610                    /* a block rendered now is heard two blocks later (audio_ahead) */
#define LINK_START_US 20000                  /* alone, PLAY: the start this far ahead, for the audio interrupt to place */
#define LINK_TURN_MS 600u                    /* K1, K2: what they were left at this long is done (a radio, or USB, anew) */
enum { NET_CABLE, NET_ROUTER, NET_OWN, NETS };

typedef struct {
    uint32_t magic, crc, seq;                /* (crc: of what is after it) */
    uint8_t wifi[PLAT_WIFI_STORE_SIZE];      /* fm1-base's: the networks kept, the Wi-Fi's mode */
    uint8_t on, net, rsv[2];                 /* LINK on; OVER: NET_* */
} link_rec_t;
_Static_assert(sizeof(link_rec_t) <= LINK_SLOT && LINK_SLOTS * LINK_SLOT <= 0xF00u, "a slot each, 0xF00 kept clear");
_Static_assert(LINK_REC_LO >= SONG_LO + 0x2000u && LINK_REC_LO + 0x2000u <= MUSIC_LO, "after the song's, before the music");

static struct {
    link_rec_t r;                            /* what fm1-base reads and writes (app_wifi_store) */
    uint8_t dirty, last;                     /* changed, not saved yet; the newest slot + 1 (0: none) */
    uint8_t failed;                          /* not saved: not tried again by itself, till a change or SAVE */
    uint8_t lead;                            /* Link leads the sequencer now */
    uint8_t applied;                         /* ON and OVER given to fm1-base since power-on */
    uint8_t sess, was;                       /* the session's start / stop, the sequencer's playing, last pass */
    uint8_t armed, mine;                     /* a start waits for the bar (PLAY again cancels it); it started the others */
    uint16_t bpm;                            /* the tempo last taken from or given to the session */
    int32_t mpb;                             /* the session's, last seen */
    int64_t arm_ub;                          /* its bar line (the session's beat; the tempo may change meanwhile) */
    uint32_t turned_at;                      /* K1 or K2 turned, not done yet (ms; 0: none) */
    uint32_t session;                        /* the session it is in, and since when (Link's clock) */
    int64_t joined;
    uint32_t peers, said;                    /* last pass; what the page showed (redrawn on a change) */
} link;

static volatile struct {                     /* for the audio interrupt (link_block): written under plat_lock */
    int64_t t0;                              /* Link's clock */
    int32_t ph0;                             /* the session's beat at t0, in its bar (micro-beats, 0..LINK_Q) */
    float ub_us;                             /* micro-beats a microsecond (the tempo) */
    int64_t arm_t;                           /* a start waiting at this time (Link's clock); 0 none */
    int32_t off;                             /* steps the FM-1's bar is from the session's (a jump while playing) */
    int32_t step_q8;                         /* the step the last block had (the MIDI clock's ticks before the next step) */
    int32_t bar_us;                          /* (the tests) the last bar's first step against the session's bar, us */
} lks;

/* Link's packets are read and answered in the main loop, and a frame of HOME takes it 100 ms and more: with LINK on, the
 * network has its turn between a frame's strips and its terricons too, once a ms at most (a ping answered late puts the
 * others' idea of our clock off by half as much). (1.7) And with Bluetooth on: its clock was seen up to 190 ms late, more
 * than ble_clock.c can even out, and notes as late */
static void input_urgent(void);              /* (1.7; app/knobs.c) */
static void link_yield(void)
{
    input_urgent();                          /* PLAY and the keys, between a frame's strips and its terricons */
    static uint32_t at;
    const uint32_t now = plat_ms();
    if (!(link.r.on || app_ble_on()) || now == at)
        return;
    at = now;
    plat_yield();
}
void app_blit_gap(void) { link_yield(); }

uint8_t *app_wifi_store(void) { return link.r.wifi; }
static void link_changed(void) { link.dirty = 1; link.failed = 0; }
void app_wifi_store_dirty(void) { link_changed(); }

/* ---- kept: LINK_REC_LO's two sectors, a record a slot, one after another; the newest whole one counts (as the song) */
static uint32_t link_place(uint32_t i) { return LINK_REC_LO + i / LINK_SLOTS * 0x1000u + i % LINK_SLOTS * LINK_SLOT; }

static const link_rec_t *link_stored(uint32_t *seq)
{
    const link_rec_t *found = 0;
    link.last = 0;
    for (uint32_t i = 0; i < 2u * LINK_SLOTS; i++) {
        const link_rec_t *r = (const link_rec_t *)plat_data(link_place(i));
        if (r && r->magic == LINK_MAGIC && (!found || (int32_t)(r->seq - *seq) > 0) && r->net < NETS &&
            r->crc == bank_crc32(&r->seq, sizeof *r - 8u, 0)) {
            found = r;
            *seq = r->seq;
            link.last = (uint8_t)(i + 1u);
        }
    }
    return found;
}

static int link_save(void)
{
    uint32_t seq = 0, i = 0;
    if (link_stored(&seq))
        i = link.last % (2u * LINK_SLOTS);
    link.r.magic = LINK_MAGIC;
    link.r.seq = link.last ? seq + 1u : 1u;
    link.r.crc = bank_crc32(&link.r.seq, sizeof link.r - 8u, 0);
    for (uint32_t k = 0; k < 2u; k++) {      /* (a slot with something in it: the other sector, from its start) */
        const uint32_t *p = (const uint32_t *)plat_data(link_place(i));
        uint32_t used = !p;
        for (uint32_t w = 0; w < sizeof link.r / 4u && !used; w++)
            used = p[w] != 0xFFFFFFFFu;
        if (!used)
            break;
        if (i % LINK_SLOTS)
            i = i < LINK_SLOTS ? LINK_SLOTS : 0u;
        else if (plat_data_erase(link_place(i)))
            return -1;
    }
    if (plat_data_write(link_place(i), &link.r, sizeof link.r) ||
        memcmp(plat_data(link_place(i)), &link.r, sizeof link.r))
        return -1;
    link.dirty = 0;
    return 0;
}

static void link_keep(int asked)             /* SAVE's (asked), or stopped a while (settings_autosave) */
{
    if (link.dirty && (asked || !link.failed) && link_save()) {
        link.failed = 1;                     /* (said once; again with the next change or SAVE: 1.6.0 forgot it) */
        app_say("LINK", "SAVE FAILED");
    }
}

static void link_init(void)                  /* app_init: before USB starts (the cable's adapter shown or not) */
{
    uint32_t seq = 0;
    memset(&link, 0, sizeof link);
    const link_rec_t *r = link_stored(&seq);
    if (r)
        link.r = *r;
    lks.arm_t = 0;
    plat_usb_net_present(link.r.on && link.r.net == NET_CABLE);
}

/* ---- the main loop */
static int link_mode(void)                   /* the Wi-Fi's, for ON and OVER */
{
    return !link.r.on || link.r.net == NET_CABLE ? WIFI_MODE_OFF : link.r.net == NET_OWN ? WIFI_MODE_AP : WIFI_MODE_AUTO;
}

static void link_apply(void)                 /* ON and OVER to fm1-base: at power-on, and once turned */
{
    link.applied = 1;
    link.turned_at = 0;
    if (link.r.on && !plat_link_on())
        plat_link_set_tempo((int32_t)(60000000u / seq.bpm));   /* (a session of our own starts at the FM-1's tempo) */
    plat_usb_net_present(link.r.on && link.r.net == NET_CABLE);
    plat_wifi_mode(link_mode());
    plat_link_enable(link.r.on);
}

static void link_follow(void)                /* the Wi-Fi turned on or off over USB (the site's page): ours follow */
{
    const int m = plat_wifi_get_mode(), own = m == WIFI_MODE_AP || m == WIFI_MODE_AP_MAN;
    if (m == link_mode() || (m == WIFI_MODE_MAN && link_mode() == WIFI_MODE_AUTO))
        return;
    link.r.on = m != WIFI_MODE_OFF;
    if (link.r.on)
        link.r.net = own ? NET_OWN : NET_ROUTER;
    link_changed();
    link_apply();
    ui.redraw = 1;
}

static int64_t link_bar(int64_t b)           /* the bar line at a beat, or the next */
{
    const int64_t p = plat_link_phase(b, LINK_Q);
    return p ? b + LINK_Q - p : b;
}

static void link_arm(int64_t ub)             /* the sequencer starts at this bar line: link_block places it */
{
    const int64_t t = plat_link_time_at(ub);
    const uint32_t f = plat_lock();
    lks.arm_t = t ? t : 1;
    plat_unlock(f);
    link.arm_ub = ub;
    link.armed = 1;
}

static int seq_starting(void) { return seq.want == SEQ_WANT_PLAY || lks.arm_t; }   /* (about to: as playing) */

static void seq_play(void)                   /* the sequencer started: at once, or with Link at the session's bar */
{
    if (!link.lead) {
        seq.want = SEQ_WANT_PLAY;
        return;
    }
    seq.count_in = 0;                        /* (the bar is the count-in) */
    const int64_t now = plat_link_now();
    int64_t b = link_bar(plat_link_beat_at(now + LINK_START_US));
    if (plat_link_peers() || plat_link_force_beat(b, now + LINK_START_US))
        app_say("PLAY", "AT THE BAR");       /* (alone: at once, the session's bar moved there) */
    link_arm(b);
    link.mine = !plat_link_playing();
    if (link.mine)
        plat_link_set_playing_at(1, b);      /* (the others start at that bar too) */
    link.sess = 1;
}

static int link_play_press(void)             /* PLAY, stopped (buttons.c): 1 taken (a start waiting: cancelled) */
{
    if (!link.armed)
        return 0;
    const uint32_t f = plat_lock();
    lks.arm_t = 0;
    plat_unlock(f);
    link.armed = 0;
    if (link.mine && plat_link_playing()) {  /* (the others play already: they play on) */
        plat_link_set_playing(0);
        link.sess = 0;
    }
    app_say("PLAY", "CANCELLED");
    return 1;
}

static void link_lead(int lead)              /* Link leads the sequencer from now on, or lets it go */
{
    int64_t put = -1, t = 0;
    if (lead && seq.playing && !plat_link_peers() && !plat_link_playing()) {   /* alone, playing: its bar is the session's */
        const uint32_t f = plat_lock();
        const uint32_t c = seq.count & 15u;
        const int32_t due = seq.due_q8;
        plat_unlock(f);
        if (due != 0x7FFFFFFF) {
            t = plat_link_now() + LINK_OUT_US + (int32_t)((float)due * (1.0f / 11.2896f));
            put = link_bar(plat_link_beat_at(t)) + (int64_t)(c * 250000u);
        }
        if (put >= 0)
            plat_link_force_beat(put, t);
        plat_link_set_playing(1);
    }
    const uint32_t f = plat_lock();
    seq.lk = (uint8_t)lead;
    if (lead)
        seq.ext = 0;                         /* (MIDI clock in no longer leads: midi.c lets it go) */
    lks.off = 0;
    lks.arm_t = 0;
    plat_unlock(f);
    link.lead = (uint8_t)lead;
    link.armed = 0;
    link.bpm = seq.bpm;                      /* (the session's tempo first: a session joined keeps its own) */
    link.mpb = -1;
    link.session = 0;                        /* (link_poll: the one it is in now) */
    link.was = seq.playing;
}

static void link_beat(int32_t mpb)           /* the beat now, for the audio interrupt (and a start's time, if waiting) */
{
    const int64_t t = plat_link_now();
    const int32_t ph = (int32_t)plat_link_phase(plat_link_beat_at(t), LINK_Q);
    int64_t arm = 0;
    if (link.armed) {
        arm = plat_link_time_at(link.arm_ub);
        if (arm - t > 9 * (int64_t)mpb || t - arm > 4 * (int64_t)mpb) {   /* (another session joined: its next bar) */
            link.arm_ub = link_bar(plat_link_beat_at(t + LINK_START_US));
            arm = plat_link_time_at(link.arm_ub);
        }
    }
    const uint32_t f = plat_lock();
    lks.t0 = t;
    lks.ph0 = ph;
    lks.ub_us = 1000000.0f / (float)mpb;
    seq.lk_step_q8 = (int32_t)((float)mpb * 2.8224f);   /* (a 16th: mpb / 4 us, 44.1 samples a ms, x 256) */
    if (lks.arm_t)
        lks.arm_t = arm ? arm : 1;
    plat_unlock(f);
}

static void link_poll(uint32_t now)          /* each pass of the main loop */
{
    if (!link.applied || (link.turned_at && now - link.turned_at >= LINK_TURN_MS))
        link_apply();
    else if (!link.turned_at)
        link_follow();
    const int lead = link.r.on && plat_link_on();
    if (lead != link.lead) {
        if (lead)
            link_beat(plat_link_mpb());      /* (before it leads: the interrupt takes it at once) */
        link_lead(lead);
    }
    if (!lead) {
        if (link.r.on && seq.bpm != link.bpm) {   /* (no network yet: the session to come starts with this tempo) */
            link.bpm = seq.bpm;
            plat_link_set_tempo((int32_t)(60000000u / seq.bpm));
        }
        return;
    }
    /* the tempo: the FM-1's changes to the session, the session's to the FM-1 */
    int32_t mpb = plat_link_mpb();
    if (seq.bpm != link.bpm) {
        plat_link_set_tempo((int32_t)(60000000u / seq.bpm));
        link.bpm = seq.bpm;
        link.mpb = mpb = plat_link_mpb();
    } else if (mpb != link.mpb && mpb > 0) {
        link.mpb = mpb;
        link.bpm = (uint16_t)clamp((60000000 + mpb / 2) / mpb, SEQ_BPM_MIN, SEQ_BPM_MAX);
        seq.bpm = link.bpm;                  /* (shown, kept; the steps follow the session's exactly) */
    }
    link_beat(mpb);
    /* start and stop: the session's to the FM-1, the FM-1's own to the session */
    const uint8_t sp = (uint8_t)plat_link_playing();
    if (plat_link_session() != link.session) {   /* another session joined: how it was is no start and no stop now */
        link.session = plat_link_session();
        link.joined = plat_link_now();
        link.sess = sp;
    }
    if (link.armed && !lks.arm_t)            /* (the audio interrupt took the start) */
        link.armed = 0;
    if (sp != link.sess) {
        const int news = plat_link_play_at() > link.joined;
        link.sess = sp;
        if (!news)                           /* (given before the FM-1 joined: a stopped Live never stops a set) */
            ;
        else if (sp && !seq.playing && !link.armed && seq.want == SEQ_WANT_NONE) {   /* another started it: at its bar */
            const int64_t at = plat_link_beat_at(plat_link_now() + LINK_START_US), b = plat_link_play_beat();
            link_arm(link_bar(b > at ? b : at));
            link.mine = 0;
            seq.count_in = 0;
            app_say("PLAY", "LINK");
        } else if (!sp && (seq.playing || link.armed)) {   /* another stopped it */
            link_play_press();
            if (seq.playing)
                seq.want = SEQ_WANT_STOP;
            app_say("STOP", "LINK");
        }
    }
    if (seq.playing != link.was) {           /* the FM-1 started or stopped by itself (the song's STOP): the session too */
        link.was = seq.playing;
        if (!seq.playing && link.sess && !link.armed) {
            plat_link_set_playing(0);
            link.sess = 0;
        } else if (seq.playing && !link.sess) {
            plat_link_set_playing(1);
            link.sess = 1;
        }
    }
}

static void link_changes(void)               /* the main loop: peers and the network as they change, said; the page */
{
    if (!link.r.on && !link.said)
        return;
    const uint32_t peers = plat_link_peers();
    if (peers != link.peers && link.lead) {
        char t[16] = "";
        if (peers)
            text_num(t, "", (int32_t)peers);
        text_cat(t, !peers ? "ALONE" : peers == 1u ? " PEER" : " PEERS");
        app_say("LINK", t);
    }
    link.peers = peers;
    const uint32_t shown = peers | (uint32_t)plat_wifi_state() << 8 | (uint32_t)plat_usb_net() << 12 |
                           (uint32_t)plat_wifi_ap_state() << 16 | plat_wifi_ap_clients() << 20 |
                           (uint32_t)plat_link_playing() << 24 | (uint32_t)link.lead << 25 | (uint32_t)link.armed << 26;
    if (shown != link.said && active_page == PAGE_LINK)
        ui.redraw = 1;
    link.said = shown;
}

/* ---- the audio interrupt: before seq_block, the steps put on the session's beat */
static int32_t link_floor(float x) { const int32_t i = (int32_t)x; return i - ((float)i > x); }

static void link_block(uint32_t n)
{
    if (!seq.lk)
        return;
    const int32_t was = lks.step_q8;
    lks.step_q8 = seq.lk_step_q8;
    const int64_t t = plat_link_now() + LINK_OUT_US;   /* (when this block is heard) */
    if (!seq.playing) {
        if (lks.arm_t && seq.want == SEQ_WANT_NONE) {
            const int32_t d = (int32_t)(lks.arm_t - t);
            if (d < (int32_t)((float)n * 22.6757f)) {   /* (in this block: n samples, 22.68 us each) */
                seq.start_q8 = d > 0 ? (int32_t)((float)d * 11.2896f) : 0;   /* (us to samples x 256) */
                seq.want = SEQ_WANT_PLAY;
                lks.arm_t = 0;
                lks.off = 0;
            }
        }
        return;
    }
    const float step = (float)seq.lk_step_q8;
    float ph = (float)lks.ph0 + (float)(int32_t)(t - lks.t0) * lks.ub_us;   /* the session's beat in its bar */
    ph -= (float)LINK_Q * (float)link_floor(ph * (1.0f / (float)LINK_Q));
    float d = (float)((seq.count + (uint32_t)lks.off) & 15u) - ph * (1.0f / 250000.0f);   /* the next step's place */
    d -= 16.0f * (float)link_floor((d + 8.0f) * (1.0f / 16.0f));                          /* (-8..8 steps from now) */
    if (seq.due_q8 == 0x7FFFFFFF) {
        seq.due_q8 = d > 0.0f ? (int32_t)(d * step) : 0;   /* (it was MIDI clock in's) */
        seq.clock_q8 = 0;
        return;
    }
    const float at = (float)seq.due_q8 / step;
    if (d - at > 0.75f || d - at < -0.75f) { /* far off (a session joined while playing): the bar's steps renamed */
        const int32_t k = link_floor(d - at + 0.5f);
        lks.off -= k;
        d -= (float)k;
    }
    const float err = d * step - (float)seq.due_q8;   /* (near: a 16th of it a block; else there at once) */
    int32_t to = seq.due_q8 + (int32_t)(err > -step / 8.0f && err < step / 8.0f ? err * 0.0625f : err);
    if (to < 0)
        to = 0;
    if (was > 0) {                           /* MIDI clock out: as many ticks before the step as there were, of its new */
        const float left = (float)(seq.due_q8 - seq.clock_q8) * (float)SEQ_CLOCKS_PER_STEP / (float)was;   /* length */
        seq.clock_q8 = to - link_floor(left + 0.5f) * (seq.lk_step_q8 / (int32_t)SEQ_CLOCKS_PER_STEP);
    }                                        /* (one due already: seq_block sends it at the block's start) */
    seq.due_q8 = to;
}

#ifdef PLAT_HOST
static void link_bar_check(uint32_t count0, int32_t due0)   /* (the tests) a bar's first step, against the session's */
{
    if (!seq.lk || !seq.playing || seq.count == count0 || ((count0 + (uint32_t)lks.off) & 15u))
        return;
    const int64_t t = plat_link_now() + LINK_OUT_US + (int64_t)((float)due0 / 11.2896f);
    int64_t p = plat_link_phase(plat_link_beat_at(t), LINK_Q);
    if (p > LINK_Q / 2)
        p -= LINK_Q;
    lks.bar_us = (int32_t)((float)p * (float)plat_link_mpb() / 1000000.0f);
}
#endif

/* ---- GLO's LINK: K1 LINK, K2 OVER */
static void link_turn(uint32_t i, int32_t e)
{
    static const char *const NET[] = {"USB CABLE", "WI-FI", "OWN WI-FI"};
    if (i > 1u)
        return;
    if (i == 0u)
        link.r.on = e > 0;
    else
        link.r.net = (uint8_t)clamp((int32_t)link.r.net + (e > 0 ? 1 : -1), NET_CABLE, NET_OWN);
    link_changed();
    link.turned_at = plat_ms() | 1u;
    app_say(i ? "OVER" : "LINK", i ? NET[link.r.net] : link.r.on ? "ON" : "OFF");
    ui.redraw = 1;
}

static void ip_text(char *t, uint32_t ip)    /* host order */
{
    for (uint32_t i = 0; i < 4u; i++)
        text_num(t, i ? "." : "", (int32_t)(ip >> (24u - 8u * i) & 255u));
}

static void draw_link_page(void)
{
    static const char *const NET[] = {"USB CABLE", "WI-FI, A ROUTER", "WI-FI, THE FM-1'S OWN"};
    char a[48] = "", b[48] = "", s[33] = "";
    const int on = link.r.on, wifi = plat_wifi_state();
    const uint32_t peers = plat_link_peers();
    uint16_t ac = C_WHITE;
    cv_text(8, 30, &FONT_XS, "K1: ABLETON LINK   K2: OVER WHAT", C_GRAY);
    cv_text(10, 48, &FONT_B, on ? "ON" : "OFF", on ? C_HI : C_WHITE);
    if (link.lead) {
        if (peers)
            text_num(a, "", (int32_t)peers);
        text_cat(a, !peers ? "ALONE" : peers == 1u ? " PEER" : " PEERS");
        text_cat(a, link.armed ? ", AT THE BAR" : plat_link_playing() ? ", PLAYING" : "");
    } else if (on)
        text_cat(a, "CONNECTING");
    cv_text(10 + text_w(&FONT_B, "OFF") + 10, 48, &FONT_S, a, link.lead ? C_HI : C_GRAY);
    cv_text(8, 76, &FONT_S, NET[link.r.net], on ? C_WHITE : C_GRAY);
    a[0] = 0;
    if (link.r.net == NET_CABLE) {
        text_cat(a, !on ? "THE COMPUTER GETS A NETWORK ADAPTER" : plat_usb_net() == USB_NET_UP ? "CONNECTED  " :
                    "WAITING FOR THE COMPUTER");
        if (on && plat_usb_net() == USB_NET_UP && plat_usb_net_addr())
            ip_text(a, plat_usb_net_addr());
        text_cat(b, "LIVE: LINK ON, START STOP SYNC ON");
    } else if (link.r.net == NET_ROUTER) {
        const int kept = plat_wifi_saved(0, s);
        if (on && wifi == WIFI_CONNECTED) {
            text_cat(a, plat_wifi_ssid());
            a[24] = 0;                       /* (32 letters may be: the address has its room) */
            ip_text(b, plat_wifi_addr());
        } else {
            text_cat(a, !kept ? "NO NETWORK YET" : !on ? s : wifi == WIFI_FAILED ? plat_wifi_why() : "LOOKING FOR ");
            if (kept && on && wifi != WIFI_FAILED)
                text_cat(a, s);
            a[34] = 0;
            if (wifi == WIFI_FAILED && on)
                ac = C_RED;
            text_cat(b, kept ? "ANOTHER ONE: THE SITE'S WI-FI PAGE" : "GIVE ONE ON THE SITE'S WI-FI PAGE");
        }
    } else {
        char key[PLAT_WIFI_AP_KEY_MAX] = "";
        plat_wifi_ap_name(s);
        text_cat(a, "NAME  ");
        text_cat(a, s);
        a[34] = 0;
        text_cat(b, "PASSWORD  ");
        text_cat(b, plat_wifi_ap_default_key(key) ? key : "YOURS");
    }
    cv_text(8, 96, &FONT_XS, a, ac);
    cv_text(8, 111, &FONT_XS, b, link.r.net == NET_CABLE || link.r.net == NET_ROUTER ? C_GRAY : C_WHITE);
    cv_text(8, 129, &FONT_XS, "KEPT BY ITSELF, OR WITH SAVE", C_GRAY);
}
