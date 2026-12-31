/* Terykons' sequencer: 8 tracks (S1..S4 the synth's, 0.16; D1..D4 the drums', 0.17) of 64 steps in 4 pages of 16,
 * each its own length of 1..64 (polymeters) and swing (0.25; the pattern's, or its own), one tempo, MIDI clock
 * out and in. It runs in the audio
 * interrupt: each block it gives the events that fall in it, at their sample offsets on a 24-sample grid (app.c renders between them: 0.5 ms, not a block's 5.8 ms). The UI edits the pattern
 * (under plat_lock) and asks for start and stop through want. */
#pragma once
#include <stdint.h>

#include "../dsp/sidechain.h"

#define SEQ_STEPS 64u
#define SEQ_CLOCKS_PER_STEP 6u                         /* MIDI clock: 24 a quarter note */
#define SEQ_PAGE 16u                     /* steps on a page: the white keys */
#define SEQ_PAGES (SEQ_STEPS / SEQ_PAGE)
#define SEQ_NOTES 4u                     /* a step's chord, at most */
enum { SEQ_ROW_NONE, SEQ_ROW_IN, SEQ_ROW_STOP };   /* (1.5) seq_t.row_ready */
#define SEQ_BPM_MIN 30u
#define SEQ_BPM_MAX 300u
#define SEQ_SWING_MIN 50u                /* straight */
#define SEQ_SWING_MAX 75u
#define SEQ_GRID 24u                     /* the events' grid in samples: GRAV_PLAITS_BLOCK, 0.54 ms */
#define SEQ_TRACKS 8u
#define SEQ_S_TRACKS 4u                  /* the synth tracks, 0..3; the drum tracks 4..7 */
#define SEQ_SOUNDING 48u                 /* notes the sequencer holds at once */
#define SEQ_EVENTS 128u                  /* a block's events, at most */
#define SEQ_MAGIC_V1 0x53455131u         /* "SEQ1": 0.15's record, one track (seq_pattern_v1_t) */
#define SEQ_MAGIC 0x53455132u            /* "SEQ2": the synth tracks' record (OBJ_SEQ; 0.16's whole pattern) */
#define SEQ_MAGIC_DRUMS 0x44524D31u      /* "DRM1": the drum tracks' record (OBJ_DRUMS) */

typedef struct {
    uint8_t on;                          /* 1: the step plays */
    uint8_t n;                           /* notes in its chord, 1..SEQ_NOTES */
    uint8_t note[SEQ_NOTES];             /* MIDI notes */
    uint8_t vel;                         /* 1..127 */
    uint8_t len;                         /* its length in steps, 1..SEQ_STEPS: the note ends an eighth of a step
                                          * before the end of its last step */
} seq_step_t;

typedef struct {
    uint8_t length;                      /* steps that play, 1..SEQ_STEPS */
    uint8_t swing;                       /* (0.25) its own swing, SEQ_SWING_MIN..MAX; 0 (as saved before): the
                                          * pattern's */
    uint8_t fx[2];                       /* (0.57) two of its pattern's own effect's values (SEQ_PAT_FX: seq_pat_fx);
                                          * 0 as saved before (rsv) */
    seq_step_t step[SEQ_STEPS];
} seq_track_t;

/* (0.35) a parameter lock: a step's own value of one of its track's knobs (SEQ_LK_*), from the step until the track's
 * next step that plays or locks; kept in its pattern's pool, sorted by key */
