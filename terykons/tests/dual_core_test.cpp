// Real concurrent DSP test. Build with tests/run_dual_core_test.py after --host.
#include <atomic>
#include <cassert>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <cmath>
#include <thread>
#include <vector>
#include "plaits/dsp/dsp.h"
#include "stmlib/dsp/filter.h"
#include "stmlib/utils/random.h"
#include "plaits/dsp/fm/lfo.h"
extern "C" {
#include "dsp/grav_engine.h"
#include "dsp/grav_plaits.h"
#include "presets/presets.h"
#include "plat.h"
}

static thread_local uint32_t core_index;
// The sound test uses factory/RAM presets only. Persistent flash behavior has its own fault-injection test.
extern "C" const uint8_t *plat_data(uint32_t) { return nullptr; }
extern "C" int plat_data_write(uint32_t, const void*, uint32_t) { return -1; }
extern "C" int plat_data_erase(uint32_t) { return -1; }
static std::thread worker;
static bool enabled = true, accept_job = true;
static std::atomic<bool> running(false);
static std::atomic<unsigned> overlaps(0);
static unsigned dispatched;

extern "C" uint32_t plat_core(void) { return core_index; }
extern "C" uint32_t plat_ticks24(void) {
    if (!core_index && running.load()) ++overlaps;
    return uint32_t(std::chrono::duration_cast<std::chrono::nanoseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count() / 1000 * 24);
}
extern "C" int plat_cpu2_on(void) { return enabled; }
extern "C" int plat_cpu2_run(void (*fn)(uint32_t), uint32_t arg) {
    if (!enabled || !accept_job) return 0;
    assert(!worker.joinable());
    ++dispatched;
    worker = std::thread([=] {
        core_index = 1;
        running = true;
        fn(arg);
        running = false;
    });
    return 1;
}
extern "C" int plat_cpu2_wait(void) { worker.join(); return 0; }
extern "C" void plat_cpu2_sync(void) { std::atomic_thread_fence(std::memory_order_seq_cst); }
// (1.10) Bluetooth audio's frames: so many wait at a block's start; each encoded once, by one core at a time
static std::atomic<int> enc_left(0), enc_busy(0);
static std::atomic<unsigned> enc_by[2];
static int enc_keep = -1;
extern "C" int plat_bta_job_pending(void) { return enc_left.load(); }
extern "C" void plat_bta_job_keep(int on) { enc_keep = on; }
extern "C" void plat_bta_job(void) {
    assert(enc_busy.exchange(1) == 0);
    assert(enc_left.load() > 0);
    --enc_left;
    ++enc_by[core_index];
    enc_busy = 0;
}
extern "C" uint32_t grav_cpu2_async;     // (1.7) 1: the job handed over first, the second core behind the first; as the FM-1

static float g_vel, g_width;             // (0.62) the filters' VEL, the synth tracks' WIDTH, for every render
static float g_drive, g_sub, g_drift;    // (0.71) the synth tracks' CHARACTER and SUB, for every render
static uint8_t g_type, g_wave, g_oct;
static uint8_t g_unison = 1;             // (0.72) S1's UNISON, DETUNE, SPREAD, for every render
static float g_detune, g_spread;
static unsigned g_model;                 // (0.72) the filters' models: 0 the SVF's types, else each track another model
static float g_damp = 0.35f;             // (its resonance's damping)
static std::vector<int32_t> render(unsigned engine, unsigned voices, bool fx_on,
                                 bool dual, bool reject, bool offline, bool toggle, bool drums = false, bool extended = false,
                                 float send = 1.0f, bool filter = false, bool mix = false, float drive = 0.0f, float blend = 0.0f, unsigned sc = 0) {
    stmlib::Random::Seed(0x21);
    synth_t synth;
    grav_engine_t dsp;
    synth_init(&synth);
    synth_set_voices(&synth, voices);
    synth.track[0].unison = g_unison;
    synth_envelopes(&synth, 0.005f, 0.02f, 0.7f, 0.025f, 44100.0f);
    grav_engine_init(&dsp);
    grav_dual_core = dual;
    enabled = !offline;
    static unsigned calls;                // (the simulator's order one time in four: each mode meets both)
    grav_cpu2_async = ++calls % 4u != 0;
    accept_job = !reject;
    grav_fx_params_t fx = {};            // (0.32) ECHO and HALL, each QUALITY in turn
    fx.hall = fx_on ? 0.6f : 0.0f; fx.time = 0.5f; fx.tone = 0.55f; fx.diffuse = 0.7f; fx.mod = 0.6f;
    fx.echo = fx_on ? 0.5f : 0.0f; fx.feedback = 0.5f; fx.echo_time = 3; fx.bpm = 140.0f;
    fx.quality = engine % GRAV_FX_QUALITIES;
    fx.drive = drive; fx.warmth = 0.4f; fx.blend = blend;
    std::vector<int32_t> result;
    for (unsigned b = 0; b < 40; ++b) {
        // Changes and steals occur while releases and reverb are still sounding.
        if (!(b % 5)) {
            if (b) synth_note_off(&synth, 48 + (b / 5 - 1) % 12);
            synth_note_on(&synth, 48 + (b / 5) % 12, 100);
        }
        if (b == 1)
            for (unsigned v = 1; v < voices; ++v) synth_note_on(&synth, 60 + 3 * v, 80 + v);
        if (drums && b % 3 == 0) {          // the drum tracks D1..D4 (voices 4..7): a hit each, in turn
            const unsigned d = SYNTH_S_TRACKS + (b / 3) % SYNTH_D_TRACKS;
            synth_track_note_off(&synth, d, 36 + 2 * (b / 3 % 4));
            synth_track_note_on(&synth, d, 36 + 2 * (b / 3 % 4), 90 + b);
        }
        if (b == 25) synth_panic(&synth);
        if (toggle) grav_dual_core = b % 3 != 0;
        if (fx_on && b == 20) fx.hall = 0.0f, fx.echo = 0.0f;   // (the sends off: the tails ring on)
        if (fx_on && b == 24) fx.hall = 0.6f, fx.echo = 0.5f;
        // 256 is not a multiple of Plaits' 12-sample FIFO; also exercise partial blocks.
        const unsigned n = b % 7 == 0 ? 37 : 256;
        int32_t output[512];
        enc_left = int(b % 3);
        const unsigned current_engine = b >= 16 && b < 33 ? (engine + 1) % GRAV_ENGINE_COUNT : engine;
        const float timbre = float(b % 3) * 0.5f;
        if (drums) {                         // each track its sound: the synth tracks the engine, the drums a kit
            static const unsigned KIT[2][SYNTH_D_TRACKS] = {   // Plaits' first models; the second (0.19)
                {GRAV_ENGINE_BASS_DRUM, GRAV_ENGINE_SNARE_DRUM, GRAV_ENGINE_HI_HAT, GRAV_ENGINE_HI_HAT},
                {GRAV_ENGINE_SYN_KICK, GRAV_ENGINE_SYN_SNARE, GRAV_ENGINE_RING_HAT, GRAV_ENGINE_HI_HAT}};
            grav_sound_t sound[SYNTH_TRACKS] = {};
            grav_controls_t controls[SYNTH_TRACKS];
            for (unsigned t = 0; t < SYNTH_TRACKS; ++t) {
                if (sc) {
                    sound[t].sc = sidechain_t SC_DEFAULT;
                    sound[t].sc.knob[SC_SOURCE] = sc == 1 ? 5 : 1 + (t + 4) % 8;
                    sound[t].sc.knob[SC_THRESHOLD] = 10;
                    if (sc == 3) sound[t].sc.knob[SC_DEPTH] = 0;
                    if (sc == 4) sound[t].sc.knob[SC_RATIO] = 1;
                }
                const bool drum = t >= SYNTH_S_TRACKS;
                sound[t].send = send < 0.0f ? 0.5f * float(t % 3) : send;   // (0.26: < 0, each its own: 0, 0.5, 1)
                sound[t].gain = send < 0.0f ? 0.25f * float(t % 4) + 0.25f : 1.0f;   // (0.27: the faders, with them)
                sound[t].pan = send < 0.0f ? 0.25f * float(t) - 0.9f : 0.0f;   // (0.43: each its place, with them)
                sound[t].engine = drum ? KIT[engine & 1u][t - SYNTH_S_TRACKS] : current_engine;
                sound[t].timbre = drum ? 0.3f + 0.1f * float(t - SYNTH_S_TRACKS) : timbre;
                sound[t].morph = drum ? 0.6f : 0.5f;
                sound[t].harmonics = drum ? 0.45f : 0.75f;
                sound[t].pitch = drum ? float(t) - 5.5f : 0.0f;   // (a drum's TUNE)
                if (filter && !drum) {       // (0.52) a synth track's filter: LP, BP, HP; the envelope, the keys on it,
                    sound[t].flt = uint8_t(g_model ? GRAV_FLT_LADDER + (t + g_model - 1u) % 3u :   // (0.72) or a model
                                                     GRAV_FLT_LP + t % 3);   // its cutoff moved mid-way (the coefficients glide)
                    sound[t].cutoff = 62.0f + 9.0f * float(t) + (b >= 12 ? 14.0f : 0.0f);
                    sound[t].flt_env = 30.0f;
                    sound[t].flt_key = 0.5f;
                    sound[t].flt_vel = g_vel;
                    sound[t].cutoff -= g_vel;
                    sound[t].damp = g_damp;
                }
                if (!drum)
                    sound[t].width = g_width;
                if (!drum) {                 // (0.71) CHARACTER and SUB
                    sound[t].drive = g_drive;
                    sound[t].drive_type = g_type;
                    sound[t].sub = g_sub;
                    sound[t].sub_wave = g_wave;
                    sound[t].sub_oct = uint8_t((g_oct + t) & 1u);
                    sound[t].drift = g_drift;
                    sound[t].detune = g_detune;   // (0.72) UNISON's
                    sound[t].spread = g_spread;
                }
                if (mix) {                   // (0.52) the mixer's filter on every track, LP and HP in turn, moved
                    sound[t].mix_flt = uint8_t(t & 1u ? GRAV_FLT_HP : GRAV_FLT_LP);
                    sound[t].mix_cut = (t & 1u ? 40.0f : 95.0f) + 3.0f * float(t) + (b >= 20 ? 10.0f : 0.0f);
                    sound[t].mix_damp = 0.6f;
                }
                grav_drum_shape(sound[t].engine, sound[t].harmonics, sound[t].shape);
                if (drum)
                    sound[t].shape[1] = 0.25f * float(t - SYNTH_S_TRACKS);   // (some DRIVE, SWEEP)
                if (extended) {
                    grav_controls_init(&controls[t]);
                    controls[t].level = 70 + t;
                    controls[t].tune = 45 + t;
                    controls[t].aux = drum ? 0 : 35;
                    controls[t].accent = 80;
                    if (drum) {              // (0.60) the drums' CLICK, each its own, COLOR a knock .. a tick
                        sound[t].click[0] = 0.4f + 0.2f * float(t - SYNTH_S_TRACKS);
                        sound[t].click[1] = 0.3f * float(t - SYNTH_S_TRACKS);
                    }
                    if (!drum && grav_controls_fm(current_engine)) {
                        grav_fm_patch(current_engine, 75, controls[t].value);
                        controls[t].flags = GRAV_CUSTOM_FM;
                        controls[t].value[134] = 31;
                        for (unsigned op = 0; op < 6; op++) controls[t].value[op * 21 + 16] = 60 + op;
                    } else if (!drum) {
                        for (unsigned page = 0; page < grav_control_pages(current_engine); page++)
                            for (unsigned knob = 0; knob < 4; knob++) {
                                grav_control_info_t info;
                                if (grav_control_info(current_engine, page, knob, &info))
                                    grav_control_write(&controls[t], &info, info.max == 1 ? 1 : info.max == 100 ?
                                        20 + (page * 4 + knob) * 7 % 70 : (page * 4 + knob) % (info.max + 1));
                            }
                    }
                    sound[t].controls = &controls[t];
                }
            }
            grav_engine_render_tracks(&dsp, output, n, &synth, 3200, sound, 0.0f, &fx);
        } else
            grav_engine_render(&dsp, output, n, &synth, current_engine, 3200, timbre, 0.5f, 0.75f, 0.0f, &fx);
        assert(!worker.joinable());
        assert((grav_debug.masks[0] & grav_debug.masks[1]) == 0);
        assert(enc_keep == int(grav_dual_core && enabled));   // (one core: left to the feed)
        assert(enc_left == (enc_keep ? 0 : int(b % 3)));
        result.insert(result.end(), output, output + 2 * n);
    }
    return result;
}

