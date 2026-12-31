/* Terykons' drums (0.19): Plaits' drum models, each with knobs of its own. Plaits' three drum engines each render
 * two models, the second to its AUX out (which Terykons leaves unused), and fold their parameters onto its three
 * knobs (the bass drum's HARMONICS is its attack, its pitch sweep and its drive in turn). Here a drum renders the
 * one model chosen, with the DRUM page's TONE and DECAY (timbre, morph) and three knobs more, the SHAPE page's:
 *   kick:  PUNCH (the attack's pitch FM), SWEEP (the body's self FM; the digital kick's sweep time), DRIVE
 *   snare: SNAPPY (the snares' noise), DRIVE, LEVEL; (0.61) on its CLICK page BODY too, the drum SNAPPY takes away
 *          given back (the voice's HARMONICS: the drum track's third OSC byte, unread before)
 *   hat:   NOISE (metal against noise), DRIVE, LEVEL; (0.61) on its CLICK page the first's (HI HAT's) CLEAN too, the
 *          808's swing VCA turned linear (its fizz gone; the same byte as a snare's BODY)
 * The first model is the one Plaits' engine sends to its main out: built the same, it sounds as it did.
 * (0.60) Every drum has a CLICK page too: CLICK and COLOR, a short burst on each hit over the drum's own sound
 * (Click, below): past the kick's TONE filter, which takes a deep kick's attack away with its top, and its DRIVE; the
 * snare's and the hat's DRIVE and LEVEL take it with the rest. CLICK 0, none: the drum as it was.
 * C++ only (dsp/grav_plaits.cpp builds them in the drum voices' slots). */
#pragma once
#include <algorithm>
extern "C" {
#include "plat.h"
}

#include "plaits/dsp/dsp.h"
#include "plaits/dsp/drums/analog_bass_drum.h"
#include "plaits/dsp/drums/analog_snare_drum.h"
#include "plaits/dsp/drums/hi_hat.h"
#include "plaits/dsp/drums/synthetic_bass_drum.h"
#include "plaits/dsp/drums/synthetic_snare_drum.h"
#include "plaits/dsp/engine/engine.h"
#include "plaits/dsp/fx/overdrive.h"
#include "dsp/drum_models.h"
#include "stmlib/dsp/filter.h"
#include "stmlib/dsp/units.h"
#include "stmlib/utils/buffer_allocator.h"

namespace grav {

class Drum : public plaits::Engine {
 public:
  explicit Drum(bool second) : second_(second), click_env_(0.0f), click_noise_(kClickSeed) {
    shape[0] = shape[1] = shape[2] = 0.0f;
    click[0] = click[1] = 0.0f;
    click_filter_.Init();
  }
  virtual void Reset() { }
  virtual void LoadUserData(const uint8_t* user_data) { (void)user_data; }
  float shape[3];                        // the SHAPE page's knobs, 0..1 (set before each block)
  float click[2];                        // (0.60) the CLICK page's: CLICK, COLOR, 0..1 (set before each block)

 protected:
  static bool Sustain(const plaits::EngineParameters& p) { return p.trigger & plaits::TRIGGER_UNPATCHED; }
  static bool Trigger(const plaits::EngineParameters& p) { return p.trigger & plaits::TRIGGER_RISING_EDGE; }
  // DRIVE and LEVEL, after the snare and the hi-hat (the kick drives its own way)
  void DriveLevel(float drive, float level, float* out, size_t size) {
    if (drive > 0.0f) {
      overdrive_.Process(0.5f + 0.5f * drive, out, size);
    }
    for (size_t i = 0; i < size; ++i) {
      out[i] *= level;
    }
  }
  static void Silence(float* aux, size_t size) { for (size_t i = 0; i < size; ++i) aux[i] = 0.0f; }
  // (0.60) CLICK over the hit: a burst of noise, the same on every hit (as a sample's), falling to a third in 3 ms,
  // through a band pass at COLOR's centre (400 Hz .. 10 kHz: a knock .. a tick); CLICK its level (squared: 25 a
  // touch, 75 a deep kick's as clicky as a club record's), the hit's accent too. CLICK 0: nothing done, the drum
  // sample for sample as it was
  void Click(const plaits::EngineParameters& p, float* out, size_t size) {
    if (click[0] <= 0.0f) {              // (none: no hit's click left to sound once it is turned up)
      click_env_ = 0.0f;
      return;
    }
    if (Trigger(p)) {
      click_env_ = 1.0f;
      click_noise_ = kClickSeed;
      click_filter_.Reset();
    }
    if (click_env_ < 1.0e-4f) {
      return;
    }
    const float f = std::min(400.0f * stmlib::SemitonesToRatio(click[1] * 55.7f) / plaits::kSampleRate, 0.24f);
    click_filter_.set_f_q<stmlib::FREQUENCY_FAST>(f, 0.7f);
    const float level = click[0] * click[0] * (0.3f + 0.7f * p.accent) * kClickGain;
    for (size_t i = 0; i < size; ++i) {
      click_noise_ = click_noise_ * 1664525u + 1013904223u;
      const float x = static_cast<float>(static_cast<int32_t>(click_noise_)) * (1.0f / 2147483648.0f);
      out[i] += level * click_env_ * click_filter_.Process<stmlib::FILTER_MODE_BAND_PASS>(x);
      click_env_ *= kClickFall;
    }
  }
  static constexpr float kClickGain = 6.0f;
  static constexpr float kClickFall = 0.99247f;      // exp(-1 / (3 ms at 44.1 kHz))
  static constexpr uint32_t kClickSeed = 0x2545F491u;

