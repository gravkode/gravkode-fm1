/* Mutable Instruments Plaits' engines for Terykons: built, chosen and rendered here for the C side (grav_plaits.h) */
#include <new>
#include <cstring>
#include <cstddef>

#include "grav_plaits.h"
#include "grav_drums.h"

#include "plaits/dsp/dsp.h"
#include "plaits/dsp/engine/additive_engine.h"
#include "plaits/dsp/engine/bass_drum_engine.h"
#include "plaits/dsp/engine/chord_engine.h"
#include "plaits/dsp/engine/fm_engine.h"
#include "plaits/dsp/engine/grain_engine.h"
#include "plaits/dsp/engine/hi_hat_engine.h"
#include "plaits/dsp/engine/modal_engine.h"
#include "plaits/dsp/engine/noise_engine.h"
#include "plaits/dsp/engine/particle_engine.h"
#include "plaits/dsp/engine/snare_drum_engine.h"
#include "plaits/dsp/engine/speech_engine.h"
#include "plaits/dsp/engine/string_engine.h"
#include "plaits/dsp/engine/swarm_engine.h"
#include "plaits/dsp/engine/virtual_analog_engine.h"
#include "plaits/dsp/engine/waveshaping_engine.h"
#include "plaits/dsp/engine/wavetable_engine.h"
#include "plaits/dsp/engine2/chiptune_engine.h"
#include "plaits/dsp/engine2/phase_distortion_engine.h"
#include "plaits/dsp/engine2/six_op_engine.h"
#include "plaits/dsp/engine2/string_machine_engine.h"
#include "plaits/dsp/engine2/virtual_analog_vcf_engine.h"
#include "plaits/dsp/engine2/wave_terrain_engine.h"
#include "plaits/resources.h"
#include "plaits/dsp/speech/lpc_speech_synth_words.h"
#include "stmlib/utils/buffer_allocator.h"
#include "stmlib/utils/random.h"

static_assert(GRAV_PLAITS_BLOCK >= plaits::kBlockSize, "grav_plaits.h: a chunk renders a block at least");
static_assert(sizeof(plaits::fm::Patch) == GRAV_CONTROL_BYTES && offsetof(plaits::fm::Patch, algorithm) == 134 &&
              offsetof(plaits::fm::Patch, transpose) == 144 && offsetof(plaits::fm::Patch, active_operators) == 155,
              "sound/controls.c: FM patch byte layout");

#ifdef PLAT_HOST
#define GRAV_POOL
#else
#define GRAV_POOL __attribute__((section(".pool")))   /* the FM-1's RAM for big buffers (plat.h PLAT_POOL) */
#endif