#define SEQ_LOCKS 512u
enum { SEQ_LK_OSC0, SEQ_LK_OSC1, SEQ_LK_OSC2,   /* OSC's (a drum's DRUM page: TONE, DECAY) */
       SEQ_LK_TUNE,                              /* a drum's TUNE */
       SEQ_LK_SHAPE0, SEQ_LK_SHAPE1, SEQ_LK_SHAPE2,   /* a drum's SHAPE */
       SEQ_LK_VOL, SEQ_LK_SEND,                  /* the mixer's */
       SEQ_LK_ATTACK, SEQ_LK_DECAY, SEQ_LK_RELEASE,   /* (0.37) a synth track's ENV */
       SEQ_LK_LFO_RATE, SEQ_LK_LFO_DEPTH,        /* and its LFO */
       SEQ_LK_SOUND,                             /* (0.51) the step's sound, a preset's: its value the preset's id
                                                  * (0..74), rsv its engine; the track's own sound until its next
                                                  * step that plays or locks, as every lock */
       SEQ_LK_CUTOFF,                            /* (0.52) a synth track's filter's CUTOFF (the last the key's four
                                                  * low bits hold: the next ones, 0.53, in its bank 1) */
       SEQ_LK_RESONANCE, SEQ_LK_FLT_TYPE,        /* (0.53) the rest of its FILTER page (TYPE 0..2), */
       SEQ_LK_ENV_AMT, SEQ_LK_KEY_TRACK,         /* its FLT MOD page */
       SEQ_LK_PAN,                               /* and the mixer's: any track's PAN, */
       SEQ_LK_MIX_FLT, SEQ_LK_MIX_RES,           /* its FILTER (50 off) and RESONANCE */
       SEQ_LK_SUSTAIN, SEQ_LK_CURVE,             /* (0.58) a synth track's ENV 2: SUSTAIN, CURVE (0 LIN, 1 EXP); a
                                                  * Terykons before reads none of that pattern's locks */
       SEQ_LK_RANGE,                             /* (0.59) and its RANGE (0 LONG, 1 SHORT); as with those */
       SEQ_LK_CLICK, SEQ_LK_COLOR,               /* (0.60) a drum track's CLICK page; as with those */
       SEQ_LK_VEL,                               /* (0.62) a synth track's FLT MOD VEL: velocity on its cutoff; */
       SEQ_LK_COND,                              /* a step's condition (no knob's: seq.c, SEQ_COND_*), */
       SEQ_LK_SLIDE,                             /* its locks reached gliding, over its value in steps (1..64); as
                                                  * with those */
       SEQ_LK_PARAMS };
/* a step's own locks, no knob's: none on every step. (1.2) Their second byte (rsv) is the step's timing: COND's its
 * MICRO + 51 (1..101; 0 none), SLIDE's its RATCHET (2..8; 0 none; 1.11: 1 a flam, which a Terykons before plays as
 * one hit and keeps), the lock's value 0 where it has no condition, no
 * slide (seq_lock_get: -1, none). A Terykons from 0.62 on, before 1.2, reads such a pattern whole, plays the step on
 * its place, once, and keeps the bytes: a key it doesn't know would have cost the pattern (seq_locks_valid) */
#define SEQ_LK_OWN(q) ((q) == SEQ_LK_COND || (q) == SEQ_LK_SLIDE)
#define SEQ_MICRO_MAX 50                 /* half a 16th either way */
#define SEQ_RATCHET_MAX 8u
#define SEQ_FLAM 16u                     /* (1.11) seq_lock_time's RATCHET: no repeats, a soft hit SEQ_FLAM_Q8 before its
                                          * own, which stays on its place */
#define SEQ_FLAM_Q8 (1104 << 8)          /* 25 ms, whatever the tempo */
/* (0.62) a step's condition (SEQ_LK_COND's value): 1..19 it plays 5 % .. 95 % of the times it comes; then A:B, on
 * the A-th of every B rounds of its track (1:2, 2:2, 1:3 .. 3:3, 1:4 .. 4:4, 1:8 .. 8:8); 1ST on the track's first
 * round only, NOT 1ST on all but it; (1.2) FILL while seq_t.fill is set, NOT FILL while it is not (a Terykons before
 * plays such a step always). A step that does not play leaves its locks too */
