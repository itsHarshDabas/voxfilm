// HOME sequence materials (floorboards, tiles, wallpaper, clapboard siding, ground).
#pragma once
#include "vf.h"
namespace homem {
using namespace vf;
inline float fr(float x){return x-std::floor(x);}
// floorboards: a/b two wood tones, p0 board width, p1 = 0 boards run along Z, 1 along X
inline void planks(const Material&m,const ShadeIn&in,Surf&s){float u=m.p1>.5f?in.wP.z:in.wP.x,v=m.p1>.5f?in.wP.x:in.wP.z;
  float x=u/m.p0;int i=(int)std::floor(x);float off=h01(hashu(uint32_t(i+911)))*1.9f;float z=(v+off)/1.5f;int k=(int)std::floor(z);
  float tone=h01(hash3(i,k,3,17));float g=noise3(V3(u*55.f,v*2.2f,tone*9.f),23);
  V3 c=lerp(m.a,m.b,tone)*(.86f+.28f*g);float fx=x-i;if(fx<.035f||fx>.965f)c=c*.35f;if(z-k<.005f)c=c*.4f;
  s.albedo=c;s.rough=m.rough;s.coat=m.p2;s.f0=.04f;}
// kitchen checker tiles: a/b, p0 size
inline void tiles(const Material&m,const ShadeIn&in,Surf&s){float x=in.wP.x/m.p0,z=in.wP.z/m.p0;int i=(int)std::floor(x),k=(int)std::floor(z);
  V3 c=((i+k)&1)?m.a:m.b;c=c*(.93f+.14f*noise3(in.wP*7.f,11));if(fr(x)<.025f||fr(z)<.025f)c=c*.45f;s.albedo=c;s.rough=m.rough;s.coat=m.p1;s.f0=.04f;}
// wallpaper with soft vertical stripes (walls are axis aligned): a base, b stripe, p0 period
inline void paper(const Material&m,const ShadeIn&in,Surf&s){float u=(in.wP.x+in.wP.z)/m.p0;float f=fr(u);V3 c=f<.42f?m.b:m.a;if(f>.69f&&f<.73f)c=m.b;s.albedo=c;s.rough=.9f;}
// horizontal clapboard siding: a colour, p0 board height
inline void siding(const Material&m,const ShadeIn&in,Surf&s){float f=fr(in.wP.y/m.p0);V3 c=m.a*(.9f+.2f*noise3(V3(in.wP.x*1.3f,std::floor(in.wP.y/m.p0),0),7));
  if(f<.10f)c=c*.35f;else if(f>.88f)c=c*1.2f;s.albedo=c;s.rough=.8f;}
// speckled ground / asphalt / lawn: a b, p0 frequency
inline void ground(const Material&m,const ShadeIn&in,Surf&s){float n=noise3(in.wP*m.p0,29),n2=noise3(in.wP*m.p0*.13f,31);s.albedo=lerp(m.a,m.b,clampf((n-.5f)*2.2f+n2-.1f,0,1));s.rough=m.rough;s.ink=0;}
}
VF_MATERIAL(homem::planks)
VF_MATERIAL(homem::tiles)
VF_MATERIAL(homem::paper)
VF_MATERIAL(homem::siding)
VF_MATERIAL(homem::ground)