namespace {

// What a note does to an engine's trigger input, as on Plaits:
enum Mode : uint8_t {
  FREE,    // nothing patched: it sounds as long as the note (most engines do not read the trigger at all)
  BOWED,   // struck when a note begins, then excited on while it is held (unpatched), and let ring once let go
  GATE,    // a gate patched: rising edge and high while held (drums, the 6-op FM's envelopes, spoken words)
};

struct Info {
  const char* name;                 // on the screen, 10 characters at most
  Mode mode;
  bool own_envelope;                // shaped by an envelope of its own (Plaits' "already enveloped"): Terykons'
                                    // envelope leaves it (Modal and String keep it: they sound on while held)
  float gain;                       // its level among the others: measured in the host simulator at the defaults
                                    // (TIMBRE 65, MORPH 50, HARMONICS 75, C4 at velocity 100), the RMS while held
                                    // brought to about -34 dB, the first three's (kept at 1); a drum by its peak
  const char* knob[3];              // its K1..K3 (Plaits' TIMBRE, MORPH, HARMONICS), by what each does (0.21)
};

// By engine_id. Constant data only: the FM-1 runs no C++ static constructors, so nothing here may need one.
const Info info[] = {
  /* WAVESHAPING      */ { "WAVESHAPE",  FREE,  false, 1.0f,  {"FOLD", "ASYMMETRY", "CURVE"} },
  /* FM               */ { "FM 2-OP",    FREE,  false, 1.0f,  {"INDEX", "FEEDBACK", "RATIO"} },
  /* VIRTUAL_ANALOG   */ { "ANALOG",     FREE,  false, 1.0f,  {"SQUARE", "SAW", "DETUNE"} },
  /* MODAL            */ { "MODAL",      BOWED, false, 0.16f, {"EXCITE", "DECAY", "MATERIAL"} },
  /* GRAIN            */ { "GRAIN",      FREE,  false, 1.75f, {"FORMANT", "WIDTH", "RATIO"} },
  /* ADDITIVE         */ { "ADDITIVE",   FREE,  false, 1.55f, {"PEAK", "SHAPE", "BUMPS"} },
  /* WAVETABLE        */ { "WAVETABLE",  FREE,  false, 1.7f,  {"ROW", "COLUMN", "BANK"} },
  /* CHORDS           */ { "CHORDS",     FREE,  false, 1.0f,  {"INVERSION", "WAVE", "CHORD"} },
  /* SPEECH           */ { "SPEECH",     GATE,  false, 2.0f,  {"SPECIES", "PHONEME", "BANK"} },
  /* SWARM            */ { "SWARM",      FREE,  false, 4.5f,  {"DENSITY", "LENGTH", "RANDOM"} },
  /* NOISE            */ { "NOISE",      FREE,  false, 0.72f, {"CLOCK", "RESONANCE", "FILTER"} },
  /* PARTICLE         */ { "PARTICLE",   GATE,  false, 3.0f,  {"DENSITY", "FILTER", "RANDOM"} },
  /* STRING           */ { "STRING",     BOWED, false, 0.62f, {"EXCITE", "DECAY", "MATERIAL"} },
  /* BASS_DRUM        */ { "KICK",       GATE,  true,  2.5f,  {"TONE", "DECAY", "PUNCH"} },
  /* SNARE_DRUM       */ { "SNARE",      GATE,  true,  1.5f,  {"TONE", "DECAY", "SNAPPY"} },
  /* HI_HAT           */ { "HI-HAT",     GATE,  true,  2.2f,  {"TONE", "DECAY", "NOISE"} },
  /* VA_VCF           */ { "VA VCF",     FREE,  false, 0.85f, {"CUTOFF", "WAVE", "RESONANCE"} },
  /* PHASE_DISTORTION */ { "PHASE DIST", FREE,  false, 0.73f, {"AMOUNT", "ASYMMETRY", "FREQUENCY"} },
  // FM operator envelopes shape the patch's timbre; the app's ENV still shapes its final amplitude.
  /* SIX_OP_1         */ { "6-OP FM 1",  GATE,  false, 1.8f,  {"BRIGHTNESS", "ENVELOPE", "PATCH"} },
  /* SIX_OP_2         */ { "6-OP FM 2",  GATE,  false, 1.8f,  {"BRIGHTNESS", "ENVELOPE", "PATCH"} },
  /* SIX_OP_3         */ { "6-OP FM 3",  GATE,  false, 1.8f,  {"BRIGHTNESS", "ENVELOPE", "PATCH"} },
  /* WAVE_TERRAIN     */ { "TERRAIN",    FREE,  false, 1.65f, {"RADIUS", "OFFSET", "TERRAIN"} },
  /* STRING_MACHINE   */ { "STRING MCH", FREE,  false, 3.3f,  {"CHORUS", "WAVE", "CHORD"} },
  /* CHIPTUNE         */ { "CHIPTUNE",   FREE,  false, 1.0f,  {"ARPEGGIO", "PULSE", "CHORD"} },
  // a drum voice's alone (dsp/grav_drums.h): Plaits' second models, brought to the first ones' peaks (measured at
  // the kit's defaults: C2, G3, C4 at velocity 100)
  /* SYN_KICK         */ { "SYN KICK",   GATE,  true,  1.62f, {"TONE", "DECAY", "PUNCH"} },
  /* SYN_SNARE        */ { "SYN SNARE",  GATE,  true,  1.84f, {"TONE", "DECAY", "SNAPPY"} },
  /* RING_HAT         */ { "RING HAT",   GATE,  true,  1.21f, {"TONE", "DECAY", "NOISE"} },
};
static_assert(sizeof(info) / sizeof(info[0]) == GRAV_ENGINE_ALL, "an Info for each engine");

// (1.10) The 6-op FM's three patch banks: the simulator's and the browser's as compiled in, an FM-1's in the flash beside
// the image (app/beside.c); null: not there, those engines are silent.
#ifdef PLAT_HOST
const uint8_t* fm_banks[3] = { plaits::syx_bank_0, plaits::syx_bank_1, plaits::syx_bank_2 };
#else
const uint8_t* fm_banks[3];
#endif
const uint8_t* fm_bank(uint32_t engine) {
  return engine >= GRAV_ENGINE_SIX_OP_1 && engine <= GRAV_ENGINE_SIX_OP_3 ? fm_banks[engine - GRAV_ENGINE_SIX_OP_1] : nullptr;
}

// ALGO's order: Plaits' own, its first sixteen engines, then the eight of its 1.2 firmware.
const uint8_t order[] = {
  GRAV_ENGINE_VIRTUAL_ANALOG, GRAV_ENGINE_WAVESHAPING, GRAV_ENGINE_FM, GRAV_ENGINE_GRAIN, GRAV_ENGINE_ADDITIVE,
  GRAV_ENGINE_WAVETABLE, GRAV_ENGINE_CHORDS, GRAV_ENGINE_SPEECH, GRAV_ENGINE_SWARM, GRAV_ENGINE_NOISE,
  GRAV_ENGINE_PARTICLE, GRAV_ENGINE_STRING, GRAV_ENGINE_MODAL, GRAV_ENGINE_VA_VCF, GRAV_ENGINE_PHASE_DISTORTION,
  GRAV_ENGINE_SIX_OP_1, GRAV_ENGINE_SIX_OP_2, GRAV_ENGINE_SIX_OP_3, GRAV_ENGINE_WAVE_TERRAIN, GRAV_ENGINE_STRING_MACHINE, GRAV_ENGINE_CHIPTUNE,
  // (1.14) not chosen on a synth track any more, D1..D4's; a pattern or a sound saved with one there plays on
  GRAV_ENGINE_BASS_DRUM, GRAV_ENGINE_SNARE_DRUM, GRAV_ENGINE_HI_HAT,
};
static_assert(sizeof(order) == GRAV_ENGINE_COUNT, "each engine once in ALGO's order");

constexpr size_t Larger(size_t a, size_t b) { return a > b ? a : b; }

template<typename T>
constexpr size_t LargestSize() { return sizeof(T); }
template<typename T, typename U, typename... Rest>
constexpr size_t LargestSize() { return Larger(sizeof(T), LargestSize<U, Rest...>()); }

template<typename T>
constexpr size_t LargestAlign() { return alignof(T); }
template<typename T, typename U, typename... Rest>
constexpr size_t LargestAlign() { return Larger(alignof(T), LargestAlign<U, Rest...>()); }

#define GRAV_ENGINE_TYPES plaits::WaveshapingEngine, plaits::FMEngine, plaits::VirtualAnalogEngine, \
  plaits::ModalEngine, plaits::GrainEngine, plaits::AdditiveEngine, plaits::WavetableEngine, plaits::ChordEngine, \
  plaits::SpeechEngine, plaits::SwarmEngine, plaits::NoiseEngine, plaits::ParticleEngine, plaits::StringEngine, \
  plaits::BassDrumEngine, plaits::SnareDrumEngine, plaits::HiHatEngine, plaits::VirtualAnalogVCFEngine, \
  plaits::PhaseDistortionEngine, plaits::SixOpEngine, plaits::WaveTerrainEngine, plaits::StringMachineEngine, \
  plaits::ChiptuneEngine
const size_t kSlotSize = LargestSize<GRAV_ENGINE_TYPES>();
const size_t kSlotAlign = LargestAlign<GRAV_ENGINE_TYPES>();

// Each voice's RAM for its engine's Init, as much as Plaits gives its own: Particle takes it all (its diffuser's
// 8192 16-bit samples: 16,384 B, the same on the FM-1 and the host), String 15 KB, Speech 14, the 6-op FM 5, the
// string machine 4; tests/engines.txt checks every engine's share. (20 KB until 0.63: 4 KB a voice nothing took.)
// (1.8) Only those first three need a big place (GRAV_ENGINE_BIG): two big and two small ones, a voice's place its own
// until another needs it (grav_plaits_room)
const size_t kVoiceRam = 16 * 1024;
const size_t kSmallRam = 5632;
const uint32_t kSmallPlaces = GRAV_BIG_VOICES - GRAV_BIG_PLACES;

// A drum voice's: Terykons' drums (a few hundred bytes each; the hi-hat Init takes 96 bytes of RAM)
#define GRAV_DRUM_TYPES grav::Kick, grav::Snare, grav::Hat
const size_t kDrumSlotSize = LargestSize<GRAV_DRUM_TYPES>();
const size_t kDrumSlotAlign = LargestAlign<GRAV_DRUM_TYPES>();
const size_t kDrumRam = 2 * plaits::kBlockSize * sizeof(float);  // Hat::Init, Kick and Snare use none
const uint32_t kDrumVoices = GRAV_VOICES - GRAV_BIG_VOICES;

// A voice's engine. The FM-1 runs no C++ static constructors (its link keeps no .init_array), so an engine can't
// be a static object (its vtable pointer would stay zero, and the first virtual call jump to nowhere): it is built
// in the voice's slot (placement new) whenever the voice takes up an engine.
//
// The engines run as on Plaits: kBlockSize (12) samples at a time, always. Some count on it: the 6-op FM renders
// its two voices staggered over blocks of one size, in a scratch buffer six blocks long (24 overran it: the voice
// after a bank change was silent). The FM-1's blocks (256) are no multiple of 12, so the engine's blocks go
// through a FIFO, each sample at most 11 late (0.25 ms).
struct Voice {
  unsigned char* slot;               // where its engine is built, and its RAM (a synth voice's big, a drum's small)
  size_t slot_size;
  char* ram;
  size_t ram_size;
  uint32_t place;                    // (1.8) a synth voice's: 0.. big ones, from GRAV_BIG_PLACES on small ones
  plaits::Engine* engine;
  float fifo_out[plaits::kBlockSize];
  float fifo_aux[plaits::kBlockSize];
  uint32_t fifo_read;                // kBlockSize: all read, the next sample wants a new block
  bool fifo_enveloped;
  bool pending;
  bool due;                          // (0.90) asleep, its track's engine changed meanwhile: built afresh as it wakes
  grav_plaits_params_t attack;
  grav_controls_t attack_controls;
  uint32_t random_state;             // voice-local stream: independent of scheduling and of Beads
  uint32_t id;                       // the engine built in it (GRAV_ENGINE_*; GRAV_ENGINE_ALL: none yet)
  uint32_t ram_used;                 // bytes of its RAM the engine's Init took
  grav::Drum* drum;                  // a drum voice's drum (its SHAPE knobs set before each block), or none
};

// The voices (plain data, no constructors), with the synth slots and scratch in the pool,
// the drum voices' in the RAM (separate scratch per drum)
Voice voices[GRAV_VOICES];
alignas(kSlotAlign) unsigned char voice_slot[GRAV_BIG_VOICES][kSlotSize] GRAV_POOL;
char big_ram[GRAV_BIG_PLACES][kVoiceRam] __attribute__((aligned(8))) GRAV_POOL;
char small_ram[kSmallPlaces][kSmallRam] __attribute__((aligned(8))) GRAV_POOL;
alignas(kDrumSlotAlign) unsigned char drum_slot[kDrumVoices][kDrumSlotSize];
char drum_ram[kDrumVoices][kDrumRam] __attribute__((aligned(8)));

static_assert(GRAV_VOICES > GRAV_BIG_VOICES, "drum voices after the synth's");

bool initialized;

// A drum voice's drum, Terykons' (dsp/grav_drums.h): the first model or the second
__attribute__((noinline, minsize)) grav::Drum* BuildDrum(uint32_t engine, void* slot) {
  switch (engine) {
    case GRAV_ENGINE_SYN_KICK: return new (slot) grav::Kick(true);
    case GRAV_ENGINE_SNARE_DRUM: return new (slot) grav::Snare(false);
    case GRAV_ENGINE_SYN_SNARE: return new (slot) grav::Snare(true);
    case GRAV_ENGINE_HI_HAT: return new (slot) grav::Hat(false);
    case GRAV_ENGINE_RING_HAT: return new (slot) grav::Hat(true);
    default: return new (slot) grav::Kick(false);
  }
}

// An engine built in a slot (the 6-op FM's three banks are one engine with three sets of user data, as on Plaits).
__attribute__((noinline, minsize)) plaits::Engine* Build(uint32_t engine, void* slot) {
  switch (engine) {
    case GRAV_ENGINE_FM: return new (slot) plaits::FMEngine();
    case GRAV_ENGINE_VIRTUAL_ANALOG: return new (slot) plaits::VirtualAnalogEngine();
    case GRAV_ENGINE_MODAL: return new (slot) plaits::ModalEngine();
    case GRAV_ENGINE_GRAIN: return new (slot) plaits::GrainEngine();
    case GRAV_ENGINE_ADDITIVE: return new (slot) plaits::AdditiveEngine();
    case GRAV_ENGINE_WAVETABLE: return new (slot) plaits::WavetableEngine();
    case GRAV_ENGINE_CHORDS: return new (slot) plaits::ChordEngine();
    case GRAV_ENGINE_SPEECH: return new (slot) plaits::SpeechEngine();
    case GRAV_ENGINE_SWARM: return new (slot) plaits::SwarmEngine();
    case GRAV_ENGINE_NOISE: return new (slot) plaits::NoiseEngine();
    case GRAV_ENGINE_PARTICLE: return new (slot) plaits::ParticleEngine();
    case GRAV_ENGINE_STRING: return new (slot) plaits::StringEngine();
    case GRAV_ENGINE_BASS_DRUM: return new (slot) plaits::BassDrumEngine();
    case GRAV_ENGINE_SNARE_DRUM: return new (slot) plaits::SnareDrumEngine();
    case GRAV_ENGINE_HI_HAT: return new (slot) plaits::HiHatEngine();
    case GRAV_ENGINE_VA_VCF: return new (slot) plaits::VirtualAnalogVCFEngine();
    case GRAV_ENGINE_PHASE_DISTORTION: return new (slot) plaits::PhaseDistortionEngine();
    case GRAV_ENGINE_SIX_OP_1:
    case GRAV_ENGINE_SIX_OP_2:
    case GRAV_ENGINE_SIX_OP_3: return new (slot) plaits::SixOpEngine();
    case GRAV_ENGINE_WAVE_TERRAIN: return new (slot) plaits::WaveTerrainEngine();
    case GRAV_ENGINE_STRING_MACHINE: return new (slot) plaits::StringMachineEngine();
    case GRAV_ENGINE_CHIPTUNE: return new (slot) plaits::ChiptuneEngine();
    default: return new (slot) plaits::WaveshapingEngine();
  }
}

// An engine chosen for a voice: built in it, from Init, with its user data (the 6-op FM's bank) and a fresh start,
// as Plaits' Voice starts an engine it switches to. (The engines' destructors do nothing: a slot is just reused.)
// Each voice its own (since 0.16: each track's engine in its voices).
int drum_kind(uint32_t engine) {
  switch (engine) {
    case GRAV_ENGINE_BASS_DRUM: case GRAV_ENGINE_SYN_KICK: return 0;
    case GRAV_ENGINE_SNARE_DRUM: case GRAV_ENGINE_SYN_SNARE: return 1;
    case GRAV_ENGINE_HI_HAT: case GRAV_ENGINE_RING_HAT: return 2;
    default: return -1;
  }
}

bool is_drum(uint32_t engine) { return drum_kind(engine) >= 0; }

void put(Voice& v, uint32_t place) {
  v.place = place;
  v.ram = place < GRAV_BIG_PLACES ? big_ram[place] : small_ram[place - GRAV_BIG_PLACES];
  v.ram_size = place < GRAV_BIG_PLACES ? kVoiceRam : kSmallRam;
}

// The words of [at, at + n) that point into [from, from + size] point as far on: what an engine (in its slot) and what it
// keeps in its RAM (the 6-op FM's voices) hold of that RAM. By their value alone, without knowing the engine: nothing
// else there reads as such an address (a float would be 7e-38; a phase, one in a million)
void repoint(void* at, size_t n, const char* from, size_t size, const char* to) {
  char* p = static_cast<char*>(at);
  for (size_t i = 0; i + sizeof(uintptr_t) <= n; i += sizeof(uintptr_t)) {
    uintptr_t x;
    std::memcpy(&x, p + i, sizeof x);
    if (x - reinterpret_cast<uintptr_t>(from) <= size) {
      x += reinterpret_cast<uintptr_t>(to) - reinterpret_cast<uintptr_t>(from);
      std::memcpy(p + i, &x, sizeof x);
    }
  }
}

// a, with a small engine in a big place, and b, about to be built anew: each in the other's place, a's sound going on
void trade(Voice& a, Voice& b) {
  const uint32_t place = a.place;
  char* const was = a.ram;
  const size_t used = a.ram_used;
  put(a, b.place);
  put(b, place);
  std::memcpy(a.ram, was, used);
  repoint(a.slot, a.slot_size, was, used, a.ram);
  repoint(a.ram, used, was, used, a.ram);
}

__attribute__((noinline, minsize)) void choose(uint32_t i, uint32_t engine) {
  Voice& v = voices[i];
  const bool drum_voice = i >= GRAV_BIG_VOICES;
  if (drum_voice && !is_drum(engine)) {
    engine = GRAV_ENGINE_BASS_DRUM;   // (a drum voice's slot fits a drum alone)
  }
  if (!drum_voice && engine >= GRAV_ENGINE_COUNT) {
    engine = GRAV_ENGINE_WAVESHAPING; // (the second drum models: a drum voice's alone)
  }
  if (GRAV_ENGINE_BIG(engine) && v.place >= GRAV_BIG_PLACES) {
    engine = GRAV_ENGINE_WAVESHAPING; // (1.8: no room for it: grav_plaits_room was not asked)
  }
  const uint32_t previous_random = stmlib::Random::state();
  stmlib::Random::Seed(0x21u + i * 0x9e3779b9u);
  // Init does not clear every engine's scratch memory (notably the staggered 6-op FM buffers).
  // A newly selected engine must not consume samples/state left by a previous engine.
  std::memset(v.slot, 0, v.slot_size);
  v.drum = drum_voice ? BuildDrum(engine, v.slot) : nullptr;
  v.engine = drum_voice ? static_cast<plaits::Engine*>(v.drum) : Build(engine, v.slot);
  stmlib::BufferAllocator allocator(v.ram, v.ram_size);
  allocator.ClearOnAllocate();
  v.engine->Init(&allocator);
  v.ram_used = v.ram_size - allocator.free();
  v.engine->LoadUserData(fm_bank(engine));
  v.engine->Reset();
  if (engine == GRAV_ENGINE_WAVETABLE) {
    // WAVETABLE built afresh starts its pitch at A0 (its gain is 1 / pitch) and its differentiator empty: its first
    // samples peaked at 30 times its level, a click as it was chosen or on its first note. On Plaits the engine runs
    // from power-on and never shows it; a few silent blocks here bring it to where it runs.
    plaits::EngineParameters warm = {};
    bool enveloped = false;
    warm.trigger = plaits::TRIGGER_UNPATCHED;
    warm.note = 60.0f;
    warm.timbre = warm.morph = warm.harmonics = 0.5f;
    for (int i = 0; i < 4; ++i) {
      v.engine->Render(warm, v.fifo_out, v.fifo_aux, plaits::kBlockSize, &enveloped);
    }
  }
  v.fifo_read = plaits::kBlockSize;
  v.pending = false;
  v.fifo_enveloped = info[engine].own_envelope;
  v.random_state = stmlib::Random::state();
  v.id = engine;
  v.due = false;
  stmlib::Random::Seed(previous_random);
}

// The engine a voice may be given (as grav_plaits_voice_engine has it): a drum voice's a drum, a synth voice's a
// synth engine
uint32_t voice_engine(uint32_t voice, uint32_t engine) {
  if (engine >= GRAV_ENGINE_ALL || (voice < GRAV_BIG_VOICES && engine >= GRAV_ENGINE_COUNT)) {
    engine = GRAV_ENGINE_WAVESHAPING; // (as choose builds it: not built anew at every block)
  }
  if (voice >= GRAV_BIG_VOICES && !is_drum(engine)) {
    engine = GRAV_ENGINE_BASS_DRUM;
  }
  return engine;
}

}  // namespace