// Audio regressions: changing ENV must change 6-op output, not just its hidden app envelope.
static std::vector<int32_t> six_op_audio(unsigned engine, float attack, float decay, float release,
                                       unsigned destination = 0, bool modulate = false, bool held = false,
                                       int retrigger_block = -1, float retrigger_attack = 0.0f) {
    stmlib::Random::Seed(0x21);
    synth_t synth;
    grav_engine_t dsp;
    synth_init(&synth);
    synth_envelopes(&synth, attack, decay, 0.7f, release, 44100.0f);
    grav_engine_init(&dsp);
    grav_dual_core = 0;
    enabled = true;
    accept_job = true;
    grav_fx_params_t fx = {};
    synth_note_on(&synth, 60, 100);
    std::vector<int32_t> result;
    for (unsigned b = 0; b < 100; ++b) {
        if (b == 60 && !held) synth_note_off(&synth, 60);
        if ((int)b == retrigger_block) {
            synth_envelopes(&synth, retrigger_attack, decay, 0.7f, release, 44100.0f);
            synth_note_on(&synth, 60, 100);
        }
        const float lfo = modulate ? 0.8f * std::sin(float(b) * 0.17f) : 0.0f;
        float timbre = 0.5f + (destination == 0 ? lfo * 0.5f : 0.0f);
        float morph = 0.5f + (destination == 1 ? lfo * 0.5f : 0.0f);
        float pitch = destination == 2 ? lfo * 2.0f : 0.0f;
        int32_t out[512];
        grav_engine_render(&dsp, out, 256, &synth, engine, 3200, timbre, morph, 0.75f, pitch, &fx);
        for (unsigned i = 0; i < 256; ++i) result.push_back(out[2 * i]);
    }
    return result;
}

static double energy(const std::vector<int32_t>& samples, unsigned first, unsigned last) {
    double sum = 0;
    for (unsigned i = first; i < last; ++i) {
        const double sample = double(samples[i]) / 8388608.0;
        sum += sample * sample;
    }
    return sum / (last - first);
}

