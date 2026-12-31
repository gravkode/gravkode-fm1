/* Terykons' effect (0.32, grav_fx.h): ECHO, then HALL (Beads' reverb, grav_reverb.h), coloured by TAPE's QUALITY.
 * Until 0.31 the effect was all of Beads (its grains, its delay, its tape and its reverb); its reverb, its tape's
 * wow and flutter and its mu-law stay. The sends come in mono; the dry goes round; the wet is added:
 *
 *   send --> ECHO (its AMOUNT a send into it, FEEDBACK, a low pass and the media in its loop) --> the echoes
 *   send + the echoes --> the media --> HALL (its AMOUNT a send into it, TIME, TONE, DIFFUSE, MOD) --> the tail
 *   l, r = send + the echoes + the tail (through the tape's wow and flutter on CLEAN and DIRTY TAPE)
 *
 * QUALITY, as Beads' media: DIGITAL clean; VINTAGE 12 bits; CLEAN TAPE saturated, a little wow and flutter; DIRTY
 * TAPE 8-bit mu-law, saturated, the full wow and flutter. Off the media darken the echoes' loop and HALL's tail.
 *
 * Each part runs only while it is used: ECHO from its AMOUNT up until its loop has died away, HALL the same (until 0.54
 * both ran whenever either's AMOUNT was up: ECHO alone paid for HALL, the most of the effect's time) */
#include <algorithm>
#include <cmath>
#include <new>
#include <cstring>

#include "grav_fx.h"
extern "C" {
#include "plat.h"
}
#include "grav_reverb.h"

#include "beads/dsp/fx/wow_and_flutter.h"
#include "beads/dsp/mu_law.h"
#include "stmlib/dsp/dsp.h"
#include "stmlib/utils/random.h"

#ifdef PLAT_HOST
#define GRAV_POOL
#else
#define GRAV_POOL __attribute__((section(".pool")))   /* the FM-1's RAM for big buffers (plat.h PLAT_POOL) */
#endif

