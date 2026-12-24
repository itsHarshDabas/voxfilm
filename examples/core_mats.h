// Materials of core_test.cpp. They live in a *_mats.h header so that the GPU renderer can compile them too.
#pragma once
#include "vf.h"
namespace coretest {
using namespace vf;
inline void stoneFn(const Material&m,const ShadeIn&in,Surf&s){V3 p=in.P*16.f;int k=(int)std::floor(p.x*.999f+8),j=(int)std::floor(p.y*.999f+8),l=(int)std::floor(p.z*.999f+8);float h=h01(hash3(k,j,l,in.seed));float n=fbm3(in.P*24.f,3,in.seed);V3 c=lerp(m.a,m.b,h);c=c*(.75f+.5f*n);s.albedo=c*in.tint*in.cav;s.rough=clampf(m.rough+.25f*(n-.5f),.1f,1);float fade=clampf(1-in.footprint*60,0,1);if(fade>0){V3 q=in.P*70.f;float e=noise3(q,3);s.N=normalize(in.N+V3(noise3(q+V3(.4f,0,0),3)-e,noise3(q+V3(0,.4f,0),3)-e,noise3(q+V3(0,0,.4f),3)-e)*(.6f*fade));}}
inline void flameFn(const Material&m,const ShadeIn&,Surf&s){s.albedo=V3(0);s.emit=m.a*m.emit;}
inline void skinFn(const Material&m,const ShadeIn&in,Surf&s){s.albedo=m.a*(.9f+.2f*noise3(in.P*20.f,5));s.sss=.8f;s.rough=.45f;}
inline void eyeFn(const Material&m,const ShadeIn&,Surf&s){s.albedo=m.a;s.rough=.25f;s.coat=1;}
}
VF_MATERIAL(coretest::stoneFn)
VF_MATERIAL(coretest::flameFn)
VF_MATERIAL(coretest::skinFn)
VF_MATERIAL(coretest::eyeFn)