static bool six_op_controls() {
    for (unsigned e = GRAV_ENGINE_SIX_OP_1; e <= GRAV_ENGINE_SIX_OP_3; ++e) {
        const auto fast = six_op_audio(e, 0.0f, 0.0f, 0.15f);
        const auto slow_attack = six_op_audio(e, 2.0f, 0.0f, 0.15f);
        const auto slow_decay = six_op_audio(e, 0.0f, 2.0f, 0.15f);
        const auto no_release = six_op_audio(e, 0.0f, 0.0f, 0.0f);
        const double early = energy(fast, 256, 12 * 256);
        const double attack_ratio = energy(slow_attack, 256, 12 * 256) / early;
        const double decay_ratio = energy(slow_decay, 5 * 256, 20 * 256) /
                                   energy(fast, 5 * 256, 20 * 256);
        const double short_release = energy(no_release, 61 * 256, 64 * 256);
        const double long_release = energy(fast, 61 * 256, 64 * 256);
        if (!(early > 1e-12 && attack_ratio < 0.02 && decay_ratio > 1.3 &&
              short_release == 0.0 && long_release > 1e-12 && energy(fast, 95 * 256, 100 * 256) == 0.0)) {
            std::fprintf(stderr, "Six-op ENV failure engine=%u: attack ratio=%g decay ratio=%g release=%g/%g\n",
                         e, attack_ratio, decay_ratio, short_release, long_release);
            return false;
        }
        const auto held_note = six_op_audio(e, 0.0f, 0.0f, 4.0f, 0, false, true);
        const auto long_tail = six_op_audio(e, 0.0f, 0.0f, 4.0f);
        const double tail_ratio = energy(long_tail, 70 * 256, 100 * 256) /
                                  energy(held_note, 70 * 256, 100 * 256);
        const auto repeat_fast = six_op_audio(e, 0.0f, 0.0f, 4.0f, 0, false, false, 70, 0.0f);
        const auto repeat_slow = six_op_audio(e, 0.0f, 0.0f, 4.0f, 0, false, false, 70, 2.0f);
        const double repeat_ratio = energy(repeat_slow, 71 * 256, 80 * 256) /
                                    energy(repeat_fast, 71 * 256, 80 * 256);
        if (!(tail_ratio > 0.8 && repeat_ratio < 0.02)) {
            std::fprintf(stderr, "Six-op repeated ENV failure engine=%u: long-release ratio=%g repeat-attack ratio=%g\n",
                         e, tail_ratio, repeat_ratio);
            return false;
        }
        std::printf("Six-op bank %u: release/held energy %.3f, slow/fast repeated-attack energy %.6f\n",
                    e - GRAV_ENGINE_SIX_OP_1 + 1, tail_ratio, repeat_ratio);
        for (unsigned destination = 0; destination < 3; ++destination) {
            const auto modulated = six_op_audio(e, 0.0f, 0.0f, 0.15f, destination, true);
            if (modulated == fast) {
                std::fprintf(stderr, "Six-op modulation did not affect audio: engine=%u dest=%u\n", e, destination);
                return false;
            }
        }
    }
    std::puts("PASS: all three 6-op banks respond to ATTACK, DECAY, RELEASE and TIMBRE/MORPH/PITCH modulation");
    return true;
}

// (0.61) A drum's third OSC byte (its voice's HARMONICS): a snare's BODY, at 1 the drum SNAPPY took given back, the
// energy below some 300 Hz over the hit's first 300 ms many times what it is at 0 (SNAPPY 90: as ZALIZNE); HI HAT's
// CLEAN, at 1 its VCA linear, the fizz the 808's swing VCA makes (the energy above some 8 kHz, of all of it) half
// of it or less, as loud (its energy within 1 dB); a kick's and RING HAT's unmoved by it.
struct drum_energy_t { double low, high, all; };
static drum_energy_t drum_energy(unsigned engine, float k3, std::vector<float> *all) {
    const bool hat = grav_drum_kind(engine) == 2;
    grav_plaits_voice_engine(GRAV_BIG_VOICES, engine == GRAV_ENGINE_HI_HAT ? GRAV_ENGINE_BASS_DRUM : GRAV_ENGINE_HI_HAT);
    grav_plaits_voice_engine(GRAV_BIG_VOICES, engine);
    stmlib::Random::Seed(0x21);              // (anew from another, the same noise each time)
    grav_plaits_params_t p;
    std::memset(&p, 0, sizeof p);
    p.note = hat ? 60.0f : 55.0f;
    p.timbre = hat ? 0.85f : 0.65f;
    p.morph = hat ? 0.25f : 0.45f;
    p.harmonics = k3;
    p.accent = 0.8f;
    p.shape[0] = hat ? 0.5f : 0.9f;
    p.shape[1] = hat ? 0.0f : 0.2f;
    p.shape[2] = 1.0f;
    float out[24], aux[24], low = 0.0f, high[24];
    stmlib::Svf above[2];                    // (8 kHz, four poles: what is above it)
    for (stmlib::Svf& f : above) {
        f.Init();
        f.set_f_q<stmlib::FREQUENCY_ACCURATE>(8000.0f / plaits::kSampleRate, 0.7f);
    }
    drum_energy_t e = {0.0, 0.0, 0.0};
    for (unsigned b = 0; b < 600u; ++b) {
        p.gate = b < 20u;
        p.strike = b == 0;
        grav_plaits_render(GRAV_BIG_VOICES, &p, out, aux, 24);
        above[0].Process<stmlib::FILTER_MODE_HIGH_PASS>(out, high, 24);
        above[1].Process<stmlib::FILTER_MODE_HIGH_PASS>(high, high, 24);
        for (unsigned i = 0; i < 24; ++i) {
            low += 0.04f * (out[i] - low);   // (one pole at some 300 Hz)
            e.low += double(low) * low;
            e.high += double(high[i]) * high[i];
            e.all += double(out[i]) * out[i];
            if (all) all->push_back(out[i]);
        }
    }
    return e;
}
static bool drum_k3() {
    for (unsigned engine : {GRAV_ENGINE_SNARE_DRUM, GRAV_ENGINE_SYN_SNARE}) {
        const double none = drum_energy(engine, 0.0f, nullptr).low, half = drum_energy(engine, 0.5f, nullptr).low,
                     whole = drum_energy(engine, 1.0f, nullptr).low;
        std::printf("%s BODY 0/50/100: energy below 300 Hz %.4f %.4f %.4f\n", grav_engine_name(engine), none, half,
                    whole);
        if (!(half > 2.0 * none && whole > 1.2 * half)) {
            std::fprintf(stderr, "%s: BODY gives no drum back\n", grav_engine_name(engine));
            return false;
        }
    }
    const drum_energy_t dirty = drum_energy(GRAV_ENGINE_HI_HAT, 0.0f, nullptr),
                        clean = drum_energy(GRAV_ENGINE_HI_HAT, 1.0f, nullptr);
    const double fizz0 = dirty.high / dirty.all, fizz1 = clean.high / clean.all, level = clean.all / dirty.all;
    std::printf("HI-HAT CLEAN 0/100: above 8 kHz %.3f %.3f of it, as loud x %.3f\n", fizz0, fizz1, level);
    if (!(fizz1 < 0.5 * fizz0 && level > 0.79 && level < 1.26)) {
        std::fprintf(stderr, "HI-HAT: CLEAN takes no fizz away, or not as loud\n");
        return false;
    }
    for (unsigned engine : {GRAV_ENGINE_BASS_DRUM, GRAV_ENGINE_SYN_KICK, GRAV_ENGINE_RING_HAT}) {
        std::vector<float> a, b;
        drum_energy(engine, 0.0f, &a);
        drum_energy(engine, 1.0f, &b);
        if (a != b) {
            std::fprintf(stderr, "%s: HARMONICS (BODY, CLEAN) heard\n", grav_engine_name(engine));
            return false;
        }
    }
    std::puts("PASS: a snare's BODY gives its drum back (SNARE, SYN SNARE), HI HAT's CLEAN takes its fizz away; kicks "
              "and RING HAT unmoved by them");
    return true;
}

// The overload protection: a lone voice is kept; a voice taken fades out over GRAV_SHED_FADE (128) samples,
// from where it was (no step at the cut), then sleeps.
// No engine may start with a click: its first two blocks after it is built peak no higher than twice what it does
// after (WAVETABLE's peaked 30 times over until 0.22). Each engine anew, in a synth voice and the drums in a drum one.
static bool start_clicks() {
    static const unsigned drums[6] = {GRAV_ENGINE_BASS_DRUM, GRAV_ENGINE_SYN_KICK, GRAV_ENGINE_SNARE_DRUM,
                                      GRAV_ENGINE_SYN_SNARE, GRAV_ENGINE_HI_HAT, GRAV_ENGINE_RING_HAT};
    for (unsigned k = 0; k < GRAV_ENGINE_COUNT + 6u; ++k) {
        const unsigned voice = k < GRAV_ENGINE_COUNT ? 0u : GRAV_BIG_VOICES;
        const unsigned engine = k < GRAV_ENGINE_COUNT ? k : drums[k - GRAV_ENGINE_COUNT];
        grav_plaits_voice_engine(voice, voice ? GRAV_ENGINE_HI_HAT : GRAV_ENGINE_FM);   // (anew from another)
        grav_plaits_voice_engine(voice, voice ? GRAV_ENGINE_BASS_DRUM : GRAV_ENGINE_WAVESHAPING);
        grav_plaits_voice_engine(voice, engine);
        grav_plaits_params_t p;
        std::memset(&p, 0, sizeof p);
        p.note = voice ? 40.0f : 60.0f;
        p.timbre = 0.65f;
        p.morph = 0.5f;
        p.harmonics = 0.75f;
        p.accent = 0.8f;
        grav_drum_shape(engine, p.harmonics, p.shape);
        float out[24], aux[24], first = 0.0f, after = 0.0f;
        for (unsigned b = 0; b < 44100u / 24u; ++b) {
            p.gate = 1;
            p.strike = b == 0;
            grav_plaits_render(voice, &p, out, aux, 24);
            for (unsigned i = 0; i < 24; ++i)
                (b < 2 ? first : after) = std::fmax(b < 2 ? first : after, std::fabs(out[i]));
        }
        if (first > 2.0f * after && first > 1.5f) {
            std::fprintf(stderr, "%s starts with a click: %.2f, then %.2f\n", grav_engine_name(engine), first, after);
            return false;
        }
    }
    std::printf("PASS: no engine starts with a click (24 engines, six drums)\n");
    return true;
}

