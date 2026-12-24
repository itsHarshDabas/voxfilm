// This video's own materials. Each is a function evaluated at every ray hit. Units are blocks, colours are linear RGB.
// They are also compiled for the graphics card, so keep them in *_mats.h headers, list each one with VF_MATERIAL at the end,
// and use only vf.h and plain math inside (no std::vector, no globals: pass values in through the Material fields a, b, c, p0..p3).
#pragma once
#include "vf.h"
namespace mats {
using namespace vf;

inline void clayFn(const Material& m, const ShadeIn& in, Surf& s) {
  float n = fbm3(in.P * 9.f, 4, in.seed);
  s.albedo = lerp(m.a, m.b, n) * in.tint;
  s.rough = m.rough;
}

}
VF_MATERIAL(mats::clayFn)
