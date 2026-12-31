/* The sequencer's timing, alone (seq/seq.c): where its events land in 256-sample blocks. Build and run:
 *   cc -std=c99 -O2 -I terykons terykons/tests/seq_test.c terykons/seq/seq.c -o /tmp/seq_test && /tmp/seq_test
 * (tests/run_seq_test.py does it). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "seq/seq.h"

#define BLOCK 256u
static int fails;

#define CHECK(c, ...) do { if (!(c)) { printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); \
    printf("\n"); fails++; } } while (0)

typedef struct { uint32_t t; seq_event_t e; } timed_t;
static timed_t log_[4096];
static uint32_t nlog, now;               /* the log, and the samples run since the scenario began */

static void run(seq_t *s, uint32_t blocks)
{
    seq_event_t ev[SEQ_EVENTS];
    for (uint32_t b = 0; b < blocks; b++) {
        const uint8_t before = s->pattern;
        uint32_t n = seq_block(s, BLOCK, ev, SEQ_EVENTS);
        if (s->pattern != before)
            CHECK(s->change_at < BLOCK && s->change_at % SEQ_GRID == 0, "change at %u", s->change_at);
        else
            CHECK(s->change_at == UINT16_MAX, "unexpected change at %u", s->change_at);
        for (uint32_t i = 0; i < n && nlog < 4096; i++) {
            CHECK(ev[i].at < BLOCK && ev[i].at % SEQ_GRID == 0, "event at %u", ev[i].at);
            CHECK(i == 0 || ev[i - 1].at <= ev[i].at, "events out of order");
            log_[nlog].t = now + ev[i].at;
            log_[nlog].e = ev[i];
            nlog++;
        }
        now += BLOCK;
    }
}

static uint32_t grid(double samples)     /* where an event at that time lands: its block, then the grid */
{
    uint32_t t = (uint32_t)samples, block = t / BLOCK * BLOCK;
    return block + (t - block) / SEQ_GRID * SEQ_GRID;
}

static uint32_t find(uint8_t type, uint32_t nth)   /* the nth event of a type: its time (or ~0) */
{
    for (uint32_t i = 0; i < nlog; i++)
        if (log_[i].e.type == type && nth-- == 0)
            return log_[i].t;
    return ~0u;
}

static uint32_t ev_vel(uint32_t nth)            /* the nth note's velocity */
{
    for (uint32_t i = 0; i < nlog; i++)
        if (log_[i].e.type == SEQ_EV_ON && nth-- == 0)
            return log_[i].e.vel;
    return 0;
}

static uint32_t count(uint8_t type)
{
    uint32_t c = 0;
    for (uint32_t i = 0; i < nlog; i++)
        c += log_[i].e.type == type;
    return c;
}

static void fresh(seq_t *s)
{
    seq_init(s);
    nlog = 0;
    now = 0;
    for (uint32_t i = 0; i < SEQ_PAGE; i++)
        s->pat.track[0].step[i].on = 1;
}