static bool shed_fade() {
    for (unsigned voices = 2; voices <= 4; voices += 2) {
        std::vector<int32_t> runs[2];
        for (int shed = 0; shed < 2; ++shed) {
            stmlib::Random::Seed(0x21);
            synth_t synth;
            grav_engine_t dsp;
            synth_init(&synth);
            synth_set_voices(&synth, voices);
            synth_envelopes(&synth, 0.0f, 0.0f, 0.7f, 2.0f, 44100.0f);
            grav_engine_init(&dsp);
            grav_dual_core = 0;
            grav_fx_params_t fx = {};
            synth_note_on(&synth, 60, 100);
            synth_shed(&synth);                        // alone: kept
            if (synth.shed_count) {
                std::fprintf(stderr, "Shed took the only voice sounding\n");
                return false;
            }
            synth_note_on(&synth, 67, 100);
            int32_t out[512];
            for (unsigned b = 0; b < 8; ++b) {
                if (b == 4 && shed) synth_shed(&synth);   // takes the older note, C4
                grav_engine_render(&dsp, out, 256, &synth, GRAV_ENGINE_VIRTUAL_ANALOG, 3200, 0.5f, 0.5f, 0.5f, 0.0f, &fx);
                if (b >= 4) runs[shed].insert(runs[shed].end(), out, out + 512);
            }
            if (shed && (synth.shed_count != 1 || synth_voices_held(&synth) != 1)) {
                std::fprintf(stderr, "Shed did not take exactly one of two voices\n");
                return false;
            }
        }
        // the first block after the cut: the same first sample, then the difference grows as C4 fades
        const int32_t first = runs[0][0] - runs[1][0];
        double early = 0, late = 0;
        for (unsigned i = 0; i < 16; ++i) early += std::fabs(double(runs[0][2 * i] - runs[1][2 * i]));
        for (unsigned i = 128; i < 144; ++i) late += std::fabs(double(runs[0][2 * i] - runs[1][2 * i]));
        if (first != 0 || !(late > 8 * early && late > 0)) {
            std::fprintf(stderr, "Shed fade failure voices=%u: first %d, early %g, late %g\n", voices, first, early, late);
            return false;
        }
    }
    // of two voices let go, the quietest tail goes, though it is the younger; one held never before one let go
    synth_t synth;
    synth_init(&synth);
    synth_set_voices(&synth, 3);
    synth_envelopes(&synth, 0.0f, 0.0f, 0.7f, 2.0f, 44100.0f);
    const int notes[3] = {60, 67, 72};
    for (int note : notes) synth_note_on(&synth, note, 100);
    synth_note_off(&synth, 60);
    synth_note_off(&synth, 67);
    for (synth_voice_t &v : synth.voice) v.env.level = v.note == 60 ? 0.5f : v.note == 67 ? 0.01f : 0.001f;
    for (int note : {67, 60, 72}) {
        if (note == 72) synth_note_on(&synth, 48, 100);   // (two held left: the older)
        synth_shed(&synth);
        for (const synth_voice_t &v : synth.voice)
            if (v.note == note && !v.shed) {
                std::fprintf(stderr, "Shed did not take note %d next\n", note);
                return false;
            }
    }
    std::puts("PASS: overload protection keeps a lone voice, fades a voice it takes, the quietest tail first");
    return true;
}

// (0.90) a track's engine changed: its voices sounding built anew at once, an asleep one as it wakes (all of them in
// the one block, at a pattern's change, went over the FM-1's budget); one back to its engine while asleep is built
// afresh all the same. (That the sound is the same as built at once: the chain of demos recorded, bit for bit.)
static bool engine_later() {
    stmlib::Random::Seed(0x21);
    synth_t synth;
    grav_engine_t dsp;
    synth_init(&synth);
    synth_set_voices(&synth, 4);
    synth_envelopes(&synth, 0.0f, 0.0f, 0.7f, 0.05f, 44100.0f);
    grav_engine_init(&dsp);
    grav_dual_core = 0;
    grav_fx_params_t fx = {};
    int32_t out[512];
    auto block = [&](unsigned engine) {
        grav_engine_render(&dsp, out, 256, &synth, engine, 3200, 0.5f, 0.5f, 0.5f, 0.0f, &fx);
    };
    auto built = [](unsigned engine) {
        unsigned n = 0;
        for (unsigned v = 0; v < 4; ++v) n += grav_plaits_voice_engine_id(v) == engine;
        return n;
    };
    block(GRAV_ENGINE_WAVESHAPING);
    synth_note_on(&synth, 60, 100);
    block(GRAV_ENGINE_VIRTUAL_ANALOG);               // one note: its voice VA, the three asleep as they were
    if (built(GRAV_ENGINE_VIRTUAL_ANALOG) != 1 || built(GRAV_ENGINE_WAVESHAPING) != 3) {
        std::fprintf(stderr, "Engine change built %u asleep voices at once\n", 4 - built(GRAV_ENGINE_WAVESHAPING) - 1);
        return false;
    }
    synth_note_on(&synth, 64, 100);
    block(GRAV_ENGINE_VIRTUAL_ANALOG);               // a second note: its voice built as it wakes
    if (built(GRAV_ENGINE_VIRTUAL_ANALOG) != 2) {
        std::fprintf(stderr, "A waking voice kept its old engine\n");
        return false;
    }
    synth_note_on(&synth, 67, 100);
    block(GRAV_ENGINE_FM);                           // the sounding two and the new one FM, the last asleep
    block(GRAV_ENGINE_WAVESHAPING);                  // back to its own while asleep: built afresh as it wakes
    synth_note_on(&synth, 71, 100);
    block(GRAV_ENGINE_WAVESHAPING);
    if (built(GRAV_ENGINE_WAVESHAPING) != 4) {
        std::fprintf(stderr, "Voices not all WAVESHAPING after the change back\n");
        return false;
    }
    std::puts("PASS: an engine change builds the voices sounding at once, an asleep one as it wakes");
    return true;
}

