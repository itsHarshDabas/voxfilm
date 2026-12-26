// Shared materials (GPU-compatible: inline fns + VF_MATERIAL). a = base colour, b = second colour, emit = emission strength, p0 = clear coat.
#pragma once
#include "vf.h"
namespace remm {
using namespace vf;
inline void paint(const Material&m,const ShadeIn&in,Surf&s){s.albedo=m.a*in.tint;s.rough=m.rough;s.coat=m.p0;s.f0=m.f0;s.metal=m.metal;}
inline void glow(const Material&m,const ShadeIn&in,Surf&s){s.albedo=m.a*.1f;s.emit=m.b*m.emit*in.tint;s.ink=0;}
inline void noink(const Material&m,const ShadeIn&in,Surf&s){s.albedo=m.a*in.tint;s.rough=m.rough;s.ink=0;}
}
VF_MATERIAL(remm::paint)
VF_MATERIAL(remm::glow)
VF_MATERIAL(remm::noink)