#define SEQ_COND_PROB 19u                /* 1..19: 5 % .. 95 % */
#define SEQ_COND_RATIO 20u               /* 20..36: the ratios, in order */
#define SEQ_COND_RATIOS 17u
#define SEQ_COND_FIRST 37u
#define SEQ_COND_NOT_FIRST 38u
#define SEQ_COND_FILL 39u
#define SEQ_COND_NOT_FILL 40u
#define SEQ_COND_MAX 40u
#define SEQ_SLIDE_MAX 64u
/* (0.62) a lock on every step of a track, the pattern's own value of its knob (a step's lock over it until the
 * track's next step that plays): its key is SEQ_LOCK_KEY(track, 0, SEQ_LK_ALL + param), after every step's. The
 * lock functions take SEQ_STEP_ALL as its step. A Terykons before reads none of that pattern's locks */
#define SEQ_LK_ALL 64u
#define SEQ_STEP_ALL 0xFFu
/* a lock's key: its parameter's low four bits, its step (6), its track (3), and its parameter's bank on top (0.53:
 * the parameters past the first 16 in bank 1). Sorted by key, a step's locks are a run in each bank. A key of bank 1
 * read by a Terykons before 0.53 has a track past the eighth: that pattern's locks are dropped, all of them */
#define SEQ_LOCK_BANKS ((SEQ_LK_PARAMS + 15u) / 16u)
_Static_assert(SEQ_LK_PARAMS <= SEQ_LK_ALL, "a lock's parameter in its key's low four bits and its top three, under the "
               "pattern's");
#define SEQ_LOCK_KEY(track, step, param) ((uint16_t)(((uint32_t)(param) >> 4) << 13 | (uint32_t)(track) << 10 | \
                                                    (uint32_t)(step) << 4 | ((uint32_t)(param) & 15u)))
#define SEQ_LOCK_PARAM(key) (((uint32_t)(key) & 15u) | ((uint32_t)(key) >> 13) << 4)
#define SEQ_LOCK_TRACK(key) ((uint32_t)(key) >> 10 & 7u)
/* (0.57) a pattern with a tempo of its own (the demos): bpm the song's from the moment it comes in (loaded,
 * replaced); turned while it plays, its own too */
#define SEQ_PAT_TEMPO 1u
/* (0.57) a pattern with an effect of its own (the demos): up to SEQ_PAT_FX_MAX values (the app's: its effect's knobs),
 * two in each track (seq_track_t.fx); the song's effect from the moment it comes in, turned while it plays its own too */
#define SEQ_PAT_FX 2u
#define SEQ_PAT_FX_MAX (2u * SEQ_TRACKS)
#define seq_pat_fx(p, i) ((p)->track[(i) >> 1].fx[(i) & 1u])

typedef struct {
    uint16_t key;                        /* SEQ_LOCK_KEY */
    uint8_t value;                       /* 0..100 */
    uint8_t rsv;                         /* (0.51) SEQ_LK_SOUND's: the sound's engine; (1.2) SEQ_LK_COND's,
                                          * SEQ_LK_SLIDE's: MICRO, RATCHET; else 0 */
} seq_lock_t;

typedef struct {
    uint32_t magic;                      /* SEQ_MAGIC */
    uint16_t bpm;                        /* the tempo it was saved with (SEQ_BPM_MIN..MAX); since 0.18 the song's
                                          * tempo is seq_t's, every pattern's (0.57: but one with SEQ_PAT_TEMPO) */
    uint8_t swing;                       /* SEQ_SWING_MIN..MAX: the first of each pair of steps' share, in %: every
                                          * track's but those with their own (seq_track_t.swing) */
    uint8_t flags;                       /* (0.57) SEQ_PAT_*; 0 as saved before (rsv) */
    seq_track_t track[SEQ_TRACKS];
    uint32_t drum_magic;                 /* SEQ_MAGIC_DRUMS: the end of the drum tracks' record */
    uint16_t nlocks;                     /* (0.35) its parameter locks; a pattern saved before has none */
    uint16_t speed;                      /* (0.62, reserved before: 0) each track's SPEED, two bits each (track k's at
                                          * 2k): its step a 16th (0, as before), an 8th, a quarter, a half note
                                          * (seq_track_div). A Terykons before plays every track as 16ths */
    seq_lock_t lock[SEQ_LOCKS];
    sidechain_t sc[SEQ_TRACKS];
} seq_pattern_t;
#define SEQ_PATTERN_V067 __builtin_offsetof(seq_pattern_t, sc)
#define SEQ_PATTERN_V018 __builtin_offsetof(seq_pattern_t, nlocks)   /* a pattern as 0.18..0.34 saved it */