// (1.8) The big engines' two places (grav_plaits_room): a voice moved out of one sounds on, to the last bit, whatever its
// small engine keeps in its RAM (1.16: the other voices with another engine, whose RAM is not a copy of its own); and of more big voices than places the first two sound, a new note taking the oldest's.
static bool voice_places() {
    grav_controls_t controls = {};
    for (unsigned e = 0; e < GRAV_ENGINE_COUNT; ++e) {
        if (GRAV_ENGINE_BIG(e)) continue;
        std::vector<float> was;
        for (unsigned moves = 0; moves < 3; ++moves) {       // never, once, and there and back
            std::vector<float> now;
            grav_plaits_init();
            for (unsigned v = 0; v < 4; ++v)
                grav_plaits_voice_engine(v, !v ? e : e == GRAV_ENGINE_FM ? GRAV_ENGINE_CHIPTUNE : GRAV_ENGINE_FM);
            for (unsigned b = 0; b < 240; ++b) {
                if (moves && b == 61 && (!grav_plaits_room(2, GRAV_ENGINE_STRING, 0) || !grav_plaits_room(3, GRAV_ENGINE_SPEECH, 0) ||
                                         grav_plaits_room(0, GRAV_ENGINE_PARTICLE, 0)))
                    return std::fprintf(stderr, "Engine %u: no place for two big voices, or one for three\n", e), false;
                if (moves == 2 && b == 130) {
                    grav_plaits_voice_engine(2, e == GRAV_ENGINE_FM ? GRAV_ENGINE_CHIPTUNE : GRAV_ENGINE_FM);
                    if (!grav_plaits_room(1, GRAV_ENGINE_PARTICLE, 0)) return false;
                }
                grav_plaits_params_t p = {};
                p.note = 40.0f + float(b / 80) * 7.0f + 0.01f * float(b);
                p.timbre = 0.3f + 0.002f * float(b); p.morph = 0.6f; p.harmonics = 0.45f;
                p.accent = 0.8f; p.gate = b % 80 < 60; p.strike = b % 80 == 0;
                p.controls = b & 1u ? nullptr : &controls;
                float out[24];
                grav_plaits_render(0, &p, out, nullptr, b % 7 ? 24 : 17);
                now.insert(now.end(), out, out + (b % 7 ? 24 : 17));
            }
            if (!moves) was = now;
            else if (was != now)
                return std::fprintf(stderr, "Engine %u changed its sound as its voice moved (%u)\n", e, moves), false;
        }
        float peak = 0.0f;
        for (float x : was) peak = std::max(peak, std::fabs(x));
        if (peak < 0.001f) return std::fprintf(stderr, "Engine %u silent in the test of the places\n", e), false;
    }
    synth_t synth;
    grav_engine_t dsp;
    synth_init(&synth);
    static const uint8_t one[4] = {1, 1, 1, 1};
    synth_set_tracks(&synth, one);
    synth_envelopes(&synth, 0.0f, 0.0f, 1.0f, 0.05f, 44100.0f);
    grav_engine_init(&dsp);
    grav_dual_core = 0;
    grav_fx_params_t fx = {};
    grav_sound_t sound[SYNTH_TRACKS] = {};
    static const unsigned BIG[4] = {GRAV_ENGINE_STRING, GRAV_ENGINE_SPEECH, GRAV_ENGINE_PARTICLE, GRAV_ENGINE_STRING};
    for (unsigned t = 0; t < SYNTH_TRACKS; ++t) {
        sound[t].engine = t < 4 ? BIG[t] : unsigned(GRAV_ENGINE_BASS_DRUM);
        sound[t].timbre = sound[t].morph = sound[t].harmonics = 0.5f;
        sound[t].gain = 1.0f; sound[t].cutoff = 20000.0f;
    }
    int32_t out[512];
    auto block = [&] { grav_engine_render_tracks(&dsp, out, 256, &synth, 3200, sound, 0.0f, &fx); };
    auto big = [&](unsigned v) { return grav_plaits_has_big(v) && !dsp.asleep[v]; };
    auto on = [&](unsigned t) { synth_track_note_on(&synth, t, 48 + int(t), 100); };
    for (unsigned t = 0; t < 4; ++t) on(t);
    for (unsigned b = 0; b < 8; ++b) block();
    if (!big(0) || !big(1) || !dsp.asleep[2] || !dsp.asleep[3])
        return std::fprintf(stderr, "Four big voices at once: not the first two alone\n"), false;
    on(2);                                               // a new note: S1's, the oldest, gives its place
    for (unsigned b = 0; b < 6; ++b) block();
    if (!big(2) || !big(1) || !dsp.asleep[0])
        return std::fprintf(stderr, "A new big note did not take the oldest's place\n"), false;
    synth_track_note_off(&synth, 2, 50);
    on(3);                                               // one let go gives its place before one held
    for (unsigned b = 0; b < 6; ++b) block();
    if (!big(3) || !big(1))
        return std::fprintf(stderr, "A new big note did not take the place of the one let go\n"), false;
    for (unsigned t = 0; t < 4; ++t) synth_track_note_off(&synth, t, 48 + int(t));
    for (unsigned b = 0; b < 40; ++b) block();
    if (!synth_quiet(&synth)) return std::fprintf(stderr, "The big voices never came to rest\n"), false;
    on(0);                                               // asleep, both places other voices': one taken at once
    block();
    if (!big(0)) return std::fprintf(stderr, "An asleep voice kept its place from a new note\n"), false;
    std::puts("PASS: two places for the big engines, a voice moved out of one sounding on to the last bit");
    return true;
}

static bool preset_audio() {
    preset_bank_t bank;
    presets_init(&bank);
    unsigned count = 0;
    for (unsigned drum = 0; drum < 2; ++drum)
        for (unsigned e = 0; e < GRAV_ENGINE_ALL; ++e)
            for (int id = 0; id < int(PRESET_FACTORY); ++id) {
                preset_t preset;
                if (!preset_get(&bank, e, drum, id, &preset)) continue;
                grav_plaits_init();
                const unsigned voice = drum ? 4 : 0;
                grav_plaits_voice_engine(voice, e);
                grav_plaits_params_t p = {};
                p.note = drum ? (e == 13 || e == 24 ? 36 : 60) : 60;
                p.timbre = preset.osc[0] * 0.01f;
                p.morph = preset.osc[1] * 0.01f;
                p.harmonics = preset.osc[2] * 0.01f;
                for (unsigned k = 0; k < 3; ++k) p.shape[k] = preset.shape[k] * 0.01f;
                p.accent = 100.0f / 127.0f;
                float peak = 0;
                for (unsigned b = 0; b < 400; ++b) {
                    float out[24], aux[24];
                    p.strike = b == 0;
                    p.gate = b < 300;
                    grav_plaits_render(voice, &p, out, aux, 24);
                    for (unsigned k = 0; k < 24; ++k) {
                        if (!std::isfinite(out[k]) || !std::isfinite(aux[k])) {
                            std::fprintf(stderr, "Invalid factory audio engine=%u drum=%u preset=%d block=%u out=%g aux=%g\n",
                                         e, drum, id, b, out[k], aux[k]);
                            return false;
                        }
                        peak = std::fmax(peak, std::fabs(out[k]));
                    }
                }
                if (peak < 1e-9f) {
                    std::fprintf(stderr, "Silent factory audio engine=%u drum=%u preset=%d\n", e, drum, id);
                    return false;
                }
                ++count;
            }
    // A short drum, a long external release: idle saves must not wait forever on an envelope frozen asleep.
    synth_t synth;
    grav_engine_t dsp;
    synth_init(&synth);
    synth_envelopes(&synth, 0, 0, 0.7f, 20, 44100);
    grav_engine_init(&dsp);
    grav_dual_core = 0;
    grav_sound_t sound[SYNTH_TRACKS] = {};
    for (unsigned t = 0; t < 8; ++t) {
        sound[t].send = 1.0f;
        sound[t].gain = 1.0f;
    }
    for (unsigned t = 4; t < 8; ++t) {
        sound[t].engine = GRAV_ENGINE_BASS_DRUM;
        sound[t].timbre = 0.3f;
        sound[t].morph = 0.05f;
    }
    synth_track_note_on(&synth, 4, 36, 100);
    grav_fx_params_t fx = {};
    for (unsigned b = 0; b < 1000; ++b) {
        if (b == 2) synth_track_note_off(&synth, 4, 36);
        int32_t out[512];
        grav_engine_render_tracks(&dsp, out, 256, &synth, 3200, sound, 0, &fx);
    }
    if (grav_debug.active || !synth_quiet(&synth)) {
        std::fprintf(stderr, "A silent drum blocked idle saving\n");
        return false;
    }
    std::printf("PASS: %u factory presets produce finite nonzero audio; a finished drum permits idle saving\n", count);
    return true;
}

