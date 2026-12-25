// Materials of cel_test.cpp
#pragma once
#include "vf.h"
namespace celtest {
using namespace vf;
inline void paint(const Material&m,const ShadeIn&in,Surf&s){s.albedo=m.a*in.tint;s.rough=m.rough;s.coat=m.p0;}
inline void ball(const Material&m,const ShadeIn&in,Surf&s){float a=std::atan2(in.P.z,in.P.x)*(3/PI);int k=(int)std::floor(a+6);s.albedo=std::fabs(in.P.y)>.93f*m.p1?m.b:(k&1)?m.a:m.b;s.rough=.3f;s.coat=1;}
}
VF_MATERIAL(celtest::paint)
VF_MATERIAL(celtest::ball)