namespace {

const float kSampleRate = 44100.0f;
const size_t kChunk = 12;                 // samples to a step of the wow and flutter
const int32_t kEchoSize = 49152;          // ECHO's line: 96 KiB of 16-bit samples, 1.11 s
const float kEchoScale = 16384.0f;        // a sample of 1 in the line (headroom: 2 before it clips)
const float kQuietPeak = 1.0e-5f;         // the tails under this...
const uint32_t kQuietSamples = 22050;     // ...for half a second: off

uint16_t reverb_buffer[grav::Reverb::kSamples] GRAV_POOL;
alignas(4) int16_t echo_buffer[kEchoSize] GRAV_POOL;
int32_t echo_size = kEchoSize;            // (1.10) of it ECHO's: its end lent while Bluetooth audio is on (grav_fx_echo_lend)

// built in place: the FM-1 runs no C++ static constructors
alignas(grav::Reverb) char reverb_storage[sizeof(grav::Reverb)];
alignas(beads::WowAndFlutter) char tape_storage[sizeof(beads::WowAndFlutter)];
grav::Reverb* reverb;
beads::WowAndFlutter* tape;

bool running;                             // processing (either part): off, it takes no time
bool echo_live, hall_live;                // each part processing
uint32_t echo_quiet, hall_quiet;          // samples each part has stayed under kQuietPeak with nothing sent to it
uint32_t random_state;                    // the wow and flutter's own random stream: the same on either core

int32_t echo_write;                       // the line's next sample
int32_t echo_fill;                        // (1.14) how many it has had since ECHO's start: nothing older is heard
float echo_delay;                         // the echoes' delay in samples, gliding to TIME's (a tape's pitch bend)
uint32_t echo_time_was = ~0u;             // TIME and the tempo echo_target_delay is for: the delay they ask for
float echo_bpm_was, echo_target_delay;
float echo_lp, echo_hp;                   // the loop's low pass and its DC blocker
float echo_send, hall_send;               // the sends, smoothed
volatile float meter_in, meter_hall;      // (0.33) for the screen: the loudest since its last take

// ECHO's TIME: note values in quarter notes, and on the screen
const float kEchoBeats[GRAV_ECHO_TIMES] = {
  0.125f, 1.0f / 6.0f, 0.25f, 1.0f / 3.0f, 0.375f, 0.5f, 2.0f / 3.0f, 0.75f, 1.0f, 4.0f / 3.0f, 1.5f, 2.0f };
const char* const kEchoNames[GRAV_ECHO_TIMES] = {
  "1/32", "1/16T", "1/16", "1/8T", "1/16.", "1/8", "1/4T", "1/8.", "1/4", "1/2T", "1/4.", "1/2" };

// a sample through the media (as Beads' dry signal goes: VINTAGE 12 bits, DIRTY TAPE mu-law; the tapes saturate)
inline __attribute__((always_inline)) float media(float x, uint8_t quality) {
  switch (quality) {
    case GRAV_FX_VINTAGE:
      return static_cast<float>(static_cast<int32_t>(x * 2048.0f)) / 2048.0f;
    case GRAV_FX_CLEAN_TAPE:
      return stmlib::SoftLimit(x * 1.2f) / 1.2f;
    case GRAV_FX_DIRTY_TAPE:
      return beads::MuLaw2Lin(beads::Lin2MuLaw(
          static_cast<int16_t>(stmlib::Clip16(static_cast<int32_t>(stmlib::SoftLimit(x * 1.5f) / 1.5f * 32768.0f)))));
    default:
      return x;
  }
}

// (1.14: the line is not cleared, 96 KB in one block each time a LIVE effect is let go: echo_fill)
void echo_start(float delay) {
  echo_write = echo_fill = 0;
  echo_lp = echo_hp = 0.0f;
  echo_send = 0.0f;
  echo_delay = delay;
  echo_quiet = 0;
  echo_live = true;
}

// Keep the delay lattice in SRAM to avoid fetching the body from flash
// alongside the two cores' oscillator code. No changes to the Beads delays.
static PLAT_RAM_CODE __attribute__((noinline)) void hall_process(
    const float* input, float* l, float* r, size_t n, float send) {
  reverb->Process(input, l, r, n, send);
}

void hall_start() {
  reverb->Clear();
  hall_send = 0.0f;
  hall_quiet = 0;
  hall_live = true;
}

// a chunk through ECHO (E: it runs) and into HALL's input (H: it runs), each part's code only when it runs
struct EchoIn {
  const float* in;
  size_t size;
  float target, echo_target, feedback, loop_lp;
  uint8_t quality;
  float scale;                            // the line's samples to 1; 0: ECHO's first echo is still to come
};

template <bool E, bool H>
inline __attribute__((always_inline)) void echo_chunk(const EchoIn& c, float* to_hall, beads::FloatFrame* wet, float* sent) {
  const bool clean = c.quality == GRAV_FX_DIGITAL;
  const int32_t line = echo_size;
  float s = *sent;
  for (size_t i = 0; i < c.size; ++i) {
    const float x = c.in[i];
    float echo = 0.0f;
    if (E) {
      echo_send += (c.echo_target - echo_send) * 0.002f;
      echo_delay += (c.target - echo_delay) * 0.0002f;   // (a change of TIME glides, ~110 ms)
      // the echoes: read back, then the send and the loop written in
      float read = echo_write - echo_delay;
      if (read < 0.0f) {
        read += float(line);
      }
      const int32_t ri = static_cast<int32_t>(read);   // (0..line: a sum rounded up to the line itself is its start)
      const float rf = read - float(ri);
      const int32_t r0 = ri < line ? ri : ri - line, r1 = r0 + 1 < line ? r0 + 1 : 0;
      const float a = echo_buffer[r0], b = echo_buffer[r1];
      echo = (a + (b - a) * rf) * c.scale;
      ONE_POLE(echo_lp, echo, c.loop_lp);
      ONE_POLE(echo_hp, echo_lp, 0.0085f);   // (~60 Hz)
      float loop = x * echo_send + (echo_lp - echo_hp) * c.feedback;
      if (!clean) {
        loop = media(loop, c.quality);
      }
      echo_buffer[echo_write] = static_cast<int16_t>(stmlib::Clip16(static_cast<int32_t>(loop * kEchoScale)));
      echo_write = echo_write + 1 < line ? echo_write + 1 : 0;
    }
    // into HALL: the send and the echoes, through the media
    if (H) {
      to_hall[i] = clean ? x + echo : media(x + echo, c.quality);
    }
    wet[i].l = wet[i].r = echo;
    s = std::max(s, __builtin_fabsf(x));
  }
  *sent = s;
}

// a part's quiet count: nothing sent and under kQuietPeak for `wait` samples, off
inline __attribute__((always_inline)) bool still_live(bool sent, float peak, uint32_t n, uint32_t* quiet, uint32_t wait) {
  if (sent || peak >= kQuietPeak) {
    *quiet = 0;
    return true;
  }
  *quiet += n;
  return *quiet < wait;
}

}  // namespace

