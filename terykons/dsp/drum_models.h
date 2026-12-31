/* (1.16) The kick's and the hat's models, once, in RAM: Terykons' drums (grav_drums.h) call them there, and Plaits' two
 * engines (an old pattern's drum on a synth track: vendor/plaits, bass_drum_engine.cc, hi_hat_engine.cc) through
 * PLAT_FAR. Each engine had its own copy in the flash before, 5.7 KB of the image. */
#ifndef GRAV_DRUM_MODELS_H
#define GRAV_DRUM_MODELS_H

#include "plat.h"
#include "plaits/dsp/drums/analog_bass_drum.h"
#include "plaits/dsp/drums/hi_hat.h"
#include "plaits/dsp/drums/synthetic_bass_drum.h"
#include "plaits/dsp/fx/overdrive.h"

namespace grav {

typedef plaits::HiHat<plaits::SquareNoise, plaits::SwingVCA, true, false> MetalHat;
typedef plaits::HiHat<plaits::RingModNoise, plaits::LinearVCA, false, true> RingHat;

struct Hit {
  bool sustain, trigger;
  float accent, f0, tone, decay;
  float a, b, c;                         // the model's own knobs, in its Render's order
};

PLAT_RAM_CODE void KickAnalog(plaits::AnalogBassDrum* d, const Hit* h, float* out, size_t n);
PLAT_RAM_CODE void KickDigital(plaits::SyntheticBassDrum* d, const Hit* h, float* out, size_t n);
PLAT_RAM_CODE void Drive(plaits::Overdrive* d, float amount, float* out, size_t n);
PLAT_RAM_CODE void HatMetal(MetalHat* d, const Hit* h, float* temp, float* out, size_t n);
PLAT_RAM_CODE void HatRing(RingHat* d, const Hit* h, float* temp, float* out, size_t n);

}  // namespace grav

#endif