/* saved in two records (a store object holds 3840 bytes at most), each as it lies in the pattern (no copy to save):
 * its head, the synth tracks with the tempo (as 0.16 saved its whole pattern), and its tail, the drum tracks */
typedef struct {
    uint32_t magic;                      /* SEQ_MAGIC */
    uint16_t bpm;
    uint8_t swing, rsv;
    seq_track_t track[SEQ_S_TRACKS];
} seq_record_t;

typedef struct {
    seq_track_t track[SEQ_TRACKS - SEQ_S_TRACKS];
    uint32_t magic;                      /* SEQ_MAGIC_DRUMS */
} seq_drum_record_t;

typedef struct {                         /* 0.15's record: one track */
    uint32_t magic;                      /* SEQ_MAGIC_V1 */
    uint16_t bpm;
    uint8_t swing, length;
    seq_step_t step[SEQ_STEPS];
} seq_pattern_v1_t;

static inline uint32_t seq_track_div(const seq_pattern_t *p, uint32_t track)   /* (0.62) the song's 16ths a step */
{
    return 1u << (p->speed >> (2u * track) & 3u);
}

/* a block's events, in the order to apply them: by offset, a note's end before a note's start at the same one (and a
 * step's locks before its notes: SEQ_EV_LOCK, its step in note, 0.35) */
enum { SEQ_EV_OFF = 1, SEQ_EV_STOP, SEQ_EV_START, SEQ_EV_CLOCK, SEQ_EV_LOCK, SEQ_EV_ON,
       SEQ_EV_BEAT };                    /* (0.24) a quarter note begins, while beats is set: the metronome's click
                                          * (note 1: the bar's first) */
typedef struct {
    uint16_t at;                         /* sample offset in the block, a multiple of SEQ_GRID */
    uint8_t type, note, vel, track;      /* a note's track (0..SEQ_TRACKS - 1); (0.62) SEQ_EV_LOCK's vel: 1 its step
                                          * plays a note, 0 its locks alone (they change only their own knobs) */
} seq_event_t;

/* (0.34) a synth track's arpeggiator, its settings its sound's (app/render.c sets them every block). The notes held (the keys
 * and MIDI in, through seq_arp_note; the track's steps, each for its length) are played one after another, a note
 * every rate ticks of the song (24 a quarter note, as MIDI clock goes: on the step grid while the song plays, on the
 * clock in while one leads), each gate % of that long; stopped, on its own ticks from the first note held. HOLD keeps
 * the keys' notes once all are let go, until the next ones come */
#define SEQ_ARP_NOTES 8u
#define SEQ_ARP_ORDER (2u * SEQ_ARP_NOTES * 4u)   /* its order's notes, at most: 8 notes, 4 octaves, up and down */
enum { SEQ_ARP_OFF, SEQ_ARP_UP, SEQ_ARP_DOWN, SEQ_ARP_UPDOWN, SEQ_ARP_RANDOM, SEQ_ARP_PLAYED, SEQ_ARP_CHORD,
       SEQ_ARP_MODES };