extern "C" const char* grav_echo_time_name(uint32_t i) {
  return kEchoNames[i < GRAV_ECHO_TIMES ? i : GRAV_ECHO_TIMES - 1];
}

extern "C" float grav_echo_seconds(uint32_t i, float bpm) {
  return kEchoBeats[i < GRAV_ECHO_TIMES ? i : GRAV_ECHO_TIMES - 1] * 60.0f / (bpm > 1.0f ? bpm : 120.0f);
}

extern "C" void grav_fx_init(void) {
  reverb = new (reverb_storage) grav::Reverb();
  reverb->Init(reverb_buffer, kSampleRate);
  tape = new (tape_storage) beads::WowAndFlutter();
  tape->Init(kSampleRate);
  tape->set_lp(0.6f);                     // (Beads' at 44.1 kHz)
  running = echo_live = hall_live = false;
  echo_size = kEchoSize;                  // (the simulator's restart: nothing is lent)
  random_state = 0xBEAD5u;
  echo_delay = 0.0f;
}

extern "C" float grav_echo_heard(uint32_t i, float bpm) {
  float seconds = grav_echo_seconds(i, bpm);
  while (seconds * kSampleRate > float(echo_size - 4)) {
    seconds *= 0.5f;
  }
  return seconds;
}

extern "C" void* grav_fx_echo_lend(uint32_t bytes) {
  const int32_t samples = static_cast<int32_t>((bytes + 3u) / 4u * 2u);
  if (samples > kEchoSize / 2) {
    return 0;
  }
  echo_size = kEchoSize - samples;
  echo_live = false;                      // (its next start clears its line, as long as it is now)
  echo_quiet = 0;
  echo_time_was = ~0u;                    // (and fits TIME to it)
  return samples ? echo_buffer + echo_size : 0;
}

extern "C" int32_t grav_fx_line(int16_t** line) {
  if (line) {
    *line = echo_buffer;
  }
  return echo_size / 2;
}

extern "C" void grav_fx_meters(float* in, float* hall) {
  *in = meter_in;
  *hall = meter_hall;
  meter_in = meter_hall = 0.0f;
}

extern "C" int grav_fx_on(void) {
  return running;
}

extern "C" int grav_fx_parts(void) {
  return (echo_live ? 1 : 0) | (hall_live ? 2 : 0);
}

extern "C" int grav_fx_busy(const grav_fx_params_t* p) {
  return running || p->hall > 0.0f || p->echo > 0.0f;
}