static std::vector<float> control_audio(unsigned e, grav_controls_t *c, unsigned context) {
    grav_plaits_init();
    grav_plaits_voice_engine(0, e);
    grav_plaits_params_t p = {};
    p.note = e == GRAV_ENGINE_BASS_DRUM ? 36 : 48 + context * 7;
    p.timbre = context == 0 ? 0.17f : context == 1 ? 0.47f : 0.87f;
    p.morph = 0.63f;
    p.harmonics = e == GRAV_ENGINE_SPEECH ? 1.0f : 0.42f;
    p.accent = 0.63f;
    p.controls = c;
    std::vector<float> result;
    for (unsigned b = 0; b < 1100; ++b) {
        p.strike = b % 200 == 0;
        p.gate = b % 200 < 140;
        float out[24], aux[24];
        grav_plaits_render(0, &p, out, aux, 24);
        for (unsigned j = 0; j < 24; ++j) {
            assert(std::isfinite(out[j]) && std::isfinite(aux[j]));
            result.push_back(out[j]); result.push_back(aux[j]);
        }
    }
    return result;
}
static bool all_controls() {
    unsigned checked = 0, failures = 0;
    for (unsigned e = 0; e < GRAV_ENGINE_COUNT; ++e) {
        grav_controls_t defaults;
        grav_controls_init(&defaults);
        const auto stock = control_audio(e, nullptr, 1);
        const auto automatic = control_audio(e, &defaults, 1);
        if (stock != automatic) {
            std::fprintf(stderr, "AUTO changed stock engine=%u\n", e);
            return false;
        }
        for (unsigned extreme = 0; extreme < 2; extreme++) {
            grav_controls_t limits = defaults;
            if (grav_controls_fm(e)) {
                grav_fm_patch(e, 42, limits.value);
                limits.flags = GRAV_CUSTOM_FM;
            }
            for (unsigned page = 0; page < grav_control_pages(e); page++)
                for (unsigned knob = 0; knob < 4; knob++) {
                    grav_control_info_t info;
                    if (grav_control_info(e, page, knob, &info)) grav_control_write(&limits, &info, extreme ? info.max : 0);
                }
            assert(grav_controls_valid(e, &limits));
            control_audio(e, &limits, 1);     // all minima/maxima together, including the FM envelopes/routing
        }
        if (grav_controls_fm(e)) continue;
        for (unsigned page = 0; page < grav_control_pages(e); ++page)
            for (unsigned knob = 0; knob < 4; ++knob) {
                grav_control_info_t info;
                if (!grav_control_info(e, page, knob, &info)) continue;
                bool changed = false;
                for (unsigned context = 0; context < 3 && !changed; ++context) {
                    grav_controls_t low = defaults, high = defaults;
                    if (e == GRAV_ENGINE_CHIPTUNE) { low.value[0] = high.value[0] = 1; low.value[1] = high.value[1] = 75; }
                    if (e == GRAV_ENGINE_PARTICLE && info.offset == 2) low.value[1] = high.value[1] = 80;
                    grav_control_write(&low, &info, info.max == 1 || info.kind == GC_STEP ? 0 : info.max / 10);
                    grav_control_write(&high, &info, info.max == 1 || info.kind == GC_STEP ? info.max : info.max * 9 / 10);
                    const auto a = control_audio(e, &low, context), b = control_audio(e, &high, context);
                    double energy = 0, difference = 0;
                    for (unsigned j = 0; j < a.size(); ++j) {
                        energy += double(a[j]) * a[j] + double(b[j]) * b[j];
                        difference += double(a[j] - b[j]) * (a[j] - b[j]);
                    }
                    changed = difference > 1e-12 && difference > energy * 1e-10;
                }
                if (!changed) {
                    std::fprintf(stderr, "No audible control path engine=%u page=%u knob=%u %s\n", e, page, knob, info.name);
                    ++failures;
                }
                ++checked;
            }
    }
    // Every audible byte of the DX Patch is mapped, including all six enable bits. Names are not sound controls.
    unsigned covered[156] = {}, fm_count = 0;
    grav_controls_t c;
    grav_controls_init(&c);
    grav_fm_patch(GRAV_ENGINE_SIX_OP_2, 42, c.value);
    c.flags = GRAV_CUSTOM_FM;
    assert(grav_controls_valid(GRAV_ENGINE_SIX_OP_2, &c));
    for (unsigned page = 0; page < grav_control_pages(GRAV_ENGINE_SIX_OP_2); ++page)
        for (unsigned knob = 0; knob < 4; ++knob) {
            grav_control_info_t info;
            if (!grav_control_info(GRAV_ENGINE_SIX_OP_2, page, knob, &info)) continue;
            const unsigned previous = grav_control_read(&c, &info);
            grav_control_write(&c, &info, info.max);
            assert(grav_control_read(&c, &info) == info.max && grav_controls_valid(GRAV_ENGINE_SIX_OP_2, &c));
            grav_control_write(&c, &info, previous);
            covered[info.offset]++;
            fm_count++;
        }
    for (unsigned i = 0; i < 145; ++i) assert(covered[i] == 1);
    assert(covered[155] == 6 && fm_count == 151);
    auto loud = c, quiet = c;
    loud.value[134] = quiet.value[134] = 31; // six parallel carriers
    for (unsigned op = 0; op < 6; ++op) {
        loud.value[21 * op + 16] = 99; quiet.value[21 * op + 16] = 0;
    }
    const auto a = control_audio(GRAV_ENGINE_SIX_OP_2, &loud, 1), b = control_audio(GRAV_ENGINE_SIX_OP_2, &quiet, 1);
    double loud_energy = 0, quiet_energy = 0;
    for (unsigned i = 0; i < a.size(); ++i) { loud_energy += double(a[i]) * a[i]; quiet_energy += double(b[i]) * b[i]; }
    assert(loud_energy > quiet_energy * 10 && loud_energy > 0.001);
    // Editing the first operator on an already-held factory note must switch to the editable patch immediately;
    // subsequent edits refresh it, and returning PATCH to AUTO switches the held note back to the factory bank.
    grav_plaits_init(); grav_plaits_voice_engine(0, GRAV_ENGINE_SIX_OP_2);
    grav_controls_t live; grav_controls_init(&live);
    grav_plaits_params_t held = {};
    held.note = 60; held.timbre = 0.7f; held.morph = 0.5f; held.harmonics = 0.42f;
    held.accent = 0.8f; held.gate = 1; held.controls = &live;
    double edited_energy = 0, muted_energy = 0, restored_energy = 0;
    for (unsigned block = 0; block < 450; block++) {
        held.strike = block == 0;
        if (block == 100) live = loud;
        if (block == 200) live = quiet;
        if (block == 320) grav_controls_init(&live);
        float out[24], aux[24]; grav_plaits_render(0, &held, out, aux, 24);
        for (unsigned j = 0; j < 24; j++) {
            const double energy = double(out[j]) * out[j];
            if (block > 110 && block < 190) edited_energy += energy;
            if (block > 210 && block < 310) muted_energy += energy;
            if (block > 330) restored_energy += energy;
        }
    }
    assert(edited_energy > muted_energy * 10 && restored_energy > muted_energy * 10 && edited_energy > 0.001);
    std::printf("%s: %u non-FM advanced controls have audible paths; all 151 FM fields mapped, operator levels reach DSP\n",
                failures ? "FAIL" : "PASS", checked);
    return failures == 0;
}

// (0.63) a 6-OP voice's LFO stepped with no patch yet (as the engine steps its inner voices' before a first note):
// at Init's 0.1 a sample it went 1.2 a block, 1 taken off (dsp/fm/lfo.h), so its phase grew without end, and a
// patch whose LFO is not reset at the key began thousands of cycles in: its level and pitch modulation thousands of
// times their depth, and no number out of the operators
static bool six_op_idle_lfo() {
    plaits::fm::Lfo lfo;
    lfo.Init(44100.0f);
    for (unsigned block = 0; block < 12000; ++block) lfo.Step(12.0f);
    plaits::fm::Patch::ModulationParameters m = {};
    m.rate = 35; m.delay = 0; m.pitch_mod_depth = 99; m.amp_mod_depth = 99; m.reset_phase = 0; m.waveform = 0;
    m.pitch_mod_sensitivity = 7;
    lfo.Set(m);
    lfo.Reset();
    float amp = 0.0f, pitch = 0.0f;
    for (unsigned block = 0; block < 4000; ++block) {
        lfo.Step(12.0f);
        amp = std::max(amp, std::fabs(lfo.amp_mod()));
        pitch = std::max(pitch, std::fabs(lfo.pitch_mod()));
    }
    const bool ok = amp <= 0.9901f && pitch <= 0.9901f && amp > 0.5f && pitch > 0.05f;   // (half the wave, x 2 at 7)
    std::printf("%s: a 6-OP LFO stepped with no patch, then given one: its level modulation %.3f at most (0.99), "
                "its pitch's %.3f (0.99)\n", ok ? "PASS" : "FAIL", double(amp), double(pitch));
    return ok;
}