  bool second_;                          // the second model (Plaits' AUX)
  plaits::Overdrive overdrive_;
  float click_env_;                      // (0.60) the click falling, its noise's state, its band pass
  uint32_t click_noise_;
  stmlib::Svf click_filter_;
};

// (drum_models.h)
PLAT_RAM_CODE __attribute__((noinline)) void KickAnalog(plaits::AnalogBassDrum* d, const Hit* h, float* out, size_t n) {
  d->Render(h->sustain, h->trigger, h->accent, h->f0, h->tone, h->decay, h->a, h->b, out, n);
}
PLAT_RAM_CODE __attribute__((noinline)) void KickDigital(plaits::SyntheticBassDrum* d, const Hit* h, float* out, size_t n) {
  d->Render(h->sustain, h->trigger, h->accent, h->f0, h->tone, h->decay, h->a, h->b, h->c, out, n);
}
PLAT_RAM_CODE __attribute__((noinline)) void Drive(plaits::Overdrive* d, float amount, float* out, size_t n) {
  d->Process(amount, out, n);
}
PLAT_RAM_CODE __attribute__((noinline)) void HatMetal(MetalHat* d, const Hit* h, float* temp, float* out, size_t n) {
  d->Render(h->sustain, h->trigger, h->accent, h->f0, h->tone, h->decay, h->a, temp, temp + n, out, n, h->b);
}
PLAT_RAM_CODE __attribute__((noinline)) void HatRing(RingHat* d, const Hit* h, float* temp, float* out, size_t n) {
  d->Render(h->sustain, h->trigger, h->accent, h->f0, h->tone, h->decay, h->a, temp, temp + n, out, n);
}

class Kick : public Drum {
 public:
  explicit Kick(bool second) : Drum(second) { }
  virtual void Init(stmlib::BufferAllocator* allocator) {
    (void)allocator;
    analog_.Init();
    synthetic_.Init();
    overdrive_.Init();
  }
  virtual PLAT_RAM_CODE void Render(const plaits::EngineParameters& p, float* out, float* aux, size_t size,
                      bool* already_enveloped) {
    const float f0 = plaits::NoteToFrequency(p.note);
    const float punch = shape[0], sweep = shape[1], drive = shape[2];
    if (!second_) {                      // as Plaits' bass drum, its HARMONICS undone into three
      const Hit h = { Sustain(p), Trigger(p), p.accent, f0, p.timbre, p.morph, punch, sweep, 0.0f };
      KickAnalog(&analog_, &h, out, size);
      Drive(&overdrive_, 0.5f + 0.5f * drive * std::max(1.0f - 16.0f * f0, 0.0f), out, size);
    } else {                             // the digital one: DRIVE its dirt, PUNCH and SWEEP its pitch envelope
      const Hit h = { Sustain(p), Trigger(p), p.accent, f0, p.timbre, p.morph, drive, punch, sweep };
      KickDigital(&synthetic_, &h, out, size);
    }
    Click(p, out, size);
    Silence(aux, size);
    *already_enveloped = true;
  }

 private:
  plaits::AnalogBassDrum analog_;
  plaits::SyntheticBassDrum synthetic_;
};

class Snare : public Drum {
 public:
  explicit Snare(bool second) : Drum(second) { }
  virtual void Init(stmlib::BufferAllocator* allocator) {
    (void)allocator;
    analog_.Init();
    synthetic_.Init();
    overdrive_.Init();
  }
  virtual void Render(const plaits::EngineParameters& p, float* out, float* aux, size_t size,
                      bool* already_enveloped) {
    const float f0 = plaits::NoteToFrequency(p.note);
    const float body = std::min(std::max(p.harmonics, 0.0f), 1.0f);   // (0.61) BODY
    if (!second_) {
      analog_.Render(Sustain(p), Trigger(p), p.accent, f0, p.timbre, p.morph, shape[0], out, size, body);
    } else {
      synthetic_.Render(Sustain(p), Trigger(p), p.accent, f0, p.timbre, p.morph, shape[0], out, size, body);
    }
    Click(p, out, size);
    DriveLevel(shape[1], shape[2], out, size);
    Silence(aux, size);
    *already_enveloped = true;
  }

 private:
  plaits::AnalogSnareDrum analog_;
  plaits::SyntheticSnareDrum synthetic_;
};

class Hat : public Drum {
 public:
  explicit Hat(bool second) : Drum(second), temp_(0) { }
  virtual void Init(stmlib::BufferAllocator* allocator) {
    metal_.Init();
    ring_.Init();
    overdrive_.Init();
    temp_ = allocator->Allocate<float>(plaits::kBlockSize * 2);
  }
  virtual PLAT_RAM_CODE void Render(const plaits::EngineParameters& p, float* out, float* aux, size_t size,
                      bool* already_enveloped) {
    const float f0 = plaits::NoteToFrequency(p.note);
    if (!second_) {                  // (0.61) CLEAN: the voice's HARMONICS
      const float clean = std::min(std::max(p.harmonics, 0.0f), 1.0f);
      const Hit h = { Sustain(p), Trigger(p), p.accent, f0, p.timbre, p.morph, shape[0], clean, 0.0f };
      HatMetal(&metal_, &h, temp_, out, size);
    } else {
      const Hit h = { Sustain(p), Trigger(p), p.accent, f0, p.timbre, p.morph, shape[0], 0.0f, 0.0f };
      HatRing(&ring_, &h, temp_, out, size);
    }
    Click(p, out, size);
    DriveLevel(shape[1], shape[2], out, size);
    Silence(aux, size);
    *already_enveloped = true;
  }

 private:
  plaits::HiHat<plaits::SquareNoise, plaits::SwingVCA, true, false> metal_;   // Plaits' first: six square waves
  plaits::HiHat<plaits::RingModNoise, plaits::LinearVCA, false, true> ring_;  // its second: ring-modulated
  float* temp_;
};

}  // namespace grav
