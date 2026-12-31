/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* The UI's state (ui: the keys and knobs as last read, the messages, what is to be redrawn, recording, step mode,
 * the hints) and the functions the parts below use before they are defined.
 * (A part of app.c, included there in its order: one unit with the parts before it.) */

/* --------------------------------------------------------------------- UI --- */
#define C_RED RGB(240, 55, 45)               /* REC, MUTE, OFF, a fault: the one red, whatever the theme */
#define LIVE_MIDI 8u                         /* MIDI in's notes held at once while recording live */
#define LIVE_SLOTS (NKEYS + LIVE_MIDI)
#ifdef PLAT_HOST                             /* (1.16) what the tests ask for, and nothing on the FM-1 reads: the simulator's */
#define FOR_TESTS(x) x
static struct {
    uint8_t vel[NKEYS];                  /* each key's last velocity */
    int32_t turns[NE];                   /* detents since boot, per encoder */
    uint32_t grid_alone_at;              /* when the strip was last drawn alone */
    uint32_t band_frames, drawn_at;      /* the bottom band's drawn alone; the whole screen's last */
    uint32_t live_frames;                /* the living icon's frames drawn */
    uint32_t lit_btn, mid_btn;           /* the buttons lit, half lit, as lights() left them */
    uint8_t level_heard;                 /* the tracks that sounded since a test last asked (a bit each) */
    uint32_t autosaves;                  /* the settings saved by themselves since power-on */
} seen;
#else
#define FOR_TESTS(x)
#endif
static struct {
    char msg[2][24];                     /* a short message over the header */
    uint32_t msg_until;
    uint32_t keys, btn;                  /* held at the last input */
    uint8_t prs[NKEYS];                  /* each key's pressure while held */
    uint8_t note[NKEYS];                 /* the note each held key plays: the octave it was pressed in, so OCTAVE
                                          * while it is held changes the next notes, never this one's note-off */
    uint8_t more[NKEYS][SEQ_NOTES - 1u];   /* (1.12) and the rest of its chord (scale.c; 0: none) */
    uint32_t key_on;                     /* the keys whose notes sound */
    int32_t last_key;                    /* the key pressed last: its numbers in the header */
    uint32_t turned_at[NE];              /* when each was last turned: it shows lit for a moment */
    uint32_t cpu, xruns, cpu_at;         /* the render's load (% of its time) and late renders, as last shown */
    uint32_t peak_pct, shed;
    uint32_t fps_at, frames, fps, turn_at, turn_ms, turn_max;
    uint8_t turn_pending, urgent, queued;
    uint8_t redraw;
    uint8_t drawing;                     /* (1.7) a frame's strips going out: PLAY and the keys between them */
    uint8_t redraw_band;                 /* the bottom band alone: the load, the volume, MIDI in, a message
                                          * over (until 0.54 the whole screen) */
    uint32_t debug_at, debug_xruns_base;
    /* the sequencer's (seq) */
    uint8_t step_mode;                   /* SEQ: the white keys are the steps of view_page (on HOME's page alone):
                                          * 1 every track, 2 (SEQ again, 0.31) the selected track alone */
    uint8_t roll_lo;                     /* the piano roll's lowest note (0xFF: found again) */
    uint32_t sweep_at;                   /* SAVE tapped, when: the white keys light first to last */
    uint8_t set_req;                     /* (1.3) SAVE tapped: the settings to write (settings_save), then the pattern */
    uint8_t seq_from, seq_from_home;     /* the page SEQ was pressed on (and HOME's): SEQ again goes back to it */
    uint8_t view_page;                   /* the page of 16 steps shown and edited */
    int8_t step_held;                    /* the step a white key holds (K1..K3 edit it); -1: none */
    uint8_t step_was_on, step_edited;    /* (a step on, let go untouched, goes off) */
    uint16_t grid_keys, grid_was_on;     /* (0.63) the keys pressed on the grid, and those whose step was on then:
                                          * a step's key let go after another's went down is still the grid's */
    uint8_t seq_down, seq_used;          /* SEQ held; and a white key pressed meanwhile (the length: no mode change) */
    uint8_t len_kept;                    /* (0.77) SEQ held, K3 doubled or halved the track: the pattern kept for
                                          * UNDO (once a hold) */
    uint8_t erasing;                     /* SEQ held while recording live: erasing */
    uint8_t hint;                        /* SEQ or EDIT held a while, nothing done: what it does, over the page
                                          * (HINT_SEQ, HINT_EDIT; 0 none) */
    uint32_t seq_at;                     /* SEQ pressed, when */
    uint8_t shown_count;                 /* the count-in's beat the screen shows (0: none) */
    uint8_t rec, rec_pos;                /* REC (stopped): the next chord goes to rec_pos */
    uint32_t key_step;                   /* the keys pressed as steps (let go as steps) */
    uint8_t chord_open, chord_n, chord_vel, chord[SEQ_NOTES];   /* the notes held together, as they came */
    uint8_t rec_live;                    /* REC while playing: the keys' notes written as they play */
    uint8_t live_track, live_step, live_ahead, live_pattern;   /* the last note recorded live (a chord: the next */
    uint32_t rec_at;                     /* within LIVE_CHORD_MS to the same step) and when */
    uint8_t live_held[LIVE_SLOTS];       /* the notes recorded live still held, a slot each (a key's: its number;
                                          * MIDI in's: NKEYS on): */
    uint8_t live_slot_step[LIVE_SLOTS], live_slot_track[LIVE_SLOTS], live_slot_note[LIVE_SLOTS];   /* its step, */
    uint32_t live_slot_at[LIVE_SLOTS];   /* track, note, and when (its length when let go) */
    uint8_t last_n, last_vel, last_chord[SEQ_NOTES];             /* the last chord: a new step's */
    uint8_t chord_h, last_h;             /* (1.12) and its HARMONICS + 1, played on one voice (0: not) */
    int8_t put_h;                        /* the lock on HARMONICS a step put on had before (-1 none; -2: not changed) */
    uint32_t beat_count, beat_at;        /* PLAY's green: the last beat, and the bar's first */
    uint8_t beat_bar;
    int32_t shown_step;                  /* the step the screen shows playing, and whether */
    uint8_t shown_playing, redraw_grid;
    uint32_t shown_bpm;                  /* the tempo the header shows (seq_bpm), and whether a clock in's */
    uint8_t shown_ext;
    char bpm_text[8];
    uint8_t key_track[NKEYS];            /* the track each held key plays (its note-off goes there) */
    uint8_t key_ch[NKEYS];               /* and the MIDI channel its note-on went out on (its note-off there) */
    uint32_t tracks_until;               /* SELECT turned: the track's card shown until then */
    uint32_t clear_until;                /* (1.13) SEQ or HOME held and REC pressed: what is cleared, until then */
    uint32_t shown_hits[SEQ_TRACKS], hit_at[SEQ_TRACKS];   /* each track's last note begun: its light flashes */
    int32_t lane_step;                   /* SEQ: the selected track's step playing, and when it began (its flash) */
    uint32_t step_at, grid_at;           /* (and the steps' strip's last frame, the whole page's or its own) */
    uint32_t grid_frames;                /* the strip's frames drawn alone (GD) */
    uint32_t vol_at;                     /* the volume last moved (SEQ's band shows it a moment) */
    /* the patterns */
    uint8_t home_down, home_used, home_shown;   /* HOME held; a pattern picked meanwhile (no page change); the grid shown */
    uint32_t home_at;                    /* when HOME went down */
    uint32_t key_pat;                    /* the keys pressed as patterns (let go as such) */
    uint32_t key_midi;                   /* the keys whose notes went out over MIDI (not to an arp: its notes go) */
    uint8_t logo;                        /* the logo at power-on still shown (until LOGO_MS, or a touch) */
    uint32_t idle_at;                    /* the last button pressed, knob turned or key played */
    uint32_t arp_sig, arp_at;            /* the ARP page: what its ladder showed, when it last changed; */
    uint8_t arp_band;                    /* its band's (held, HOLD) */
    uint8_t edit_down, edit_used;        /* EDIT held; a step's locks cleared or SELECT turned meanwhile (no page) */
    uint32_t edit_at;                    /* when EDIT went down (0.53: held long, a word on where LOCK went) */
    uint16_t lock_held;                  /* the view page's steps held in step mode, a bit each (0.35..0.52: LOCK
                                          * mode's; the knobs lock them on every page but SEQ's grid) */
    uint16_t lock_touched;               /* and those a knob or PRESET changed since (let go: not a tap) */
    uint32_t held_at[SEQ_PAGE];          /* when each went down (held longer than a tap, let go: looked at) */
    uint8_t rec_down, rec_used, rec_stop;   /* REC held; a knob locked meanwhile (recording live, the step
                                             * playing); pressed recording live: let go untouched, it stops */
    uint32_t key_lock;                   /* the keys pressed with EDIT held, a step's locks cleared (let go as such) */
    uint32_t key_mix;                    /* the keys pressed on the mixer (mutes, tracks: let go as such) */
    uint32_t key_tap;                    /* the keys tapped on TEMPO (let go as such) */
    uint32_t tap_at[TAP_TAPS];           /* the last taps, oldest first (ms) */
    uint8_t tap_n;                       /* how many of them count */
    uint8_t mixer_from;                  /* the page SEL opened the mixer on (SEL again: back to it; 0.48..0.52 and
                                          * step mode as it was there: it stays on now) */
    uint8_t sel_down;                    /* SEL held (let go: the mixer) */
    uint8_t sel_fill;                    /* (1.2) and long enough, while playing, for a fill (let go: the fill's end) */
    uint8_t sel_used;                    /* (1.16) and another button pressed meanwhile (let go: nothing) */
    uint32_t sel_at;                     /* when it went down */
    uint8_t page_down, page_moved;       /* GLO, FX or ARP held (its button + 1; 0 none); its page opened as it
                                          * went down, SELECT turned or LIVE called meanwhile (let go: no next page) */
    uint8_t perf_held, perf_from;        /* (1.14) LIVE called for as long as FX is held; the page under it */
    uint32_t fx_at;                      /* when FX went down */
    uint8_t curve_dirty;
    uint16_t peak_hold[SYNTH_TRACKS];
    uint32_t peak_at[SYNTH_TRACKS];
    uint16_t meter[SYNTH_TRACKS];        /* the mixer's meters, 0..256, falling back */
    float level[SYNTH_TRACKS];           /* each track's level, followed: HOME's terricons (0.28; rings before) */
    uint32_t level_at;                   /* (its last update) */
    uint8_t preset_edited;               /* the tracks whose sound was changed after its preset (a * by it) */
    uint8_t solo;                        /* the tracks soloed, a bit each (black keys 1..8 on the mixer; not
                                          * saved): some, and only they sound, whatever their mutes */
    uint32_t patterns_until;             /* K4 turned: the patterns' grid shown until then */
    uint8_t save_req;                    /* SAVE: the pattern too, then SAVED */
    uint8_t full_said;                   /* (no free slot while playing: said once) */
    uint8_t copy_req, bank_copy;         /* HOME + OCT-: the pattern to copy (into BANK_CLIP); its copy being
                                          * written */
    uint8_t confirm;                     /* HOME held: the button pressed once, asking (B_OCTUP:
                                          * PASTE, 0.77 B_EDIT: RELOAD; SEQ held, CONFIRM_TRACK: a track's PASTE);
                                          * again, it acts. 0: none */
    uint8_t shown_pattern;               /* the pattern announced, + 1 (0: none yet) */
    uint32_t save_gen;                   /* the edits the save under way holds */
    uint32_t quiet_at, tidy_at, blink_at;   /* the last sound (stale copies erased 3 s after), an erase, a blink */
    /* the icons */
    int32_t live_x, live_y, live_w, live_h; /* the live area on the page (0 wide: none): its icon redrawn alone */
    uint32_t live_at;                    /* its last frame */
    uint32_t splash_until;               /* ALGO turned: the engine's splash shown until then */
    uint8_t preset_down, preset_used, preset_shown, preset_page;
    uint8_t rec_kept;                    /* a take's first note (or lock, or erase): the pattern kept for UNDO before it
                                          * (once a take: HOME + SEQ undoes the whole take) */
    uint8_t preset_saved;                /* SAVE held: a slot saved (let go without one, after the slots' page or a
                                          * name: PRESET NOT SAVED) */
    uint8_t place;                       /* SAVE held, SELECT: the name a sound saved takes (places.h, A to Z) */
    uint32_t preset_at, key_preset;      /* SAVE modifier, its grid, and keys that must never play/record notes */
    uint8_t sound_page[SYNTH_TRACKS];
    uint8_t fm_deep[SYNTH_TRACKS], fm_op[SYNTH_TRACKS];
    int32_t dial_q8[4];
    uint32_t dial_id, dial_at, dial_frames;
    uint8_t dial_hot, dial_dirty, dial_next;
    uint32_t icon_strikes[SYNTH_TRACKS], icon_hit_at[SYNTH_TRACKS];   /* each track's notes begun: its icon's strike */
} ui;

static void text_cat(char *d, const char *s);
static void text_num(char *d, const char *before, int32_t v);
static uint32_t sound_pages(void);
static uint32_t pages_shown(void);
static void sound_page_fit(uint32_t t);
#define FLT_PAGES 5u                         /* a synth track's FILTER and FLT MOD; (0.71) CHARACTER, SUB; (0.72) UNISON */
/* a synth track's page past its engine's by its place from the end (OUTPUT 1, UNISON 2, SUB 3, CHARACTER 4, FLT MOD
 * 5, FILTER 6; another page: 0) */
#define TAIL_BACK(p) ((p) == PAGE_OUTPUT ? 1u : (p) == PAGE_UNISON ? 2u : (p) == PAGE_SUB ? 3u : \
                      (p) == PAGE_CHARACTER ? 4u : (p) == PAGE_FLT_MOD ? 5u : (p) == PAGE_FILTER ? 6u : 0u)
static void draw_track_line(int32_t y);
static int page_covered(void) { return ui.clear_until || ui.tracks_until; }   /* (1.13) a card over the whole page: CLEAR's, the track's */
static void mutes_apply(void);
static void int_text(int32_t v, char *b);