extern "C" __attribute__((minsize)) void grav_plaits_init(void) {
  plaits::SixOpEngine::PrepareAlgorithms();
  for (uint32_t i = 0; i < GRAV_VOICES; ++i) {   // each voice its storage (no static constructors: set here)
    Voice& v = voices[i];
    const bool drum = i >= GRAV_BIG_VOICES;
    v.slot = drum ? drum_slot[i - GRAV_BIG_VOICES] : voice_slot[i];
    v.slot_size = drum ? kDrumSlotSize : kSlotSize;
    if (drum) {
      v.place = GRAV_BIG_VOICES;
      v.ram = drum_ram[i - GRAV_BIG_VOICES];
      v.ram_size = kDrumRam;
    } else {
      put(v, i);
    }
    choose(i, drum ? GRAV_ENGINE_BASS_DRUM : GRAV_ENGINE_WAVESHAPING);
  }
  initialized = true;
}

extern "C" void grav_plaits_voice_engine(uint32_t voice, uint32_t engine) {
  if (!initialized) {
    grav_plaits_init();
  }
  if (voice >= GRAV_VOICES) {
    return;
  }
  engine = voice_engine(voice, engine);
  if (engine != voices[voice].id || voices[voice].due) {
    choose(voice, engine);
  }
}

// (0.90) an asleep voice: not built now (all of a track's voices in the one block its engine changed went over the
// budget, at a pattern's change, and the overload protection took a voice), but as it wakes, from the same start
// (its build depends on nothing else: its own random seed). Back to the engine it has: built afresh all the same
extern "C" void grav_plaits_voice_engine_later(uint32_t voice, uint32_t engine) {
  if (!initialized || voice >= GRAV_VOICES) {
    return;
  }
  if (voice_engine(voice, engine) != voices[voice].id) {
    voices[voice].due = true;
  }
}