typedef struct {
    volatile uint8_t mode;               /* SEQ_ARP_* (the app's) */
    volatile uint8_t rate;               /* ticks between its notes: 3 (a 32nd) .. 48 (a half) */
    volatile uint8_t octaves;            /* 1..4: its notes, then an octave up, ... */
    volatile uint8_t gate;               /* a note's length, % of rate: 5..100 */
    volatile uint8_t hold;               /* HOLD: 1 */
    volatile uint8_t n;                  /* notes held, in the order they came (the screen's) */
    volatile uint8_t note[SEQ_ARP_NOTES];
    uint8_t vel[SEQ_ARP_NOTES];
    int32_t rel_q8[SEQ_ARP_NOTES];       /* a step's note: when it is let go; SEQ_FAR (seq.c): a key's */
    uint8_t latched;                     /* HOLD: every key let go, their notes kept until the next */
    uint8_t pos;                         /* where it is in its order */
    uint8_t was;                         /* at the last block: 1 on, 2 HOLD (to see them go) */
    volatile uint8_t last;               /* the note it played last (the screen's) */
    volatile uint32_t played;            /* its notes played (the screen's, the tests) */
    int32_t free_q8;                     /* stopped: to its next tick (SEQ_FAR: not running); its ticks so far */
    uint32_t free_ticks;
    uint32_t rnd;
    uint8_t in_n;                        /* this block's steps' notes: held from at_q8, let go at rel_q8 */
    struct { uint8_t note, vel; int32_t at_q8, rel_q8; } in[SEQ_ARP_NOTES];
} seq_arp_t;

/* (1.2) a step waiting for its time */
typedef struct {
    int32_t at_q8;                       /* when (SEQ_FAR in seq.c: none), */
    int32_t gate_q8, gap_q8;             /* its notes' length, from one repeat to the next */
    uint8_t step, left, rep;             /* which step, its repeats after this one, 1: this one is a repeat */
    uint8_t soft;                        /* (1.11) 1: a flam's soft hit, its own to come */
} seq_pend_t;

/* the UI's requests (and MIDI in's stop), taken by the audio interrupt at its next block */
enum { SEQ_WANT_NONE, SEQ_WANT_PLAY, SEQ_WANT_STOP };
#define SEQ_NO_PATTERN 0xFFu

/* The patterns (0.18): pat is the one playing and edited; another is queued (next), and once the one playing is saved
 * (edits == saved: the UI counts its edits under plat_lock, and the saves that caught up with them) and the main
 * loop has found the next one's steps (next_src, staged in RAM; 0: an empty pattern) and set next_ready, the audio
 * interrupt copies it in at the pattern's end: when its longest track (of those with a step on) comes round. */