static void short_strikes() {
    grav_plaits_init();
    for (unsigned phase = 1; phase <= 12; ++phase) {
        for (unsigned n = 1; n <= 12; ++n) {
            grav_plaits_voice_engine(4, GRAV_ENGINE_SNARE_DRUM);
            grav_plaits_voice_engine(4, GRAV_ENGINE_BASS_DRUM);
            grav_plaits_params_t p = {};
            p.note = 36;
            p.timbre = p.morph = p.harmonics = 0.5f;
            p.accent = 1;
            float out[24], aux[24], peak = 0;
            grav_plaits_render(4, &p, out, aux, phase);
            p.strike = p.gate = 1;
            grav_plaits_render(4, &p, out, aux, n);
            assert(grav_plaits_pending(4) == (phase + n <= 12));
            p.strike = p.gate = 0;
            for (unsigned k = 0; k < 24; ++k) {
                grav_plaits_render(4, &p, out, aux, 24);
                for (float sample : out) peak = std::max(peak, std::fabs(sample));
            }
            assert(peak > 0.01f && !grav_plaits_pending(4));
        }
    }
    std::puts("PASS: KICK at all 144 FIFO phases and short span lengths");
}

static void fader_glide() {
    synth_t synth;
    grav_engine_t dsp;
    synth_init(&synth);
    synth_envelopes(&synth, 0, 0, 0.7f, 1, 44100);
    grav_engine_init(&dsp);
    grav_dual_core = 0;
    grav_sound_t sound[SYNTH_TRACKS] = {};
    grav_fx_params_t fx = {};
    int32_t out[512];
    auto render = [&](unsigned n) {
        grav_engine_render_tracks(&dsp, out, n, &synth, 3200, sound, 0, &fx);
    };
    synth_track_note_on(&synth, 0, 60, 100);
    sound[0].manual_gain = 1;
    sound[0].gain = 1.0f;
    render(256);
    unsigned v = 0;
    while (v < SYNTH_VOICES_MAX && !synth.voice[v].gate) ++v;
    assert(v < SYNTH_VOICES_MAX && dsp.fader[v] == 1 && !dsp.ramp[v]);
    sound[0].gain = 0;
    render(44);
    assert(dsp.ramp[v] == 44 && std::fabs(dsp.fader[v] - 0.5f) < 1e-6f);
    render(43);
    assert(dsp.ramp[v] == 1);
    render(1);
    assert(!dsp.ramp[v] && dsp.fader[v] == 0);
    sound[0].gain = 1;
    render(12);
    assert(dsp.ramp[v] == 76);
    sound[0].manual_gain = 0;
    sound[0].gain = 0.25f;
    render(1);
    assert(!dsp.ramp[v] && dsp.fader[v] == 0.25f);
    std::puts("PASS: split fader glide and immediate volume locks");
}

