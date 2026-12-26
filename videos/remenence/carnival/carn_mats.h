// carnival-only materials
#pragma once
#include "vf.h"
namespace carnm {
using namespace vf;
// dark glossy liquid with a strong reflection (T11 pool): a colour, rough from m.rough
inline void mirror(const Material&m,const ShadeIn&in,Surf&s){s.albedo=m.a*in.tint;s.rough=m.rough;s.coat=0;s.f0=.04f;s.metal=.85f;s.ink=0;s.emit=m.b*m.emit;}
}
VF_MATERIAL(carnm::mirror)
