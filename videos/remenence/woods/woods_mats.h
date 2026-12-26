// WOODS sequence materials (T12-T19). Inline + VF_MATERIAL so the GPU path can use them too.
#pragma once
#include "vf.h"
namespace wdm {
using namespace vf;
inline float sm(float a,float b,float x){float t=(x-a)/(b-a);t=t<0?0:(t>1?1:t);return t*t*(3-2*t);}
// BARK: a = bark colour, b = moss colour. Large vertical streaks + moss on the lower trunk / one side (big-scale albedo only, cel friendly).
inline void bark(const Material&m,const ShadeIn&in,Surf&s){V3 p=in.P;float st=noise3(V3(p.x*5.f,p.y*.35f,p.z*5.f),201);float st2=noise3(V3(p.x*13.f,p.y*1.1f,p.z*13.f),203);
  float ms=sm(.50f,.72f,noise3(V3(p.x*1.1f,p.y*.5f,p.z*1.1f),202))*sm(3.0f,.2f,p.y)+.35f*sm(.2f,.9f,p.x+p.z*.3f)*sm(.6f,.75f,noise3(p*.9f,204));
  V3 c=m.a*in.tint*(.78f+.30f*st+.12f*st2);c=lerp(c,m.b,clampf(ms,0,1)*.75f);s.albedo=c;s.rough=.92f;s.f0=.03f;}
// GROUND: a = dark soil, b = moss, c = dry leaf litter. World-space patches.
inline void ground(const Material&m,const ShadeIn&in,Surf&s){V3 w=in.wP;float n1=noise3(V3(w.x*.35f,.5f,w.z*.35f),211),n2=noise3(V3(w.x*1.7f,1.5f,w.z*1.7f),212),n3=noise3(V3(w.x*.9f,2.5f,w.z*.9f),213);
  V3 c=lerp(m.a,m.b,sm(.45f,.70f,n1)*.8f);c=lerp(c,m.c,sm(.40f,.62f,n3)*.85f);c=c*(.85f+.25f*n2);s.albedo=c*in.tint;s.rough=.95f;s.f0=.02f;}
// LEAF (vertex colour, no ink lines, a touch of translucency): albedo = a * vertex colour * tint
inline void leaf(const Material&m,const ShadeIn&in,Surf&s){s.albedo=m.a*in.col*in.tint;s.rough=.7f;s.f0=.03f;s.ink=0;s.sss=m.p0;}
// FOLIAGE (canopy clumps / bushes): a dark green, b lighter tip colour; ink on (silhouettes) unless p1>0
inline void foliage(const Material&m,const ShadeIn&in,Surf&s){float n=noise3(in.P*2.2f,221);s.albedo=lerp(m.a,m.b,sm(.45f,.75f,n))*in.tint;s.rough=.85f;s.ink=m.p1>0?0.f:1.f;}
// MOON DISC (flat disc in its XY plane, radius 1): b = colour, emit = strength. Soft maria + limb darkening, no ink.
inline void moon(const Material&m,const ShadeIn&in,Surf&s){float x=in.P.x,y=in.P.y;float r2=x*x+y*y;float limb=std::sqrt(std::max(0.f,1-r2*.80f));
  float a=fbm3(V3(x*1.3f+3.1f,y*1.3f,2.3f),4,11),b=fbm3(V3(x*4.f,y*4.f,7.7f),3,12);float mar=1-.30f*sm(.48f,.66f,a)-.10f*sm(.4f,.7f,b);
  s.albedo=V3(0);s.ink=0;s.emit=m.b*(m.emit*mar*(.72f+.28f*limb));}
// SHOCK RING / ground crack glow: emissive b*emit*tint.x, no ink
inline void hot(const Material&m,const ShadeIn&in,Surf&s){s.albedo=m.a;s.ink=0;s.emit=m.b*(m.emit*in.tint.x);}
// BREATH / mist puff: faint self-lit pale, no ink (reads as vapour in the dark)
inline void mist(const Material&m,const ShadeIn&in,Surf&s){s.albedo=m.a*.2f;s.ink=0;s.emit=m.b*(m.emit*in.tint.x);s.rough=1;}
}
VF_MATERIAL(wdm::bark)
VF_MATERIAL(wdm::ground)
VF_MATERIAL(wdm::leaf)
VF_MATERIAL(wdm::foliage)
VF_MATERIAL(wdm::moon)
VF_MATERIAL(wdm::hot)
VF_MATERIAL(wdm::mist)
