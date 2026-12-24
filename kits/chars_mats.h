// Procedural character materials. Baked per-chip colour arrives in in.col, chip edge/groove factor in in.cav (0..1 groove, >1 worn convex edge).
// Also compiled for the GPU: plain math only, nothing from the standard library but <cmath>, min, max.
#pragma once
#include "chars_math.h"
#include "chars_cracks.h"
namespace vf{ namespace ck{
inline float fade(float fp,float size){return 1-smooth(size*.30f,size*.9f,fp);}
template<class F> inline V3 bump(V3 N,V3 p,float e,float amp,F f){float c=f(p);V3 g((f(p+V3(e,0,0))-c)/e,(f(p+V3(0,e,0))-c)/e,(f(p+V3(0,0,e))-c)/e);g=g-N*dot(g,N);return normalize(N-g*amp);}
inline float cavMul(float k,float depth){return k<1?lerp(1-depth,1,k):1+(k-1)*.35f;}
inline V3 vmax(V3 a,float b){return{std::max(a.x,b),std::max(a.y,b),std::max(a.z,b)};}

inline void fSkin(const Material&M,const ShadeIn&in,Surf&s){
  V3 p=in.P*64.f; float fm=fade(in.footprint*64,.9f),fp=fade(in.footprint*64,.12f);
  V3 c=in.col*in.tint; float blot=noise3(p*.35f,11)*.6f+noise3(p*1.1f,12)*.4f;
  c=c*lerp(V3(1.05f,.94f,.90f),V3(.96f,1.03f,1.05f),blot)*(.93f+.14f*noise3(p*2.7f,5));
  float por=0; if(fp>0){ auto f=[](V3 q){float a=noise3(q*13.f,21),b=noise3(q*3.1f,22),c2=noise3(V3(q.x*9.f+q.y*4.f,q.y*9.f-q.x*4.f,q.z*9.f),23);return -.016f*smooth(.60f,.88f,a)+.045f*b+.007f*c2;}; s.N=bump(s.N,p,.018f,.85f*fp,f); por=smooth(.60f,.88f,noise3(p*13.f,21))*fp; }
  else if(fm>0){auto f=[](V3 q){return .05f*noise3(q*3.1f,22);};s.N=bump(s.N,p,.06f,.8f*fm,f);}
  c=c*(1-.13f*por); c=c*V3(cavMul(in.cav,.20f),cavMul(in.cav,.30f),cavMul(in.cav,.34f));
  s.albedo=c; float oil=noise3(p*.5f,31); s.rough=clampf(lerp(.36f,.62f,oil)+.14f*por+(in.cav<1?(1-in.cav)*.2f:0),.2f,1); s.f0=.034f; s.sss=.45f; s.coat=.10f*(1-oil); }

inline void fCloth(const Material&M,const ShadeIn&in,Surf&s){
  V3 p=in.P*64.f; V3 a=vabs(in.N); float u,v; if(a.z>=a.x&&a.z>=a.y){u=p.x;v=p.y;}else if(a.x>=a.y){u=p.z;v=p.y;}else{u=p.x;v=p.z;}
  const float T=9.f; float fw=fade(in.footprint*64,.20f),fm=fade(in.footprint*64,.8f); V3 c=in.col*in.tint;
  float n=noise3(p*1.3f,41),n2=noise3(V3(p.x*.4f,p.y*.4f,p.z*.4f),42); c=c*(.80f+.28f*n)*(.88f+.24f*n2);
  if(fw>0){ float U=u*T,V=v*T,iu=std::floor(U/PI),iv=std::floor(V/PI); bool over=(int(iu)+int(iv))&1; float su=std::fabs(std::sin(U)),sv=std::fabs(std::sin(V)); float ht=over?su*(.55f+.45f*sv):sv*(.55f+.45f*su);
    float thr=.75f+.5f*h01(hash3(over?(int)iu:(int)iv,over?1:0,7,3)); c=c*lerp(1,(.55f+.6f*ht)*thr,fw*.85f);
    V3 g(0);float du=over?std::cos(U)*(std::sin(U)>0?1:-1):.45f*std::cos(U)*(std::sin(U)>0?1:-1),dv=over?.45f*std::cos(V)*(std::sin(V)>0?1:-1):std::cos(V)*(std::sin(V)>0?1:-1);
    if(a.z>=a.x&&a.z>=a.y)g=V3(du,dv,0);else if(a.x>=a.y)g=V3(0,dv,du);else g=V3(du,0,dv); s.N=normalize(s.N-g*(.42f*fw)); }
  if(fm>0){auto f=[](V3 q){return .10f*noise3(q*1.7f,43);};s.N=bump(s.N,p,.08f,.9f*fm,f);}
  float fuzz=std::pow(1-clampf(std::fabs(dot(s.N,in.N)),0,1),2.f);
  s.albedo=c*cavMul(in.cav,.40f)*(1+.3f*fuzz); s.rough=.93f; s.f0=.025f; s.sss=.12f; }

inline void fHair(const Material&M,const ShadeIn&in,Surf&s){ // strands: thin striations along object Y (or Z on top faces)
  V3 p=in.P*64.f; V3 a=vabs(in.N); float u=(a.x>a.z&&a.x>a.y)?p.z:p.x, along=(a.y>a.x&&a.y>a.z)?p.z:p.y; float ff=fade(in.footprint*64,.22f); V3 c=in.col*in.tint;
  float w=u+.25f*noise3(V3(u*.4f,along*.18f,3),51); float st=noise3(V3(w*6.5f,along*.35f,p.z*.2f+p.x*.1f),52);
  c=c*lerp(1.f,.66f+.72f*st,ff*.9f+.1f)*(.85f+.3f*noise3(V3(w*1.5f,along*.2f,0),53));
  if(ff>0){float e=.02f;float g=(noise3(V3((w+e)*6.5f,along*.35f,p.z*.2f+p.x*.1f),52)-st)/e;V3 d(0);if(a.x>a.z&&a.x>a.y)d.z=1;else d.x=1;d=d-in.N*dot(d,in.N);s.N=normalize(s.N-d*(g*.07f*ff));}
  s.albedo=c*cavMul(in.cav,.6f); s.rough=.46f+.2f*st; s.f0=.045f; s.sss=.05f; }

inline void fSclera(const Material&M,const ShadeIn&in,Surf&s){ // object origin = eye centre at the front of the ball
  V3 p=in.P*64.f; float r=std::sqrt(p.x*p.x+p.y*p.y*1.5f); V3 c=in.col; float glow=std::max(0.f,in.tint.x-1);
  float ff=fade(in.footprint*64,.35f); if(ff>0){ float ang=std::atan2(p.y,p.x); float w=ang*5+1.4f*noise3(p*.8f,61)+.8f*noise3(p*2.3f,62); float v=std::fabs(noise3(V3(w*1.6f,r*.35f,2),63)-.5f); float vein=smooth(.055f,.0f,v)*smooth(2.4f,4.6f,r)*ff; c=c*lerp(V3(1),V3(.93f,.40f,.34f),vein*.6f); }
  c=c*lerp(V3(1),V3(.95f,.74f,.70f),smooth(3.4f,5.4f,r)*.6f); // pinker, darker toward the lids
  s.N=normalize(in.N*1.0f+V3(p.x*.085f,p.y*.11f,0)); s.albedo=c; s.emit=c*(M.p0*(glow+.006f)); s.rough=.09f; s.f0=.045f; s.coat=1; s.sss=.35f; }
inline void fIris(const Material&M,const ShadeIn&in,Surf&s){ // object origin = pupil centre
  V3 p=in.P*64.f; float r=std::sqrt(p.x*p.x+p.y*p.y),ang=std::atan2(p.y,p.x); float ff=fade(in.footprint*64,.25f); V3 c=in.col; float glow=std::max(0.f,in.tint.x-1);
  if(ff>0&&lum(c)>.02f){float f=noise3(V3(std::cos(ang)*7,std::sin(ang)*7,r*.7f),71);c=c*lerp(1.f,.45f+1.15f*f,ff);}
  V3 N=normalize(in.N+V3(p.x*.17f,p.y*.17f,0)); s.N=N; s.albedo=c; s.emit=c*(M.p0*glow); s.rough=.05f; s.f0=.05f; s.coat=1; }

inline void fWet(const Material&M,const ShadeIn&in,Surf&s){ // monster hide: tarry, wet, stringy
  V3 p=in.P*64.f; V3 c=in.col*in.tint; float n=fbm3(p*.33f,2,81); float ff=fade(in.footprint*64,.5f),fb=fade(in.footprint*64,2.2f);
  c=c*(.55f+.9f*n)*lerp(V3(1.0f,.95f,.92f),V3(.90f,1.0f,1.12f),noise3(p*.12f,82));
  if(fb>0){auto f=[&](V3 q){float a=noise3(V3(q.x*.9f,q.y*.28f,q.z*.9f),83);float v=ff>0?noise3(q*2.6f,84):.5f;float str=smooth(.34f,.5f,a)*smooth(.66f,.5f,a);return .20f*str+.07f*v*ff+.12f*a;};s.N=bump(s.N,p,.10f,.7f*fb,f);}
  float wet=smooth(.38f,.62f,noise3(V3(p.x*.21f,p.y*.10f,p.z*.21f),85)); float ph=ff>0?noise3(p*3.7f,86):.5f;
  s.albedo=c*cavMul(in.cav,.7f)*(1-.35f*wet); s.rough=clampf(lerp(.58f,.22f,wet)+.10f*(ph-.5f),.12f,1); s.f0=.045f; s.coat=.35f+.65f*wet; s.sss=.05f; }

inline void fPorc(const Material&M,const ShadeIn&in,Surf&s){ // glazed bone-white plate, stained, crazed and cracked. object origin = head centre.
  // Baked colour: x,y = colour, z = vertical stretch (p) of the grin at this vertex, so that stains and crazing travel with the porcelain. Blue is derived.
  V3 p=in.P*64.f; p.y-=in.col.z; V3 c=V3(in.col.x,in.col.y,.938f*in.col.y*in.col.y/std::max(.01f,in.col.x))*in.tint; V3 an=vabs(in.N);
  if(p.z>12&&(an.z>.55f||(an.x<.75f&&std::fabs(p.x)<23)))p.z=26;else if(std::fabs(p.x)>17&&an.x>.4f)p.x=p.x>0?26.f:-26.f; // flatten relief: pattern space is the undeformed cube
  float st=fbm3(p*.085f,3,91),st2=fbm3(p*V3(.30f,.07f,.30f)+V3(3,0,0),2,92);
  c=c*lerp(V3(1),V3(.72f,.62f,.47f),smooth(.50f,.78f,st)*.75f)*lerp(V3(1),V3(.62f,.55f,.46f),smooth(.60f,.84f,st2)*.6f); // tea-coloured stains, drips
  c=c*(.94f+.12f*noise3(p*1.9f,93)); float ff=fade(in.footprint*64,.30f);
  float w=0; V3 g(0); crackField(p,in.footprint*64,w,g);
  float cz=0; if(ff>0){ auto vor=[&](V3 q,float wd){float d1=9,d2=9;V3 n1,n2;int X=ifl(q.x),Y=ifl(q.y),Z=ifl(q.z);for(int k=-1;k<=1;k++)for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++){uint32_t h=hash3(X+i,Y+j,Z+k,97);V3 o(X+i+h01(h),Y+j+h01(hashu(h+1)),Z+k+h01(hashu(h+2)));V3 r=o-q;float d=dot(r,r);if(d<d1){d2=d1;n2=n1;d1=d;n1=r;}else if(d<d2){d2=d;n2=r;}}float e=dot((n1+n2)*.5f,normalize(n2-n1));return smooth(wd,wd*.2f,e);}; // true distance to the cell border: straight, constant-width lines
      V3 j(noise3(p*.9f,94)-.5f,noise3(p*.9f,95)-.5f,0); float m1=smooth(.34f,.62f,noise3(p*.11f,98)),m2=smooth(.52f,.74f,noise3(p*.15f+V3(9,0,0),96)); if(m1>0)cz=vor(p*.34f+j*.22f,.022f)*m1; if(m2>0)cz=std::max(cz,.75f*vor(p*.95f+j*.3f,.045f)*m2); cz*=ff; }
  c=c*(1-.40f*cz)*lerp(V3(1),V3(.045f,.030f,.024f),w); s.N=normalize(s.N+g*.9f);
  if(ff>0){auto f=[](V3 q){return .035f*noise3(q*2.2f,99);};s.N=bump(s.N,p,.06f,.8f*ff,f);}
  s.albedo=c*cavMul(in.cav,.5f); s.rough=clampf(.20f+.32f*smooth(.45f,.75f,st)+.5f*w,.12f,1); s.f0=.05f; s.coat=.85f*(1-w)*(1-.5f*smooth(.45f,.75f,st)); s.sss=.22f; }

inline void fTeeth(const Material&M,const ShadeIn&in,Surf&s){ // in.col.x.. baked, K groove; stained vertical striae
  V3 p=in.P*64.f; float ff=fade(in.footprint*64,.4f); V3 c=in.col; float n=noise3(V3(p.x*1.1f,p.y*.22f,p.z*1.1f),101); c=c*lerp(V3(.86f,.78f,.64f),V3(1.03f),smooth(.25f,.60f,n));
  if(ff>0){float cr=std::fabs(noise3(V3(p.x*2.2f,p.y*.25f,p.z*2.2f),102)-.5f);c=c*(1-.35f*smooth(.03f,0,cr)*ff);auto f=[](V3 q){return .08f*noise3(V3(q.x*2.4f,q.y*.8f,q.z*2.4f),103);};s.N=bump(s.N,p,.06f,.8f*ff,f);}
  s.albedo=c*cavMul(in.cav,.55f); s.rough=.17f+.2f*(1-n); s.f0=.05f; s.coat=.9f; s.sss=.5f; }
inline void fFlesh(const Material&M,const ShadeIn&in,Surf&s){ // gums, throat, tongue
  V3 p=in.P*64.f; float ff=fade(in.footprint*64,.45f); V3 c=in.col; float n=fbm3(p*.45f,2,111); c=c*(.55f+.9f*n);
  float ve=std::fabs(noise3(p*.55f,112)-.5f); c=c*lerp(V3(1),V3(.55f,.30f,.45f),smooth(.05f,0,ve)*.7f);
  auto f=[&](V3 q){return .30f*noise3(q*.8f,113)+(ff>0?.09f*ff*noise3(q*3.6f,114):0.f);};s.N=bump(s.N,p,.08f,.75f,f);
  s.albedo=c*cavMul(in.cav,.6f); s.rough=.16f+.22f*n; s.f0=.045f; s.coat=1; s.sss=.6f; }
inline void fLeather(const Material&M,const ShadeIn&in,Surf&s){V3 p=in.P*64.f;V3 c=in.col*in.tint;float n=fbm3(p*.5f,2,121),ff=fade(in.footprint*64,.4f);c=c*(.6f+.8f*n);if(in.cav>1)c=c*1.35f;
  auto f=[&](V3 q){return .20f*noise3(q*1.2f,122)+(ff>0?.10f*ff*noise3(q*4.f,123):0.f);};s.N=bump(s.N,p,.07f,.7f,f);s.albedo=c*cavMul(in.cav,.6f);s.rough=.42f+.3f*n;s.f0=.04f;s.coat=.12f;}
inline void fMetal(const Material&M,const ShadeIn&in,Surf&s){V3 p=in.P*64.f;V3 c=in.col;float n=fbm3(p*.8f,2,131);s.albedo=c*(.6f+.6f*n)*cavMul(in.cav,.6f);s.rough=.28f+.35f*n;s.f0=.6f;s.metal=.9f*smooth(.7f,.45f,n)+.1f;}
inline void fBone(const Material&M,const ShadeIn&in,Surf&s){V3 p=in.P*64.f;V3 c=in.col*in.tint;float n=noise3(V3(p.x*1.2f,p.y*.35f,p.z*1.2f),141),ff=fade(in.footprint*64,.4f);c=c*(.62f+.6f*n)*lerp(V3(.7f,.55f,.42f),V3(1),smooth(.2f,.55f,noise3(p*.4f,142)));
  if(ff>0){auto f=[](V3 q){return .12f*noise3(V3(q.x*2.8f,q.y*.7f,q.z*2.8f),143);};s.N=bump(s.N,p,.06f,.8f*ff,f);}s.albedo=c*cavMul(in.cav,.6f);s.rough=.33f+.25f*n;s.f0=.045f;s.coat=.5f;s.sss=.3f;}
inline void fNail(const Material&M,const ShadeIn&in,Surf&s){s.albedo=in.col*in.tint*cavMul(in.cav,.4f);s.rough=.22f;s.f0=.045f;s.coat=.4f;s.sss=.3f;}
}}
VF_MATERIAL(vf::ck::fSkin)
VF_MATERIAL(vf::ck::fCloth)
VF_MATERIAL(vf::ck::fHair)
VF_MATERIAL(vf::ck::fSclera)
VF_MATERIAL(vf::ck::fIris)
VF_MATERIAL(vf::ck::fWet)
VF_MATERIAL(vf::ck::fPorc)
VF_MATERIAL(vf::ck::fTeeth)
VF_MATERIAL(vf::ck::fFlesh)
VF_MATERIAL(vf::ck::fLeather)
VF_MATERIAL(vf::ck::fMetal)
VF_MATERIAL(vf::ck::fBone)
VF_MATERIAL(vf::ck::fNail)
