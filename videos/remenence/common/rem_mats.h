// Shared materials (GPU-compatible: inline fns + VF_MATERIAL). a = base colour, b = second colour, emit = emission strength, p0 = clear coat.
#pragma once
#include "vf.h"
namespace remm {
using namespace vf;
inline void paint(const Material&m,const ShadeIn&in,Surf&s){s.albedo=m.a*in.tint;s.rough=m.rough;s.coat=m.p0;s.f0=m.f0;s.metal=m.metal;}
inline void glow(const Material&m,const ShadeIn&in,Surf&s){s.albedo=m.a*.1f;s.emit=m.b*m.emit*in.tint;s.ink=0;}
inline void noink(const Material&m,const ShadeIn&in,Surf&s){s.albedo=m.a*in.tint;s.rough=m.rough;s.ink=0;}
// ---- added by lookdev ----
inline float sm(float a,float b,float x){float t=(x-a)/(b-a);t=t<0?0:(t>1?1:t);return t*t*(3-2*t);}
inline float cl01(float x){return x<0?0:(x>1?1:x);}
// vertex colour paint: albedo = a * vertex colour * tint. p0 coat, p1 = emission from vertex colour
inline void vcol(const Material&m,const ShadeIn&in,Surf&s){s.albedo=m.a*in.col*in.tint;s.rough=m.rough;s.coat=m.p0;s.f0=m.f0;s.emit=in.col*m.b*m.p1;}
// anime hair: base a, "angel ring" band colour b between object-space heights p0..p1 (head space), broken into streaks
inline void hair(const Material&m,const ShadeIn&in,Surf&s){V3 c=m.a*in.tint;float y=in.P.y;float band=sm(m.p0-.012f,m.p0,y)*(1-sm(m.p1,m.p1+.012f,y));
  float st=noise3(V3(in.P.x*38.f+in.P.z*21.f,1.3f,in.P.z*9.f),77);band*=sm(.35f,.6f,st)*(in.P.z>-.02f?1.f:.4f);s.albedo=lerp(c,m.b,band);s.rough=.55f;s.f0=.04f;}
// glossy wet surface (soaked suit, blood pool, ink pool): a colour, rough from m.rough, strong coat
inline void wet(const Material&m,const ShadeIn&in,Surf&s){float n=noise3(in.P*9.f,31);s.albedo=m.a*in.tint*(.85f+.3f*n);s.rough=m.rough+.1f*n;s.coat=m.p0>0?m.p0:.9f;s.f0=.05f;}
// white ceramic with a coloured rim above object height p0 (teacup)
inline void ceramic(const Material&m,const ShadeIn&in,Surf&s){bool rim=in.P.y>m.p0;s.albedo=rim?m.b:m.a;s.rough=.18f;s.coat=1;s.f0=.05f;}
// glass shard: dark tinted, mirror coat; emit faint edge colour b*emit so shards read against black
inline void glass(const Material&m,const ShadeIn&in,Surf&s){s.albedo=m.a*in.tint;s.rough=.04f;s.coat=1;s.f0=.09f;s.emit=m.b*m.emit*in.tint;}
// ANIME EYE decal. vertex colour = (u, v, side) in eye units (half eye width = 1, +v up, side +1 = character's left eye).
// Instance tint = (gazeX, gazeY, code), code packs lid/brow/red/pupil (see rem_cast.cpp eyeCode()).
// a iris colour, b skin colour, c lash/brow colour, emit = red glow strength, p0 = brow (0 none, 1 drawn), p1 = iris scale, p2 = lash weight
inline void eye(const Material&m,const ShadeIn&in,Surf&s){
  float u=in.col.x,v=in.col.y,side=in.col.z>0?1.f:-1.f,uo=u*side; // uo + = towards the outer corner
  float code=std::floor(in.tint.z+.5f);float pq=code-16.f*std::floor(code/16.f);code=std::floor(code/16.f);float rq=code-129.f*std::floor(code/129.f);code=std::floor(code/129.f);
  float bq=code-33.f*std::floor(code/33.f);float lidq=std::floor(code/33.f);
  float lid=lidq/64.f,brow=bq/32.f*2.4f-1.f,red=cl01(rq/128.f),pup=pq/15.f*1.5f;float gx=in.tint.x,gy=in.tint.y;
  V3 skin=m.b,ink=m.c,col=skin;float em=0;V3 emc(0);s.rough=.6f;s.f0=.04f;
  float au=std::fabs(u);float w=au<1?std::sqrt(1-u*u):0;
  float yT=.60f*std::pow(w,.55f)+.10f*uo-.02f,yB=-.46f*std::pow(w,.8f)+.04f*uo;     // open lids
  float yC=yB+.03f+.10f*w;                                                           // closed lid line (arc)
  float yt=yT+(yC-yT)*lid;                                                           // current upper lid
  float lw=(.10f+.11f*sm(-.2f,1.f,uo))*(m.p2>0?m.p2:1.f)*(1+.35f*lid);              // lash thickness, heavier outside
  bool inEye=au<1&&v<yt&&v>yB;
  if(inEye&&lid<.97f){
    V3 scl=V3(.93f,.92f,.95f);col=scl*(1-.30f*sm(yt-.30f,yt-.02f,v));               // lid shadow on the white
    float isz=m.p1>0?m.p1:1.f;float icx=gx*.40f,icy=gy*.24f-.04f;float rx=.50f*isz,ry=.64f*isz;
    float dx=(u-icx)/rx,dy=(v-icy)/ry,r=std::sqrt(dx*dx+dy*dy);
    V3 irisC=lerp(m.a,V3(1.f,.10f,.12f),red);
    if(r<1){float g=sm(.35f,-.6f,dy);V3 ic=lerp(irisC*.32f,irisC*1.15f,g);            // dark top, bright bottom
      ic=ic*(1-.55f*sm(.80f,.98f,r));                                               // dark ring
      ic=lerp(ic,irisC*1.6f+V3(.08f),sm(.45f,.8f,-dy)*sm(.95f,.55f,r)*.6f);           // lower crescent
      col=ic*(1-.25f*sm(yt-.25f,yt,v));
      float px=(u-icx)/(rx*lerp(.40f,.13f,sm(.3f,.8f,red))*pup),py=(v-icy)/(ry*lerp(.45f,.70f,sm(.3f,.8f,red))*lerp(pup,1.f,sm(.3f,.8f,red)));
      bool pupilIn=px*px+py*py<1;if(pupilIn){col=V3(.012f,.008f,.012f);}
      em=red*red;emc=V3(1.f,.045f,.035f)*(.55f+1.1f*sm(.95f,.25f,r))+V3(.25f,.05f,0)*sm(.6f,.15f,r);   // demon glow: deep red, hotter (orange) near the pupil
      if(pupilIn)emc=V3(0);}
    else if(red>0){float dx2=(u-icx)/rx,dy2=(v-icy)/ry;float rr=std::sqrt(dx2*dx2+dy2*dy2);col=lerp(col,V3(.55f,.25f,.27f),red*.6f);em=red*red;emc=V3(1.f,.04f,.03f)*(.35f*sm(1.6f,1.f,rr));} // reddened white + spill
    // highlights (always on top)
    float h1x=(u-(icx-.20f*isz))/(.15f*isz),h1y=(v-(icy+.26f*isz))/(.17f*isz),h2x=(u-(icx+.21f*isz))/(.075f*isz),h2y=(v-(icy-.24f*isz))/(.075f*isz);
    if(h1x*h1x+h1y*h1y<1||h2x*h2x+h2y*h2y<1){col=V3(.97f);em=std::max(em,.0f);emc=V3(0);s.emit=V3(.35f);}
    s.rough=.15f;s.coat=.6f;}
  // upper lash line (+ outer wing), lower lash, crease line
  float lashTop=yt+lw;bool lash=(au<1.06f&&v>=yt-.015f&&v<lashTop&&!(au>1&&uo<0));
  if(uo>.85f&&uo<1.28f){float wy=yt+(uo-.85f)*.25f;float wt=lw*(1-sm(.95f,1.28f,uo));if(v>wy-.02f&&v<wy+wt)lash=true;}
  if(lash){col=ink;s.rough=.7f;s.coat=0;em=0;s.emit=V3(0);}
  if(lid<.5f&&au<.95f&&uo>-.6f&&v<yB+.012f&&v>yB-.045f)col=lerp(skin,ink,.75f);                 // lower lash
  if(lid<.6f&&au<.9f){float yc=yT+.30f+.04f*uo;if(std::fabs(v-yc)<.025f*(1-au))col=lerp(skin,ink,.55f);} // lid crease
  if(m.p0>0){float yb=1.02f+.10f*w-.06f*uo+brow*.22f+(brow<0?brow*-.14f*uo:0);float bt=.075f*(1-.5f*sm(-.6f,1.1f,uo));if(u*side>-1.05f&&uo<1.05f&&std::fabs(v-yb)<bt)col=ink*1.2f;}
  s.albedo=col;if(em>0)s.emit=emc*(m.emit*em);}
// ANIME MOUTH decal. vertex colour = (u, v) in mouth units (half mouth width = 1). tint = (open 0..1, smile -1..1, wide 0..1)
// a = inside colour, b = skin colour, c = line colour
inline void mouth(const Material&m,const ShadeIn&in,Surf&s){float u=in.col.x,v=in.col.y,op=cl01(in.tint.x),smile=in.tint.y,wide=cl01(in.tint.z);
  float W=.55f+.45f*wide+.15f*op;float au=std::fabs(u)/W;V3 col=m.b;s.rough=.6f;
  float yc=smile*.30f*(au*au)-smile*.10f;                                           // centre line (smile curves corners up)
  if(au<1){float h=op*.95f*std::pow(1-au*au,.6f);float top=yc+.04f+h*.18f,bot=yc-.04f-h;
    if(v<top&&v>bot){col=m.a;if(op>.25f&&v>top-.16f*op&&au<.8f)col=V3(.92f,.90f,.86f);                // upper teeth
      if(op>.3f&&v<bot+.25f*op&&au<.6f)col=lerp(m.a,V3(.55f,.12f,.14f),.7f);}                    // tongue
    float lt=.045f*(1-.6f*au*au);if(op<.08f&&std::fabs(v-yc)<lt)col=m.c;                          // closed: a line
    if(op>=.08f&&(std::fabs(v-top)<.03f||std::fabs(v-bot)<.025f*(1-au)))col=m.c;}
  if(wide>.3f&&au>.92f&&au<1.08f&&std::fabs(v-(yc+.05f))<.04f)col=m.c;                              // dimple ticks
  s.albedo=col;}
// RIM-GLOW darkness (tendrils, ink blobs, pillar). Instance tint = camera position in the instance OBJECT space (set by rem pose helpers),
// so silhouettes glow exactly under any rotation / stretch.
// a core colour, b edge glow colour, emit glow strength, p0 rim power, p1 vein amount, p2 time scroll
inline void rimGlow(const Material&m,const ShadeIn&in,Surf&s){V3 V=normalize(in.tint-in.P);float nv=std::fabs(dot(normalize(in.N),V));
  float rim=std::pow(1-nv,m.p0>0?m.p0:2.5f);float vein=0;if(m.p1>0){float n=noise3(V3(in.wP.x*4.f,in.wP.y*4.f-in.t*m.p2,in.wP.z*4.f),5);vein=sm(.08f,0.f,std::fabs(n-.5f))*m.p1;}
  s.albedo=m.a;s.rough=.9f;s.coat=0;s.f0=.02f;s.ink=0;s.emit=m.b*(m.emit*(rim+vein*.6f));}
// glossy INK with a thin glowing rim (ink pour streams/mounds): like rimGlow (object-space camera in in.tint) but wet-glossy; a body, b rim colour, emit, p0 rim power
inline void inkRim(const Material&m,const ShadeIn&in,Surf&s){V3 V=normalize(in.tint-in.P);float nv=std::fabs(dot(normalize(in.N),V));float rim=std::pow(1-nv,m.p0>0?m.p0:3.5f);
  s.albedo=m.a;s.rough=.18f;s.coat=.8f;s.f0=.04f;s.ink=0;s.emit=m.b*(m.emit*rim);}
// INK SKIN with glowing cracks (monster-Claire): a skin, b crack glow colour, emit strength, p0 crack scale, p1 crack width
inline void cracks(const Material&m,const ShadeIn&in,Surf&s){V3 p=in.P*(m.p0>0?m.p0:9.f);float n1=noise3(p,41),n2=noise3(p*2.1f+V3(3.f),42);
  float c=sm(m.p1>0?m.p1:.035f,0.f,std::fabs(n1-.5f))*sm(.35f,.6f,noise3(p*.5f,43))+.6f*sm(.02f,0.f,std::fabs(n2-.5f))*sm(.5f,.7f,noise3(p*.7f,44));
  s.albedo=m.a*(1-c);s.rough=.3f;s.coat=.6f;s.f0=.04f;s.emit=m.b*(m.emit*cl01(c)*in.tint.x);}
// EMBER: hot core b*emit, ink off
inline void ember(const Material&m,const ShadeIn&in,Surf&s){s.albedo=m.a;s.ink=0;s.emit=m.b*(m.emit*in.tint.x);}
// flat graphic blood/ink colour with a single glossy highlight (direction.md sec. 6): a colour
inline void blood(const Material&m,const ShadeIn&in,Surf&s){s.albedo=m.a*in.tint;s.rough=.12f;s.coat=1;s.f0=.05f;}
}
VF_MATERIAL(remm::paint)
VF_MATERIAL(remm::glow)
VF_MATERIAL(remm::noink)
VF_MATERIAL(remm::vcol)
VF_MATERIAL(remm::hair)
VF_MATERIAL(remm::wet)
VF_MATERIAL(remm::ceramic)
VF_MATERIAL(remm::glass)
VF_MATERIAL(remm::eye)
VF_MATERIAL(remm::mouth)
VF_MATERIAL(remm::rimGlow)
VF_MATERIAL(remm::inkRim)
VF_MATERIAL(remm::cracks)
VF_MATERIAL(remm::ember)
VF_MATERIAL(remm::blood)