typedef struct {
    seq_pattern_t pat;
    uint16_t bpm;                        /* the tempo now: SEQ_BPM_MIN..SEQ_BPM_MAX, quarter notes a minute; a step is
                                          * a 16th */
    uint16_t song_bpm;                   /* (1.3) the song's, kept while a pattern with its own plays (tempo_own: 1):
                                          * back once one without comes in (seq_tempo) */
    uint8_t tempo_own;
    volatile uint8_t pattern;            /* the pattern playing: 0..15 */
    volatile uint8_t next;               /* the one queued, SEQ_NO_PATTERN: none */
    const seq_pattern_t *volatile next_src;
    volatile uint8_t next_ready;
    volatile uint8_t row_ready;          /* (1.5) the song's next row waits (SEQ_ROW_*): in at the pattern's end, or with
                                          * the first step of a start, together with the pattern queued if there is one:
                                          * row_mute is mute from there; or the end of the song: it stops */
    volatile uint8_t row_mute;
    uint8_t fresh;                       /* (1.5) started, the first step still to play */
    uint8_t next_arps;                   /* (1.3) 1: the tracks' arps change with it (the sounds do): next_arp, theirs
                                          * from its first step on */
    struct { uint8_t mode, rate, octaves, gate, hold; } next_arp[SEQ_S_TRACKS];
    uint16_t change_at;                   /* queued change on the event grid, UINT16_MAX otherwise */
    volatile uint32_t edits, saved;
    uint32_t pat_steps;                  /* steps since the pattern began */
    volatile uint32_t turns;             /* (0.41) the patterns' ends so far (each a loop, or the next one in): the
                                          * app's chains follow them */
    volatile uint8_t want;               /* SEQ_WANT_* */
    volatile uint8_t playing;
    volatile uint8_t lk;                 /* (1.6) Ableton Link leads: the steps on the session's beat (app/link.c moves
                                          * due_q8 there each block), a step lk_step_q8 long */
    volatile int32_t lk_step_q8;
    int32_t start_q8;                    /* (1.6) a start inside the next block: from its start, samples x 256 */
    volatile uint8_t ext;                /* following MIDI clock in (one came in the last half second) */
    uint8_t all_off;                     /* a MIDI start: the notes sounding end at the next block */
    volatile int32_t step[SEQ_TRACKS];   /* each track's step playing, 0..its length - 1; -1: none yet */
    volatile uint32_t hits[SEQ_TRACKS];  /* notes each track began (the screen's and the lights' flashes) */
    volatile uint32_t count;             /* steps played since the start (their parity swings them) */
    volatile uint8_t skip[SEQ_TRACKS];   /* (0.24) a step + 1 a track does not play when it next comes (a note
                                          * recorded live just ahead of it: already heard); 0: none */
    volatile uint8_t beats;              /* (0.24) SEQ_EV_BEAT on every quarter note (the UI: the metronome on) */
    volatile uint8_t mute;               /* (0.26) the tracks muted, a bit each (the mixer): their steps start no notes,
                                          * the ones sounding end */
    volatile uint8_t count_in;           /* (0.25) steps of a count-in still to come before the first (set with
                                          * want = SEQ_WANT_PLAY): only the beats sound, the tracks wait */
    uint8_t start_due;                   /* the count-in over: MIDI start with the next step */
    seq_pend_t pend[SEQ_TRACKS][2];      /* (0.25) a track's steps still to play: the one its swing (1.2: or MICRO)
                                          * puts later, or its ratchet's repeats, and the next one, played early */
    uint8_t early[SEQ_TRACKS];           /* (1.2) the next step + 1, already seen to before its 16th; 0: not */
    volatile uint8_t fill;               /* (1.2) a fill on (the app's): the FILL steps play, the NOT FILL ones don't */
    int32_t due_q8;                      /* samples x 256 from this block's start to the next step (SEQ_FAR: none) */
    int32_t clock_q8;                    /* to the next MIDI clock out (24 a quarter note, straight) */
    uint32_t ext_ticks;                  /* MIDI clocks in since the start: every 6th is a step */
    uint32_t ext_quiet;                  /* samples since the last clock in */
    uint32_t win_samples, win_ticks;     /* the clock in's tempo: samples over a beat's 24 ticks */
    int32_t ext_step_q8;                 /* a step's length by the clock in */
    struct { uint8_t note, track; int32_t off_q8; } sounding[SEQ_SOUNDING];
    uint32_t nsounding;
    seq_arp_t arp[SEQ_S_TRACKS];         /* (0.34) the synth tracks' arpeggiators */
    uint8_t ticking;                     /* (0.34) the song's ticks run: its first step played (no count-in left) */
    uint8_t tick_left;                   /* the song's ticks still to come in this step (6 a step), the next's */
    int32_t tick_q8;                     /* time and number */
    uint32_t tick_no;
    uint8_t ext_ticks_n;                 /* clocks in since the last block: the arps' ticks at its start */
    uint32_t ext_tick[4];
    uint8_t sub[SEQ_TRACKS];             /* (0.62) a slower track (SPEED): the song's 16ths into its step */
    uint32_t rounds[SEQ_TRACKS];         /* each track's rounds since the pattern began (its conditions' A:B) */
    uint32_t rnd;                        /* the conditions' chances */
} seq_t;