extern "C" int grav_plaits_has_big(uint32_t voice) {
  return voice < GRAV_BIG_VOICES && GRAV_ENGINE_BIG(voices[voice].id);
}

extern "C" __attribute__((minsize)) int grav_plaits_room(uint32_t voice, uint32_t engine, uint32_t asleep) {
  if (!initialized) {
    grav_plaits_init();
  }
  if (voice >= GRAV_BIG_VOICES || !GRAV_ENGINE_BIG(engine)) {
    return 1;
  }
  Voice& v = voices[voice];
  if (v.place >= GRAV_BIG_PLACES) {
    uint32_t from = GRAV_BIG_VOICES;
    for (uint32_t i = 0; i < GRAV_BIG_VOICES; ++i) {      // a small engine's, first
      if (voices[i].place < GRAV_BIG_PLACES && !GRAV_ENGINE_BIG(voices[i].id)) {
        from = i;
      }
    }
    for (uint32_t i = 0; i < GRAV_BIG_VOICES && from == GRAV_BIG_VOICES; ++i) {
      if (voices[i].place < GRAV_BIG_PLACES && (asleep >> i & 1u)) {
        choose(i, GRAV_ENGINE_WAVESHAPING);               // (its own again as it wakes: grav_plaits_voice_engine)
        from = i;
      }
    }
    if (from == GRAV_BIG_VOICES) {
      return 0;
    }
    trade(voices[from], v);
  }
  if (v.id != engine || v.due) {                          // (at once: the next one asking must not take its place)
    choose(voice, engine);
  }
  return 1;
}