int main() {
    for (bool fx : {false, true}) {
        auto mix = [fx](bool dual, unsigned mode) {
            return render(GRAV_ENGINE_WAVESHAPING, 4, fx, dual, false, false, false,
                          true, false, 1, false, false, 0, 0, mode);
        };
        auto dry = mix(false, 0);
        assert(dry == mix(true, 3) && dry == mix(true, 4));
        for (unsigned mode : {1u, 2u}) {
            auto duck = mix(false, mode);
            assert(duck != dry && duck == mix(true, mode));
        }
    }
    std::puts("PASS: shared and mutual detectors, FX, bypass and dual-core equality");
    fader_glide();
    short_strikes();
    if (!six_op_idle_lfo()) return 1;
    if (!all_controls()) return 1;
    if (!preset_audio()) return 1;
    if (!start_clicks()) return 1;
    if (!shed_fade()) return 1;
    if (!engine_later()) return 1;
    if (!voice_places()) return 1;
    if (!drum_k3()) return 1;
    // Retrigger a still-audible envelope, then shorten a release which is already in progress.
    envelope_t envelope;
    envelope_init(&envelope);
    envelope_set(&envelope, 0.0f, 0.0f, 0.7f, 1.0f, 1000.0f);
    envelope_note_on(&envelope);
    envelope_process(&envelope); envelope_process(&envelope);
    envelope_set(&envelope, 2.0f, 0.0f, 0.7f, 1.0f, 1000.0f);
    envelope_note_on(&envelope);
    for (unsigned i = 0; i < 4; ++i) envelope_process(&envelope);
    assert(envelope.level < 0.002f);
    for (unsigned i = 0; i < 100; ++i) envelope_process(&envelope);
    envelope_note_off(&envelope);
    for (unsigned i = 0; i < 10; ++i) envelope_process(&envelope);
    assert(envelope.level > 0.0f);
    envelope_set(&envelope, 2.0f, 0.0f, 0.7f, 0.0f, 1000.0f);
    assert(envelope_process(&envelope) == 0.0f && envelope.stage == ENV_IDLE);
    if (!six_op_controls()) return 1;
    unsigned comparisons = 0;
    for (unsigned e = 0; e < GRAV_ENGINE_COUNT; ++e) {
        for (unsigned voices = 1; voices <= 5; ++voices) {   // 5: the four synth voices and the four drums'
            const bool drums = voices > 4;
            for (bool fx : {false, true}) {
                const auto reference = render(e, drums ? 4 : voices, fx, false, false, false, false, drums);
                for (unsigned mode = 0; mode < 4; ++mode) {
                    const auto actual = render(e, drums ? 4 : voices, fx, true, mode == 1, mode == 2, mode == 3, drums);
                    if (actual != reference) {
                        std::fprintf(stderr, "Mismatch engine=%u voices=%u drums=%d fx=%d mode=%u\n", e,
                                     drums ? 4 : voices, drums, fx, mode);
                        return 1;
                    }
                    ++comparisons;
                }
            }
        }
    }
    for (unsigned e = 0; e < GRAV_ENGINE_COUNT; e++)
        for (bool fx : {false, true}) {
            const auto reference = render(e, 4, fx, false, false, false, false, true, true);
            const auto actual = render(e, 4, fx, true, false, false, false, true, true);
            if (reference != actual) {
                std::fprintf(stderr, "Extended control dual-core mismatch engine=%u fx=%d\n", e, fx);
                return 1;
            }
            ++comparisons;
        }
    // (0.26) each track its own share through the effect: the same on one core or two; sent none, the effect hears
    // nothing and every track goes past it: as with the effect off
    for (unsigned e = 0; e < GRAV_ENGINE_COUNT; e += 5)
        for (bool fx : {false, true}) {
            const auto reference = render(e, 4, fx, false, false, false, false, true, false, -1.0f);
            const auto actual = render(e, 4, fx, true, false, false, false, true, false, -1.0f);
            if (reference != actual) {
                std::fprintf(stderr, "Track send dual-core mismatch engine=%u fx=%d\n", e, fx);
                return 1;
            }
            ++comparisons;
        }
    {
        const auto past = render(3, 4, true, false, false, false, false, true, false, 0.0f);
        const auto off = render(3, 4, false, false, false, false, false, true, false, 1.0f);
        const auto through = render(3, 4, true, false, false, false, false, true, false, 1.0f);
        if (past != off || through == off) {
            std::fprintf(stderr, "Track send 0 is not the effect bypassed (or 1 not through it)\n");
            return 1;
        }
    }
    // (0.52) the synth tracks' filters, each voice its own: the same on one core or two, and heard
    for (unsigned e = 0; e < GRAV_ENGINE_COUNT; e += 3)
        for (bool fx : {false, true}) {
            const auto reference = render(e, 4, fx, false, false, false, false, true, false, 1.0f, true);
            for (unsigned mode = 0; mode < 4; ++mode) {
                const auto actual = render(e, 4, fx, true, mode == 1, mode == 2, mode == 3, true, false, 1.0f, true);
                if (actual != reference) {
                    std::fprintf(stderr, "Filter dual-core mismatch engine=%u fx=%d mode=%u\n", e, fx, mode);
                    return 1;
                }
                ++comparisons;
            }
            if (reference == render(e, 4, fx, false, false, false, false, true)) {
                std::fprintf(stderr, "The filter changes nothing: engine=%u fx=%d\n", e, fx);
                return 1;
            }
        }
    // (0.52) the mixer's filter on each track (after the envelope, each voice its own): the same on one core or two
    for (unsigned e = 1; e < GRAV_ENGINE_COUNT; e += 4)
        for (bool fx : {false, true}) {
            const auto reference = render(e, 4, fx, false, false, false, false, true, false, -1.0f, e & 2u, true);
            for (unsigned mode = 0; mode < 4; ++mode) {
                const auto actual = render(e, 4, fx, true, mode == 1, mode == 2, mode == 3, true, false, -1.0f, e & 2u, true);
                if (actual != reference) {
                    std::fprintf(stderr, "Mixer filter dual-core mismatch engine=%u fx=%d mode=%u\n", e, fx, mode);
                    return 1;
                }
                ++comparisons;
            }
            if (reference == render(e, 4, fx, false, false, false, false, true, false, -1.0f, e & 2u)) {
                std::fprintf(stderr, "The mixer's filter changes nothing: engine=%u fx=%d\n", e, fx);
                return 1;
            }
        }
    // (0.62) VEL on the filters and WIDTH on the synth tracks (each its place): the same on one core or two, and heard
    g_vel = 24.0f;
    g_width = 0.6f;
    for (unsigned e = 2; e < GRAV_ENGINE_COUNT; e += 5)
        for (bool fx : {false, true}) {
            const auto reference = render(e, 4, fx, false, false, false, false, true, false, -1.0f, true);
            for (unsigned mode = 0; mode < 4; ++mode) {
                const auto actual = render(e, 4, fx, true, mode == 1, mode == 2, mode == 3, true, false, -1.0f, true);
                if (actual != reference) {
                    std::fprintf(stderr, "VEL/WIDTH dual-core mismatch engine=%u fx=%d mode=%u\n", e, fx, mode);
                    return 1;
                }
                ++comparisons;
            }
        }
    {
        const auto wide = render(2, 4, false, false, false, false, false, true, false, 0.0f, true);
        g_width = 0.0f;
        const auto narrow = render(2, 4, false, false, false, false, false, true, false, 0.0f, true);
        g_vel = 0.0f;
        bool apart = false, same = true;   // (WIDTH 0: left and right alike, the tracks in the centre)
        for (size_t i = 0; i + 1 < wide.size(); i += 2) {
            apart |= wide[i] != wide[i + 1];
            same &= narrow[i] == narrow[i + 1];
        }
        if (!apart || !same) {
            std::fprintf(stderr, "WIDTH: its sides apart %d, none alike %d\n", apart, same);
            return 1;
        }
    }
    // (0.71) CHARACTER (each TYPE) and SUB (each WAVE), with DRIFT: the same on one core or two, and heard
    for (unsigned type = 0; type < 4; ++type) {
        const unsigned e = 1 + 6 * type;
        const auto plain = render(e, 4, type & 1u, false, false, false, false, true, false, 1.0f, type >= 2);
        g_drive = 0.25f + 0.25f * float(type);
        g_type = uint8_t(type);
        g_sub = type == 3 ? 0.0f : 0.8f;
        g_wave = uint8_t(type % 3);
        g_oct = uint8_t(type);
        g_drift = type & 1u ? 1.0f : 0.0f;
        const auto reference = render(e, 4, type & 1u, false, false, false, false, true, false, 1.0f, type >= 2);
        for (unsigned mode = 0; mode < 4; ++mode) {
            const auto actual = render(e, 4, type & 1u, true, mode == 1, mode == 2, mode == 3, true, false, 1.0f, type >= 2);
            if (actual != reference) {
                std::fprintf(stderr, "CHARACTER dual-core mismatch type=%u mode=%u\n", type, mode);
                return 1;
            }
            ++comparisons;
        }
        g_drive = g_sub = g_drift = 0.0f;
        g_type = g_wave = g_oct = 0;
        if (reference == plain) {
            std::fprintf(stderr, "CHARACTER changes nothing: type=%u\n", type);
            return 1;
        }
    }
    // (0.72) UNISON on S1 (4 voices: two stacks of 2, one of 4), DETUNE and SPREAD: the same on one core or two, heard
    for (unsigned u = 0; u < 3; ++u) {
        const unsigned e = 2 + 5 * u;
        const auto plain = render(e, 4, u == 1, false, false, false, false, true, false, 1.0f, u == 2);
        g_unison = uint8_t(u == 0 ? 2 : 4);
        g_detune = 0.08f + 0.2f * float(u);
        g_spread = u == 1 ? 0.0f : 0.5f + 0.5f * float(u == 2);
        const auto reference = render(e, 4, u == 1, false, false, false, false, true, false, 1.0f, u == 2);
        for (unsigned mode = 0; mode < 4; ++mode) {
            const auto actual = render(e, 4, u == 1, true, mode == 1, mode == 2, mode == 3, true, false, 1.0f, u == 2);
            if (actual != reference) {
                std::fprintf(stderr, "UNISON dual-core mismatch u=%u mode=%u\n", u, mode);
                return 1;
            }
            ++comparisons;
        }
        g_unison = 1;
        g_detune = g_spread = 0.0f;
        if (reference == plain) {
            std::fprintf(stderr, "UNISON changes nothing: u=%u\n", u);
            return 1;
        }
    }
    // (0.72) the filters' models, LADDER, ACID, DIRTY, each track another, their resonance some and at its top: the
    // same on one core or two, and none the SVF's
    for (unsigned m = 1; m <= 3; ++m) {
        const unsigned e = 1 + 7 * m;
        g_damp = m == 2 ? 0.03125f : 0.35f;
        const auto svf = render(e, 4, m == 3, false, false, false, false, true, false, 1.0f, true);
        g_model = m;
        const auto reference = render(e, 4, m == 3, false, false, false, false, true, false, 1.0f, true);
        for (unsigned mode = 0; mode < 4; ++mode) {
            const auto actual = render(e, 4, m == 3, true, mode == 1, mode == 2, mode == 3, true, false, 1.0f, true);
            if (actual != reference) {
                std::fprintf(stderr, "filter model dual-core mismatch m=%u mode=%u\n", m, mode);
                return 1;
            }
            ++comparisons;
        }
        g_model = 0;
        g_damp = 0.35f;
        if (reference == svf) {
            std::fprintf(stderr, "filter models change nothing: m=%u\n", m);
            return 1;
        }
    }
    for (bool fx : {false, true}) {
        const auto dry = render(2, 4, fx, false, false, false, false, true);
        for (float drive : {0.0f, 0.3f, 1.0f})
            for (float blend : {0.0f, 0.75f, 1.0f}) {
                const auto single = render(2, 4, fx, false, false, false, false, true, false, 1, false, false, drive, blend);
                const auto dual = render(2, 4, fx, true, false, false, true, true, false, 1, false, false, drive, blend);
                assert(single == dual);
                assert((single == dry) == (!drive || !blend));
                ++comparisons;
            }
    }
    assert(dispatched > 0 && overlaps > 0);
    std::printf("PASS: %u bit-exact comparisons (960 stock + 48 extended controls and drum clicks + 10 track sends + 64 filters + 48 mixer filters + 40 VEL and WIDTH + 16 CHARACTER and SUB + 12 UNISON + 12 filter models + 18 master) across 24 engines, 1..4 voices and 4 + 4 drums, FX off/on; send 0 bypasses the effect; WIDTH apart, none alike; "
                "%u real worker jobs, %u overlap observations\n", comparisons, dispatched, overlaps.load());
}
