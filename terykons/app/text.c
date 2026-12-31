/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* Text: wrapped lines, numbers, the band's moment (app_say), MIDI in's last message, the screen reader's words
 * (speak), note names, the octave; and GLO's VOICES as a knob sets them.
 * (A part of app.c, included there in its order: one unit with the parts before it.) */

/* text centred on x; ending at x */
static void cv_box(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t edge, uint16_t in)   /* a box framed */
{
    cv_rect(x, y, w, h, edge);
    cv_rect(x + 1, y + 1, w - 2, h - 2, in);
}

static void cv_mid(int32_t x, int32_t y, const felucca_font_t *f, const char *s, uint16_t c)
{
    cv_text(x - text_w(f, s) / 2, y, f, s, c);
}

static void cv_right(int32_t x, int32_t y, const felucca_font_t *f, const char *s, uint16_t c)
{
    cv_text(x - text_w(f, s), y, f, s, c);
}

/* text in lines of w pixels at most, word by word (lines at most): left, or centred on x + w / 2 */
static void draw_wrapped(const char *s, int32_t x, int32_t y, int32_t w, uint32_t lines, int centre, uint16_t c)
{
    char line[48];
    for (uint32_t l = 0; l < lines && *s; l++) {
        uint32_t n = 0, fit = 0;
        while (s[n] && n < sizeof line - 1u) {   /* the most words that fit */
            uint32_t e = n;
            while (s[e] == ' ')
                e++;
            while (s[e] && s[e] != ' ')
                e++;
            if (e >= sizeof line)
                break;
            memcpy(line, s, e);
            line[e] = 0;
            if (fit && text_w(&FONT_XS, line) > w)
                break;
            fit = n = e;
        }
        if (!fit)
            break;
        memcpy(line, s, fit);
        line[fit] = 0;
        cv_text(centre ? x + (w - text_w(&FONT_XS, line)) / 2 : x, y + (int32_t)l * 13, &FONT_XS, line, c);
        s += fit;
        while (*s == ' ')
            s++;
    }
}

static void text_cat(char *d, const char *s)
{
    while (*d)
        d++;
    while (*s)
        *d++ = *s++;
    *d = 0;
}

static void text_num(char *d, const char *before, int32_t v)   /* (1.5) and a number after it */
{
    char n[12];
    int_text(v, n);
    text_cat(d, before);
    text_cat(d, n);
}

static void int_text(int32_t v, char *b)     /* signed, no padding */
{
    char t[12];
    int n = 0;
    uint32_t u = (uint32_t)(v < 0 ? -v : v);
    do
        t[n++] = (char)('0' + u % 10u);
    while ((u /= 10u) && n < 11);
    if (v < 0)
        *b++ = '-';
    while (n)
        *b++ = t[--n];
    *b = 0;
}

void app_say(const char *a, const char *b)
{
    uint32_t i;
    char t[48];
    for (i = 0; i < 23u && a && a[i]; i++)
        ui.msg[0][i] = a[i];
    ui.msg[0][i] = 0;
    for (i = 0; i < 23u && b && b[i]; i++)
        ui.msg[1][i] = b[i];
    ui.msg[1][i] = 0;
    ui.msg_until = plat_ms() + 1300u;
    ui.redraw = 1;
    if (ann_on()) {                          /* and to a screen reader (announce.c, fm1-reader) */
        t[0] = 0;
        text_cat(t, ui.msg[0]);
        if (ui.msg[1][0]) {
            text_cat(t, " ");
            text_cat(t, ui.msg[1]);
        }
        ann_say(t, 0, ANN_NOW);
    }
}

/* the last MIDI message in: its three bytes in hex ("90 3C 64"), and where from */
static void midi_in_text(char *h)
{
    static const char HEX[] = "0123456789ABCDEF";
    for (uint32_t b = 0; b < 3u; b++) {
        const uint32_t v = (midi_last >> (8u + 8u * b)) & 0xFFu;
        h[3 * b] = HEX[v >> 4];
        h[3 * b + 1] = HEX[v & 15u];
        h[3 * b + 2] = b < 2u ? ' ' : 0;
    }
}

static const char *midi_in_port(void)
{
    static const char *const PORT[NPORTS] = {"USB", "BLE", "TRS"};
    return midi_last_port < NPORTS ? PORT[midi_last_port] : "";
}

static void octave_text(char *t)
{
    t[0] = set.octave < 0 ? '-' : '+';
    t[1] = (char)('0' + (set.octave < 0 ? -set.octave : set.octave));
    t[2] = 0;
}