extern "C" uint32_t grav_plaits_voice_engine_id(uint32_t voice) {
  return voice < GRAV_VOICES ? voices[voice].id : GRAV_ENGINE_ALL;
}

extern "C" void grav_plaits_reset_voice(uint32_t voice) {
  if (!initialized || voice >= GRAV_VOICES) return;
  Voice& v = voices[voice];
  v.engine->Reset();
  v.fifo_read = plaits::kBlockSize;
  v.pending = false;
  v.fifo_enveloped = info[v.id].own_envelope;
}

static PLAT_RAM_CODE __attribute__((noinline)) int render_fifo(uint32_t voice, const grav_plaits_params_t* in, float* out, float* aux,
                                  uint32_t size) {
  Voice& v = voices[voice < GRAV_VOICES ? voice : 0];
  const uint32_t previous_random = stmlib::Random::state();
  stmlib::Random::Seed(v.random_state);
  const Info& e = info[v.id < GRAV_ENGINE_ALL ? v.id : 0];
  if (v.drum) {                      // a drum: its SHAPE knobs (0.60: and its CLICK page's)
    for (uint32_t k = 0; k < 3; ++k) {
      v.drum->shape[k] = in->shape[k];
    }
    v.drum->click[0] = in->click[0];
    v.drum->click[1] = in->click[1];
  }

  int first, held;                   // the trigger in the first block, and in the blocks after it
  switch (e.mode) {
    case BOWED:
      held = in->gate ? plaits::TRIGGER_UNPATCHED : plaits::TRIGGER_LOW;
      first = in->strike ? plaits::TRIGGER_RISING_EDGE : held;
      break;
    case GATE:
      held = in->gate ? plaits::TRIGGER_HIGH : plaits::TRIGGER_LOW;
      first = held | (in->strike ? plaits::TRIGGER_RISING_EDGE : 0);
      break;
    default:
      held = first = plaits::TRIGGER_UNPATCHED;
      break;
  }

  plaits::EngineParameters p = {};
  p.trigger = first;
  p.note = in->note;
  p.timbre = in->timbre;
  p.morph = in->morph;
  p.harmonics = in->harmonics;
  p.accent = in->accent;
  p.extra = in->controls ? in->controls->value : nullptr;
  p.fm_patch = in->controls && (in->controls->flags & GRAV_CUSTOM_FM) ? in->controls->value : nullptr;
  p.grav_strike = in->strike;
  if (v.drum && in->controls) {
    p.accent *= in->controls->accent * 0.01f;
    if ((in->controls->flags & GRAV_DRUM_HOLD) && in->gate) {
      p.trigger |= plaits::TRIGGER_UNPATCHED;
      held |= plaits::TRIGGER_UNPATCHED;
    }
  }

  const float mix = in->controls && !v.drum ? in->controls->aux * 0.01f : 0.0f;
  const float level = in->controls ? in->controls->level * 0.01f : 1.0f;
  for (uint32_t i = 0; i < size;) {
    if (v.fifo_read == plaits::kBlockSize) {
      bool already_enveloped = e.own_envelope;   // an engine may say otherwise (Speech: a word, or a vowel)
      v.engine->Render(p, v.fifo_out, v.fifo_aux, plaits::kBlockSize, &already_enveloped);
      v.fifo_enveloped = already_enveloped;
      p.trigger = held;
      p.grav_strike = false;
      v.fifo_read = 0;
    }
    const uint32_t k = v.fifo_read;
    const uint32_t n = std::min(size - i, uint32_t(plaits::kBlockSize) - k);
    if (!aux && !mix) {
      for (uint32_t j = 0; j < n; ++j)
        out[i + j] = v.fifo_out[k + j] * e.gain * level;
    } else for (uint32_t j = 0; j < n; ++j) {
      float x = v.fifo_out[k + j] * e.gain;
      const float y = v.fifo_aux[k + j] * e.gain;
      if (mix) x += (y - x) * mix;
      out[i + j] = x * level;
      if (aux) aux[i + j] = y * level;
    }
    i += n;
    v.fifo_read = k + n;
  }
  v.random_state = stmlib::Random::state();
  stmlib::Random::Seed(previous_random);
  return v.fifo_enveloped ? 1 : 0;
}