// (1.8) in RAM: it runs at every chunk, behind the voices
extern "C" PLAT_RAM_CODE void grav_fx_process(const grav_fx_params_t* p, const float* in, float* l, float* r, uint32_t n) {
  const bool echo_on = p->echo > 0.0f && !p->cut.fx, hall_on = p->hall > 0.0f, on = echo_on || hall_on;
  if (p->cut.fx && echo_live) {             // (1.14: a LIVE effect has its line)
    echo_live = false;
    running = hall_live;
  }
  if (!running && !on) {
    float sent = 0.0f;
    for (uint32_t i = 0; i < n; ++i) {
      l[i] = r[i] = in[i];
      sent = std::max(sent, __builtin_fabsf(in[i]));
    }
    if (sent > meter_in) {
      meter_in = sent;
    }
    return;
  }
  // ECHO's time fitted to the line (halved until it fits: still in time)
  if (p->echo_time != echo_time_was || p->bpm != echo_bpm_was) {   // (1.8: worked out as they change)
    echo_time_was = p->echo_time;
    echo_bpm_was = p->bpm;
    echo_target_delay = PLAT_FAR(grav_echo_heard)(p->echo_time, p->bpm) * kSampleRate;
  }
  const float target = echo_target_delay;
  if (echo_on && !echo_live) {
    PLAT_FAR(echo_start)(target);
  }
  if (hall_on && !hall_live) {
    PLAT_FAR(hall_start)();
  }
  running = true;
  const bool echo_runs = echo_live, hall_runs = hall_live;
  const uint8_t quality = p->quality % GRAV_FX_QUALITIES;
  const bool clean = quality == GRAV_FX_DIGITAL;
  const bool tape_on = quality >= GRAV_FX_CLEAN_TAPE;

  // HALL: Beads' REVERB curve for the send (its mix, its send), TIME and TONE over the range Beads' one knob swept,
  // and further; off DIGITAL the tail longer and darker, as Beads' "caveman" media have it
  {
    const float m = 0.9f * p->hall * p->hall;
    const float s = m * (2.0f - m);
    hall_send = s * (2.0f - s);
    if (hall_runs) {
      reverb->Configure((clean ? 0.3f : 0.38f) + (clean ? 0.67f : 0.6f) * p->time,
                        (0.2f + 0.75f * p->tone) * (clean ? 1.0f : 0.72f),
                        0.3f + 0.45f * p->diffuse, 1.6f * p->mod, n);
    }
  }

  // ECHO: its send squared, the loop's gain under 1 (a tape's a little over: its saturation holds it), its low pass
  // darker as the media wear
  const float echo_target = p->echo * p->echo;
  const float feedback = p->feedback * (tape_on ? 1.04f : 0.97f);
  static const float kLoopLp[GRAV_FX_QUALITIES] = { 0.85f, 0.6f, 0.45f, 0.3f };
  const float loop_lp = kLoopLp[quality];

  // the wow and flutter's randomness from its own stream, whichever core runs it
  uint32_t previous_random = 0;
  if (tape_on) {
    previous_random = stmlib::Random::state();
    stmlib::Random::Seed(random_state);
    tape->set_amount(quality == GRAV_FX_DIRTY_TAPE ? 1.0f : 0.35f);
  }

  float sent = 0.0f, tail = 0.0f, looped = 0.0f;
  for (uint32_t base = 0; base < n; base += kChunk) {
    const size_t size = std::min(size_t(n - base), kChunk);
    float to_hall[kChunk];
    beads::FloatFrame wet[kChunk];
    const EchoIn c = { in + base, size, target, echo_target, feedback, loop_lp, quality,
                       float(echo_fill) < echo_delay + float(kChunk + 2) ? 0.0f : 1.0f / kEchoScale };
    if (echo_fill < echo_size) {
      echo_fill += int32_t(size);
    }
    if (echo_runs && hall_runs) {
      echo_chunk<true, true>(c, to_hall, wet, &sent);
    } else if (echo_runs) {
      echo_chunk<true, false>(c, to_hall, wet, &sent);
    } else {
      echo_chunk<false, true>(c, to_hall, wet, &sent);
    }
    if (echo_runs && !echo_on) {             // (nothing sent to ECHO: its echoes watched, to stop once they end)
      for (size_t i = 0; i < size; ++i) {
        looped = std::max(looped, __builtin_fabsf(wet[i].l));
      }
    }
    if (hall_runs) {
      float hall_l[kChunk], hall_r[kChunk];
      hall_process(to_hall, hall_l, hall_r, size, hall_send);
      for (size_t i = 0; i < size; ++i) {
        wet[i].l += hall_l[i];
        wet[i].r += hall_r[i];
        tail = std::max(tail, std::max(__builtin_fabsf(hall_l[i]), __builtin_fabsf(hall_r[i])));
      }
    }
    if (tape_on) {
      tape->Process(wet, size);
    }
    for (size_t i = 0; i < size; ++i) {
      const float x = in[base + i];
      l[base + i] = x + wet[i].l;
      r[base + i] = x + wet[i].r;
    }
  }
  if (tape_on) {
    random_state = stmlib::Random::state();
    stmlib::Random::Seed(previous_random);
  }
  if (sent > meter_in) {
    meter_in = sent;
  }
  if (tail > meter_hall) {
    meter_hall = tail;
  }

  // each part: nothing sent to it, and its tail died away, off (its next start clears its line). ECHO's echoes quiet
  // for its delay longer: what went in last has come out (and stayed under)
  if (echo_runs) {
    echo_live = still_live(echo_on, looped, n, &echo_quiet, kQuietSamples + static_cast<uint32_t>(echo_delay));
  }
  if (hall_runs) {
    hall_live = still_live(hall_on, tail, n, &hall_quiet, kQuietSamples);
  }
  running = echo_live || hall_live;
}