/* a screen reader that has just started listening (or asks) hears the whole screen */
static void speak(void)
{
    char t[160], o[4];
    if (ann_on() && ann_where()) {
        octave_text(o);
        t[0] = 0;
        text_cat(t, APP_NAME ". OCTAVE ");
        text_cat(t, o);
        text_cat(t, ". WAVE ");
        text_cat(t, grav_engine_name(*track_engine(track_sel)));
        text_cat(t, ". TRACK ");
        text_cat(t, TRACK_NAME[track_sel]);
        text_num(t, ". TEMPO ", (int32_t)seq_bpm(&seq));
        text_cat(t, ". PAGE ");
        text_cat(t, page_name(active_page));
        text_cat(t, ". PRESET ");
        text_cat(t, preset_label(track_sel));
        if (midi_count) {                    /* the last MIDI message in, as the screen shows it */
            char h[12];
            midi_in_text(h);
            text_cat(t, ". MIDI IN ");
            text_cat(t, midi_in_port());
            text_cat(t, " ");
            text_cat(t, h);
        }
        ann_say(t, 0, ANN_NOW);
    }
    ann_tick(plat_ms());
}

static const char *pitch_name(int32_t note)   /* "F#" */
{
    static const char *const N[] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    return N[note % 12];
}

static void note_name(int32_t note, char *b)
{
    b[0] = 0;
    text_cat(b, pitch_name(note));
    text_num(b, "", note / 12 - 1);
}

static void octave_step(int32_t d)
{
    int32_t o = clamp(set.octave + d, -2, 2);
    char t[4];
    if (o == set.octave)
        return;
    set.octave = (int8_t)o;                  /* held keys keep their notes (ui.note) until they are let go */
    set_dirty = 1;
    octave_text(t);
    app_say("OCTAVE", t);
}

#ifndef FELUCCA_ID
#define FELUCCA_ID "HOST"                /* (the host simulator: no package identity) */
#endif

static const char *voices_text(uint32_t voices)   /* GLO VOICES: OFF (none), MONO, or how many */
{
    static const char *const T[] = {"OFF", "MONO", "2", "3", "4"};
    return T[voices <= SYNTH_POLY_VOICES ? voices : 1];
}

static const char *track_state(uint32_t t)    /* NO VOICE (VOICES OFF: it cannot sound), MUTE, SOLO or nothing */
{
    return !SYNTH_IS_DRUM(t) && !set.trk_voices[t] ? "NO VOICE" : seq.mute >> t & 1u ? "MUTE" : ui.solo >> t & 1u ? "SOLO" : "";
}

static const char *track_voices_text(uint32_t t)   /* a track's: a synth track's VOICES, a drum's own */
{
    return SYNTH_IS_DRUM(t) ? "DRUM" : voices_text(set.trk_voices[t]);
}

/* the selected track's voices, by e: more take the free ones, then one from a track with more than one (the one with
 * the most; never another's last, 0.27.1: it would fall silent); none to take: as it was, NO VOICE FREE. Fewer are
 * left free. Every voice let go, as the layout changes */
static void voices_turn(int32_t e)
{
    uint8_t c[SYNTH_S_TRACKS];
    const uint32_t t = track_sel;
    uint32_t total = 0;
    char a[16];
    a[0] = 0;
    text_cat(a, TRACK_NAME[t]);
    text_cat(a, " VOICES");
    if (SYNTH_IS_DRUM(t)) {                  /* a drum track: its one voice, always */
        app_say(a, "DRUM");
        return;
    }
    for (uint32_t k = 0; k < SYNTH_S_TRACKS; k++)
        total += c[k] = set.trk_voices[k];
    int32_t want = clamp((int32_t)c[t] + e, 0, (int32_t)SYNTH_POLY_VOICES);
    int none = 0;
    while ((int32_t)c[t] < want) {
        if (total < SYNTH_POLY_VOICES) {
            total++;
        } else {
            uint32_t from = SYNTH_S_TRACKS;
            for (uint32_t k = SYNTH_S_TRACKS; k-- > 0;)
                if (k != t && c[k] > 1u && (from == SYNTH_S_TRACKS || c[k] > c[from]))
                    from = k;
            if (from == SYNTH_S_TRACKS) {
                none = 1;
                break;
            }
            c[from]--;
        }
        c[t]++;
    }
    if ((int32_t)c[t] > want)
        c[t] = (uint8_t)want;
    if (memcmp(c, set.trk_voices, sizeof c)) {
        memcpy(set.trk_voices, c, sizeof c);
        set_dirty = 1;
        queue_key_event(SYNTH_EVENT_VOICES, 0, 0, 0);   /* (the audio interrupt's to change) */
    }
    char b[24];
    b[0] = 0;
    text_cat(b, none ? "NO VOICE FREE" : voices_text(c[t]));
    if (!none && c[t] > GRAV_BIG_PLACES && GRAV_ENGINE_BIG(*track_engine(t)))   /* (1.8: it sounds on two at once) */
        text_cat(b, ", BUT ITS SOUND 2");
    app_say(a, b);
}