// A sequencer event can leave less than one Plaits block in this span. If the
// FIFO covers all of it, keep the strike until the first actual engine call.
// Copy the controls too: a lock or a new span can change them in the meantime.
extern "C" PLAT_RAM_CODE int grav_plaits_render(uint32_t voice, const grav_plaits_params_t* in, float* out, float* aux,
                                  uint32_t size) {
  if (!initialized) PLAT_FAR(grav_plaits_init)();
  Voice& v = voices[voice < GRAV_VOICES ? voice : 0];
  const uint32_t left = plaits::kBlockSize - v.fifo_read;
  if (in->strike) {
    v.pending = size <= left;  // at most one attack per 12-sample synthesis period
    if (v.pending) {
      PLAT_FAR(std::memcpy)(&v.attack, in, sizeof v.attack);
      if (in->controls) {
        PLAT_FAR(std::memcpy)(&v.attack_controls, in->controls, sizeof v.attack_controls);
        v.attack.controls = &v.attack_controls;
      }
    }
  } else if (v.pending && size > left) {
    v.pending = false;
    const uint32_t first = std::min(size, left + uint32_t(plaits::kBlockSize));
    const int own = render_fifo(voice, &v.attack, out, aux, first);
    if (size == first) return own;
    return render_fifo(voice, in, out + first, aux ? aux + first : nullptr, size - first);
  }
  return render_fifo(voice, in, out, aux, size);
}