void seq_defaults(seq_pattern_t *p);
void seq_init(seq_t *s);
/* audio interrupt: the events of the next n samples (into ev, at most max), sorted; returns how many */
uint32_t seq_block(seq_t *s, uint32_t n, seq_event_t *ev, uint32_t max);
void seq_midi_clock(seq_t *s);           /* audio interrupt, MIDI in: a clock (F8) */
void seq_midi_start(seq_t *s, int cont); /* audio interrupt, MIDI in: start (FA) or continue (FB); stop (FC) is
                                          * want = SEQ_WANT_STOP */
int seq_bpm_off(const seq_t *s, uint32_t shown);   /* more than 0.6 from the one shown */
uint32_t seq_bpm(const seq_t *s);        /* the tempo playing: the song's, or the clock in's */
int32_t seq_step_q8(const seq_t *s);     /* (0.62) a 16th's length now, in samples x 256 */
/* (0.25) a track's swing: its own, or the pattern's */
static inline uint32_t seq_track_swing(const seq_pattern_t *p, uint32_t track)
{
    return p->track[track].swing ? p->track[track].swing : p->swing;
}
/* (0.24) live recording, under plat_lock: the step of a track a note played now goes to, quantized: the one playing
 * while in its first half, else the next (*ahead = 1: it has not played yet); -1 when not playing. (1.15) micro: not
 * quantized: the nearer of the two where their swing puts them, and how far from it the note is, as its MICRO (at most
 * half a 16th, whatever the track's SPEED). 0: quantized */
int32_t seq_quantize(const seq_t *s, uint32_t track, int *ahead, int32_t *micro);
/* (1.15) the step a note was recorded on, heard just now: not again this time round (ahead: it has not come yet) */
void seq_heard(seq_t *s, uint32_t track, uint32_t step, int ahead);
/* a pattern's length: its longest track's of those with a step on (SEQ_PAGE if none has) */
uint32_t seq_length(const seq_pattern_t *p);
int seq_has_steps(const seq_pattern_t *p);
/* a pattern copied in to play (src: 0, an empty one), from its first step (the audio interrupt at a pattern's end;
 * the main loop, under plat_lock, while stopped) */
void seq_load(seq_t *s, const seq_pattern_t *src);
void seq_tempo(seq_t *s);                /* (1.3) the tempo the pattern's own (SEQ_PAT_TEMPO), else the song's again */
static inline uint32_t seq_song_bpm(const seq_t *s) { return s->tempo_own ? s->song_bpm : s->bpm; }
void seq_replace(seq_t *s, const seq_pattern_t *src);   /* (0.40) a paste (src) or a clear (0): the tracks go on */
/* the pattern's SPEEDs changed (was: as they were): the tracks turned step on the pattern's own 16ths. Between the other
 * tracks' (at 1/8 on the odd 16ths) until STOP, for a SPEED turned until 0.62, for a pattern or a track replaced while
 * playing (paste, UNDO, clear) until 1.6.0 */
void seq_speeds(seq_t *s, uint32_t was);
int seq_valid(const seq_pattern_t *p);   /* a loaded record that can be played (its steps: as 0.18 saved it) */
int seq_locks_valid(const seq_pattern_t *p);   /* (0.35) its locks: sorted, each where a step can be */
/* (0.35) the main loop, under plat_lock: a step's lock of param, its value (-1: none); set (value -1: removed; -1
 * returned: the pool full); a step's locks gone (every step's of a track: step -1); the ones it has, a bit each,
 * their values into val (SEQ_LK_PARAMS) */
