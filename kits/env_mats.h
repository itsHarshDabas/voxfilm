// Procedural materials of the environment kit. Also compiled for the GPU: plain math only, nothing from the standard library but <cmath>, min, max.
#pragma once
#include "vf.h"
namespace vf::envk {
inline float fade(float fp,float freq){return 1-smooth(.2f,.7f,fp*freq);}      // 1 = detail fully resolved
inline V3 bump(V3 N,V3 P,float freq,float amp,uint32_t s){V3 q=P*freq;float e=.35f,c=noise3(q,s);V3 g(noise3(q+V3(e,0,0),s)-c,noise3(q+V3(0,e,0),s)-c,noise3(q+V3(0,0,e),s)-c);g=g*(amp/e);return normalize(N-(g-N*dot(g,N)));}
inline void cavity(V3&c,float k,float lo,float wear,V3 wearCol,float n){c=c*lerp(lo,1.f,clampf(k,0,1));if(k>1)c=lerp(c,wearCol,clampf((k-1)*2.6f,0,1)*wear*smooth(.25f,.7f,n));}
inline void matStone(const Material&M,const ShadeIn&in,Surf&s){ // stone, rock, dirt, plaster: p0 wetness, p1 micro bump, p2 dust, p3 wear
  float fp=in.footprint,f1=fade(fp,30),f2=fade(fp,110),f3=fade(fp,340);V3 o=V3(in.seed&63,(in.seed>>6)&63,0);
  float n1=noise3(in.P*27+o,M.seed),n2=f2>0?lerp(.5f,noise3(in.P*105+o,M.seed+1),f2):.5f;V3 c=in.col*in.tint;
  c=c*(.50f+.54f*lerp(.5f,n1,f1)+.46f*n2);float pit=0;if(f3>0){float n3=noise3(in.P*330+o,M.seed+2);c=c*(1+(n3-.5f)*.5f*f3);pit=smooth(.70f,.86f,noise3(in.P*V3(74)+o,M.seed+3))*f2;c=c*(1-.55f*pit);}cavity(c,in.cav,.34f,M.p3,c*1.55f+V3(.012f),n1);
  float w=0;if(M.p0>0){float a=noise3(in.wP*V3(.55f,.2f,.55f)+V3(3,1,7),77),b=noise3(in.wP*V3(2.3f,.8f,2.3f),78);w=M.p0*smooth(.34f,.62f,a*.72f+b*.28f)*lerp(1.f,.35f,smooth(.1f,1.6f,in.wP.y));w*=lerp(1.f,.75f,clampf(in.cav,0,1));}
  if(M.p2>0&&in.wP.y<1.2f){float d=M.p2*(1-in.wP.y/1.2f)*smooth(.3f,.8f,noise3(in.wP*3.1f,5));c=lerp(c,V3(.055f,.045f,.03f),clampf(d,0,.7f));}
  s.albedo=c*lerp(1.f,.52f,w);s.rough=clampf(lerp(M.rough+(n2-.5f)*.25f,.20f+.16f*n1,w),.12f,1);s.f0=lerp(M.f0,.05f,w);s.coat=w*.6f;
  if(f1>0)s.N=bump(s.N,in.P+o,38,M.p1*f1*lerp(1.f,.62f,w),9);if(f2>0)s.N=bump(s.N,in.P+o,130,M.p1*.70f*f2*lerp(1.f,.42f,w),10);if(f3>0)s.N=bump(s.N,in.P+o,340,M.p1*.45f*f3*lerp(1.f,.3f,w),12);s.rough=clampf(s.rough+.25f*pit,.12f,1);}
inline void matWood(const Material&M,const ShadeIn&in,Surf&s){ // p0 grain axis, p1 bump, p2 polish
  int ax=int(M.p0);float fp=in.footprint;V3 q=in.P+V3((in.seed&31)*1.7f);V3 f(1);f[ax]=.045f;float f1=fade(fp,60),f2=fade(fp,190);
  float w=noise3(q*3.f,4)*.35f;V3 g=q*f+V3(w*.05f);float n1=noise3(g*58,M.seed),n2=f2>0?lerp(.5f,noise3(g*185,M.seed+1),f2):.5f;V3 c=in.col*in.tint;
  float line=smooth(.62f,.80f,n1)*f1;c=c*(.74f+.34f*lerp(.5f,n1,f1)+.22f*n2)*(1-.38f*line);cavity(c,in.cav,.30f,.55f,c*1.7f+V3(.014f,.011f,.008f),noise3(q*21,3));
  s.albedo=c;s.rough=clampf(M.rough-.12f*n1+(n2-.5f)*.2f,.2f,1);s.f0=.04f;
  if(f1>0){V3 e;float eps=.004f;V3 gr;for(int a=0;a<3;a++){if(a==ax){gr[a]=0;continue;}V3 d(0);d[a]=eps;gr[a]=(noise3((g+d)*58,M.seed)-n1)/(eps*58);}s.N=normalize(s.N-(gr-s.N*dot(gr,s.N))*(M.p1*f1));}}
inline void matLeaf(const Material&M,const ShadeIn&in,Surf&s){s.ink=0;float n=noise3(in.P*31+V3(in.seed&31),2);V3 c=in.col*in.tint*(.65f+.7f*n);cavity(c,in.cav,.4f,.4f,c*1.5f,n);s.albedo=c;s.rough=M.rough-.15f*n;s.sss=.35f;s.f0=.04f;float f=fade(in.footprint,60);if(f>0)s.N=bump(s.N,in.P,52,.35f*f,3);}
inline void matBlade(const Material&M,const ShadeIn&in,Surf&s){s.ink=0;float n=noise3(in.wP*6,2);float k=clampf(in.cav,0,1);s.albedo=in.col*in.tint*lerp(.22f,1.35f,k)*(.7f+.6f*n);s.rough=.42f;s.sss=.45f;s.f0=.04f;}
inline void matMetal(const Material&M,const ShadeIn&in,Surf&s){V3 q=in.P+V3(in.seed&31);float n=fbm3(q*17,2,3),m=noise3(q*70,4);float r=clampf(smooth(.42f,.68f,n+(1-clampf(in.cav,0,1))*.3f)*M.p0,0,1);
  V3 c=in.col*in.tint*(.8f+.4f*m);V3 rust=lerp(V3(.12f,.045f,.018f),V3(.05f,.022f,.012f),m);cavity(c,in.cav,.5f,.7f,c*1.6f,n);s.albedo=lerp(c,rust,r);s.metal=lerp(.95f,.0f,r);s.rough=clampf(lerp(M.rough+.22f*(m-.5f),.85f,r),.14f,1);s.f0=.05f;float f=fade(in.footprint,90);if(f>0)s.N=bump(s.N,q,80,M.p1*f,6);}
inline void matPane(const Material&M,const ShadeIn&in,Surf&s){ // dark window glass, wavy and grimy; emit>0: dying light behind it
  float g=smooth(.45f,.75f,fbm3(in.P*V3(9,6,9)+V3(in.seed&31),2,3));s.albedo=lerp(V3(.004f,.006f,.009f),V3(.05f,.05f,.045f),g*.7f);s.rough=lerp(.06f,.5f,g);s.f0=.06f;s.coat=.8f*(1-g);s.N=bump(s.N,in.P+V3(in.seed&15),7,.05f,8);
  if(M.emit>0){float d=length(in.P-V3(0,-.25f,in.P.z));s.emit=M.a*in.tint*(M.emit*std::exp(-d*d*7.f)*(1-.6f*g)*in.col.x);}}
inline void matLGlass(const Material&M,const ShadeIn&in,Surf&s){ // lantern glass: seen-through flame glow. flame centre = object origin
  float g=fbm3(in.P*V3(28,18,28)+V3(in.seed&31),2,4);float r=std::sqrt(in.P.x*in.P.x*.5f+in.P.z*in.P.z*.5f);(void)r;float h=in.P.y;float side=std::min(std::fabs(in.P.x),std::fabs(in.P.z));
  float core=std::exp(-(side*side*420.f+(h+.01f)*(h+.01f)*(h>0?90.f:260.f)));float halo=std::exp(-(side*side*60.f+h*h*30.f));s.albedo=V3(.10f,.07f,.04f)*(.4f+g);s.rough=.12f+.3f*g;s.f0=.05f;s.coat=.6f;
  V3 hot(1.f,.62f,.22f),warm(1.f,.33f,.07f);s.emit=(hot*(core*9.f)+warm*(halo*1.5f*(.45f+.8f*g)+.07f))*in.tint*M.emit;}
inline void matFlame(const Material&M,const ShadeIn&in,Surf&s){s.albedo=V3(0);s.emit=in.col*in.tint*M.emit;s.rough=1;s.f0=0;}
inline void matWax(const Material&M,const ShadeIn&in,Surf&s){float n=noise3(in.P*40,2);s.albedo=in.col*in.tint*lerp(.6f,1.f,clampf(in.cav,0,1))*(.85f+.3f*n);s.rough=.32f+.2f*n;s.f0=.045f;s.sss=.7f;s.coat=.2f;float gl=clampf(in.cav-1.4f,0,1.5f);s.emit=V3(1.f,.38f,.09f)*(gl*M.emit)*in.tint;}
inline void matCloth(const Material&M,const ShadeIn&in,Surf&s){float f=fade(in.footprint,130);V3 q=in.P*402.f;float w=f>0?(std::sin(q.x)*std::sin(q.y+1.3f)+std::sin(q.z)*std::cos(q.x*.5f+q.y*.5f))*.5f:0;float n=noise3(in.P*24+V3(in.seed&31),2),n3=noise3(in.wP*2.1f,6);
  V3 c=in.col*in.tint*(.66f+.34f*n+.34f*n3+.22f*w*f);cavity(c,in.cav,.42f,.35f,c*1.4f,n);s.albedo=c;s.rough=.93f;s.f0=.03f;s.sss=.1f;float f2=fade(in.footprint,60);if(f2>0)s.N=bump(s.N,in.P,55,.45f*f2,5);}
inline void matWater(const Material&M,const ShadeIn&in,Surf&s){s.albedo=V3(.006f,.007f,.008f);s.rough=.05f;s.f0=.03f;s.coat=1;V3 p=in.wP*V3(5,1,5);s.N=bump(s.N,p+V3(in.t*.15f,0,0),1,.035f,8);}
inline void matFruit(const Material&M,const ShadeIn&in,Surf&s){float n=noise3(in.P*V3(60,14,60)+V3(in.seed&31),2),m=noise3(in.P*20+V3(in.seed&15),3);V3 c=in.col*in.tint*(.7f+.6f*n);c=lerp(c,V3(.35f,.24f,.04f),smooth(.62f,.85f,m)*.5f);cavity(c,in.cav,.5f,.2f,c*1.3f,n);s.albedo=c;s.rough=.22f+.2f*m;s.f0=.05f;s.coat=.5f;}
inline void matVoid(const Material&M,const ShadeIn&in,Surf&s){s.albedo=V3(.0012f);s.rough=1;s.f0=0;}
}
VF_MATERIAL(vf::envk::matStone)
VF_MATERIAL(vf::envk::matWood)
VF_MATERIAL(vf::envk::matLeaf)
VF_MATERIAL(vf::envk::matBlade)
VF_MATERIAL(vf::envk::matMetal)
VF_MATERIAL(vf::envk::matPane)
VF_MATERIAL(vf::envk::matLGlass)
VF_MATERIAL(vf::envk::matFlame)
VF_MATERIAL(vf::envk::matWax)
VF_MATERIAL(vf::envk::matCloth)
VF_MATERIAL(vf::envk::matWater)
VF_MATERIAL(vf::envk::matFruit)
VF_MATERIAL(vf::envk::matVoid)
