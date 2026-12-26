// OPEN sequence materials (underworld room, street outside the fence)
#pragma once
#include "vf.h"
namespace openm {
using namespace vf;
// asphalt: a base colour, b speckle colour. Wet patches (p0 = amount) turn glossy and reflect the bulbs.
inline void asphalt(const Material&m,const ShadeIn&in,Surf&s){V3 p=in.wP;float sp=noise3(p*38.f,5),gr=noise3(p*7.f,9),big=noise3(p*.75f+V3(3.1f,0,1.7f),11)+.35f*noise3(p*2.3f,12);
  V3 c=m.a*(.8f+.4f*gr);if(sp>.72f)c=lerp(c,m.b,.7f);float wet=clampf((big-.72f)*7.f,0,1)*m.p0;
  s.albedo=c*(1-.55f*wet);s.rough=lerp(.9f,.06f,wet);s.coat=wet;s.f0=lerp(.02f,.06f,wet);
  float cr=std::fabs(noise3(p*1.7f+V3(9.f),13)-.5f);if(cr<.006f&&wet<.3f)s.albedo=s.albedo*.45f;s.ink=0;}
// wooden boards: a colour, instance tint varies each board; grain runs along object X (p0=0) or Y (p0=1)
inline void board(const Material&m,const ShadeIn&in,Surf&s){V3 p=in.wP;V3 q=m.p0>0?V3(p.x*26.f,p.y*1.6f,p.z*26.f):V3(p.x*1.6f,p.y*26.f,p.z*26.f);float g=noise3(q,21);
  s.albedo=m.a*in.tint*(.78f+.44f*g);s.rough=m.rough;s.coat=.05f;s.ink=1;}
// cloth with soft folds tone
inline void cloth(const Material&m,const ShadeIn&in,Surf&s){float n=noise3(in.wP*6.f,31);s.albedo=m.a*in.tint*(.85f+.3f*n);s.rough=.95f;s.f0=.02f;}
// matte black ink with a violet edge glow (no glossy coat: highlights on the blobs read as polka dots). instance tint = camera in object space
// p1 = height/radius stretch of the instance, so the rim is measured in (approximate) world space on tall thin streams
inline void ink(const Material&m,const ShadeIn&in,Surf&s){float k=m.p1>0?m.p1:1.f;V3 V=in.tint-in.P,N=in.N;V.y*=k;N.y/=k;float nv=std::fabs(dot(normalize(N),normalize(V)));float rim=std::pow(1-nv,m.p0>0?m.p0:3.5f);
  s.albedo=m.a*.4f;s.rough=.7f;s.coat=0;s.f0=.01f;s.ink=0;s.emit=m.b*(m.emit*rim);}
// striped carnival tent, dimly self lit: stripes by angle around object Y
inline void tent(const Material&m,const ShadeIn&in,Surf&s){float a=std::atan2(in.P.z,in.P.x)*(10.f/3.14159265f);bool odd=(int(std::floor(a))&1)!=0;V3 c=odd?m.a:m.b;
  s.albedo=c*.5f;s.emit=c*m.emit*(1.f+.8f*(in.P.y<1.2f?1.f:0.f));s.rough=.9f;s.ink=0;}
}
VF_MATERIAL(openm::asphalt)
VF_MATERIAL(openm::board)
VF_MATERIAL(openm::cloth)
VF_MATERIAL(openm::tent)
VF_MATERIAL(openm::ink)