int seq_lock_get(const seq_pattern_t *p, uint32_t track, uint32_t step, uint32_t param);
int seq_lock_set(seq_pattern_t *p, uint32_t track, uint32_t step, uint32_t param, int32_t value);
void seq_lock_clear(seq_pattern_t *p, uint32_t track, int32_t step);
uint32_t seq_lock_mask(const seq_pattern_t *p, uint32_t track, uint32_t step, uint8_t *val);
/* (0.62) a track's locks on every step (SEQ_STEP_ALL's), a bit each, their values into val; and gone, all of them */
uint32_t seq_lock_mask_all(const seq_pattern_t *p, uint32_t track, uint8_t *val);
void seq_lock_clear_all(seq_pattern_t *p, uint32_t track);
int seq_track_empty(const seq_pattern_t *p, uint32_t t);   /* (1.13) no step on, no lock */
/* (1.13) a track's LENGTH, SWING, SPEED and its steps' notes as in a new pattern: 1 if the first three are not; put: made so */
int seq_track_reset(seq_pattern_t *p, uint32_t t, int put);
int seq_track_put(seq_pattern_t *p, uint32_t dt, const seq_pattern_t *src, uint32_t st);   /* (0.77) a track pasted */
int seq_track_double(seq_pattern_t *p, uint32_t t);   /* (0.77) its LENGTH doubled, its steps and locks repeated */
/* (0.62) a step's condition met this round (SEQ_COND_*; 0, none: always); its words ("50%", "1:4", "1ST") */
int seq_cond_pass(seq_t *s, uint32_t track, uint32_t cond);
void seq_cond_text(uint32_t cond, char *t);
/* (0.51) a step's sound (SEQ_LK_SOUND): set (id < 0: removed; -1 the pool full or out of range), and read (its id,
 * -1 none; *engine its engine) */
int seq_lock_set_sound(seq_pattern_t *p, uint32_t track, uint32_t step, uint32_t engine, int32_t id);
int seq_lock_sound(const seq_pattern_t *p, uint32_t track, uint32_t step, uint32_t *engine);
/* (1.2) a step's timing (its COND's and SLIDE's second bytes): micro -50..50, in hundredths of a 16th sooner (below 0)
 * or later; ratchet: its notes played that many times over its length (2..8; 0 or 1: once; SEQ_FLAM). Set (0 and once: none, no
 * lock left for it; -1 the pool full, nothing set), and read (micro; *ratchet 1 with none) */
int seq_lock_set_time(seq_pattern_t *p, uint32_t track, uint32_t step, int32_t micro, uint32_t ratchet);
int32_t seq_lock_time(const seq_pattern_t *p, uint32_t track, uint32_t step, uint32_t *ratchet);
/* 0.15's record, read into S1 of a pattern (the others empty); 0 if it is no such record */
int seq_from_v1(const seq_pattern_v1_t *v1, seq_pattern_t *p);
/* a pattern's two records, where they lie in it: OBJ_SEQ's (a seq_record_t) and OBJ_DRUMS' (a seq_drum_record_t) */
static inline const void *seq_record_of(const seq_pattern_t *p) { return p; }
static inline const void *seq_drum_record_of(const seq_pattern_t *p) { return &p->track[SEQ_S_TRACKS]; }
int seq_from_record(const seq_record_t *r, seq_pattern_t *p);          /* the synth tracks, tempo, swing; 0: refused */
int seq_from_drum_record(const seq_drum_record_t *d, seq_pattern_t *p);   /* the drum tracks; 0: refused */
/* (0.34) audio interrupt: a note from the keys or MIDI in for a synth track's arpeggiator (vel 0: let go), from the
 * next block's start; 1 if it took it (its arp on; a let-go: a note it holds), 0: to play as it is */
int seq_sounds(const seq_t *s, uint32_t track, uint8_t note);   /* (1.16) a step's or the arp's sounds on it now */
int seq_arp_note(seq_t *s, uint32_t track, uint8_t note, uint8_t vel);
/* (0.34) an arp's order: the notes held, low to high (AS PLAYED: as they came), each octave up as many as it has; DOWN
 * the other way, UP-DOWN up and back (the ends once): into out (SEQ_ARP_ORDER at most); how many */
uint32_t seq_arp_order(const seq_arp_t *a, uint8_t *out);
/* (0.34) a synth track's arp on (its mode not OFF) */
static inline int seq_arp_on(const seq_t *s, uint32_t track)
{
    return track < SEQ_S_TRACKS && s->arp[track].mode != SEQ_ARP_OFF && s->arp[track].mode < SEQ_ARP_MODES;
}