int main(void)
{
    static seq_t s;
    const double step = 44100.0 * 60.0 / 120.0 / 4.0;   /* 5512.5 samples at 120 BPM */

    /* straight: a step every 5512.5 samples, on the 24-sample grid; MIDI start, 6 clocks a step */
    fresh(&s);
    s.want = SEQ_WANT_PLAY;
    run(&s, 400);                        /* 102400 samples: 18.6 steps */
    CHECK(count(SEQ_EV_START) == 1, "start sent once");
    for (uint32_t k = 0; k < 16; k++)
        CHECK(find(SEQ_EV_ON, k) == grid(k * step), "straight step %u at %u, not %u", k, find(SEQ_EV_ON, k),
              grid(k * step));
    CHECK(count(SEQ_EV_ON) == 19, "19 steps in 102400 samples, got %u", count(SEQ_EV_ON));
    {
        uint32_t clocks = count(SEQ_EV_CLOCK);
        CHECK(clocks >= 111 && clocks <= 112, "6 clocks a step: %u", clocks);
    }
    /* a step's note: ends an eighth of a step before the next */
    CHECK(find(SEQ_EV_OFF, 0) == grid(step - step / 8), "gate end at %u", find(SEQ_EV_OFF, 0));

    /* swing 75: the second of each pair starts three quarters of the pair in */
    fresh(&s);
    s.pat.swing = 75;
    s.want = SEQ_WANT_PLAY;
    run(&s, 200);
    for (uint32_t k = 0; k < 8; k++) {
        double at = (k / 2) * 2 * step + ((k & 1) ? 1.5 * step : 0.0);
        CHECK(find(SEQ_EV_ON, k) == grid(at), "swing step %u at %u, not %u", k, find(SEQ_EV_ON, k), grid(at));
    }

    /* the length: steps past it do not play; a length of 3 loops 0, 1, 2 */
    fresh(&s);
    s.pat.track[0].length = 3;
    s.pat.track[0].step[1].on = 0;
    s.pat.track[0].step[1].note[0] = 61;
    s.pat.track[0].step[2].note[0] = 62;
    s.want = SEQ_WANT_PLAY;
    run(&s, 140);                        /* 6.5 steps: 0 (1 off) 2 0 (1) 2 0 */
    CHECK(count(SEQ_EV_ON) == 5, "length 3: 5 notes, got %u", count(SEQ_EV_ON));
    {
        const uint8_t want[5] = {60, 62, 60, 62, 60};
        uint32_t k = 0;
        for (uint32_t i = 0; i < nlog && k < 5; i++)
            if (log_[i].e.type == SEQ_EV_ON) {
                CHECK(log_[i].e.note == want[k], "length 3 note %u: %u", k, log_[i].e.note);
                k++;
            }
    }

    /* a chord, held two steps; the same note again ends the one sounding first */
    fresh(&s);
    s.pat.track[0].step[0].n = 3;
    s.pat.track[0].step[0].note[1] = 64;
    s.pat.track[0].step[0].note[2] = 67;
    s.pat.track[0].step[0].len = 2;
    s.pat.track[0].step[1].on = 0;
    s.want = SEQ_WANT_PLAY;
    run(&s, 60);                         /* 15360 samples: past step 2 (11025) */
    CHECK(find(SEQ_EV_ON, 2) == 0 && find(SEQ_EV_ON, 3) == grid(2 * step), "a chord at 0, the next note at step 2");
    CHECK(find(SEQ_EV_OFF, 0) == grid(2 * step - step / 8), "the chord ends after 2 steps: %u", find(SEQ_EV_OFF, 0));

    /* stop: every note sounding ends, MIDI stop goes out, nothing more plays */
    fresh(&s);
    s.pat.track[0].step[0].len = 8;
    s.want = SEQ_WANT_PLAY;
    run(&s, 10);
    s.want = SEQ_WANT_STOP;
    nlog = 0;
    run(&s, 100);
    CHECK(count(SEQ_EV_STOP) == 1 && count(SEQ_EV_OFF) == 1 && count(SEQ_EV_ON) == 0 && !s.playing,
          "stop: one off, one MIDI stop, no more notes");

    /* the clock in: started by MIDI start, a step every 6 clocks, its tempo measured; swing on the clock in */
    fresh(&s);
    s.pat.swing = 75;
    {
        const uint32_t tick = 1024;      /* samples a clock: 107.7 BPM */
        uint32_t t = 0, next = 0;
        seq_event_t ev[SEQ_EVENTS];
        seq_midi_start(&s, 0);
        for (uint32_t b = 0; b < 600; b++) {
            while (next < t + BLOCK) {   /* the clocks that came in before this block (at its start) */
                seq_midi_clock(&s);
                next += tick;
            }
            uint32_t n = seq_block(&s, BLOCK, ev, SEQ_EVENTS);
            for (uint32_t i = 0; i < n && nlog < 4096; i++) {
                log_[nlog].t = t + ev[i].at;
                log_[nlog].e = ev[i];
                nlog++;
            }
            t += BLOCK;
        }
        CHECK(s.ext, "following the clock in");
        CHECK(count(SEQ_EV_CLOCK) == 0 && count(SEQ_EV_START) == 0, "no clock out while following one in");
        CHECK(find(SEQ_EV_ON, 0) == 0, "the first step on the first clock: %u", find(SEQ_EV_ON, 0));
        CHECK(find(SEQ_EV_ON, 2) == grid(12 * tick), "step 2 on clock 12: %u, not %u", find(SEQ_EV_ON, 2),
              grid(12 * tick));
        {
            uint32_t bpm = seq_bpm(&s);
            CHECK(bpm >= 106 && bpm <= 109, "the clock in's tempo: %u BPM", bpm);
        }
        /* swung: the second of a pair later than its clock (by half a step at 75 %), late steps once measured */
        uint32_t at = find(SEQ_EV_ON, 21), on_clock = 21 * 6 * tick;
        CHECK(at > on_clock + 2 * tick && at < on_clock + 4 * tick, "swung on the clock in: step 21 at %u, clock %u",
              at, on_clock);
    }

    /* the clock in stops: half a second later the tempo is ours again, and the steps go on */
    {
        seq_event_t ev[SEQ_EVENTS];
        uint32_t ons = 0;
        for (uint32_t b = 0; b < 400; b++) {
            uint32_t n = seq_block(&s, BLOCK, ev, SEQ_EVENTS);
            for (uint32_t i = 0; i < n; i++)
                ons += ev[i].type == SEQ_EV_ON;
        }
        CHECK(!s.ext && s.playing && ons > 5, "on our own tempo again: ext %u, %u notes", s.ext, ons);
    }

    /* tracks: each its own length (polymeter), each event its track; S2 (length 3) and D2 (length 5, its steps 1 and
     * 3: a snare's note) beside S1 (length 4) */
    fresh(&s);
    for (uint32_t i = 0; i < 4; i++)
        s.pat.track[0].step[i].note[0] = (uint8_t)(60 + i);
    s.pat.track[0].length = 4;
    s.pat.track[1].length = 3;
    for (uint32_t i = 0; i < 3; i++) {
        s.pat.track[1].step[i].on = 1;
        s.pat.track[1].step[i].note[0] = (uint8_t)(40 + i);
    }
    s.pat.track[5].length = 5;
    s.pat.track[5].step[0].on = s.pat.track[5].step[2].on = 1;
    s.pat.track[5].step[0].note[0] = s.pat.track[5].step[2].note[0] = 38;
    s.want = SEQ_WANT_PLAY;
    run(&s, 260);                        /* 66560 samples: 12 steps */
    {
        uint32_t k0 = 0, k1 = 0, k5 = 0;
        for (uint32_t i = 0; i < nlog; i++) {
            if (log_[i].e.type != SEQ_EV_ON)
                continue;
            if (log_[i].e.track == 0) {
                CHECK(log_[i].e.note == 60 + k0 % 4, "S1 step %u: note %u", k0, log_[i].e.note);
                k0++;
            } else if (log_[i].e.track == 1) {
                CHECK(log_[i].e.note == 40 + k1 % 3, "S2 step %u: note %u", k1, log_[i].e.note);
                k1++;
            } else if (log_[i].e.track == 5) {
                CHECK(log_[i].e.note == 38, "D2: note %u", log_[i].e.note);
                k5++;
            } else
                CHECK(0, "a note on track %u", log_[i].e.track);
        }
        CHECK(k0 == 13 && k1 == 13, "both tracks every step: %u %u", k0, k1);
        CHECK(k5 == 6, "D2 on its steps 1 and 3 of 5 (steps 1 3 6 8 11 13): %u", k5);
        CHECK(s.step[0] == 0 && s.step[1] == 0 && s.step[5] == 2 && s.hits[0] == 13 && s.hits[1] == 13 &&
              s.hits[5] == 6, "after 13 steps: S1 at %d, S2 at %d, D2 at %d", s.step[0], s.step[1], s.step[5]);
    }

    /* 0.18, the patterns: one queued comes in at the pattern's end (its longest track with steps: S1's 4 here; D1's
     * 64, all off, don't count), once the one playing is saved (edits == saved); until then it plays on */
    {
        static seq_pattern_t next;
        seq_defaults(&next);
        CHECK(seq_length(&next) == SEQ_PAGE && !seq_has_steps(&next), "an empty pattern: 16 steps long");
        next.track[0].length = 2;
        next.track[0].step[0].on = next.track[0].step[1].on = 1;
        next.track[0].step[0].note[0] = next.track[0].step[1].note[0] = 70;
        fresh(&s);
        s.pat.track[0].length = 4;
        s.pat.track[4].length = 64;
        CHECK(seq_length(&s.pat) == 4, "the pattern's length: its longest track with steps, %u", seq_length(&s.pat));
        s.next = 3;
        s.next_src = &next;
        s.edits = 1;                     /* unsaved: it waits */
        s.next_ready = 1;
        s.want = SEQ_WANT_PLAY;
        run(&s, 140);                    /* 35840 samples: 7 steps */
        CHECK(s.pattern == 0 && s.next == 3 && count(SEQ_EV_ON) == 7, "unsaved: no switch at its end (%u, %u notes)",
              s.pattern, count(SEQ_EV_ON));
        s.saved = s.edits;               /* saved: in at the next end, step 9 */
        run(&s, 120);                    /* to 66560 samples: 13 steps */
        {
            uint32_t k = 0;
            for (uint32_t i = 0; i < nlog; i++)
                if (log_[i].e.type == SEQ_EV_ON) {
                    CHECK(log_[i].e.note == (k < 8 ? 60 : 70), "step %u: note %u", k, log_[i].e.note);
                    CHECK(k != 8 || log_[i].t == grid(8 * step), "the switch on step 9's time: %u", log_[i].t);
                    k++;
                }
            CHECK(k == 13, "13 steps: %u", k);
        }
        CHECK(s.pattern == 3 && s.next == SEQ_NO_PATTERN && !s.next_ready && s.pat.track[0].length == 2,
              "pattern 3 playing: %u", s.pattern);
        /* polymeter: the end when the longest track with steps comes round (S2's 6 beside S1's 4) */
        s.pat.track[1].length = 6;
        s.pat.track[1].step[2].on = 1;
        CHECK(seq_length(&s.pat) == 6, "S1 4, S2 6: 6 steps, %u", seq_length(&s.pat));
        seq_load(&s, 0);
        CHECK(!seq_has_steps(&s.pat) && s.step[0] == -1 && s.pat_steps == 0, "an empty pattern loaded");
        /* the tempo is the song's, whichever pattern plays */
        fresh(&s);
        s.bpm = 60;
        s.pat.bpm = 200;
        s.want = SEQ_WANT_PLAY;
        run(&s, 100);
        CHECK(find(SEQ_EV_ON, 1) == grid(2.0 * step), "the song's tempo, not the pattern's: %u", find(SEQ_EV_ON, 1));
        /* 0.57: one with a tempo of its own (a demo's) sets the song's as it comes in, loaded or queued; one
         * without: (1.3) the song's again */
        {
            static seq_pattern_t own;
            seq_defaults(&own);
            own.flags = SEQ_PAT_TEMPO;
            own.bpm = 172;
            own.track[0].length = 2;
            own.track[0].step[0].on = 1;
            fresh(&s);
            s.bpm = 90;
            seq_load(&s, &own);
            CHECK(s.bpm == 172, "loaded: its tempo, the song's: %u", s.bpm);
            CHECK(seq_song_bpm(&s) == 90, "the song's kept: %u", seq_song_bpm(&s));
            seq_load(&s, 0);
            CHECK(s.bpm == 90 && seq_song_bpm(&s) == 90, "(1.3) one without loaded: the song's again: %u", s.bpm);
            own.bpm = 140;
            s.next = 2;
            s.next_src = &own;
            s.next_ready = 1;
            s.want = SEQ_WANT_PLAY;
            run(&s, 600);                /* (an empty pattern's 16 steps at 90, then in) */
            CHECK(s.pattern == 2 && s.bpm == 140, "queued: its tempo as it comes in: pattern %u, %u", s.pattern, s.bpm);
            seq_replace(&s, 0);
            CHECK(s.bpm == 90 && !(s.pat.flags & SEQ_PAT_TEMPO), "(1.3) cleared: the song's again, no tempo of its own");
            own.bpm = 150;                   /* (1.3) from one with its own to another: the song's kept through both */
            seq_load(&s, &own);
            own.bpm = 160;
            seq_load(&s, &own);
            CHECK(s.bpm == 160 && seq_song_bpm(&s) == 90, "two with their own: %u, the song's %u", s.bpm, seq_song_bpm(&s));
            /* (1.3) the arps of the sounds that come in with a queued pattern: theirs from its first step on */
            static seq_pattern_t arped;
            seq_defaults(&arped);
            arped.track[0].length = 16;
            arped.track[0].step[0].on = 1;
            arped.track[0].step[0].n = 3;
            arped.track[0].step[0].len = 4;
            arped.track[0].step[0].note[0] = 60, arped.track[0].step[0].note[1] = 64, arped.track[0].step[0].note[2] = 67;
            for (uint32_t with = 0; with < 2u; with++) {
                fresh(&s);
                seq_load(&s, 0);
                s.bpm = 120;
                s.next = 3;
                s.next_src = &arped;
                s.next_arps = (uint8_t)with;
                s.next_arp[0].mode = SEQ_ARP_UP, s.next_arp[0].rate = 6, s.next_arp[0].octaves = 1, s.next_arp[0].gate = 50;
                s.next_ready = 1;
                s.want = SEQ_WANT_PLAY;
                uint32_t at_once = 0;
                for (uint32_t i = 0; i < 2000u && s.pattern != 3u; i++) {
                    seq_event_t e[SEQ_EVENTS];
                    const uint32_t k = seq_block(&s, 128, e, SEQ_EVENTS);
                    at_once = 0;             /* (the block it comes in with alone) */
                    for (uint32_t j = 0; j < k; j++)
                        at_once += e[j].type == SEQ_EV_ON;
                }
                CHECK(s.pattern == 3u && at_once == (with ? 1u : 3u), "its first step: %u notes at once, arps %u", at_once, with);
                CHECK(s.arp[0].mode == (with ? SEQ_ARP_UP : SEQ_ARP_OFF) && !s.next_arps, "its arp");
            }
        }
    }

    /* a record saved, read back; 0.15's (one track) read into S1 */
    {
        seq_pattern_t p;
        static seq_pattern_v1_t v1;
        seq_defaults(&p);
        CHECK(seq_valid(&p), "the defaults are valid");
        p.track[2].length = 0;
        CHECK(!seq_valid(&p), "length 0 refused");
        v1.magic = SEQ_MAGIC_V1;
        v1.bpm = 97;
        v1.swing = 61;
        v1.length = 24;
        for (uint32_t i = 0; i < SEQ_STEPS; i++) {
            v1.step[i] = p.track[0].step[i];
            v1.step[i].on = i == 5;
        }
        CHECK(seq_from_v1(&v1, &p) && seq_valid(&p) && p.bpm == 97 && p.swing == 61 && p.track[0].length == 24 &&
              p.track[0].step[5].on && !p.track[1].step[5].on && p.track[1].length == 16, "0.15's pattern into S1");
        v1.magic = 0;
        CHECK(!seq_from_v1(&v1, &p), "not a 0.15 record: refused");
    }

    /* 0.17: the synth tracks (tempo, swing) and the drum tracks in two records (a store object: 3840 bytes at most) */
    {
        static seq_pattern_t p, q;
        static seq_record_t r;
        static seq_drum_record_t d;
        CHECK(sizeof r <= 3840u && sizeof d <= 3840u, "the records fit the store: %u %u", (unsigned)sizeof r,
              (unsigned)sizeof d);
        seq_defaults(&p);
        p.bpm = 133;
        p.swing = 58;
        p.track[1].length = 7;
        p.track[1].step[3].on = 1;
        p.track[5].length = 12;
        p.track[5].step[9].on = 1;
        p.track[5].step[9].note[0] = 38;
        memcpy(&r, seq_record_of(&p), sizeof r);   /* (as the app saves them: where they lie in the pattern) */
        memcpy(&d, seq_drum_record_of(&p), sizeof d);
        CHECK(r.magic == SEQ_MAGIC && r.bpm == 133 && r.track[1].length == 7 && d.magic == SEQ_MAGIC_DRUMS &&
              d.track[1].length == 12 && d.track[1].step[9].note[0] == 38, "the records in the pattern");
        seq_defaults(&q);
        CHECK(seq_from_record(&r, &q) && seq_from_drum_record(&d, &q) && !memcmp(&p, &q, sizeof p),
              "both records back into the pattern");
        d.track[2].length = 0;
        CHECK(!seq_from_drum_record(&d, &q) && q.track[6].length == 16, "a bad drum record refused, the drums kept");
        r.magic = 0;
        CHECK(!seq_from_record(&r, &q) && q.bpm == 133, "not a record: refused");
    }

    /* (0.24) live recording's quantizing: the step playing in its first half, the next in its second; stopped, none */
    {
        int ahead = 7;
        fresh(&s);
        CHECK(seq_quantize(&s, 0, &ahead, 0) == -1 && ahead == 0, "stopped: no step");
        s.want = SEQ_WANT_PLAY;
        run(&s, 1);                      /* step 0 began at 0; 256 samples in */
        CHECK(seq_quantize(&s, 0, &ahead, 0) == 0 && !ahead, "early in step 0: step 0");
        run(&s, 12);                     /* 3328 samples: past step 0's half (2756) */
        CHECK(seq_quantize(&s, 0, &ahead, 0) == 1 && ahead, "late in step 0: step 1, ahead");
        s.pat.track[0].length = 1;       /* a track of one step: late, the same again */
        CHECK(seq_quantize(&s, 0, &ahead, 0) == 0 && ahead, "length 1: step 0 again, ahead");
    }
    /* (1.15) not quantized: a note heard at any block, recorded with its MICRO, comes back a round later where it was, to
     * a hundredth of a 16th and the event grid; swung, on a slower track (there no further than half a 16th from its
     * step), by the clock in; the step it lies on heard once this time round, not twice */
    {
        static const struct { uint8_t swing, speed, ext; } F[] = {{50, 0, 0}, {62, 0, 0}, {75, 0, 0}, {50, 1, 0}, {50, 0, 1}};
        for (uint32_t m = 0; m < sizeof F / sizeof F[0]; m++) {
            uint32_t exact = 0, ends = 0, before = 0, after = 0;
            for (uint32_t b = 90; b < 90u + 170u; b++) {   /* (from the second round on, two rounds of four steps) */
                fresh(&s);
                for (uint32_t i = 0; i < SEQ_PAGE; i++)
                    s.pat.track[0].step[i].on = 0;
                s.pat.track[0].length = s.pat.track[1].length = 4;
                s.pat.track[1].step[0].on = 1;   /* (another track's: the pattern as long before the note as after) */
                s.mute = 2;
                s.pat.swing = F[m].swing;
                s.pat.speed = (uint16_t)(F[m].speed * 5u);
                const uint32_t round = F[m].speed ? 8u : 4u;
                /* (the clock in: six a step, each on a block's start: 21 blocks a step, so 3 or 4 between them) */
                const double st = F[m].ext ? 21.0 * BLOCK : step;
                if (F[m].ext)
                    seq_midi_start(&s, 0);
                else
                    s.want = SEQ_WANT_PLAY;
                int ahead = 0;
                int32_t micro = 0, at = -1;
                uint32_t t0 = 0;
                for (uint32_t k = 0; k < b + 3u * round * 22u; k++) {
                    if (F[m].ext && (k % 21u) * 6u % 21u < 6u)
                        seq_midi_clock(&s);
                    if (k == b) {            /* heard now: written, as the app does */
                        at = seq_quantize(&s, 0, &ahead, &micro);
                        t0 = now;
                        s.pat.track[0].step[at].on = 1;
                        seq_lock_set_time(&s.pat, 0, (uint32_t)at, micro, 1);
                        seq_heard(&s, 0, (uint32_t)at, ahead);
                    }
                    run(&s, 1);
                }
                const uint32_t on = find(SEQ_EV_ON, 0);
                const double off = (double)on - (double)t0 - round * st;
                before += ahead != 0;
                after += ahead == 0;
                if (micro == SEQ_MICRO_MAX || micro == -SEQ_MICRO_MAX) {   /* (as far as it goes) */
                    ends++;
                    CHECK(off > -0.55 * st && off < 0.55 * st, "case %u, at its end, block %u: %.0f", m, b, off);
                } else {
                    exact++;
                    CHECK(off > -st / 150.0 - (F[m].ext ? BLOCK : 40.0) && off < st / 150.0 + (F[m].ext ? BLOCK : 40.0),
                          "swing %u speed %u clock %u, block %u: step %d micro %d, %.0f samples off", F[m].swing, F[m].speed,
                          F[m].ext, b, (int)at, (int)micro, off);
                }
            }
            CHECK(before > 20u && after > 20u, "case %u: sooner %u, later %u", m, before, after);
            CHECK(F[m].speed || F[m].swing > 62u ? exact > 60u : ends < (F[m].swing > 50u ? 30u : 20u), "case %u: %u exact, %u at the end", m, exact, ends);
        }
    }
    /* a step swung and still to come, played over just before: heard once this round */
    fresh(&s);
    s.pat.track[0].length = 4;
    s.pat.swing = 75;
    s.want = SEQ_WANT_PLAY;
    run(&s, 24);                             /* step 1's 16th at 21.5 blocks, itself at 32.3 */
    {
        int ahead;
        int32_t micro;
        CHECK(count(SEQ_EV_ON) == 1, "step 1 not yet");
        CHECK(seq_quantize(&s, 0, &ahead, &micro) == 1 && !ahead && micro < -30 && micro > -45, "step 1, sooner: %d", (int)micro);
        seq_heard(&s, 0, 1, ahead);
        run(&s, 16);
        CHECK(count(SEQ_EV_ON) == 1, "not again: %u", count(SEQ_EV_ON));
        run(&s, 90);
        CHECK(count(SEQ_EV_ON) == 6, "the others, and it the next time: %u", count(SEQ_EV_ON));
    }
    /* the skip: the next step (+ 1) not played as it comes, once (any other step comes first: none); the beats: a quarter note each 4 steps, the bar's
     * first marked, only while beats is set */
    fresh(&s);
    s.want = SEQ_WANT_PLAY;
    s.beats = 1;
    s.skip[0] = 3;                       /* (a start clears it) */
    run(&s, 1);
    CHECK(s.skip[0] == 0, "a start: no skip");
    s.skip[0] = 2;                       /* step 1, the next, set while playing */
    run(&s, 399);                        /* 18.6 steps in all */
    CHECK(count(SEQ_EV_ON) == 18 && s.skip[0] == 0, "step 1 skipped once: %u notes", count(SEQ_EV_ON));
    CHECK(find(SEQ_EV_ON, 1) == grid(2 * step), "the note after step 0's is step 2's: %u", find(SEQ_EV_ON, 1));
    CHECK(count(SEQ_EV_BEAT) == 5, "5 beats in 18.6 steps: %u", count(SEQ_EV_BEAT));
    for (uint32_t k = 0; k < 5; k++)
        CHECK(find(SEQ_EV_BEAT, k) == grid(4 * k * step), "beat %u at %u", k, find(SEQ_EV_BEAT, k));
    {
        uint32_t marked = 0;
        for (uint32_t i = 0; i < nlog; i++)
            if (log_[i].e.type == SEQ_EV_BEAT)
                marked += log_[i].e.note;
        CHECK(marked == 2, "the bars' first beats (0 and 16): %u", marked);
    }
    fresh(&s);
    s.want = SEQ_WANT_PLAY;
    run(&s, 100);
    CHECK(count(SEQ_EV_BEAT) == 0, "no beats unless asked");

    /* (0.25) a track's own swing: track 1 at 75 % on a straight pattern: its second of each pair three quarters of the
     * pair in, track 0's on the grid; its notes' end swung too; a bad swing refused */
    fresh(&s);
    for (uint32_t i = 0; i < SEQ_PAGE; i++) {
        s.pat.track[1].step[i].on = 1;
        s.pat.track[1].step[i].note[0] = 72;
    }
    s.pat.track[1].swing = 75;
    s.want = SEQ_WANT_PLAY;
    run(&s, 200);
    {
        uint32_t k0 = 0, k1 = 0;
        for (uint32_t i = 0; i < nlog; i++) {
            if (log_[i].e.type != SEQ_EV_ON)
                continue;
            if (log_[i].e.track == 0 && k0 < 8) {
                CHECK(log_[i].t == grid(k0 * step), "straight track: step %u at %u", k0, log_[i].t);
                k0++;
            } else if (log_[i].e.track == 1 && k1 < 8) {
                double at = (k1 / 2) * 2 * step + ((k1 & 1) ? 1.5 * step : 0.0);
                CHECK(log_[i].t == grid(at), "swung track: step %u at %u, not %u", k1, log_[i].t, grid(at));
                k1++;
            }
        }
        CHECK(k0 == 8 && k1 == 8, "both tracks played: %u %u", k0, k1);
        uint32_t offs = 0;                   /* track 1's first note (step 0) ends where step 1 starts, less an eighth */
        for (uint32_t i = 0; i < nlog && !offs; i++)
            if (log_[i].e.type == SEQ_EV_OFF && log_[i].e.track == 1)
                offs = log_[i].t;
        CHECK(offs == grid(1.5 * step - step / 8), "a swung track's gate: %u, not %u", offs, grid(1.5 * step - step / 8));
    }
    {
        static seq_pattern_t p;
        seq_defaults(&p);
        p.track[2].swing = 49;
        CHECK(!seq_valid(&p), "a track's swing below 50 refused");
        p.track[2].swing = 0;
        CHECK(seq_valid(&p) && seq_track_swing(&p, 2) == p.swing, "0: the pattern's swing");
    }

    /* (0.25) a count-in: a bar of beats (4, the first marked), no notes, no MIDI start; then MIDI start and the first
     * step on the next bar's first beat; quantizing waits for the count-in's last half step */
    fresh(&s);
    s.count_in = 16;
    s.want = SEQ_WANT_PLAY;
    run(&s, 1);
    {
        int ahead = 0;
        CHECK(seq_quantize(&s, 0, &ahead, 0) == -1, "counting in: nothing recorded yet");
    }
    run(&s, 320);                        /* 82176 samples: in the count-in's 15th step */
    {
        int ahead = 0;
        CHECK(seq_quantize(&s, 0, &ahead, 0) == -1, "counting in, a step before the last: nothing recorded");
    }
    run(&s, 10);                         /* 84736: early in its last step (82687..88200) */
    CHECK(count(SEQ_EV_ON) == 0 && count(SEQ_EV_START) == 0 && count(SEQ_EV_BEAT) == 4, "a count-in: 4 beats only (%u)",
          count(SEQ_EV_BEAT));
    {
        int ahead = 0;
        CHECK(seq_quantize(&s, 0, &ahead, 0) == -1, "early in the count-in's last step: nothing");
        run(&s, 6);                      /* 86272: late in it */
        CHECK(seq_quantize(&s, 0, &ahead, 0) == 0 && ahead, "late in the count-in's last step: the first step, ahead");
    }
    run(&s, 24);
    CHECK(find(SEQ_EV_START, 0) == grid(16 * step) && find(SEQ_EV_ON, 0) == grid(16 * step) &&
          find(SEQ_EV_BEAT, 3) == grid(12 * step), "the first step after a bar: %u", find(SEQ_EV_ON, 0));
    CHECK(s.count_in == 0, "the count-in over");

    if (fails) {
        printf("%d failures\n", fails);
        return 1;
    }
    /* (0.34) the arp: S1's chord step (C E G, 4 steps long) held for its length, UP over two octaves at a 16th: a note
     * on each step, on the step grid, C E G C5, each half a step long (GATE 50), none after the step lets go */
    {
        static const uint8_t up[4] = {60, 64, 67, 72};
        fresh(&s);
        for (uint32_t i = 0; i < SEQ_PAGE; i++)
            s.pat.track[0].step[i].on = 0;
        seq_step_t *c = &s.pat.track[0].step[0];
        c->on = 1, c->n = 3, c->note[0] = 60, c->note[1] = 64, c->note[2] = 67, c->len = 4;
        s.arp[0].mode = SEQ_ARP_UP, s.arp[0].rate = 6, s.arp[0].octaves = 2, s.arp[0].gate = 50;
        s.want = SEQ_WANT_PLAY;
        run(&s, 100);                    /* 4.6 steps */
        CHECK(count(SEQ_EV_ON) == 4, "arp: 4 notes over the chord's 4 steps, got %u", count(SEQ_EV_ON));
        for (uint32_t k = 0; k < 4; k++) {
            uint32_t at = find(SEQ_EV_ON, k), i;
            for (i = 0; i < nlog && !(log_[i].e.type == SEQ_EV_ON && log_[i].t == at); i++) {}
            CHECK(at == grid(k * step), "arp note %u at %u, not %u", k, at, grid(k * step));
            CHECK(i < nlog && log_[i].e.note == up[k] && log_[i].e.track == 0, "arp note %u: %u", k, log_[i].e.note);
            CHECK(find(SEQ_EV_OFF, k) == grid(k * step + step / 2), "arp gate %u ends at %u", k, find(SEQ_EV_OFF, k));
        }
        CHECK(s.arp[0].played == 4 && s.hits[0] == 4, "arp: played %u, hits %u", s.arp[0].played, s.hits[0]);
    }
    /* DOWN at a 32nd (3 ticks): G E C G E C ..., two a step; UP-DOWN: C E G E C E ... */
    {
        static const uint8_t want_down[6] = {67, 64, 60, 67, 64, 60}, want_ud[6] = {60, 64, 67, 64, 60, 64};
        for (uint32_t m = 0; m < 2; m++) {
            fresh(&s);
            for (uint32_t i = 0; i < SEQ_PAGE; i++)
                s.pat.track[0].step[i].on = 0;
            seq_step_t *c = &s.pat.track[0].step[0];
            c->on = 1, c->n = 3, c->note[0] = 60, c->note[1] = 64, c->note[2] = 67, c->len = 8;
            s.arp[0].mode = m ? SEQ_ARP_UPDOWN : SEQ_ARP_DOWN, s.arp[0].rate = 3, s.arp[0].octaves = 1;
            s.arp[0].gate = 50;
            s.want = SEQ_WANT_PLAY;
            run(&s, 70);                 /* 3.25 steps: 7 notes */
            uint32_t k = 0;
            for (uint32_t i = 0; i < nlog && k < 6; i++)
                if (log_[i].e.type == SEQ_EV_ON) {
                    CHECK(log_[i].t == grid(k * step / 2), "arp %s note %u at %u", m ? "up-down" : "down", k, log_[i].t);
                    CHECK(log_[i].e.note == (m ? want_ud : want_down)[k], "arp %s note %u: %u", m ? "up-down" : "down",
                          k, log_[i].e.note);
                    k++;
                }
            CHECK(k == 6, "arp %s: 6 notes", m ? "up-down" : "down");
        }
    }
    /* stopped: the keys' notes (seq_arp_note) on its own ticks from the first, a 16th apart at the song's tempo; let go,
     * nothing more; a let-go of a note it does not hold is not its */
    fresh(&s);
    for (uint32_t i = 0; i < SEQ_PAGE; i++)
        s.pat.track[0].step[i].on = 0;
    s.arp[1].mode = SEQ_ARP_UP, s.arp[1].rate = 6, s.arp[1].octaves = 1, s.arp[1].gate = 50;
    CHECK(seq_arp_note(&s, 1, 64, 90) == 1 && seq_arp_note(&s, 1, 60, 80) == 1, "arp: the keys' notes taken");
    CHECK(seq_arp_note(&s, 2, 60, 80) == 0, "no arp on S3: its note not taken");
    run(&s, 60);                         /* 2.8 steps: C at 0, E, C */
    CHECK(count(SEQ_EV_ON) == 3, "arp stopped: 3 notes, got %u", count(SEQ_EV_ON));
    CHECK(find(SEQ_EV_ON, 0) == 0 && find(SEQ_EV_ON, 1) == grid(step) && find(SEQ_EV_ON, 2) == grid(2 * step),
          "arp stopped: on its own ticks (%u %u %u)", find(SEQ_EV_ON, 0), find(SEQ_EV_ON, 1), find(SEQ_EV_ON, 2));
    CHECK(log_[0].e.note == 60 && log_[0].e.vel == 80 && log_[0].e.track == 1, "arp stopped: C first, its velocity");
    CHECK(seq_arp_note(&s, 1, 62, 0) == 0, "arp: a let-go of a note not held is not its");
    seq_arp_note(&s, 1, 60, 0);
    seq_arp_note(&s, 1, 64, 0);
    {
        const uint32_t before = count(SEQ_EV_ON);
        run(&s, 60);
        CHECK(count(SEQ_EV_ON) == before && s.nsounding == 0, "arp: let go, nothing more, nothing sounding");
    }
    /* HOLD: the notes kept once the keys are let go; the next key starts anew; CHORD: all its notes at once */
    s.arp[1].hold = 1;
    seq_arp_note(&s, 1, 60, 100);
    seq_arp_note(&s, 1, 67, 100);
    seq_arp_note(&s, 1, 60, 0);
    seq_arp_note(&s, 1, 67, 0);
    CHECK(s.arp[1].n == 2 && s.arp[1].latched, "arp HOLD: kept (%u)", s.arp[1].n);
    seq_arp_note(&s, 1, 72, 100);
    CHECK(s.arp[1].n == 1 && s.arp[1].note[0] == 72 && !s.arp[1].latched, "arp HOLD: the next key anew");
    s.arp[1].mode = SEQ_ARP_CHORD;
    seq_arp_note(&s, 1, 76, 100);
    nlog = 0;
    run(&s, 30);
    CHECK(count(SEQ_EV_ON) >= 2 && find(SEQ_EV_ON, 0) == find(SEQ_EV_ON, 1), "arp CHORD: its notes at once");
    /* turned off: its notes end at once, nothing more; HOLD off lets the kept notes go */
    s.arp[1].mode = SEQ_ARP_OFF;
    nlog = 0;
    run(&s, 30);
    CHECK(count(SEQ_EV_ON) == 0 && s.nsounding == 0 && s.arp[1].n == 0, "arp off: silent, nothing held");
    /* on the clock in: a note every 6 clocks */
    fresh(&s);
    for (uint32_t i = 0; i < SEQ_PAGE; i++)
        s.pat.track[0].step[i].on = 0;
    s.arp[0].mode = SEQ_ARP_UP, s.arp[0].rate = 6, s.arp[0].octaves = 1, s.arp[0].gate = 50;
    seq_arp_note(&s, 0, 60, 100);
    seq_arp_note(&s, 0, 64, 100);
    run(&s, 1);
    seq_midi_start(&s, 0);
    nlog = 0;
    for (uint32_t c = 0; c < 24; c++) {  /* a quarter note's clocks, one a block */
        seq_midi_clock(&s);
        run(&s, 1);
    }
    CHECK(count(SEQ_EV_ON) == 4, "arp on the clock in: 4 notes in 24 clocks, got %u", count(SEQ_EV_ON));

    /* (1.0) the tempo of a clock in is the nearest one: a computer's clock measures ~0.05 % slow (the FM-1's own runs
     * that much fast), and each clock is seen at a block's start: right within 30 beats (from 120), and it stays */
    for (uint32_t bpm = 60; bpm <= 180; bpm++) {
        const double tick = 44100.0 * 1.0005 * 60 / 24 / bpm;
        double next = 0;
        uint32_t wrong = 0;
        seq_event_t ev[SEQ_EVENTS];
        fresh(&s);
        seq_midi_start(&s, 0);
        for (uint32_t t = 0; t < 44100u * 40u; t += BLOCK) {
            for (; next < t + BLOCK; next += tick)
                seq_midi_clock(&s);
            seq_block(&s, BLOCK, ev, SEQ_EVENTS);
            if (t > 44100u * 60u * 30u / bpm && seq_bpm(&s) != bpm)
                wrong = seq_bpm(&s);
        }
        CHECK(!wrong, "a clock in of %u BPM shown as %u", bpm, wrong);
    }

    /* (0.35) locks: set, read, kept sorted, a step's cleared, a track's cleared; the pool full */
    {
        static seq_pattern_t p;
        uint8_t val[SEQ_LK_PARAMS];
        seq_defaults(&p);
        CHECK(seq_lock_set(&p, 3, 10, SEQ_LK_OSC2, 40) == 0 && seq_lock_set(&p, 0, 1, SEQ_LK_VOL, 90) == 0 &&
              seq_lock_set(&p, 3, 10, SEQ_LK_OSC0, 5) == 0 && seq_lock_set(&p, 3, 10, SEQ_LK_OSC2, 41) == 0,
              "locks set");
        CHECK(p.nlocks == 3 && seq_locks_valid(&p), "locks kept sorted, one each: %u", p.nlocks);
        CHECK(seq_lock_get(&p, 3, 10, SEQ_LK_OSC2) == 41 && seq_lock_get(&p, 3, 11, SEQ_LK_OSC2) == -1, "lock read");
        CHECK(seq_lock_mask(&p, 3, 10, val) == (1u << SEQ_LK_OSC0 | 1u << SEQ_LK_OSC2) && val[SEQ_LK_OSC0] == 5,
              "a step's locks");
        seq_lock_set(&p, 3, 10, SEQ_LK_OSC0, -1);
        CHECK(seq_lock_mask(&p, 3, 10, 0) == 1u << SEQ_LK_OSC2, "a lock removed");
        {                                    /* (0.51) a step's sound: its id and engine, a knob's lock beside it */
            uint32_t e = 0;
            CHECK(seq_lock_set_sound(&p, 3, 10, 21, 66) == 0 && seq_lock_sound(&p, 3, 10, &e) == 66 && e == 21 &&
                  seq_lock_mask(&p, 3, 10, 0) == (1u << SEQ_LK_OSC2 | 1u << SEQ_LK_SOUND) && seq_locks_valid(&p),
                  "a step's sound");
            CHECK(seq_lock_set_sound(&p, 3, 10, 21, 101) == -1 && seq_lock_sound(&p, 3, 11, 0) == -1, "a sound out of range");
            seq_lock_set_sound(&p, 3, 10, 0, -1);
            CHECK(seq_lock_sound(&p, 3, 10, 0) == -1 && seq_lock_mask(&p, 3, 10, 0) == 1u << SEQ_LK_OSC2, "a sound removed");
        }
        {                                    /* (0.53) bank 1: past the first 16, a run of its own, its key's top bits */
            CHECK(seq_lock_set(&p, 3, 10, SEQ_LK_MIX_RES, 77) == 0 && seq_lock_set(&p, 3, 10, SEQ_LK_RESONANCE, 9) == 0 &&
                  seq_lock_set(&p, 7, 63, SEQ_LK_PAN, 100) == 0 && seq_locks_valid(&p), "bank 1's locks set");
            CHECK(seq_lock_mask(&p, 3, 10, val) == (1u << SEQ_LK_OSC2 | 1u << SEQ_LK_RESONANCE | 1u << SEQ_LK_MIX_RES) &&
                  val[SEQ_LK_MIX_RES] == 77 && val[SEQ_LK_RESONANCE] == 9 && seq_lock_get(&p, 7, 63, SEQ_LK_PAN) == 100,
                  "a step's locks in both banks");
            CHECK(SEQ_LOCK_PARAM(SEQ_LOCK_KEY(5, 33, SEQ_LK_MIX_FLT)) == SEQ_LK_MIX_FLT &&
                  SEQ_LOCK_TRACK(SEQ_LOCK_KEY(5, 33, SEQ_LK_MIX_FLT)) == 5 &&
                  SEQ_LOCK_KEY(5, 33, SEQ_LK_CUTOFF) == (5u << 10 | 33u << 4 | 15u), "the key's bank on top, bank 0 as before");
            CHECK((SEQ_LOCK_KEY(0, 0, SEQ_LK_PAN) >> 10) >= SEQ_TRACKS, "bank 1 read by 0.52 as past the eighth track");
            seq_lock_set(&p, 7, 63, SEQ_LK_PAN, -1);
            p.lock[p.nlocks - 1u].key |= 7u << 13;   /* (a parameter past them all: refused) */
            CHECK(!seq_locks_valid(&p), "a parameter past the last refused");
            p.lock[p.nlocks - 1u].key &= (uint16_t)~(6u << 13);
            CHECK(seq_locks_valid(&p), "and put back");
        }
        seq_lock_set(&p, 3, 20, SEQ_LK_SEND, 0);
        seq_lock_clear(&p, 3, 10);
        CHECK(seq_lock_get(&p, 3, 10, SEQ_LK_OSC2) == -1 && seq_lock_get(&p, 3, 10, SEQ_LK_MIX_RES) == -1 &&
              seq_lock_get(&p, 3, 20, SEQ_LK_SEND) == 0, "a step's cleared, both banks");
        seq_lock_set(&p, 3, 63, SEQ_LK_ENV_AMT, 60);
        seq_lock_clear(&p, 3, -1);
        CHECK(p.nlocks == 1 && seq_lock_get(&p, 0, 1, SEQ_LK_VOL) == 90, "a track's cleared");
        uint32_t n = 0;
        for (uint32_t t = 0; t < SEQ_TRACKS; t++)
            for (uint32_t st = 0; st < SEQ_STEPS; st++)
                n += seq_lock_set(&p, t, st, SEQ_LK_OSC1, 50) == 0;
        CHECK(n == SEQ_LOCKS - 1u && p.nlocks == SEQ_LOCKS && seq_lock_set(&p, 7, 63, SEQ_LK_SEND, 1) == -1,
              "the pool full at %u", SEQ_LOCKS);
        p.nlocks = 600;
        CHECK(!seq_locks_valid(&p), "a pool past its size refused");
    }
    /* a step's locks reach the render before its notes (at its time); a step off with locks: its locks alone; a step
     * playing without any: a lock event all the same (the track's knobs again) */
    fresh(&s);
    for (uint32_t i = 0; i < SEQ_PAGE; i++)
        s.pat.track[0].step[i].on = 0;
    s.pat.track[0].step[0].on = 1;
    s.pat.track[0].step[2].on = 1;
    seq_lock_set(&s.pat, 0, 0, SEQ_LK_OSC0, 20);
    seq_lock_set(&s.pat, 0, 1, SEQ_LK_OSC0, 80);   /* (step 1 off: a lock without a note) */
    s.want = SEQ_WANT_PLAY;
    run(&s, 70);                         /* 3.25 steps */
    CHECK(count(SEQ_EV_LOCK) == 3 && count(SEQ_EV_ON) == 2, "locks: 3 lock events (%u), 2 notes (%u)",
          count(SEQ_EV_LOCK), count(SEQ_EV_ON));
    for (uint32_t k = 0; k < 3; k++)
        CHECK(find(SEQ_EV_LOCK, k) == grid(k * step), "lock event %u at %u", k, find(SEQ_EV_LOCK, k));
    {
        uint32_t i = 0;
        while (i < nlog && log_[i].e.type != SEQ_EV_LOCK)
            i++;
        CHECK(i + 1u < nlog && log_[i + 1u].e.type == SEQ_EV_ON && log_[i].t == log_[i + 1u].t && log_[i].e.note == 0,
              "a step's locks before its notes");
    }

    /* (0.62) a lock event says whether its step plays a note (vel 1) or not (0) */
    {
        uint32_t on = 0, off = 0;
        for (uint32_t i = 0; i < nlog; i++)
            if (log_[i].e.type == SEQ_EV_LOCK)
                *(log_[i].e.vel ? &on : &off) += 1u;
        CHECK(on == 2 && off == 1, "lock events: %u with a note, %u without", on, off);
    }

    /* (0.62) a step's condition: 1:2 on the first of every two rounds; 3:4 the third of four; 1ST, NOT 1ST; a step
     * that does not play leaves its locks too */
    {
        static const struct { uint8_t cond; const char *text; uint8_t plays[8]; } C[] = {
            {SEQ_COND_RATIO, "1:2", {1, 0, 1, 0, 1, 0, 1, 0}},
            {SEQ_COND_RATIO + 7u, "3:4", {0, 0, 1, 0, 0, 0, 1, 0}},
            {SEQ_COND_FIRST, "1ST", {1, 0, 0, 0, 0, 0, 0, 0}},
            {SEQ_COND_NOT_FIRST, "NOT 1ST", {0, 1, 1, 1, 1, 1, 1, 1}},
        };
        for (uint32_t c = 0; c < sizeof C / sizeof C[0]; c++) {
            char t[12];
            seq_cond_text(C[c].cond, t);
            CHECK(!strcmp(t, C[c].text), "condition %u says %s", C[c].cond, t);
            fresh(&s);
            for (uint32_t i = 0; i < SEQ_PAGE; i++)
                s.pat.track[0].step[i].on = 0;
            s.pat.track[0].step[0].on = 1;
            s.pat.track[0].length = 2;       /* (a round: two steps) */
            seq_lock_set(&s.pat, 0, 0, SEQ_LK_COND, C[c].cond);
            seq_lock_set(&s.pat, 0, 0, SEQ_LK_OSC0, 30);
            s.want = SEQ_WANT_PLAY;
            run(&s, 340);                    /* (just short of) 16 steps: 8 rounds */
            uint32_t ons = 0;
            for (uint32_t r = 0; r < 8; r++) {
                const uint32_t at = grid(2u * r * step);
                int heard = 0, locked = 0;
                for (uint32_t i = 0; i < nlog; i++) {
                    heard |= log_[i].t == at && log_[i].e.type == SEQ_EV_ON;
                    locked |= log_[i].t == at && log_[i].e.type == SEQ_EV_LOCK;
                }
                CHECK(heard == C[c].plays[r] && locked == heard, "%s: round %u heard %d (its locks %d)", C[c].text, r,
                      heard, locked);
                ons += (uint32_t)heard;
            }
            CHECK(ons == count(SEQ_EV_ON), "%s: no other notes", C[c].text);
        }
        char t[12];
        seq_cond_text(10, t);
        CHECK(!strcmp(t, "50%"), "50%%: %s", t);
        seq_cond_text(0, t);
        CHECK(!strcmp(t, "ALWAYS"), "ALWAYS: %s", t);
        /* 50 %: about half of 400 */
        fresh(&s);
        uint32_t pass = 0;
        for (uint32_t i = 0; i < 400; i++)
            pass += (uint32_t)seq_cond_pass(&s, 0, 10);
        CHECK(pass > 160 && pass < 240, "50%%: %u of 400", pass);
        for (uint32_t i = 0; i < 100; i++)
            CHECK(seq_cond_pass(&s, 0, 0), "none: always");
    }

    /* (0.62) a track's SPEED: an 8th, a step every two 16ths (its notes twice as long); the pattern's end as long as
     * its slowest track's */
    fresh(&s);
    s.pat.speed = 1u << 2u * 0u;         /* (track 0 an 8th) */
    s.pat.track[0].length = 16;
    s.pat.track[1].length = 16;
    s.pat.track[1].step[0].on = 1;
    CHECK(seq_track_div(&s.pat, 0) == 2u && seq_track_div(&s.pat, 1) == 1u, "the tracks' steps: 2, 1");
    s.want = SEQ_WANT_PLAY;
    run(&s, 85);                         /* (just short of) 4 16ths */
    {
        uint32_t t0 = 0, t1 = 0;
        for (uint32_t i = 0; i < nlog; i++)
            if (log_[i].e.type == SEQ_EV_ON)
                *(log_[i].e.track ? &t1 : &t0) += 1u;
        CHECK(t0 == 2 && t1 == 1, "an 8th: 2 notes in four 16ths (%u), the other track's 1 (%u)", t0, t1);
        CHECK(find(SEQ_EV_ON, 1) == grid(2.0 * step) || find(SEQ_EV_ON, 2) == grid(2.0 * step), "the second an 8th on");
    }
    s.pat.speed = 3u;                    /* (a half note) */
    CHECK(seq_track_div(&s.pat, 0) == 8u, "a half note: 8 16ths");

    /* (0.62) a lock on every step: the pattern's, its key after every step's, a sound's too; a step's condition or
     * slide never on every step; cleared alone */
    {
        static seq_pattern_t p;
        memset(&p, 0, sizeof p);
        CHECK(seq_lock_set(&p, 2, 5, SEQ_LK_OSC0, 10) == 0 && seq_lock_set(&p, 2, SEQ_STEP_ALL, SEQ_LK_OSC0, 70) == 0 &&
              seq_lock_set(&p, 2, SEQ_STEP_ALL, SEQ_LK_VEL, 40) == 0, "set on every step");
        CHECK(seq_lock_set(&p, 2, SEQ_STEP_ALL, SEQ_LK_COND, 3) == -1 && seq_lock_set(&p, 2, SEQ_STEP_ALL, SEQ_LK_SLIDE, 3)
              == -1, "no condition, no slide on every step");
        CHECK(seq_lock_get(&p, 2, SEQ_STEP_ALL, SEQ_LK_OSC0) == 70 && seq_lock_get(&p, 2, 5, SEQ_LK_OSC0) == 10 &&
              seq_lock_get(&p, 2, 0, SEQ_LK_OSC0) == -1, "every step's apart from the steps'");
        CHECK(seq_lock_set_sound(&p, 2, SEQ_STEP_ALL, 7, 3) == 0, "a sound on every step");
        uint32_t e = 0;
        CHECK(seq_lock_sound(&p, 2, SEQ_STEP_ALL, &e) == 3 && e == 7, "its sound");
        uint8_t v[SEQ_LK_PARAMS];
        const uint32_t m = seq_lock_mask_all(&p, 2, v);
        CHECK(m == (1u << SEQ_LK_OSC0 | 1u << SEQ_LK_VEL | 1u << SEQ_LK_SOUND) && v[SEQ_LK_OSC0] == 70 &&
              v[SEQ_LK_VEL] == 40, "every step's mask %x", m);
        CHECK(seq_lock_mask(&p, 2, 0, 0) == 0 && seq_lock_mask_all(&p, 1, 0) == 0, "not a step's, not another track's");
        CHECK(seq_locks_valid(&p), "valid");
        CHECK(SEQ_LOCK_PARAM(p.lock[p.nlocks - 1u].key) >= SEQ_LK_ALL, "after every step's");
        seq_lock_clear(&p, 2, -1);
        CHECK(p.nlocks == 3 && seq_lock_mask_all(&p, 2, 0) != 0, "the track's steps' cleared, every step's kept");
        seq_lock_clear_all(&p, 2);
        CHECK(p.nlocks == 0, "every step's cleared");
        seq_lock_set(&p, 2, 9, SEQ_LK_SLIDE, SEQ_SLIDE_MAX);
        seq_lock_set(&p, 2, 9, SEQ_LK_COND, SEQ_COND_MAX);
        CHECK(seq_locks_valid(&p) && seq_lock_get(&p, 2, 9, SEQ_LK_SLIDE) == (int)SEQ_SLIDE_MAX, "a step's slide");
    }

    /* (0.63) a long step of a slow track at a slow tempo, 64 steps at 1/2 and 30 BPM: its length, 512 16ths of
     * 5644800, past what 32 bits hold: the note ends after it began (it never ended until 0.63), as late as they hold */
    fresh(&s);
    s.bpm = 30;
    s.pat.speed = 3u;
    for (uint32_t i = 1; i < SEQ_PAGE; i++)
        s.pat.track[0].step[i].on = 0;
    s.pat.track[0].length = 64;
    s.pat.track[0].step[0].len = 64;
    s.want = SEQ_WANT_PLAY;
    run(&s, 29500);                      /* 171 s */
    CHECK(count(SEQ_EV_ON) == 1 && count(SEQ_EV_OFF) == 1, "a long slow note: on %u, off %u", count(SEQ_EV_ON),
          count(SEQ_EV_OFF));
    CHECK(find(SEQ_EV_OFF, 0) != ~0u && find(SEQ_EV_OFF, 0) > find(SEQ_EV_ON, 0) + 100u * 44100u,
          "its end long after its start: %u", find(SEQ_EV_OFF, 0));

    /* (0.63) the swing's pairs by the pattern's own steps: after a pattern of an odd length the next one's first
     * step on its time, its second late (the other way round until 0.63, in every pattern after it) */
    {
        static seq_pattern_t next;
        seq_defaults(&next);
        next.swing = 75;
        next.track[0].length = 4;
        for (uint32_t i = 0; i < 4; i++) {
            next.track[0].step[i].on = 1;
            next.track[0].step[i].note[0] = 70;
        }
        fresh(&s);
        s.pat.swing = 75;
        s.pat.track[0].length = 3;
        s.next = 3;
        s.next_src = &next;
        s.next_ready = 1;
        s.saved = s.edits;
        s.want = SEQ_WANT_PLAY;
        run(&s, 160);                    /* 40960 samples: 7.4 steps */
        CHECK(s.pattern == 3, "the next pattern in: %u", s.pattern);
        CHECK(find(SEQ_EV_ON, 2) == grid(2.0 * step), "the odd pattern's third step at %u", find(SEQ_EV_ON, 2));
        CHECK(find(SEQ_EV_ON, 3) == grid(3.0 * step), "the next pattern's first step on its time: %u, not %u",
              find(SEQ_EV_ON, 3), grid(3.0 * step));
        CHECK(find(SEQ_EV_ON, 4) == grid(4.5 * step), "its second swung: %u, not %u", find(SEQ_EV_ON, 4), grid(4.5 * step));
        CHECK(find(SEQ_EV_ON, 5) == grid(5.0 * step), "its third on its time: %u", find(SEQ_EV_ON, 5));
    }

    /* (0.63) a queued pattern with a tempo of its own: its first step's note as long as its own tempo's step (the
     * tempo before it until 0.63) */
    {
        static seq_pattern_t next;
        seq_defaults(&next);
        next.flags |= SEQ_PAT_TEMPO;
        next.bpm = 60;
        next.track[0].length = 4;
        for (uint32_t i = 0; i < 4; i++) {
            next.track[0].step[i].on = 1;
            next.track[0].step[i].note[0] = 70;
        }
        fresh(&s);
        s.pat.track[0].length = 4;
        s.next = 3;
        s.next_src = &next;
        s.next_ready = 1;
        s.saved = s.edits;
        s.want = SEQ_WANT_PLAY;
        run(&s, 160);                    /* 40960 samples: four steps at 120, then 1.7 at 60 */
        const uint32_t on = find(SEQ_EV_ON, 4), off = find(SEQ_EV_OFF, 4), want = grid(4.0 * step + 2.0 * step * 7.0 / 8.0);
        CHECK(s.pattern == 3 && seq_bpm(&s) == 60, "the next pattern and its tempo in: %u, %u", s.pattern, seq_bpm(&s));
        CHECK(on == grid(4.0 * step), "its first step at %u", on);
        CHECK(off != ~0u && off + 48u >= want && off <= want + 48u, "its first note's end at %u, not %u", off, want);
    }

    /* (0.77) a track pasted from another pattern: its steps, length, swing, speed and locks (its ALL locks too) in
     * the other track's place, that track's own gone, the other tracks' untouched; and a track doubled */
    {
        static seq_pattern_t a, b;
        seq_defaults(&a);
        seq_defaults(&b);
        a.track[1].length = 12;
        a.track[1].swing = 60;
        a.track[1].step[3].on = 1;
        a.track[1].step[3].note[0] = 64;
        a.speed = 2u << 2;
        seq_lock_set(&a, 1, 3, SEQ_LK_OSC1, 40);
        seq_lock_set(&a, 1, 5, SEQ_LK_CUTOFF, 70);   /* (bank 0 and bank 1) */
        seq_lock_set(&a, 1, SEQ_STEP_ALL, SEQ_LK_PAN, 20);
        seq_lock_set_sound(&a, 1, 7, 9, 4);
        seq_lock_set(&a, 0, 2, SEQ_LK_OSC0, 11);     /* (another track's: not taken) */
        seq_lock_set(&b, 2, 1, SEQ_LK_OSC2, 90);     /* (the track pasted over: its own gone) */
        seq_lock_set(&b, 2, SEQ_STEP_ALL, SEQ_LK_VOL, 30);
        seq_lock_set(&b, 0, 4, SEQ_LK_OSC0, 55);     /* (the others' stay) */
        seq_lock_set(&b, 3, 4, SEQ_LK_RESONANCE, 66);
        b.track[2].fx[0] = 9;                        /* (the pattern's effect, kept in the track: stays) */
        CHECK(seq_track_put(&b, 2, &a, 1) == 0, "a track pasted");
        uint32_t e = 0;
        CHECK(b.track[2].length == 12 && b.track[2].swing == 60 && b.track[2].step[3].on && b.track[2].step[3].note[0] == 64 &&
              (b.speed >> 4 & 3u) == 2u && b.track[2].fx[0] == 9, "its steps, length, swing, speed; the effect's byte kept");
        CHECK(seq_lock_get(&b, 2, 3, SEQ_LK_OSC1) == 40 && seq_lock_get(&b, 2, 5, SEQ_LK_CUTOFF) == 70 &&
              seq_lock_get(&b, 2, SEQ_STEP_ALL, SEQ_LK_PAN) == 20 && seq_lock_sound(&b, 2, 7, &e) == 4 && e == 9,
              "its locks, ALL and the sound's");
        CHECK(seq_lock_get(&b, 2, 1, SEQ_LK_OSC2) == -1 && seq_lock_get(&b, 2, SEQ_STEP_ALL, SEQ_LK_VOL) == -1 &&
              seq_lock_get(&b, 2, 2, SEQ_LK_OSC0) == -1, "the track's own gone, the source's other track not taken");
        CHECK(seq_lock_get(&b, 0, 4, SEQ_LK_OSC0) == 55 && seq_lock_get(&b, 3, 4, SEQ_LK_RESONANCE) == 66 &&
              b.nlocks == 6 && seq_locks_valid(&b), "the other tracks' kept, %u locks, sorted", b.nlocks);
        CHECK(seq_track_put(&b, 2, &b, 2) == -1, "not from itself");
        b.nlocks = 0;
        for (uint32_t i = 0; i < SEQ_LOCKS - 2u; i++)
            seq_lock_set(&b, 5, i % 64u, i / 64u, 1);
        const uint32_t before = b.nlocks;
        CHECK(seq_track_put(&b, 2, &a, 1) == -1 && b.nlocks == before && b.track[2].step[3].on,
              "no room: refused, nothing changed (%u)", b.nlocks);
        /* doubled: 12 -> 24, steps 0..11 again at 12..23 with their locks, over the locks past the length; ALL as
         * it was; 33 or more: refused */
        seq_lock_set(&a, 1, 14, SEQ_LK_OSC0, 77);    /* (past the length: written over) */
        seq_lock_set(&a, 1, 30, SEQ_LK_OSC0, 88);    /* (past twice the length: kept) */
        CHECK(seq_track_double(&a, 1) == 0 && a.track[1].length == 24, "doubled to %u", a.track[1].length);
        CHECK(a.track[1].step[15].on && a.track[1].step[15].note[0] == 64 && seq_lock_get(&a, 1, 15, SEQ_LK_OSC1) == 40 &&
              seq_lock_get(&a, 1, 17, SEQ_LK_CUTOFF) == 70 && seq_lock_sound(&a, 1, 19, &e) == 4 && e == 9 &&
              seq_lock_get(&a, 1, 3, SEQ_LK_OSC1) == 40, "the steps and their locks again, a length later");
        CHECK(seq_lock_get(&a, 1, 14, SEQ_LK_OSC0) == -1 && seq_lock_get(&a, 1, 30, SEQ_LK_OSC0) == 88 &&
              seq_lock_get(&a, 1, SEQ_STEP_ALL, SEQ_LK_PAN) == 20 && seq_lock_get(&a, 0, 2, SEQ_LK_OSC0) == 11 &&
              seq_locks_valid(&a), "written over past the length, kept past twice it, ALL and the others' as they were");
        CHECK(seq_track_double(&a, 1) == 0 && a.track[1].length == 48 && seq_track_double(&a, 1) == -1 &&
              a.track[1].length == 48 && seq_lock_get(&a, 1, 39, SEQ_LK_OSC1) == 40 && seq_locks_valid(&a),
              "48, then no more");
    }
    {   /* (1.6.1) many locks, some banks growing before others shrink: never past the array on the way there (until
         * 1.6.0 over the sidechain and the sequencer's own fields) */
        static struct { seq_pattern_t p; uint8_t after[2048]; } g;
        static seq_pattern_t a, was;
        for (uint32_t twice = 0; twice < 2u; twice++) {
            seq_pattern_t *const p = &g.p;
            const uint32_t len = twice ? 32u : 64u;
            seq_defaults(p);
            seq_defaults(&a);
            memset(g.after, 0xA5, sizeof g.after);
            for (uint32_t t = 1; t < 4u; t++)
                for (uint32_t i = 0; i < 64u; i++) {
                    seq_lock_set(p, t, i, SEQ_LK_OSC0, 10);
                    seq_lock_set(p, t, i, SEQ_LK_OSC1, 20);
                }
            for (uint32_t i = 0; i < 64u; i++) {     /* S1: all in bank 1 (doubled: past its length), then in bank 0 */
                if (!twice || i >= 32u) {
                    seq_lock_set(p, 0, i, SEQ_LK_RESONANCE, 30);
                    seq_lock_set(p, 0, i, SEQ_LK_PAN, 40);
                } else {
                    seq_lock_set(p, 0, i, SEQ_LK_OSC0, 50);
                    seq_lock_set(p, 0, i, SEQ_LK_OSC1, 60);
                }
                seq_lock_set(&a, 0, i, SEQ_LK_OSC0, 50);
                seq_lock_set(&a, 0, i, SEQ_LK_OSC1, 60);
            }
            p->track[0].length = (uint8_t)len;
            memcpy(&was, p, sizeof was);
            CHECK(p->nlocks == SEQ_LOCKS, "full: %u", p->nlocks);
            CHECK((twice ? seq_track_double(p, 0) : seq_track_put(p, 0, &a, 0)) == 0 && p->nlocks == SEQ_LOCKS &&
                  seq_locks_valid(p), "%s: %u locks, in order", twice ? "doubled" : "pasted", p->nlocks);
            uint32_t bad = 0;
            for (uint32_t i = 0; i < 64u; i++)
                bad += seq_lock_get(p, 0, i, SEQ_LK_OSC0) != 50 || seq_lock_get(p, 0, i, SEQ_LK_OSC1) != 60 ||
                       seq_lock_get(p, 0, i, SEQ_LK_PAN) != -1 || seq_lock_get(p, 3, i, SEQ_LK_OSC1) != 20;
            for (uint32_t i = 0; i < sizeof g.after; i++)
                bad += g.after[i] != 0xA5;
            CHECK(!bad && !memcmp(p->sc, was.sc, sizeof was.sc), "every lock, nothing past them touched (%u)", bad);
        }
    }
    {   /* (1.6.1) a pattern replaced while playing: its slower tracks on the pattern's own 16ths, whenever it came */
        static seq_t s;
        static seq_pattern_t p;
        seq_event_t ev[128];
        for (uint32_t when = 2; when < 4u; when++) {
            uint32_t t = 0, odd = 0, ons = 0;
            int put = 0;
            seq_init(&s);
            seq_defaults(&p);
            p.speed = 1u;                    /* S1 at 1/8 */
            for (uint32_t i = 0; i < 16u; i++) {
                p.track[0].step[i].on = 1;
                p.track[0].step[i].n = 1;
            }
            s.want = SEQ_WANT_PLAY;
            for (uint32_t k = 0; k < 400u; k++, t += 256u) {
                if (!put && t >= 5513u * when + 500u) {
                    seq_replace(&s, &p);
                    put = 1;
                }
                const uint32_t n = seq_block(&s, 256u, ev, 128u);
                for (uint32_t i = 0; i < n; i++)
                    if (ev[i].type == SEQ_EV_ON && put) {
                        ons++;
                        odd += ((t + ev[i].at + 100u) * 2u / 11025u) & 1u;
                    }
            }
            CHECK(ons > 4u && !odd, "replaced in 16th %u: %u notes, %u on an odd 16th", when, ons, odd);
        }
        /* back to 1/16: no phase left over (MICRO's early steps were passed by) */
        seq_defaults(&p);
        s.sub[0] = 1;
        seq_replace(&s, &p);
        CHECK(!s.sub[0], "1/16 again: phase %u", s.sub[0]);
    }
    {   /* (1.6.1) the arp's HOLD: turned off with a key still down, the notes let go before go; nine keys and more:
         * the next key after they were let go starts anew */
        static seq_t s;
        seq_event_t ev[128];
        seq_init(&s);
        s.arp[0].mode = SEQ_ARP_UP;
        s.arp[0].rate = 2;
        s.arp[0].octaves = 1;
        s.arp[0].gate = 50;
        s.arp[0].hold = 1;
        seq_block(&s, 256u, ev, 128u);
        for (uint32_t k = 0; k < 3u; k++)
            seq_arp_note(&s, 0, (uint8_t)(60u + k), 100);
        seq_arp_note(&s, 0, 61, 0);
        seq_block(&s, 256u, ev, 128u);
        CHECK(s.arp[0].n == 3u && !s.arp[0].latched, "one let go of three: %u kept", s.arp[0].n);
        s.arp[0].hold = 0;
        seq_block(&s, 256u, ev, 128u);
        CHECK(s.arp[0].n == 2u, "HOLD off: the two keys down, %u", s.arp[0].n);
        seq_arp_note(&s, 0, 60, 0);
        seq_arp_note(&s, 0, 62, 0);
        seq_block(&s, 256u, ev, 128u);
        CHECK(!s.arp[0].n, "all let go: %u held", s.arp[0].n);
        s.arp[0].hold = 1;
        seq_block(&s, 256u, ev, 128u);
        for (uint32_t k = 0; k < 10u; k++)
            seq_arp_note(&s, 0, (uint8_t)(50u + k), 100);
        for (uint32_t k = 0; k < 10u; k++)
            seq_arp_note(&s, 0, (uint8_t)(50u + k), 0);
        CHECK(s.arp[0].n == SEQ_ARP_NOTES && s.arp[0].latched, "ten keys: %u kept, latched %u", s.arp[0].n, s.arp[0].latched);
        seq_arp_note(&s, 0, 70, 100);
        CHECK(s.arp[0].n == 1u && s.arp[0].note[0] == 70u && !s.arp[0].latched, "the next key alone: %u", s.arp[0].n);
    }

    /* (1.2) MICRO and RATCHET, the second bytes of a step's COND and SLIDE: set, read, removed when there is neither,
     * refused past their ends and when the pool is full; the condition and the slide beside them each on its own; what a
     * Terykons before 1.2 (0.62 on) checks a pattern by still met, or it would take the pattern for a broken one */
    {
        static seq_pattern_t p;
        uint32_t n = 9;
        seq_defaults(&p);
        CHECK(seq_lock_time(&p, 1, 4, &n) == 0 && n == 1, "none: on its 16th, once (%u)", n);
        CHECK(seq_lock_set_time(&p, 1, 4, -30, 3) == 0 && seq_lock_time(&p, 1, 4, &n) == -30 && n == 3 && p.nlocks == 2,
              "set: %d, %u", (int)seq_lock_time(&p, 1, 4, 0), n);
        CHECK(seq_lock_set_time(&p, 1, 4, 0, 8) == 0 && seq_lock_time(&p, 1, 4, &n) == 0 && n == 8 && p.nlocks == 1 &&
              seq_locks_valid(&p), "its ratchet alone");
        CHECK(seq_lock_set_time(&p, 1, 4, 51, 1) == -1 && seq_lock_set_time(&p, 1, 4, 0, 9) == -1, "past their ends");
        CHECK(seq_lock_set_time(&p, 1, 4, 0, 1) == 0 && p.nlocks == 0, "neither: no lock");
        CHECK(seq_lock_set_time(&p, 1, SEQ_STEPS, 5, 1) == -1 && seq_lock_set_time(&p, 1, SEQ_STEP_ALL, 5, 1) == -1 &&
              p.nlocks == 0, "not on every step");
        seq_lock_set_time(&p, 1, 4, 50, 2);
        CHECK(seq_lock_get(&p, 1, 4, SEQ_LK_COND) == -1 && seq_lock_get(&p, 1, 4, SEQ_LK_SLIDE) == -1, "no COND, no SLIDE");
        seq_lock_set(&p, 1, 4, SEQ_LK_COND, 25);
        seq_lock_set(&p, 1, 4, SEQ_LK_SLIDE, 7);
        CHECK(seq_lock_get(&p, 1, 4, SEQ_LK_COND) == 25 && seq_lock_get(&p, 1, 4, SEQ_LK_SLIDE) == 7 && p.nlocks == 2 &&
              seq_lock_time(&p, 1, 4, &n) == 50 && n == 2, "beside them");
        seq_lock_set_time(&p, 1, 4, 0, 1);
        CHECK(seq_lock_get(&p, 1, 4, SEQ_LK_COND) == 25 && seq_lock_get(&p, 1, 4, SEQ_LK_SLIDE) == 7 && p.nlocks == 2,
              "the timing gone, they stay");
        seq_lock_set_time(&p, 1, 4, -50, 6);
        seq_lock_set(&p, 1, 4, SEQ_LK_COND, -1);
        seq_lock_set(&p, 1, 4, SEQ_LK_SLIDE, -1);
        CHECK(p.nlocks == 2 && seq_lock_time(&p, 1, 4, &n) == -50 && n == 6 && seq_lock_get(&p, 1, 4, SEQ_LK_COND) == -1 &&
              seq_lock_get(&p, 1, 4, SEQ_LK_SLIDE) == -1, "they gone, the timing stays");
        for (uint32_t i = 0; i < p.nlocks; i++)
            CHECK(SEQ_LOCK_PARAM(p.lock[i].key) <= 30u && p.lock[i].value <= 100u, "read by 0.62 .. 1.1.1 (%04X %u)",
                  p.lock[i].key, p.lock[i].value);
        seq_lock_clear(&p, 1, 4);
        CHECK(p.nlocks == 0 && seq_lock_time(&p, 1, 4, &n) == 0 && n == 1, "cleared with the step's locks");
        for (uint32_t i = 0; p.nlocks < SEQ_LOCKS - 1u; i++)
            seq_lock_set(&p, i / 640u, i / 10u % 64u, i % 10u, 50);
        CHECK(seq_lock_set_time(&p, 7, 0, 5, 2) == -1 && p.nlocks == SEQ_LOCKS - 1u && seq_lock_set_time(&p, 7, 0, 5, 1) == 0 &&
              p.nlocks == SEQ_LOCKS && seq_lock_time(&p, 7, 0, 0) == 5, "room for one of the two: neither; for one: it");
        CHECK(seq_lock_set_time(&p, 7, 0, 0, 3) == -1 && seq_lock_time(&p, 7, 0, 0) == 5 && seq_locks_valid(&p), "full");
    }
    /* a step moved: +25 a quarter of a 16th later, -25 sooner, its end with it; each played once a round. The first
     * step of all on the start; from the second round on early, before the loop's end */
    {
        static const struct { uint8_t at; int8_t micro; uint8_t swing; double t[3]; } M[] = {
            {2, 25, 50, {2.25, 6.25, 10.25}}, {2, -25, 50, {1.75, 5.75, 9.75}}, {2, -50, 50, {1.5, 5.5, 9.5}},
            {0, -25, 50, {0.0, 3.75, 7.75}},  {0, 50, 50, {0.5, 4.5, 8.5}},     {1, 50, 75, {2.0, 6.0, 10.0}},
            {1, -25, 75, {1.25, 5.25, 9.25}}, {1, -50, 60, {0.7, 4.7, 8.7}},
        };
        for (uint32_t m = 0; m < sizeof M / sizeof M[0]; m++) {
            fresh(&s);
            for (uint32_t i = 0; i < SEQ_PAGE; i++)
                s.pat.track[0].step[i].on = i == M[m].at;
            s.pat.track[0].length = 4;
            s.pat.swing = M[m].swing;
            seq_lock_set_time(&s.pat, 0, M[m].at, M[m].micro, 1);
            s.want = SEQ_WANT_PLAY;
            run(&s, 250);                    /* 11.6 steps: three rounds, less a little */
            CHECK(count(SEQ_EV_ON) == (M[m].at == 0 ? 3u + (M[m].micro < 0) * (M[m].t[2] + 4.0 < 11.6) : 3u),
                  "micro %d on step %u: %u notes", M[m].micro, M[m].at, count(SEQ_EV_ON));
            for (uint32_t k = 0; k < 3; k++) {
                const uint32_t on = find(SEQ_EV_ON, k), want = grid(M[m].t[k] * step);
                CHECK(on + 24u >= want && on <= want + 24u, "micro %d on step %u, round %u: at %u, not %u", M[m].micro,
                      M[m].at, k, on, want);
            }
        }
        /* its condition is for the round it comes in: NOT 1ST early from the first round's end on */
        fresh(&s);
        for (uint32_t i = 1; i < SEQ_PAGE; i++)
            s.pat.track[0].step[i].on = 0;
        s.pat.track[0].length = 4;
        seq_lock_set_time(&s.pat, 0, 0, -25, 1);
        seq_lock_set(&s.pat, 0, 0, SEQ_LK_COND, SEQ_COND_NOT_FIRST);
        s.want = SEQ_WANT_PLAY;
        run(&s, 200);
        CHECK(count(SEQ_EV_ON) == 2 && find(SEQ_EV_ON, 0) + 24u >= grid(3.75 * step) &&
              find(SEQ_EV_ON, 0) <= grid(3.75 * step) + 24u, "early, not the first round: %u notes, at %u",
              count(SEQ_EV_ON), find(SEQ_EV_ON, 0));
        /* recorded live just ahead of an early step: not played again */
        fresh(&s);
        for (uint32_t i = 0; i < SEQ_PAGE; i++)
            s.pat.track[0].step[i].on = i == 2u;
        seq_lock_set_time(&s.pat, 0, 2, -10, 1);
        s.want = SEQ_WANT_PLAY;
        run(&s, 36);                         /* 1.67 steps: seen to, not yet played */
        s.skip[0] = 3;
        run(&s, 60);
        CHECK(count(SEQ_EV_ON) == 0, "recorded ahead of an early step: heard already (%u)", count(SEQ_EV_ON));
        /* another pattern waiting: the one playing does not begin again early, and the next begins on its beat */
        static seq_pattern_t next;
        seq_defaults(&next);
        next.track[0].step[0].on = 1;
        next.track[0].step[0].note[0] = 72;
        seq_lock_set_time(&next, 0, 0, -40, 1);
        fresh(&s);
        for (uint32_t i = 1; i < SEQ_PAGE; i++)
            s.pat.track[0].step[i].on = 0;
        s.pat.track[0].length = 4;
        seq_lock_set_time(&s.pat, 0, 0, -40, 1);
        s.next = 3;
        s.next_src = &next;
        s.next_ready = 1;
        s.saved = s.edits;
        s.want = SEQ_WANT_PLAY;
        run(&s, 120);
        CHECK(s.pattern == 3 && count(SEQ_EV_ON) == 2 && find(SEQ_EV_ON, 1) == grid(4.0 * step),
              "the next pattern in on its beat: %u notes, the second at %u", count(SEQ_EV_ON), find(SEQ_EV_ON, 1));
        /* following a clock a little uneven: every step once, early ones too */
        fresh(&s);
        for (uint32_t i = 0; i < SEQ_PAGE; i++)
            seq_lock_set_time(&s.pat, 0, i, i % 3u == 0u ? -8 : i % 3u == 1u ? -45 : 20, 1);
        seq_midi_start(&s, 0);
        for (uint32_t c = 0; c < 6u * 64u; c++) {
            seq_midi_clock(&s);
            run(&s, 3u + (c * 7u % 5u == 0u));
        }
        CHECK(count(SEQ_EV_ON) >= 63 && count(SEQ_EV_ON) <= 65, "64 steps on a clock in: %u notes", count(SEQ_EV_ON));
    }
    /* a ratchet: its notes that many times over its length, each let go before the next, one lock event; the track's
     * next step ends it; moved by MICRO as a whole */
    {
        static const struct { uint8_t n, len, next; int8_t micro; uint8_t ons; double t[8]; } R[] = {
            {4, 1, 0, 0, 4, {0, .25, .5, .75}},  {2, 1, 0, 0, 2, {0, .5}},  {3, 2, 0, 0, 3, {0, 2. / 3, 4. / 3}},
            {8, 1, 0, 0, 8, {0, .125, .25, .375, .5, .625, .75, .875}},     {3, 2, 1, 0, 3, {0, 2. / 3, 1.}},
            {2, 1, 0, 50, 2, {.5, 1.}},          {4, 1, 1, 50, 3, {.5, .75, 1.}},
        };
        for (uint32_t m = 0; m < sizeof R / sizeof R[0]; m++) {
            fresh(&s);
            for (uint32_t i = 0; i < SEQ_PAGE; i++)
                s.pat.track[0].step[i].on = i == 0u || (i == 1u && R[m].next);
            s.pat.track[0].step[0].len = R[m].len;
            seq_lock_set_time(&s.pat, 0, 0, R[m].micro, R[m].n);
            s.want = SEQ_WANT_PLAY;
            run(&s, 80);                     /* 3.7 steps */
            CHECK(count(SEQ_EV_ON) == R[m].ons && count(SEQ_EV_OFF) == R[m].ons, "ratchet %u over %u: %u notes, %u ends",
                  R[m].n, R[m].len, count(SEQ_EV_ON), count(SEQ_EV_OFF));
            CHECK(count(SEQ_EV_LOCK) == 1u + R[m].next, "its locks once (%u)", count(SEQ_EV_LOCK));
            for (uint32_t k = 0; k < R[m].ons; k++) {
                const uint32_t on = find(SEQ_EV_ON, k), off = find(SEQ_EV_OFF, k), want = grid(R[m].t[k] * step);
                CHECK(on + 24u >= want && on <= want + 24u, "ratchet %u, note %u: at %u, not %u", R[m].n, k, on, want);
                CHECK(off > on && (k + 1u == R[m].ons || off <= find(SEQ_EV_ON, k + 1u)), "note %u let go at %u", k, off);
            }
        }
        /* a track muted half way through: no more of it */
        fresh(&s);
        for (uint32_t i = 1; i < SEQ_PAGE; i++)
            s.pat.track[0].step[i].on = 0;
        s.pat.track[0].step[0].len = 4;
        seq_lock_set_time(&s.pat, 0, 0, 0, 8);
        s.want = SEQ_WANT_PLAY;
        run(&s, 30);                         /* 1.4 steps: three of the eight */
        s.mute = 1;
        run(&s, 60);
        CHECK(count(SEQ_EV_ON) == 3 && s.nsounding == 0, "muted: %u notes", count(SEQ_EV_ON));
    }
    /* (1.11) a flam: a soft hit 25 ms before the step's own, which stays on its place with its length and velocity; kept as
     * 1, a hit once to a Terykons before; no time before the first step after PLAY, or a pattern coming in: its own alone */
    {
        static const struct { uint8_t at, next; int8_t micro; uint8_t swing; double t[3]; } F[] = {
            {2, 0, 0, 50, {2.0, 6.0, 10.0}},  {0, 0, 0, 50, {0.0, 4.0, 8.0}},    {1, 0, 0, 75, {1.5, 5.5, 9.5}},
            {2, 0, 50, 50, {2.5, 6.5, 10.5}}, {2, 0, -50, 50, {1.5, 5.5, 9.5}},  {2, 1, 0, 50, {2.0, 6.0, 10.0}},
        };
        const uint32_t early = SEQ_FLAM_Q8 >> 8;
        seq_pattern_t p;
        uint32_t n = 0;
        seq_defaults(&p);
        CHECK(seq_lock_set_time(&p, 0, 3, 0, SEQ_FLAM) == 0 && seq_lock_time(&p, 0, 3, &n) == 0 && n == SEQ_FLAM &&
              p.nlocks == 1 && p.lock[0].rsv == 1u && p.lock[0].value == 0 && seq_locks_valid(&p), "a flam kept: %u", n);
        CHECK(seq_lock_set_time(&p, 0, 3, 0, 1) == 0 && p.nlocks == 0, "and gone");
        for (uint32_t m = 0; m < sizeof F / sizeof F[0]; m++) {
            fresh(&s);
            for (uint32_t i = 0; i < SEQ_PAGE; i++) {
                s.pat.track[0].step[i].on = i == F[m].at || (F[m].next && i == F[m].at + 1u);
                s.pat.track[0].step[i].vel = 101;
            }
            s.pat.track[0].length = 4;
            s.pat.swing = F[m].swing;
            seq_lock_set_time(&s.pat, 0, F[m].at, F[m].micro, SEQ_FLAM);
            s.want = SEQ_WANT_PLAY;
            run(&s, F[m].next ? 260 : 250);   /* three rounds, less a little */
            uint32_t k = 0;
            for (uint32_t r = 0; r < 3; r++) {
                const uint32_t want = grid(F[m].t[r] * step);
                if (F[m].at || r) {          /* (no soft hit before the first step of all) */
                    const uint32_t on = find(SEQ_EV_ON, k);
                    CHECK(on + 24u >= want - early && on <= want - early + 24u && ev_vel(k) == 51u && find(SEQ_EV_OFF, k) <= want,
                          "flam %u, round %u: soft at %u (%u), not %u", m, r, on, ev_vel(k), want - early);
                    k++;
                }
                const uint32_t on = find(SEQ_EV_ON, k), off = find(SEQ_EV_OFF, k);
                CHECK(on + 24u >= want && on <= want + 24u && ev_vel(k) == 101u, "flam %u, round %u: at %u (%u), not %u", m, r, on,
                      ev_vel(k), want);
                CHECK(off > on + (uint32_t)(0.3 * step) && off <= on + (uint32_t)step, "flam %u, round %u: let go at %u", m, r, off);
                k += 1u + F[m].next;
            }
            CHECK(count(SEQ_EV_ON) == k && count(SEQ_EV_LOCK) == 3u * (1u + F[m].next), "flam %u: %u notes, %u locks, not %u", m,
                  count(SEQ_EV_ON), count(SEQ_EV_LOCK), k);
        }
        /* every step a flam, three tracks, on our clock and on one coming in: two hits each, none lost */
        for (uint32_t ext = 0; ext < 2; ext++) {
            fresh(&s);
            for (uint32_t i = 0; i < SEQ_PAGE; i++)
                seq_lock_set_time(&s.pat, 0, i, 0, SEQ_FLAM);
            if (ext) {
                seq_midi_start(&s, 0);
                for (uint32_t c = 0; c < 6u * 64u; c++) {
                    seq_midi_clock(&s);
                    run(&s, 3u + (c * 7u % 5u == 0u));
                }
            } else {
                s.want = SEQ_WANT_PLAY;
                run(&s, 1379);               /* 64 steps, less a little */
            }
            CHECK(count(SEQ_EV_ON) >= 125 && count(SEQ_EV_ON) <= 129, "64 flams (clock in %u): %u hits", ext, count(SEQ_EV_ON));
        }
        /* muted between the two: the second is not played; the arp: its notes once */
        fresh(&s);
        for (uint32_t i = 0; i < SEQ_PAGE; i++)
            s.pat.track[0].step[i].on = i == 2u;
        seq_lock_set_time(&s.pat, 0, 2, 0, SEQ_FLAM);
        s.want = SEQ_WANT_PLAY;
        run(&s, 40);                         /* 1.86 steps */
        s.mute = 1;
        run(&s, 60);
        CHECK(count(SEQ_EV_ON) == 1 && s.nsounding == 0, "muted between: %u notes", count(SEQ_EV_ON));
    }
    /* an arp on a long step: STOP ends it (it went on to the step's end); a key held keeps it */
    for (uint32_t key = 0; key < 2; key++) {
        fresh(&s);
        for (uint32_t i = 1; i < SEQ_PAGE; i++)
            s.pat.track[0].step[i].on = 0;
        s.pat.track[0].step[0].len = 16;
        s.arp[0].mode = SEQ_ARP_UP;
        s.arp[0].rate = 6;
        s.arp[0].octaves = 1;
        s.arp[0].gate = 50;
        s.want = SEQ_WANT_PLAY;
        run(&s, 50);
        if (key)
            seq_arp_note(&s, 0, 48, 90);
        CHECK(count(SEQ_EV_ON) == 3, "the arp on its step: %u notes", count(SEQ_EV_ON));
        s.want = SEQ_WANT_STOP;
        nlog = 0;
        run(&s, 100);
        CHECK((count(SEQ_EV_ON) > 0) == key && (key || s.nsounding == 0), "stopped, a key %u: %u notes", key,
              count(SEQ_EV_ON));
    }
    /* FILL and NOT FILL: while a fill is on, and while none is */
    {
        char t[12];
        seq_cond_text(SEQ_COND_FILL, t);
        CHECK(!strcmp(t, "FILL"), "FILL: %s", t);
        seq_cond_text(SEQ_COND_NOT_FILL, t);
        CHECK(!strcmp(t, "NOT FILL"), "NOT FILL: %s", t);
        fresh(&s);
        for (uint32_t i = 0; i < SEQ_PAGE; i++)
            seq_lock_set(&s.pat, 0, i, SEQ_LK_COND, i & 1u ? SEQ_COND_FILL : SEQ_COND_NOT_FILL);
        s.want = SEQ_WANT_PLAY;
        run(&s, 170);                        /* 7.9 steps: 4 even */
        CHECK(count(SEQ_EV_ON) == 4 && find(SEQ_EV_ON, 1) == grid(2.0 * step), "no fill: the NOT FILL steps, %u",
              count(SEQ_EV_ON));
        s.fill = 1;
        nlog = 0;
        run(&s, 172);                        /* to 15.9: 4 odd */
        CHECK(count(SEQ_EV_ON) == 4 && find(SEQ_EV_ON, 0) == grid(9.0 * step), "a fill: the FILL steps, %u, from %u",
              count(SEQ_EV_ON), find(SEQ_EV_ON, 0));
    }

    if (fails) {                         /* (0.62: the checks after the count-in's too) */
        printf("%d failures\n", fails);
        return 1;
    }
    printf("PASS: sequencer timing (straight, swing, length, chords, stop, clock out and in, 8 tracks, records, patterns, live quantizing, notes not quantized, skip, beats, a track's swing, count-in, the arp, locks, conditions, speed, every step's locks, a long slow note, swing after an odd pattern, a queued pattern's tempo, a track pasted and doubled, steps moved, ratchets, fills, an arp stopped)\n");
    return 0;
}
