// Cel shading, shared by the CPU and GPU renderers. Turned on per shot with Scene::cel (see vf.h).
// Path-traced light is noisy, and cutting noisy light into bands gives ragged edges that crawl. So here the direct light is worked out
// exactly, per anti-aliasing sample: every light from its centre, one shadow ray each, then the sum is cut into flat tones. Ink lines are
// found with rays around the sample, so they have the same width everywhere and are as smooth as any other edge. None of it is random
// from frame to frame. Only the soft bounced light (Cel::gi) still comes from the path tracer, through the usual filters.
#pragma once
#include "shade.h"
namespace core {
struct CelHit{ float t; V3 P,N; }; // t = view depth, N = geometric normal (world), facing the camera. t<0: nothing there
constexpr int CELRING=8; // directions looked at per sample; the ring is turned differently for every sample of a pixel
constexpr int CELMIN=5; // samples before a pixel may be called flat; hard edges need more than the usual 3
// width of a line in pixels at depth z: the picture's short side sets the scale, far things get thinner lines
inline float inkWidth(const Cel&c,const Cam&cam,float z){float k=std::min(cam.W,cam.H)/1080.f;return std::max(c.line*k*clampf(std::sqrt(c.lineNear/std::max(z,.01f)),.4f,1.25f),.75f);}
// how strongly this sample is ink, 0..1. probe(dirs,n,hits) traces camera rays. The sample draws a line when a surface behind it starts closer than the
// line width (outline), or when the surface folds within half of it (crease). Relief smaller than c.detail blocks gets no lines.
template<class Probe> inline float inkAt(const Cel&c,const Cam&cam,const SP&s,float z,float px,float py,float turn,Probe&&probe){
  float w=inkWidth(c,cam,z);if(c.line<=0||s.ink<=0)return 0;V3 d[2*CELRING];CelHit h[2*CELRING],f[2*CELRING];float cs[CELRING],sn[CELRING],pw=z*2*cam.th/cam.H;bool far=false; // pw: size of a pixel at the sample, in blocks
  for(int i=0;i<CELRING;i++){float a=2*PI*(i+turn)/CELRING;cs[i]=std::cos(a);sn[i]=std::sin(a);d[i]=cam.dir(px+cs[i]*w,py+sn[i]*w);d[i+CELRING]=cam.dir(px+cs[i]*w*.5f,py+sn[i]*w*.5f);}
  probe(d,2*CELRING,h);
  // is the step or fold in direction i only a small chip or groove? look further along: past a groove the surface of the sample comes back, and behind a chip that of q
  auto same=[&](const CelHit&p,V3 N,V3 P){return p.t>=0&&dot(p.N,N)>.7f&&std::fabs(dot(N,P-p.P))<c.detail*2.5f;};
  auto small=[&](int i,const CelHit&q,bool back){int k=(i+CELRING/2)%CELRING;
    if(!far){far=true;for(int j=0;j<2*CELRING;j++){float r=std::max(w,(j<CELRING?1.2f:2.2f)*c.detail/pw);d[j]=cam.dir(px+cs[j%CELRING]*r,py+sn[j%CELRING]*r);}probe(d,2*CELRING,f);}
    return same(f[i],s.Ng,s.P)||same(f[i+CELRING],s.Ng,s.P)||(back&&(same(f[k],q.N,q.P)||same(f[k+CELRING],q.N,q.P)));};
  for(int i=0;i<2*CELRING;i++){const CelHit&q=h[i];if(q.t<0){if(i<CELRING)return s.ink;continue;}float gap=dot(s.Ng,s.P-q.P); // how far q lies behind the plane of the sample
    if(q.t>z&&gap>std::max(c.detail*(i<CELRING?3.f:1.f),pw*w*3)&&!small(i%CELRING,q,gap<c.detail*3))return s.ink;} // big steps get the full width, small ones half
  if(c.crease<=0)return 0;
  for(int i=0;i<CELRING;i++){const CelHit&q=h[i+CELRING];if(q.t<0||dot(q.N,s.Ng)>.55f||std::fabs(dot(s.Ng,s.P-q.P))>c.detail+pw*w*3||small(i,q,true))continue;return s.ink*c.crease;}
  return 0;}
// flat tone for an amount of light x (1 = fully lit): bands steps, each a third of the light and about half the brightness of the one above
inline float celTone(const Cel&c,float x){float th=.6f,v=1;for(int i=0;i<c.bands;i++){if(x>=th)return v;th*=.33f;v*=.5f;}return 0;}
// direct light on a sample, in flat tones. light(i) returns light i, occluded(o,d,tnear,tfar) traces a shadow ray
template<class L,class Occ> inline V3 celLight(const Cel&c,const SP&s,int nl,float expo,L&&light,Occ&&occluded){V3 E(0),H(0);float gloss=std::max(s.coat,smooth(.5f,.25f,s.rough));
  for(int i=0;i<nl;i++){const auto&l=light(i);V3 v;float sc=1,far=1e6f;if(l.type==L_SUN)v=-l.dir;else{v=l.pos-s.P;float d2=dot(v,v),d=std::sqrt(d2)+1e-9f;v=v/d;sc=1/std::max(d2,l.radius*l.radius);far=std::max(d-l.radius*1.01f,d*.02f);if(l.type==L_SPOT)sc*=smooth(l.cosOut,l.cosIn,-dot(v,l.dir));}
    float n=dot(s.Ns,v);if(n<=.02f||dot(s.Ng,v)<=-.2f)continue;V3 e=l.power*(sc*n*2.05f*expo/PI);if(mx(e)<.004f)continue;
    V3 o=s.P+s.Ns*std::min(c.detail,far*.25f)+s.Ng*s.eps;if(occluded(o,v,0.f,far))continue; // start above the small relief, it would only add grit
    E+=e;if(gloss>.05f&&c.highlight>0){float nh=dot(s.N,normalize(v+s.V)),a=s.coat>.3f?.05f:s.rough*s.rough;if(nh>1-std::max(.004f,.35f*a))H+=l.power*(gloss*c.highlight*std::min(1.f,mx(e)*2)/std::max(1e-6f,mx(l.power)));}}
  float x=.5f*(lum(E)+mx(E)),k=celTone(c,x);V3 A=s.A+V3(std::max(0.f,s.F0.x-.05f),std::max(0.f,s.F0.y-.05f),std::max(0.f,s.F0.z-.05f)); // metals show their colour as paint
  V3 r=A*c.shadow;if(k>0)r+=A*E*(c.key*k/x);return (r+H)*(1/std::max(1e-6f,expo));}
inline void celPaint(const Cel&c,SP&s){float l=lum(s.A);s.A=V3(l)+(s.A-V3(l))*c.sat;s.A=V3(clampf(s.A.x,0,.96f),clampf(s.A.y,0,.96f),clampf(s.A.z,0,.96f));}
}