extern "C" int grav_plaits_pending(uint32_t voice) {
  if (voice >= GRAV_VOICES) return 0;
  const Voice& v = voices[voice];
  // (1.6.1) a word being spoken, its key let go: it fell asleep at the word's first silent frame
  return v.pending || (v.id == GRAV_ENGINE_SPEECH && v.fifo_enveloped &&
                       static_cast<const plaits::SpeechEngine*>(v.engine)->speaking());
}

extern "C" int grav_engine_is_drum(uint32_t engine) {
  return is_drum(engine) ? 1 : 0;
}

extern "C" int grav_drum_kind(uint32_t engine) {
  return drum_kind(engine);
}

static const uint8_t drums[6] = {GRAV_ENGINE_BASS_DRUM, GRAV_ENGINE_SYN_KICK, GRAV_ENGINE_SNARE_DRUM,
                                 GRAV_ENGINE_SYN_SNARE, GRAV_ENGINE_HI_HAT, GRAV_ENGINE_RING_HAT};

// (0.27) the engines by their place in ALGO's order (a synth track's 24, a drum track's 6), and an engine's place
extern "C" uint32_t grav_engine_at(int drum, uint32_t i) {
  return drum ? drums[i % 6u] : order[i % GRAV_ENGINE_COUNT];
}

