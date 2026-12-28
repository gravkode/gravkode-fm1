// Copyright 2021 Emilie Gillet.
//
// Author: Emilie Gillet (emilie.o.gillet@gmail.com)
//
// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"), to deal
// in the Software without restriction, including without limitation the rights
// to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
// copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions:
// 
// The above copyright notice and this permission notice shall be included in
// all copies or substantial portions of the Software.
// 
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
// THE SOFTWARE.
// 
// See http://creativecommons.org/licenses/MIT/ for more information.
//
// -----------------------------------------------------------------------------
//
// 6-operator FM synth.

#include "plaits/dsp/engine2/six_op_engine.h"

#include <algorithm>
#include <cstring>
#include <new>

#include "plaits/resources.h"

namespace plaits {

using namespace fm;
using namespace std;
using namespace stmlib;

void FMVoice::Init(fm::Algorithms<6>* algorithms, float sample_rate) {
  voice_.Init(algorithms, sample_rate);
  lfo_.Init(sample_rate);
  
  parameters_.sustain = false;
  parameters_.gate = false;
  parameters_.note = 48.0f;
  parameters_.velocity = 0.5f;
  parameters_.brightness = 0.5f;
  parameters_.envelope_control = 0.5f;
  parameters_.pitch_mod = 0.0f;
  parameters_.amp_mod = 0.0f;
  
  patch_ = NULL;
}

PLAT_RAM_CODE __attribute__((noinline)) void FMVoice::Render(float* buffer, size_t size) {
  if (!patch_) {
    return;
  }
  voice_.Render(parameters_, buffer, size);
}

void FMVoice::LoadPatch(const fm::Patch* patch) {
  if (patch == patch_) {
    return;
  }
  patch_ = patch;
  voice_.SetPatch(patch_);
  lfo_.Set(patch_->modulations);
}

const int kNumPatchesPerBank = 32;

// Routing programs never change after compilation. Build one table
// before the audio thread starts. The FM-1 has no static constructors.
fm::Algorithms<6>* SixOpEngine::algorithms_ = nullptr;

void SixOpEngine::PrepareAlgorithms() {
  using Table = fm::Algorithms<6>;
  alignas(Table) static unsigned char storage[sizeof(Table)];
  if (!algorithms_) {
    algorithms_ = new (storage) Table();
    algorithms_->Init();
  }
}

void SixOpEngine::Init(BufferAllocator* allocator) {
  patch_index_quantizer_.Init(32, 0.005f, false);

  PrepareAlgorithms();
  for (int i = 0; i < kNumSixOpVoices; ++i) {
    voice_[i].Init(algorithms_, kCorrectedSampleRate);
  }
  temp_buffer_ = allocator->Allocate<float>(kMaxBlockSize * 4);
  acc_buffer_ = allocator->Allocate<float>(kMaxBlockSize * kNumSixOpVoices);
  patches_ = allocator->Allocate<fm::Patch>(kNumPatchesPerBank);
  
  active_voice_ = kNumSixOpVoices - 1;
  rendered_voice_ = 0;
  custom_valid_ = false;
}

void SixOpEngine::Reset() {
  // Terykons: after the outer ENV reaches zero, discard the held DX gates and staggered tail.
  // Keep the allocated patch bank; restarting a silent voice must not unpack all 32 patches again.
  for (int i = 0; i < kNumSixOpVoices; ++i) {
    voice_[i].Init(algorithms_, kCorrectedSampleRate);
  }
  fill(temp_buffer_, temp_buffer_ + kMaxBlockSize * 4, 0.0f);
  fill(acc_buffer_, acc_buffer_ + kMaxBlockSize * kNumSixOpVoices, 0.0f);
  active_voice_ = kNumSixOpVoices - 1;
  rendered_voice_ = 0;
}

void SixOpEngine::LoadUserData(const uint8_t* user_data) {
  // Terykons banks are immutable ROM. Decode only the requested patches
  // and keep their addresses stable for the other internal voice's tail.
  bank_ = user_data;
  loaded_ = 0;
  for (int i = 0; i < kNumSixOpVoices; ++i) {
    voice_[i].UnloadPatch();
  }
}

// Terykons 1.8: SixOpEngine::Render and FMVoice::Render run from the RAM of the
// FM-1. The free-running mode and the loading of patches stay in the flash.
__attribute__((noinline)) void SixOpEngine::Patches(
    SixOpEngine* e, const EngineParameters& parameters, int patch_index) {
  // Terykons: the sound editor's patch (parameters.fm_patch) replaces the bank's, for held notes too.
  if (parameters.fm_patch) {
    std::memcpy(&e->custom_patch_, parameters.fm_patch, sizeof(e->custom_patch_));
    e->custom_valid_ = true;
    for (int i = 0; i < kNumSixOpVoices; ++i)
      if (e->voice_[i].patch() == &e->custom_patch_) e->voice_[i].RefreshPatch();
  } else {
    if (e->bank_) {
      e->patches_[patch_index].Unpack(e->bank_ + patch_index * fm::Patch::SYX_SIZE);
    } else {
      e->patches_[patch_index] = fm::Patch();   // (Terykons 1.10: the banks are not in the flash: silent)
    }
    e->loaded_ |= 1u << patch_index;
  }
}

__attribute__((noinline)) void SixOpEngine::Load(FMVoice* v, const fm::Patch* patch) {
  v->LoadPatch(patch);
}

__attribute__((noinline)) void SixOpEngine::Unpatched(
    SixOpEngine* e, const EngineParameters& parameters, const fm::Patch* patch) {
  const float t = parameters.morph;
  e->voice_[0].mutable_lfo()->Scrub(2.0f * kCorrectedSampleRate * t);

  for (int i = 0; i < kNumSixOpVoices; ++i) {
    e->voice_[i].LoadPatch(patch);
    Voice<6>::Parameters* p = e->voice_[i].mutable_parameters();
    p->sustain = i == 0 ? true : false;
    p->gate = false;
    p->note = parameters.note;
    p->velocity = parameters.accent;
    p->brightness = parameters.timbre;
    p->envelope_control = t;
    e->voice_[i].set_modulations(e->voice_[0].lfo());
  }
}

PLAT_RAM_CODE void SixOpEngine::Render(
    const EngineParameters& parameters,
    float* out,
    float* aux,
    size_t size,
    bool* already_enveloped) {
  int patch_index = patch_index_quantizer_.Process(
      parameters.harmonics * 1.02f);
  if (parameters.fm_patch
      ? !custom_valid_ || PLAT_FAR(memcmp)(&custom_patch_, parameters.fm_patch, sizeof(custom_patch_))
      : !(loaded_ & (1u << patch_index)))
    PLAT_FAR(Patches)(this, parameters, patch_index);
  const fm::Patch* selected_patch = parameters.fm_patch ? &custom_patch_ : &patches_[patch_index];
  
  if (parameters.trigger & TRIGGER_UNPATCHED) {
    PLAT_FAR(Unpatched)(this, parameters, selected_patch);
  } else {
    // Terykons: a knob edit must reach a currently held note too. Do not retarget a previous release on a new strike:
    // that strike chooses its own internal voice below, preserving the other voice's old patch tail.
    if (!(parameters.trigger & TRIGGER_RISING_EDGE) && (parameters.trigger & TRIGGER_HIGH) &&
        voice_[active_voice_].patch() != selected_patch)
      PLAT_FAR(Load)(&voice_[active_voice_], selected_patch);
    if (parameters.trigger & TRIGGER_RISING_EDGE) {
      active_voice_ = (active_voice_ + 1) % kNumSixOpVoices;
      PLAT_FAR(Load)(&voice_[active_voice_], selected_patch);
      voice_[active_voice_].mutable_lfo()->Reset();
    }
    Voice<6>::Parameters* p = voice_[active_voice_].mutable_parameters();
    p->note = parameters.note;
    p->velocity = parameters.accent;
    p->envelope_control = parameters.morph;
    voice_[active_voice_].mutable_lfo()->Step(float(size));
    
    for (int i = 0; i < kNumSixOpVoices; ++i) {
      Voice<6>::Parameters* p = voice_[i].mutable_parameters();
      p->brightness = parameters.timbre;
      p->sustain = false;
      p->gate = (parameters.trigger & TRIGGER_HIGH) && (i == active_voice_);
      if (voice_[i].patch() != voice_[active_voice_].patch()) {
        voice_[i].mutable_lfo()->Step(float(size));
        voice_[i].set_modulations(voice_[i].lfo());
      } else {
        voice_[i].set_modulations(voice_[active_voice_].lfo());
      }
    }
  }

  // Naive block rendering.
  // fill(temp_buffer_[0], temp_buffer_[size], 0.0f);
  // for (int i = 0; i < kNumSixOpVoices; ++i) {
  //   voice_[i].Render(temp_buffer_, size);
  // }

  // Staggered rendering.
  PLAT_FAR(memcpy)(
      &temp_buffer_[0], &acc_buffer_[0],
      (kNumSixOpVoices - 1) * size * sizeof(float));
  PLAT_FAR(memset)(
      &temp_buffer_[(kNumSixOpVoices - 1) * size], 0, size * sizeof(float));
  rendered_voice_ = (rendered_voice_ + 1) % kNumSixOpVoices;
  voice_[rendered_voice_].Render(temp_buffer_, size * kNumSixOpVoices);

  for (size_t i = 0; i < size; ++i) {
    aux[i] = out[i] = SoftClip(temp_buffer_[i] * 0.25f);
  }
  PLAT_FAR(memcpy)(
      &acc_buffer_[0], &temp_buffer_[size],
      (kNumSixOpVoices - 1) * size * sizeof(float));
}

}  // namespace plaits