extern "C" uint32_t grav_engine_rank(int drum, uint32_t engine) {
  const uint32_t n = drum ? 6u : GRAV_ENGINE_COUNT;
  for (uint32_t i = 0; i < n; ++i)
    if (grav_engine_at(drum, i) == engine) return i;
  return 0;
}

extern "C" uint32_t grav_drum_step(uint32_t engine, int32_t steps) {
  int32_t at = 0;
  while (at < 6 && drums[at] != engine) {
    ++at;
  }
  at = ((at % 6 + steps) % 6 + 6) % 6;
  return drums[at];
}

extern "C" void grav_drum_shape(uint32_t engine, float harmonics, float shape[3]) {
  if (drum_kind(engine) == 0) {      // Plaits' bass drum: its attack FM, self FM and drive, each a quarter or a half
    shape[0] = std::min(harmonics * 4.0f, 1.0f);
    shape[1] = std::max(std::min(harmonics * 4.0f - 1.0f, 1.0f), 0.0f);
    shape[2] = std::max(harmonics * 2.0f - 1.0f, 0.0f);
  } else {
    shape[0] = harmonics;
    shape[1] = 0.0f;
    shape[2] = 1.0f;
  }
}

extern "C" const char* grav_engine_name(uint32_t engine) {
  return info[engine < GRAV_ENGINE_ALL ? engine : 0].name;
}

extern "C" const char* grav_engine_knob(uint32_t engine, uint32_t k) {
  return info[engine < GRAV_ENGINE_ALL ? engine : 0].knob[k % 3];
}

extern "C" uint32_t grav_engine_step(uint32_t engine, int32_t steps) {
  int32_t at = 0;
  while (at < GRAV_ENGINE_COUNT && order[at] != engine) {
    ++at;
  }
  const int32_t n = GRAV_ENGINE_SYNTHS;
  if (at >= n) at = steps > 0 ? -1 : 0;    // (from a drum: on to the first, back to the last)
  return order[((at + steps) % n + n) % n];
}

extern "C" uint32_t grav_plaits_ram_used(uint32_t voice) {
  return voices[voice % GRAV_VOICES].ram_used;
}

/* (0.62) an engine's cost, 1 (light) .. 5 (heavy): a voice's render time against WAVESHAPE's (3), on the
 * simulator, its knobs at a few places, notes struck four times a second; ALGO's splash. A guide: the FM-1's own
 * times differ (TRACKS shows each track's as it plays) */
static const uint8_t ENGINE_COST[GRAV_ENGINE_ALL] = {
  3, 5, 2, 4, 3, 4, 3, 3, 1, 3, 2, 5, 4, 3, 2, 2, 2, 3, 4, 4, 4, 3, 3, 2, 1, 2, 3};
extern "C" uint32_t grav_engine_cost(uint32_t engine) {
  return engine < GRAV_ENGINE_ALL ? ENGINE_COST[engine] : 0u;
}

extern "C" void grav_fm_at(const uint8_t* banks) {
  for (uint32_t i = 0; i < 3; ++i) fm_banks[i] = banks ? banks + i * 32 * plaits::fm::Patch::SYX_SIZE : nullptr;
}

extern "C" const float* const grav_sine = plaits::lut_sine;

extern "C" void grav_words_at(uint32_t bank, const uint8_t* words) { plaits::word_bank_at[bank] = words; }

/* (0.62) a 6-OP engine's patch at HARMONICS (0..100), by its name (10 letters at most, upper case; a run of spaces
 * one, those after it gone) */
extern "C" void grav_fm_patch_name(uint32_t engine, uint32_t harmonics, char name[11]) {
  name[0] = 0;
  if (engine < GRAV_ENGINE_SIX_OP_1 || engine > GRAV_ENGINE_SIX_OP_3) return;
  uint32_t index = harmonics * 3264u / 10000u;
  if (index > 31) index = 31;
  const uint8_t* const bank = fm_bank(engine);
  if (!bank) return;
  plaits::fm::Patch patch;
  patch.Unpack(bank + index * plaits::fm::Patch::SYX_SIZE);
  int n = 0, end = 0;
  for (int i = 0; i < 10; ++i) {
    char c = static_cast<char>(patch.name[i]);
    c = c >= 'a' && c <= 'z' ? static_cast<char>(c - 32) : c < 32 || c > 126 ? ' ' : c;
    if (c == ' ' && (n == 0 || name[n - 1] == ' ')) continue;
    name[n++] = c;
    if (c != ' ') end = n;
  }
  name[end] = 0;
}

extern "C" void grav_fm_patch(uint32_t engine, uint32_t harmonics, uint8_t raw[GRAV_CONTROL_BYTES]) {
  if (engine < GRAV_ENGINE_SIX_OP_1 || engine > GRAV_ENGINE_SIX_OP_3) return;
  uint32_t index = harmonics * 3264u / 10000u;
  if (index > 31) index = 31;
  plaits::fm::Patch patch = {};
  const uint8_t* const bank = fm_bank(engine);
  if (bank) patch.Unpack(bank + index * plaits::fm::Patch::SYX_SIZE);
  std::memcpy(raw, &patch, sizeof patch);
}
