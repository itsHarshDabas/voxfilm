// Villagers. All geometry in p units (1/64 block); person is 115 p tall at scale 1.
#include "chars.h"
#include "meshkit_chars.h"
#include <map>
#include <cstring>
#include <cstdio>
#include <cstdlib>
namespace vf{ using namespace ck;
// ---- part ids
enum{ PP_PELVIS,PP_BELLY,PP_CHEST,PP_NECK,PP_HEAD,PP_EYEL,PP_EYER,PP_IRISL,PP_IRISR,PP_LIDUL,PP_LIDUR,PP_LIDLL,PP_LIDLR,PP_BROWL,PP_BROWR,PP_LIP,
      PP_UARML,PP_UARMR,PP_FARML,PP_FARMR,PP_HANDL,PP_HANDR,PP_FINGL,PP_FINGR,PP_THIGHL,PP_THIGHR,PP_SHINL,PP_SHINR,PP_FOOTL,PP_FOOTR,PP_COUNT };
// ---- skeleton constants (p)
static constexpr float HIPY=45,HIPX=6.6f,THIGH=21,SHIN=20,ANKLE=4, WAIST=54, SHY=76.5f,SHX=17.4f, UARM=18,FARM=16.5f, NECKB=83,HEADC=101.5f, EYEX=7.f,EYEZ=12.0f, WR=1.5f;
struct Pal{ V3 skin,hair,top,bot,trim; uint32_t sd; PersonStyle st; bool hero; float h,hh; /*body cell, head cell*/ };
static V3 jit(V3 c,uint32_t h,float a){float k=1+a*(h01(h)*2-1),q=a*.35f*(h01(hashu(h+9))*2-1);return V3(c.x*(k+q),c.y*k,c.z*(k-q));}
static V3 grayish(V3 c,float k){return lerp(c,V3(lum(c)),k);}

// ================= HEAD =================
static V3 skinTone(const Pal&P,V3 q){ // q in head space, per-texel painted skin
  int X=ifl(q.x),Y=ifl(q.y),Z=ifl(q.z); V3 c=P.skin; c=jit(c,hash3(X,Y,Z,P.sd+1),.055f); c=jit(c,hash3(ifl(q.x/3+50),ifl(q.y/3+50),ifl(q.z/3+50),P.sd+2),.07f);
  if(q.z>12){ float ax=std::fabs(q.x); float cheek=smooth(6.5f,1.5f,length(V3((ax-8.f),(q.y+6.f)*1.2f,0))); c=lerp(c,c*V3(1.04f,.80f,.78f),cheek*.55f);
    float bag=smooth(4.6f,1.f,length(V3((ax-6.6f)*.8f,(q.y+4.1f)*1.9f,0))); c=lerp(c,c*V3(.74f,.60f,.66f),bag*(P.hero?.70f:.55f)); // sleepless shadows
    float sock=smooth(6.2f,3.2f,length(V3((ax-7.f)*.75f,(q.y-.8f)*1.1f,0))); c=lerp(c,c*V3(.84f,.72f,.72f),sock*.45f);
    if(ax<2.6f&&q.y>-7&&q.y<-2.5f)c=c*V3(1.03f,.88f,.86f); // nose
    if(P.hero&&hsh(X,Y,7,P.sd)<.10f&&q.y<-1&&q.y>-7.5f&&ax<11)c=c*V3(.80f,.68f,.60f); // freckles
    if(P.hero&&X==9&&Y==-9)c=c*V3(.30f,.22f,.2f); // mole
    c=c*lerp(1.f,.86f,smooth(-11,-14.5f,q.y)); }
  if(std::fabs(q.x)>15)c=c*V3(1.02f,.84f,.82f); return c; }
static bool headSolid(V3 q,const Pal&P){ float ax=std::fabs(q.x); // stepped rounding of the cube
  if(ax>15||q.y<-15||q.y>15||q.z<-14||q.z>14)return false; int e=(ax>14)+(q.z>13)+(q.y<-14)+(q.y>14)+(q.z<-13); if(e>=2)return false;
  if(q.y<-13&&(ax>13||(ax>12&&q.z>12)))return false; if(q.y<-10&&ax>14&&q.z>9)return false; return true; }
struct EyeBox{float x0,x1,y0,y1;}; static const EyeBox EB={3.f,11.f,-3.f,3.f};
// smooth relief of the face plane (p), applied as a warp to everything that sits on the face
static float bell(float x,float w){float t=clampf(std::fabs(x)/w,0,1);t=1-t*t;return t*t;}
static float faceRelief(float x,float y,const Pal&P){ float ax=std::fabs(x); float r=.35f*bell(x,16)*bell(y+1,19); bool old=P.st.hairStyle==2;
  r+=.95f*bell(y-5.4f,3.2f)*bell(ax-6.5f,7.5f);                 // brow ridge
  r-=1.15f*bell(y-.2f,5.2f)*bell(ax-6.6f,6.2f);                 // eye sockets
  r+=(old?1.2f:.95f)*bell(y+6.2f,4.6f)*bell(ax-9.2f,5.f);       // cheekbones / apples
  r-=(P.hero?.55f:old?1.2f:.4f)*bell(y+10.5f,4.f)*bell(ax-10.2f,4.2f); // hollow cheeks
  r+=.85f*bell(x,7.5f)*bell(y+9.5f,6.f);                        // muzzle
  r+=.75f*bell(x,6)*bell(y+14,3.5f); r-=.7f*bell(ax-15,3.5f)*bell(y-6,9); // chin, temples
  return r; }
static float noseH(const Pal&P,float x,float y){ float ax=std::fabs(x),s=P.hero?0.f:hsh(P.sd,1),w=P.hero?0.f:1.0f*hsh(P.sd,2),L=P.hero?0.f:1.3f*hsh(P.sd,6); // height above the face plane
  float h=0; float t=clampf((3.8f-y)/(8.4f+L),0,1); if(y<4.2f&&y>-5.2f-L){ float hw=lerp(1.05f,1.75f+w*.5f,t*t); float top=lerp(.9f,3.6f+s*.9f,std::pow(t,1.25f)); h=ax<hw?top:ax<hw+.95f?top*.45f:0; }
  if(y>-6.3f-L&&y<-2.9f-L*.6f){ float d=length(V3(x,(y+4.5f+L)*1.05f,0)); if(d<2.25f+w*.4f)h=std::max(h,4.3f+s*.8f-(d>1.5f?1.f:0)-(y<-5.6f-L?1.1f:0)); float d2=length(V3(ax-2.4f-w*.4f,(y+5.0f+L)*1.1f,0)); if(d2<1.35f)h=std::max(h,2.1f-(d2>.85f?.6f:0)); }
  return h; }
static uint32_t chipG(float x,float y,float z,uint32_t sd,float p2=.5f,float h=1){int X=ifl(x/(2*h)+99),Y=ifl(y/(2*h)+99),Z=ifl(z/(2*h)+99);uint32_t g=hash3(X,Y,Z,sd*3+17);return h01(g)<p2?(g|1):0;}
static void skinVox(Vox&v,V3 q,uint32_t sd,float p2=.5f){ v.g=chipG(q.x,q.y,q.z,sd,p2);v.r=v.g?.045f*(h01(hashu(v.g))*2-1):.05f*hs(ifl(q.x+64),ifl(q.y+64),ifl(q.z+64),sd);v.gr=.045f; }
static Mesh buildHead(const Pal&P,const std::vector<int>&mt){ Mesh M; int hst=P.st.hairStyle; bool old=hst==2; uint32_t sd=P.sd;
  std::vector<int> tb={mt[MT_SKIN],mt[MT_FLESH],mt[MT_TEETH]};
  auto W=[&](V3 q){ float f=smooth(7,14,q.z); float j=smooth(-5,-15,q.y); q.x*=1-.055f*j; if(f>0)q.z+=f*faceRelief(q.x,q.y,P); return q;};
  voxelize(M,V3(-19,-17,-15),V3(19,17,15),P.hh,[&](V3 q)->Vox{ Vox v; float ax=std::fabs(q.x); bool sol=headSolid(q,P);
    if(!sol&&ax>15&&ax<17.5f){ // ears
      float y=q.y+.5f,z=q.z+.5f; if(in(y,-5,4)&&in(z,-3,3)){bool corner=(y>3&&std::fabs(z)>2)||(y<-4&&(z<-1||z>2));if(!corner){bool rim=ax>16&&!(in(y,-3,2.6f)&&in(z,-1.2f,2)); if(ax<16||rim){v.m=1;v.c=skinTone(P,q)*(ax<16&&!rim?.72f:1.f);v.gr=.05f;return v;}}} }
    if(!sol)return v;
    if(q.z>8.5f){ if(ax>EB.x0&&ax<EB.x1&&q.y>EB.y0&&q.y<EB.y1&&q.z>9)return v; // eye socket
      if(ax<5&&in(q.y,-12,-9)&&q.z>8){ if(q.z>9)return v; v.m=2;v.c=V3(.10f,.018f,.016f);return v; } } // mouth cavity
    v.m=1;v.c=skinTone(P,q);skinVox(v,q,sd,.55f); if(q.z>13&&ax<12.5f&&q.y<7&&q.y>-9&&hsh(ifl(q.x/2+50),ifl(q.y/2+50),4,sd)<.5f)v.g=0;
    if(q.z<13&&q.z>8.5f&&(ax<12&&ax>2&&q.y>-4&&q.y<4)){v.c=v.c*V3(.55f,.30f,.28f);v.g=0;} // socket walls
    if(q.z>13&&(old||(!P.hero&&hsh(sd,5)<.4f))){ if(in(q.y,8,9)||in(q.y,11,12)){v.g=0;v.r=-.30f;v.c=v.c*.80f;} }
    return v;},tb,.20f,W);
  // sculpted relief at double resolution: nose, lips, chin, nasolabial folds
  float hf=P.hero?.5f:1.f;
  voxelize(M,V3(-6,-16,13),V3(6,6,21),hf,[&](V3 q)->Vox{ Vox v; float ax=std::fabs(q.x),y=q.y; float h=noseH(P,q.x,y); int kind=0;
      float lipw=4.3f; if(in(y,-9,-7.9f)&&ax<lipw){ float bow=(ax<.7f?.35f:.8f)-(ax>3?.35f:0); float l=y<-8.45f||ax<2.6f?bow:0; if(l>h){h=l;kind=1;} }
      if(q.z<14){ if(h<=0&&!(in(ax,0,5)&&in(y,-12,-9))){v.m=GHOST;return v;} if(h<=0)return v; v.m=GHOST; if(q.z<13.6f)return v; }
      if(q.z-14>h)return v; v.m=1; v.c=skinTone(P,V3(q.x,q.y,13.6f)); if(kind)v.c=lerp(v.c,v.c*V3(.96f,.60f,.60f),.75f); skinVox(v,q/hf*1.f,sd+9,.35f); if(kind)v.g=0;
      if(in(y,-6.9f,-5.2f)&&in(ax,.7f,2.1f)&&q.z<16.2f&&q.z>14&&y<-5.4f)v.c=v.c*.35f; return v;},tb,.22f,W);
  voxelize(M,V3(-4,-11,11),V3(4,-8.6f,12.9f),.4f,[&](V3 q){Vox v;v.m=3;int k=ifl((q.x+4)/1.6f);v.g=900+k;v.r=.1f*hs(k,3,sd);v.c=V3(.62f,.56f,.44f)*(.9f+.1f*hs(k,2,sd));v.gr=.5f;return v;},tb,.3f);
  return M; }

// strand helper: colour for a strand with id g at fraction t (0 root..1 tip)
static V3 strandCol(const Pal&P,uint32_t g,float t){V3 c=P.hair;float k=.62f+.85f*h01(hashu(g+5));c=c*k;c=lerp(c*.75f,c*1.25f,t);if(h01(hashu(g+77))<.10f)c=c*1.6f;return c;}
static void tuft(Mesh&M,const Pal&P,const std::vector<int>&mt,Xf x,float w,float th,float len,float bend,uint32_t seed){ // a lock of tapering strands growing along +Y from the origin, bending toward +Z
  Mesh T;float h=P.hero?.34f:1.f; float sw=P.hero?1.36f:1.f; voxelize(T,V3(-w,0,-th-h),V3(w,len+h,th+h),h,[&](V3 q){Vox v;float su=(q.x+w)/sw;int s=ifl(su);float f=su-s;float mid=1-std::fabs(q.x)/w;float l=len*(.58f+.42f*std::sqrt(std::max(0.f,mid)))*(.80f+.20f*hsh(s,seed,1));float tt=q.y/l;if(tt>1)return v;
      float zc=.45f*th*hs(s,seed,9);float hw=sw*.5f*(tt>.6f?1-(tt-.6f)*1.5f:1.f);if(std::fabs((f-.5f)*sw)>hw)return v;float tk=th*(tt>.7f?.7f:1.f)-(P.hero&&std::fabs(f-.5f)>.26f?h*.9f:0);if(std::fabs(q.z-zc)>std::max(tk,h*.51f))return v;
      v.m=1;v.g=hash3(s,(int)seed,7)|1;v.r=.06f*hs(s,seed,2);v.gr=.22f;v.c=strandCol(P,hash3(s,seed,3),tt);return v;},{mt[MT_HAIR]},.30f,
    [&](V3 q){float t=q.y/len;q.z+=bend*t*t*len*.5f;q.x*=(1-.30f*t);q.y-=.12f*std::fabs(bend)*t*t*len;return q;}); 
  append(M,T,x); }
static Mesh buildHair(const Pal&P,const std::vector<int>&mt){ Mesh M; int st=P.st.hairStyle; uint32_t sd=P.sd*7+3; float h=P.hero?.5f:1.f; std::vector<int> tb={mt[MT_HAIR],mt[MT_CLOTH],mt[MT_LEATHER]};
  float sw=P.hero?1.5f:2.f; // strand width
  auto rnd=[&](int a,int b,int c=0){return hsh(a,b,c,sd);};
  if(st!=2) voxelize(M,V3(-19,-22,-19),V3(19,20,18),h,[&](V3 q)->Vox{ Vox v; float ax=std::fabs(q.x); if(headSolid(q,P)){v.m=GHOST;return v;}
    float dx=ax-15,dy=q.y-15,dz=q.z>0?q.z-14:-q.z-14; float T; int face,id; float t=0; float end=0;
    if(st==4&&q.y>7.5f)return v; // under the cap
    if(dx<=0.01f&&dy<=0.01f&&dz<=0.01f){ // the stepped corners: fill with hair where hair covers
      if(q.y>14||(q.z<-8&&q.y>-9)||(ax>14&&q.y>2&&q.z<9)){v.m=1;v.g=0;v.c=P.hair*.8f;return v;}return v;}
    if(dy>0){face=0;id=ifl((q.x+(q.z*.06f*(sd%3)))/sw+100);T=2.0f+1.6f*rnd(id,1)+(q.z<6&&q.z>-10?.8f:0); if(dy>T||dx>T-.8f||dz>T-.6f)return v; if(dx>0&&dy+dx>T)return v;if(dz>0&&dy+dz>T+.4f)return v; t=clampf((q.z+14)/28,0,1);}
    else if(dz>0&&q.z>0&&dz>=dx){face=1;id=ifl((q.x+(q.y-15)*.22f*(P.hero?1.f:rnd(3,3)-.5f))/sw+100);T=1.1f+1.5f*rnd(id,2);float side=P.hero?smooth(-13,13,q.x):.5f; float part=std::fabs(q.x-(P.hero?-5.f:hs(sd,9)*6));
      end=(P.hero?11.2f-4.6f*side*(.55f+.45f*rnd(id,3))-1.6f*rnd(id,8):(st==1?10.5f:st==3?12.5f:9.0f)-(st==1?3.f*smooth(2,11,part):2.0f*rnd(id,3))); if(st==1&&ax>12)end=-16+4*rnd(id,3); if(ax>13&&st!=1)end=std::min(end,3+2*rnd(id,4)); if(q.y<end||dz>T*(q.y<end+1?.6f:1))return v; if(dx>0&&dz+dx>T+.6f)return v; t=clampf((15-q.y)/(15-end),0,1); }
    else if(dx>0){face=q.x>0?2:3;id=ifl(q.z/sw+100);T=1.0f+1.4f*rnd(id,face,5);bool ear=q.z>-4&&q.z<4;end=st==1?-19+5*rnd(id,face,6):st==3?-7+2*rnd(id,face,6):(q.z>4?(q.z>10?2.f:-1.5f)+2*rnd(id,face,6):ear?3.6f:-7+3*rnd(id,face,6)); if(st==1&&q.z>8)end=-17+5*rnd(id,face,6); if(ear&&st!=1&&q.y>3.5f&&q.y<6)T=std::max(T,2.f); if(st==1)T+=1.1f; if(q.z>12.5f&&st!=1)return v; if(q.y<end||dx>T*(q.y<end+1.2f?.6f:1))return v; if(dz>0&&dz+dx>T+.6f)return v; t=clampf((15-q.y)/(15-end),0,1);}
    else {face=4;id=ifl(q.x/sw+100);T=1.4f+1.5f*rnd(id,7);end=st==1?-20+4*rnd(id,8):-10+3*rnd(id,8);if(st==1)T+=1;if(q.y<end||dz>T*(q.y<end+1.2f?.6f:1))return v;t=clampf((15-q.y)/(15-end),0,1);}
    if(P.hero&&face!=0){float u=face==1?(q.x+(q.y-15)*.22f)/sw+100:face<4?q.z/sw+100:q.x/sw+100;float f=u-std::floor(u);float dd=face==1||face==4?dz:dx;if((f<.30f||f>.70f)&&dd>T-.75f&&dd>.5f)return v;}
    v.m=1;v.g=hash3(id,face,(int)std::floor((face==0?dy:face>=2&&face<4?dx:dz)/2.f)*0+1,sd)|1;v.r=(P.hero?.34f:.26f)*hs(id,face,11,sd);v.gr=.26f;v.c=strandCol(P,hash3(id,face,2,sd),t);return v;},tb,.26f);
  if(st==1){ // long hair falling behind shoulders is in the shell already; add a middle parting ribbon
    voxelize(M,V3(-16.6f,8,-17.6f),V3(16.6f,10,16.6f),1.f,[&](V3 q){Vox v;float ax=std::fabs(q.x);if((ax>15.4f||q.z<-16.4f)&&(sd&1)&&q.z<12){v.m=2;v.g=5;v.c=P.trim;}return v;},tb); }
  if(P.hero){ // tousled locks
    struct L{float x,y,z,rx,ry,rz,w,l,b;}; const L ls[]={{-3,16,8,-.9f,.3f,.5f,2.2f,8,.5f},{4,16.5f,4,-.5f,-.4f,-.6f,2.4f,8,.7f},{9,16,8,-1.0f,.2f,-.5f,2.2f,8,.6f},{-9,15.5f,3,-.3f,.2f,.9f,2.4f,7,-.4f},{0,17,-3,.35f,.1f,.15f,2.0f,8.5f,-.9f},{3,17,-6,.6f,.8f,-.35f,1.8f,7.5f,-.7f},{-6,16,-9,.9f,-.3f,.5f,2.4f,7,-.5f},{8,16,-8,.9f,.3f,-.6f,2.4f,7,-.5f},{12,15,2,-.1f,0,-1.1f,2.2f,6,.3f},{-13,14,-3,.2f,0,1.2f,2.2f,6,.3f},
      {6,13.5f,14.6f,2.55f,.0f,.35f,2.3f,9.5f,-.35f},{1,14,14.8f,2.6f,-.1f,.25f,2.3f,8.5f,-.35f},{11,13,14.2f,2.65f,.1f,.42f,2.0f,10,-.3f},{-5,14.5f,14.6f,2.45f,.1f,-.30f,2.2f,6.5f,-.35f},{-10,14,14.2f,2.55f,.0f,-.18f,2.0f,8,-.3f}};
    int i=0;for(auto&l:ls)tuft(M,P,mt,tp(l.x,l.y,l.z)*rotZ(l.rz)*rotY(l.ry)*rotX(l.rx),l.w,1.0f,l.l,l.b,sd+100+i++); }
  else if(st==0||st==4||st==1){int n=st==0?9:4;for(int i=0;i<n;i++){float x=hs(i,1,5,sd)*12,z=st==0?hs(i,2,5,sd)*11:-14.5f,y=st==0?16.2f:hs(i,3,5,sd)*4;tuft(M,P,mt,tp(x,y,z)*rotY(hs(i,4,5,sd)*1.2f)*rotX(st==0?-.9f+.6f*hs(i,5,5,sd):-2.7f),2,1.f,6,.6f*hs(i,6,5,sd),sd+50+i);}}
  if(st==3){ // bun: layered coil
    voxelize(M,V3(-8,10,-25),V3(8,25,-9),1.f,[&](V3 q){Vox v;V3 c(0,17.5f,-16.5f);V3 d=q-c;float r=length(d*V3(1,1.05f,1.1f));float a=std::atan2(d.x,d.y);int k=ifl((a+r*.35f)*2.2f+20);if(r<7.0f-.6f*(k&1)){v.m=1;v.g=hash3(k,1,2,sd)|1;v.r=.3f*hs(k,3,sd);v.gr=.3f;v.c=strandCol(P,hash3(k,9,sd),clampf(r/7,0,1));}if(r<7.4f&&std::fabs(d.y+5.2f)<1&&d.z>-6){v.m=2;v.g=3;v.c=P.trim;}return v;},tb,.28f);
    tuft(M,P,mt,tp(-13.5f,6,13.2f)*rotX(PI)*rotZ(.1f),1.2f,1,14,.1f,sd+61);tuft(M,P,mt,tp(13.5f,6,13.2f)*rotX(PI)*rotZ(-.1f),1.2f,1,12,.1f,sd+62); }
  if(st==4){ // flat cap: panels, band, peak, button
    voxelize(M,V3(-20,5,-20),V3(20,23,24),1.f,[&](V3 q){Vox v;float ax=std::fabs(q.x);float top=20.5f-2.2f*smooth(4,17,length(V3(q.x,q.z,0)));float R=17.4f+.9f*smooth(8,14,q.y)*(q.y<17.5f?1:0)-(q.y>18?1.2f:0);float rr=std::max(ax,std::fabs(q.z-.3f)*1.02f);float cr=ax+std::fabs(q.z);
      if(q.y>8&&q.y<top&&rr<R&&cr<R*1.72f&&!(headSolid(q,P))){v.m=2;int pn=ifl((std::atan2(q.z,q.x)+PI)/(PI/4));bool seam=std::fabs(std::fmod(std::atan2(q.z,q.x)+PI,PI/4)-.03f)<.05f&&q.y>12;v.c=jit(P.trim,hash3(ifl(q.x),ifl(q.y),ifl(q.z),sd),.14f)*((pn&1)?1.f:.88f);if(((ifl(q.x)+ifl(q.z)+40)%4==0)!=(ifl(q.y)%3==0))v.c=v.c*.75f;if(q.y<10){v.c=P.trim*.45f;v.r=-.1f;}if(seam){v.r=-.3f;v.c=v.c*.6f;}else v.r=.12f*hs(ifl(q.x),ifl(q.y),ifl(q.z),sd);}
      if(q.z>13&&in(q.y,8,9.9f-.0f)&&ax<13.5f&&q.z<20.8f-ax*ax*.028f&&q.z>16){v.m=3;v.g=77;v.c=P.trim*.30f;}
      if(length(q-V3(0,20.6f,0))<1.6f){v.m=3;v.g=78;v.c=P.trim*.4f;}return v;},tb,.24f,[](V3 q){if(q.z>16&&q.y<11)q.y-=.010f*q.x*q.x*smooth(15,22,q.z)-smooth(16,23,q.z)*.5f;return q;}); }
  if(st==2){ // fringe of grey around the skull + full beard and moustache
    voxelize(M,V3(-19,-26,-19),V3(19,12,20),1.f,[&](V3 q)->Vox{Vox v;float ax=std::fabs(q.x);if(headSolid(q,P)){v.m=GHOST;return v;}float dx=ax-15,dz=q.z>0?q.z-14:-q.z-14;
      if(q.z<6&&q.y<6&&q.y>-9&&(dx>0||dz>0)&&!(dx>0&&q.z>-4&&q.y<4&&q.y>-6)){int f=dx>0?(q.x>0?1:2):3;int id=ifl((dx>0?q.z:q.x)/2+60);float T=1.2f+1.4f*rnd(id,f);float top=3.5f+2*rnd(id,f,2),bot=-8+3*rnd(id,f,3);if(std::max(dx,dz)<T&&q.y<top&&q.y>bot){v.m=1;v.g=hash3(id,f,4,sd)|1;v.r=.25f*hs(id,f,sd);v.gr=.26f;v.c=strandCol(P,hash3(id,f,5,sd),.5f);return v;}}
      // beard
      int id=ifl(q.x/2+60);bool front=q.z>9;float len=-17-6.5f*(1-ax*ax/230)-2.5f*rnd(id,7);float top=ax>5.5f?(ax>12?-2.f:-6.f-.5f*(rnd(id,8))):-11.6f;float T=2.2f+1.3f*rnd(id,9)+(q.y<-14?0:.0f);
      if(front&&ax<16.5f&&q.y>len&&q.y<top&&q.z<14+T-(q.y<-15?(-15-q.y)*.18f:0)&&(q.z>13.5f||q.y<-14.5f||ax>14.5f)&&(q.z>10||ax>14)){v.m=1;v.g=hash3(id,20,ifl(q.z/2),sd)|1;v.r=.3f*hs(id,21,sd);v.gr=.28f;v.c=strandCol(P,hash3(id,22,sd),clampf((top-q.y)/16,0,1));return v;}
      if(in(q.y,-9.2f+(ax>5?-3.f:0),-6.6f-(ax>4?.9f:0))&&ax<8&&ax>.3f&&q.z>13&&q.z<16.6f-ax*.14f){int m=ifl(q.y*1.f)+(q.x>0?100:0);v.m=1;v.g=hash3(m,33,sd)|1;v.r=.2f*hs(m,3,sd);v.gr=.28f;v.c=strandCol(P,hash3(m,34,sd),.7f);}
      return v;},tb,.28f); }
  return M; }

static Mesh buildEye(const Pal&P,const std::vector<int>&mt){ Mesh M; // origin: centre of the front of the ball
  voxelize(M,V3(-4.75f,-3.75f,-3),V3(4.75f,3.75f,0),.5f,[&](V3 q){Vox v;v.m=1;v.g=1;v.c=V3(.93f,.92f,.88f);return v;},{mt[MT_SCLERA]},.3f,[](V3 q){float k=smooth(-3,0,q.z);q.z+=k*(.9f-.036f*q.x*q.x-.03f*q.y*q.y);return q;});return M; }
static V3 irisCol(const Pal&P){ if(P.hero)return V3(.20f,.40f,.40f);static const V3 c[5]={{.17f,.30f,.44f},{.22f,.12f,.05f},{.20f,.30f,.12f},{.32f,.19f,.06f},{.25f,.30f,.33f}};return c[hash3(P.sd,3,3)%5]; }
static Mesh buildIris(const Pal&P,const std::vector<int>&mt){ Mesh M;V3 ic=irisCol(P);uint32_t sd=P.sd; // 4p blocky-round disc, small pupil
  voxelize(M,V3(-2.25f,-2.25f,-.75f),V3(2.25f,2.25f,.25f),.25f,[&](V3 q){Vox v;float ax=std::fabs(q.x),ay=std::fabs(q.y);float qx=(std::floor(ax/.5f+.5f))*.5f,qy=(std::floor(ay/.5f+.5f))*.5f;float r=std::sqrt(qx*qx+qy*qy);if(qx+qy>2.3f||r>1.85f)return v;v.m=1;int X=ifl(q.x*2+.5f),Y=ifl(q.y*2+.5f);v.g=hash3(X,Y,1)|1;
      if(ax<.62f&&ay<.62f){ if(q.z>-.01f){v.m=0;return v;}v.c=V3(.004f);v.g=7;} else if(r>1.45f||qx+qy>1.8f){v.c=ic*.13f;v.g=8;} else {float n=hsh(X,Y,sd);v.c=lerp(ic*.75f,ic*1.7f,n)*(q.y>.3f?.75f:1.15f);if(r<.9f)v.c=lerp(v.c,V3(.42f,.26f,.08f),.40f);v.r=.18f*hs(X,Y,sd);v.gr=.16f;if(P.hero&&X==-1&&Y==2){v.c=V3(1.25f);v.r=.3f;}}return v;},{mt[MT_IRIS]},.25f,[](V3 q){q.z+=.30f-.055f*(q.x*q.x+q.y*q.y);return q;});return M; }
static Mesh buildLidU(const Pal&P,const std::vector<int>&mt,int side){ Mesh M;std::vector<int> tb={mt[MT_SKIN],mt[MT_HAIR]};float h=P.hero?.5f:1.f; // origin: eye centre x, lash-line y (centre), face plane z
  auto edge=[](float x){float a=std::fabs(x);return a>3.4f?1.0f:a>2.4f?.5f:0.f;};
  voxelize(M,V3(-4.5f,0,-2.5f),V3(4.5f,7.5f,0),h,[&](V3 q){Vox v;float e=P.hero?edge(q.x):(std::fabs(q.x)>3?1.f:0.f);if(q.y<e)return v;v.m=1;v.c=skinTone(P,V3(q.x+EYEX*side,2,13.5f))*lerp(V3(.86f,.70f,.70f),V3(1.0f,.93f,.92f),smooth(0,4.0f,q.y))*(.98f+.04f*hsh(ifl(q.x/h),ifl(q.y/h),(int)P.sd));v.gr=.05f;v.g=hash3(ifl((q.x+9+.7f*ifl((q.y+9)/1.5f))/2),ifl((q.y+9)/1.5f),5)|1;v.r=.03f*hs(v.g&4095);if(q.y<e+.99f){v.g=0;}return v;},tb,.22f,[](V3 q){float k=smooth(-2.5f,0,q.z);q.z+=k*(1.05f*(1-q.x*q.x/22)*smooth(6.4f,2.6f,q.y)*lerp(.45f,1.f,smooth(-.2f,1.8f,q.y)));return q;});
  // lash line + lashes
  voxelize(M,V3(-5,-1.75f,-1.25f),V3(5,1.25f,1.75f),.25f,[&](V3 q){Vox v;float e=P.hero?edge(q.x):(std::fabs(q.x)>3?1.f:0.f);float ax=std::fabs(q.x);if(ax>4.35f)return v;float y=q.y-e;V3 hc=P.hair*.35f+V3(.004f);if(in(y,-.26f,.26f)&&in(q.z,-1,.80f)){v.m=2;v.g=3;v.c=hc;return v;}
      int k=ifl((q.x+5)/.75f);float cx=(k+.5f)*.75f-5;float out=(q.x*side>0?.35f:0);bool fem=P.st.hairStyle==1||P.st.hairStyle==3;float L=fem?1.05f+.5f*hsh(k,P.sd,4)+out:.42f+.35f*hsh(k,P.sd,4)+out*.6f;if(std::fabs(q.x-cx)<.2f&&y<0&&y>-L&&in(q.z,.45f+(-y)*.45f,.80f+(-y)*.45f)){v.m=2;v.g=10+k;v.c=hc;}return v;},tb,.25f);
  return M; }
static Mesh buildLidL(const Pal&P,const std::vector<int>&mt,int side){ Mesh M;std::vector<int> tb={mt[MT_SKIN],mt[MT_HAIR],mt[MT_FLESH]};float h=P.hero?.5f:1.f; // origin: eye centre x, top edge y, face plane
  voxelize(M,V3(-4.5f,-3,-2.5f),V3(4.5f,1,0),h,[&](V3 q){Vox v;float e=std::fabs(q.x)>3?(P.hero&&std::fabs(q.x)<3.5f?.5f:1.f):0.f;if(q.y>e)return v;v.m=1;v.c=skinTone(P,V3(q.x+EYEX*side,-3.5f,13.5f))*V3(.95f,.80f,.80f);if(q.y>e-.51f){v.m=3;v.c=V3(.42f,.17f,.14f);}else v.g=hash3(ifl((q.x+9)/2),ifl(q.y+9),6)|1;v.gr=.05f;return v;},tb,.22f);
  return M; }
static Mesh buildBrow(const Pal&P,const std::vector<int>&mt,int side){ Mesh M;float h=P.hero?.25f:.5f;float w=4.7f;uint32_t sd=P.sd+side*13; // origin: brow centre on the brow ridge plane
  voxelize(M,V3(-5.5f,-2.f,-1.f),V3(5.5f,2.5f,1.75f),h,[&](V3 q){Vox v;float s=q.x*side;float arch=.75f*(1-(s-1.2f)*(s-1.2f)/20)-.5f;float sl=lerp(.35f,1.1f,smooth(-4,4,s));float kw=P.hero?.62f:.75f;float ku=(s-(q.y-arch)*sl)/kw+60;int k=ifl(ku);float f=ku-k;float th=.95f*(s<-3.6f?.80f:s>2.5f?lerp(.95f,.5f,(s-2.5f)/2.2f):1.f);float up=th*(.80f+.45f*hsh(k,2,(int)sd)),lo=-th*(.75f+.40f*hsh(k,3,(int)sd));float y=q.y-arch;if(std::fabs(s)>w-.4f*hsh(k,(int)sd)||y>up||y<lo)return v;
      float t=(y-lo)/(up-lo);float zt=.45f+.50f*hsh(k,5,(int)sd)-.45f*t*t-(P.hero&&(f<.25f||f>.78f)?.25f:0);if(q.z>zt)return v;v.m=1;v.g=hash3(k,4,(int)sd)|1;v.r=.1f*hs(k,6,(int)sd);v.gr=.25f;v.c=strandCol(P,hash3(k,8,(int)sd),.2f+.5f*t)*.9f;return v;},{mt[MT_HAIR]},.28f);return M; }
static Mesh buildLip(const Pal&P,const std::vector<int>&mt){ Mesh M;std::vector<int> tb={mt[MT_SKIN],mt[MT_FLESH]};float h=P.hero?.5f:1.f; // origin: mouth line centre at face plane
  voxelize(M,V3(-6,-4,-2),V3(6,1,2),h,[&](V3 q){Vox v;float ax=std::fabs(q.x);bool lip=in(q.y,-1.6f,0)&&ax<3.6f-(q.y<-1?1.1f:0.f);float z=lip?(q.y<-1.05f?.55f:1.05f):.0f;if(q.y>0||ax>5.f||q.y<-3.f)return v;if(q.z>z)return v;v.m=1;v.c=skinTone(P,V3(q.x,q.y-9,13.7f));if(lip)v.c=lerp(v.c,v.c*V3(.98f,.56f,.56f),.8f);skinVox(v,q/h,P.sd+4,.4f);if(lip)v.g=0;return v;},tb,.22f,[&](V3 q){q.z+=faceRelief(q.x,q.y-9,P);return q;});return M; }

// ================= BODY =================
static float foldn(V3 q,uint32_t s,float fy=.055f,float fx=.23f){return noise3(V3(q.x*fx+7,q.y*fy+3,q.z*fx+5),s);} // vertical pleats
struct Cloth{ int kind; V3 a,b; }; // 0 plain 1 stripes 2 check 3 herringbone-ish flecks
static V3 clothCol(const Cloth&c,V3 q,uint32_t sd){ int X=ifl(q.x+64),Y=ifl(q.y+64),Z=ifl(q.z+64);float n=.95f+.10f*hsh(X,Y,Z,sd);V3 k=c.a;int hc=(std::fabs(q.z)>7?X:X+Z);
  if(c.kind==1&&(hc%6)<2)k=c.b; if(c.kind==2){int a=(hc/3)&1,b=(Y/3)&1;k=a&&b?c.b:(a||b)?lerp(c.a,c.b,.45f):c.a;} if(c.kind==3&&((hc+Y)%4==0))k=lerp(c.a,c.b,.6f); return k*n; }
static Cloth topCloth(const Pal&P){Cloth c;c.a=P.top;if(P.st.nightshirt){c.kind=1;c.b=P.top*V3(.78f,.80f,.90f);}else{c.kind=int(hash3(P.sd,1,17)%4);float l=lum(P.top);c.b=l<.12f?lerp(P.top*2.0f,V3(.30f,.26f,.19f),.45f):P.top*.45f;}return c;}
static std::vector<int> bodyTab(const std::vector<int>&mt){return {mt[MT_SKIN],mt[MT_CLOTH],mt[MT_LEATHER],mt[MT_METAL],mt[MT_BONE],mt[MT_HAIR]};}
static V3 bodySkin(const Pal&P,V3 q){V3 c=jit(P.skin,hash3(ifl(q.x),ifl(q.y),ifl(q.z),P.sd+5),.06f);return jit(c,hash3(ifl(q.x/3+40),ifl(q.y/3+40),ifl(q.z/3+40),P.sd+6),.08f);}
static void button(Mesh&M,const std::vector<int>&tb,V3 c,V3 col,int m=5){voxelize(M,c-V3(1.0f,1.0f,.4f),c+V3(1.0f,1.0f,.6f),.2f,[&](V3 q){Vox v;V3 d=q-c;float r=std::sqrt(d.x*d.x+d.y*d.y);if(r<.95f&&d.z<(r>.62f?.5f:.3f)&&!(std::fabs(std::fabs(d.x)-.25f)<.13f&&std::fabs(std::fabs(d.y)-.25f)<.13f&&d.z>-.1f)){v.m=(uint8_t)m;v.g=1;v.c=col;}return v;},tb,.25f);}
static int vest(const Pal&P){return P.st.nightshirt?0:int(hash3(P.sd,2,19)%4);} // 0 none 1 vest 2 apron 3 suspenders
static bool chestShape(V3 q,float g){ // body of the shirt; q.y in root space. g = thickness offset
  float ax=std::fabs(q.x);float W=13.6f+g-(q.y>76?(q.y-76)*.55f:0),D=7.2f+g*.9f;if(q.y>81.6f+g*.4f)return false;if(ax>W||std::fabs(q.z)>D)return false;int e=(ax>W-1.2f)+(std::fabs(q.z)>D-1.2f)+(q.y>80.4f+g*.4f);return e<2;}
static Mesh buildChest(const Pal&P,const std::vector<int>&mt){ Mesh M;auto tb=bodyTab(mt);uint32_t sd=P.sd;Cloth cl=topCloth(P);int ve=vest(P);bool ns=P.st.nightshirt;V3 trim=P.trim; // origin at (0,WAIST+8,0)... root space minus (0,62,0)
  auto fn=[&](V3 q0)->Vox{ V3 q=q0+V3(0,62,0);Vox v;float ax=std::fabs(q.x);float f=foldn(q,sd+31);float g=1.5f*std::max(0.f,f-.52f)/.48f*1.6f; if(q.y<59)return v; // stepped folds
    float open=ns?std::max(0.f,(q.y-70.5f)*.32f):std::max(0.f,(q.y-77)*.45f); bool neckHole=q.z>0&&ax<open; // V opening
    if(length(V3(q.x*.95f,0,q.z-0.5f))<5.6f&&q.y>80.0f)return v;
    // collar
    float cr=std::sqrt(q.x*q.x+(q.z-.4f)*(q.z-.4f)*1.1f); if(in(q.y,79.5f,84.6f-(q.z>4?1.6f:0))&&cr>5.6f&&cr<8.0f-(q.y-80)*.15f&&!(q.z>0&&ax<open+.3f)){v.m=2;v.c=clothCol(cl,q,sd)*1.08f;v.r=.1f*hs(ifl(q.x),ifl(q.y),ifl(q.z),sd);return v;}
    // collar flaps lying on chest
    if(q.z>6.5f&&in(q.y,74.5f,81.5f)&&in(ax,open+.0f,open+4.6f-(81.5f-q.y)*.28f)&&chestShape(V3(q.x,q.y,q.z-1.5f),.9f)&&!chestShape(q,.9f)){v.m=2;v.c=clothCol(cl,q,sd)*1.12f;v.r=.08f;return v;}
    if(ve==1&&(q.z<0||ax>2.6f+std::max(0.f,(q.y-66)*.28f))&&chestShape(q,1.6f)&&!chestShape(q,.4f)&&q.y<81){v.m=2;v.c=jit(trim,hash3(ifl(q.x),ifl(q.y),ifl(q.z),sd),.16f);v.r=.12f*hs(ifl(q.x),ifl(q.y),ifl(q.z),sd);if(q.z>0&&ax<3.7f+std::max(0.f,(q.y-66)*.28f)){v.c=v.c*.6f;v.r=.25f;}return v;}
    if(ve==3&&in(ax,6,8.2f)&&chestShape(q,1.4f)&&!chestShape(q,.4f)){v.m=3;v.g=4;v.c=trim*.6f;v.r=.1f;return v;}
    if(ve==2&&q.z>0&&((ax<8.5f&&q.y<76)||(in(ax,6.4f,8.4f)))&&chestShape(q,1.5f)&&!chestShape(q,.4f)){v.m=2;v.c=jit(V3(.34f,.29f,.21f),hash3(ifl(q.x),ifl(q.y),0,sd),.18f);if(noise3(q*.25f,sd+8)>.68f)v.c=v.c*V3(.55f,.42f,.32f);if(q.y>74.9f){v.c=v.c*.7f;v.r=.2f;}return v;}
    if(!chestShape(q,neckHole?-.6f:.35f+g*.55f))return v;
    if(neckHole&&q.z>5){ v.m=1;v.c=bodySkin(P,q);if(ax<.9f)v.r=-.12f;if(in(q.y,79,80.4f)&&in(ax,1,7))v.r=.3f;v.gr=.085f;return v; } // skin: sternum, collar bones
    v.m=2;v.c=clothCol(cl,q,sd);v.r=.10f*hs(ifl(q.x),ifl(q.y),ifl(q.z),sd)+(f>.5f?.08f:-.06f);if(ax<1.8f&&q.z>0){v.r=.28f;v.c=v.c*1.07f;if(ax>1.2f){v.c=v.c*.72f;}} // placket
    if(std::fabs(q.x)>11.2f&&q.y>77)v.c=v.c*.75f; return v; };
  float h=P.h; voxelize(M,V3(-18,-4,-11),V3(18,24,12),h,fn,tb,.22f);
  for(int i=0;i<(ns?2:3);i++){float y=ns?68.f-i*5.f:73.f-i*5.f;button(M,tb,V3(0,y-62,8.0f+(P.h>1.5f?.8f:.1f)),ns?V3(.62f,.56f,.44f):trim*1.5f);}
  if(ns)voxelize(M,V3(4.5f,2,7),V3(11,9,9.4f),P.h*.5f,[&](V3 q){Vox v;float x=q.x-7.7f;bool rim=q.y>7.4f;if(std::fabs(x)<3.0f&&q.z<(rim?9.0f:8.6f)&&q.y>2.4f+(std::fabs(x)>2.2f?.8f:0)){v.m=2;v.c=clothCol(cl,q,sd)*(rim?.85f:1.05f);if(std::fabs(x)>2.4f||q.y<3)v.c=v.c*.75f;}return v;},tb,.22f); // breast pocket over the heart
  return M; }
static Mesh buildBelly(const Pal&P,const std::vector<int>&mt){ Mesh M;auto tb=bodyTab(mt);uint32_t sd=P.sd;Cloth cl=topCloth(P);int ve=vest(P); // origin at WAIST
  voxelize(M,V3(-16,-7,-10),V3(16,12,10),P.h,[&](V3 q0)->Vox{V3 q=q0+V3(0,WAIST,0);Vox v;float ax=std::fabs(q.x);float f=foldn(q,sd+31);float g=(ve==1||ve==2&&q.z>0)?1.0f:.35f+1.3f*std::max(0.f,f-.52f);float W=13.75f+g,D=7.35f+g*.9f;float yy=(q.y-WAIST-2.5f)/9;if(std::fabs(yy)>1)return v;float sh=std::sqrt(1-yy*yy)*.10f+.90f;if(ax>W*sh||std::fabs(q.z)>D*sh)return v;if((ax>W*sh-1.2f)&&(std::fabs(q.z)>D*sh-1.2f))return v;
    v.m=2;v.c=clothCol(cl,q,sd);if(ve==1&&(ax>2.6f||q.z<0))v.c=jit(P.trim,hash3(ifl(q.x),ifl(q.y),ifl(q.z),sd),.16f);if(ve==2&&q.z>0&&ax<9.5f)v.c=jit(V3(.34f,.29f,.21f),hash3(ifl(q.x),ifl(q.y),0,sd),.18f);if(ve==3&&in(ax,6,8.2f))v.c=P.trim*.6f;v.r=.1f*hs(ifl(q.x),ifl(q.y),ifl(q.z),sd);if(ax<1.8f&&q.z>0&&ve!=2){v.r=.25f;if(ax>1.2f)v.c=v.c*.72f;}return v;},tb,.22f);return M; }
static Mesh buildPelvis(const Pal&P,const std::vector<int>&mt){ Mesh M;auto tb=bodyTab(mt);uint32_t sd=P.sd;Cloth cl=topCloth(P);bool ns=P.st.nightshirt;int ve=vest(P); // origin at HIPY
  voxelize(M,V3(-17,-13,-11),V3(17,14,12),P.h,[&](V3 q0)->Vox{V3 q=q0+V3(0,HIPY,0);Vox v;float ax=std::fabs(q.x);float f=foldn(q,sd+33,.05f,.30f);
    if(ns){ float fl=smooth(56,34,q.y);float g=.8f+1.6f*fl+2.6f*std::max(0.f,f-.5f)*(.4f+fl);float W=13.2f+g,D=7.0f+g;float hem=34.5f+1.2f*noise3(V3(q.x*.3f,0,q.z*.3f),sd);if(q.y<hem||q.y>57.5f||ax>W||std::fabs(q.z)>D)return v;if(ax>W-1.3f&&std::fabs(q.z)>D-1.3f)return v;if(q.y<44&&ax<W-2.2f&&std::fabs(q.z)<D-2.2f&&q.y<42)return v; // hollow skirt
      v.m=2;v.c=clothCol(cl,q,sd);if(q.y<hem+1.5f){v.c=v.c*.82f;v.r=.2f;}else v.r=.1f*hs(ifl(q.x),ifl(q.y),ifl(q.z),sd)+(f>.5f?.08f:-.05f);return v; }
    if(ve==2&&q.z>6&&ax<9.8f&&q.y>33.5f&&q.y<54&&q.z<9.6f+(f>.55f?1:0)&&q.z>7.6f){v.m=2;v.c=jit(V3(.34f,.29f,.21f),hash3(ifl(q.x),ifl(q.y),0,sd),.18f);if(noise3(q*.25f,sd+8)>.62f)v.c=v.c*V3(.55f,.42f,.32f);if(q.y<35)v.c=v.c*.7f;return v;}
    // belt + buckle
    if(in(q.y,50.5f,54.5f)&&ax<14.6f&&std::fabs(q.z)<8.4f&&!(ax>13.6f&&std::fabs(q.z)>7.4f)){ if(q.z>7.4f&&ax<3){bool rim=ax>1.8f||q.y>53.3f||q.y<51.6f;v.m=4;v.c=V3(.42f,.30f,.12f);v.g=9;v.r=rim?.35f:-.4f;if(!rim){v.m=3;v.g=0;v.c=V3(.03f,.018f,.01f);}return v;}v.m=3;v.g=6;v.c=V3(.055f,.028f,.014f);v.r=.1f;return v; }
    float g=1.0f*std::max(0.f,f-.55f);float W=13.2f+g,D=7.0f+g;if(ax>W||std::fabs(q.z)>D||q.y>55||q.y<37)return v;if(ax>W-1.2f&&std::fabs(q.z)>D-1.2f)return v;if(q.y<39.5f&&(ax<1.2f||ax>W-1.5f))return v;
    v.m=2;v.c=jit(P.bot,hash3(ifl(q.x),ifl(q.y),ifl(q.z),sd),.2f);v.r=.1f*hs(ifl(q.x),ifl(q.y),ifl(q.z),sd);if(ax<.9f&&q.z>0){v.r=-.2f;v.c=v.c*.6f;}return v;},tb,.22f);
  // skirt-like shirt tail
  if(!ns)voxelize(M,V3(-17,-6,-11),V3(17,7,11),P.h,[&](V3 q0)->Vox{V3 q=q0+V3(0,HIPY,0);Vox v;float ax=std::fabs(q.x);float f=foldn(q,sd+33,.05f,.30f);float g=1.0f+1.6f*std::max(0.f,f-.5f);float W=13.2f+g,D=7.0f+g;float hem=43.f+(f>.5f?-1.f:0);if(q.y<hem||q.y>50.5f||ax>W||std::fabs(q.z)>D)return v;if(ax<W-1.8f&&std::fabs(q.z)<D-1.8f)return v;if(ax>W-1.2f&&std::fabs(q.z)>D-1.2f)return v;if(q.z>0&&ax<1.4f)return v;v.m=2;v.c=clothCol(cl,q,sd)*(q.y<hem+1.5f?.8f:1.f);v.r=.1f*hs(ifl(q.x),ifl(q.y),ifl(q.z),sd);return v;},tb,.22f);
  return M; }
static Mesh buildNeck(const Pal&P,const std::vector<int>&mt){ Mesh M;auto tb=bodyTab(mt);voxelize(M,V3(-6,-7,-6),V3(6,8,6),P.hero?1.f:1.f,[&](V3 q){Vox v;float r=std::sqrt(q.x*q.x+q.z*q.z);if(r>5.4f)return v;v.m=1;v.c=bodySkin(P,q)*.92f;v.gr=.08f;float ax=std::fabs(q.x);if(q.z>3&&in(q.y,0,2)&&ax<1.2f)v.r=.4f;if(q.z>2&&std::fabs(ax-3.2f+q.y*.25f)<.6f)v.r=.25f;return v;},tb,.2f);return M; }
// limb: rounded in the YZ plane at both joints so bends never open a gap. local origin = upper joint, limb runs to -Y
static bool limb(V3 q,float L,float wx,float wz0,float wz1,float rTop,float rBot){float y=-q.y;float t=clampf(y/L,0,1);float wz=lerp(wz0,wz1,t);if(std::fabs(q.x)>wx)return false;if(y<0){float r=rTop;return std::sqrt(y*y+q.z*q.z)<r&&std::fabs(q.z)<wz;}if(y>L){float r=rBot;float d=y-L;return std::sqrt(d*d+q.z*q.z)<r&&std::fabs(q.z)<wz;}if(std::fabs(q.z)>wz)return false;return !(std::fabs(q.x)>wx-1.1f&&std::fabs(q.z)>wz-1.1f);}
static Mesh buildUArm(const Pal&P,const std::vector<int>&mt,int s){ Mesh M;auto tb=bodyTab(mt);uint32_t sd=P.sd+s*3;Cloth cl=topCloth(P);voxelize(M,V3(-8,-26,-8),V3(8,7,8),P.h,[&](V3 q)->Vox{Vox v;float f=foldn(q,sd+35,.10f,.25f);float g=.4f+1.6f*std::max(0.f,f-.5f);if(q.y>2.5f)g*=.5f;if(!limb(q,UARM,5.2f+g*.8f,5.4f+g,5.0f+g,5.2f,5.4f))return v;if(q.y>3.4f&&std::fabs(q.x)>4.2f)return v;v.m=2;v.c=clothCol(cl,q,sd);v.r=.1f*hs(ifl(q.x),ifl(q.y),ifl(q.z),sd)+(f>.5f?.08f:-.05f);if(in(q.y,1.2f,2.6f)){v.r=-.22f;v.c=v.c*.7f;}if(P.hero==false&&(hash3(sd,5,5)%5)==0&&q.x*s>4&&in(q.y,-12,-6)&&std::fabs(q.z)<3){v.c=P.trim*.8f;v.r=.3f;}return v;},tb,.22f);return M; }
static Mesh buildFArm(const Pal&P,const std::vector<int>&mt,int s){ Mesh M;auto tb=bodyTab(mt);uint32_t sd=P.sd+s*3+1;Cloth cl=topCloth(P);bool rolled=!P.st.nightshirt&&hash3(P.sd,4,21)%2;float cuff=rolled?-5.f:P.st.nightshirt?-12.5f:-13.5f;
  voxelize(M,V3(-9,-20,-9),V3(9,7,9),P.h,[&](V3 q)->Vox{Vox v;float f=foldn(q,sd+37,.10f,.25f);float g=.3f+1.6f*std::max(0.f,f-.5f);bool cf=in(q.y,cuff,cuff+2.6f);if(q.y>=cuff){if(cf)g=rolled?1.6f:1.3f;if(!limb(q,FARM,5.0f+g*.8f,5.0f+g,4.4f+g,5.3f,4))return v;if(cf&&q.y<cuff+1&&std::fabs(q.x)<4.2f&&std::fabs(q.z)<4.0f&&false)return v;v.m=2;v.c=clothCol(cl,q,sd);if(cf){v.c=v.c*1.12f;v.r=.12f;}else v.r=.1f*hs(ifl(q.x),ifl(q.y),ifl(q.z),sd)+(f>.5f?.08f:-.05f);return v;}return v;},tb,.22f);
  voxelize(M,V3(-6,-20,-6),V3(6,0,6),std::min(P.h,1.f),[&](V3 q)->Vox{Vox v;float t=clampf(-q.y/FARM,0,1);float w=lerp(4.4f,3.4f,t),d=lerp(4.2f,2.9f,t);if(!limb(q,FARM,w,d,d,4,2.9f)||q.y>cuff+3)return v;v.m=1;v.c=bodySkin(P,q);skinVox(v,q,sd+7);v.r=.05f*hs(ifl(q.x),ifl(q.y),ifl(q.z),sd);if(q.z>1.8f&&std::fabs(std::fabs(q.x)-1.0f)<.6f&&q.y<-10)v.r=.22f;return v;},tb,.2f); // wrist tendons
  if(P.st.nightshirt){button(M,tb,V3(0,0,0)+V3(3.2f,cuff+1.3f,6.0f),V3(.62f,.56f,.44f));}
  return M; }
static void handVox(Vox&v,V3 q,uint32_t sd){uint32_t g=hash3(ifl(q.x/1.5f+90),ifl(q.y/1.5f+90),ifl(q.z/1.5f+90),sd);v.g=g|1;v.r=.04f*(h01(hashu(g))*2-1);v.gr=.06f;}
static Mesh buildHand(const Pal&P,const std::vector<int>&mt,int s){ Mesh M;auto tb=bodyTab(mt);tb.push_back(mt[MT_NAIL]);uint32_t sd=P.sd+s; // hangs along -Y; palm faces the body (-X*s side is palm): width along Z, thickness along X; thumb toward +Z
  float h=P.hero?.5f:1.f; auto col=[&](V3 q){return bodySkin(P,q);};
  voxelize(M,V3(-3,-8,-5),V3(3,3,5),h,[&](V3 q)->Vox{Vox v;float w=q.y>-1.5f?3.0f:4.1f;if(std::fabs(q.x)>1.95f||std::fabs(q.z)>w||q.y>2||q.y<-6.6f)return v;if(std::fabs(q.x)>1.4f&&std::fabs(q.z)>w-.6f)return v;v.m=1;v.c=col(q/1.5f*1.f);handVox(v,q,sd);if(q.x*s>1&&q.y<-2){float k=std::fmod(q.z+8,2.05f);if(std::fabs(k-1)<.36f)v.r=.22f;if(q.y<-5.4f)v.r+=.2f;}if(q.x*s<-1){v.c=v.c*V3(1.08f,.90f,.86f);if(std::fabs(q.y+4-q.z*.35f)<.35f)v.r=-.3f;}return v;},tb,.2f);
  Mesh T;voxelize(T,V3(-1.5f,-6,-1.5f),V3(1.5f,1.5f,1.5f),h,[&](V3 q)->Vox{Vox v;if(std::fabs(q.x)>1.3f||std::fabs(q.z)>1.3f||q.y<-5.4f)return v;v.m=1;v.c=col(q/1.5f);handVox(v,q,sd);if(q.y<-3.2f&&q.z>.7f){v.m=7;v.c=lerp(P.skin,V3(.75f,.55f,.48f),.55f);v.g=2;}return v;},tb,.22f);append(M,T,tp(0,-1.4f,3.6f)*rotX(.62f)*rotY(-.35f*s));
  return M; }
static Mesh buildFing(const Pal&P,const std::vector<int>&mt,int s){ Mesh M;auto tb=bodyTab(mt);tb.push_back(mt[MT_NAIL]);uint32_t sd=P.sd+s;float h=P.hero?.5f:1.f; // origin at knuckle line; four fingers, each two phalanges, resting curl toward the palm
  for(int f=0;f<4;f++){float z=3.05f-f*2.03f;float L[4]={6.6f,7.4f,6.9f,5.4f};float l1=L[f]*.52f,l2=L[f]*.55f;float cu=.13f+.10f*f+.07f*hs(f,sd);
    for(int k=0;k<2;k++){Mesh T;float l=k?l2:l1,w=k?.74f:.84f;voxelize(T,V3(-1.25f,-l-.5f,-1.f),V3(1.25f,1.f,1.f),std::min(h,.5f),[&](V3 q)->Vox{Vox v;float y=-q.y;float r=1.15f;if(std::fabs(q.z)>w)return v;if(y<0&&std::sqrt(y*y+q.x*q.x)>r)return v;if(y>l||std::fabs(q.x)>r-(k?.1f:0))return v;if(k&&y>l-.5f&&std::fabs(q.x)>.7f)return v;v.m=1;v.c=bodySkin(P,q/1.5f+V3(0,f*3,f*7))*(y<.6f?V3(1.02f,.84f,.80f):V3(1));handVox(v,q+V3(0,f*3,f*7),sd);if(k==0&&y<.6f&&q.x*s>.5f){v.r=.3f;v.g=9;}if(k&&y>l-2.0f&&q.x*s>.6f){v.m=7;v.g=3;v.c=lerp(P.skin,V3(.78f,.58f,.50f),.55f);v.r=.1f;}return v;},tb,.22f);
      Xf x=tp(0,0,z)*rotZ(-cu*s);if(k)x=x*tp(0,-l1,0)*rotZ(-(cu*1.5f+.08f)*s);append(M,T,x);}}
  return M; }
static bool barefoot(const Pal&P){return P.st.nightshirt||hash3(P.sd,6,23)%3==0;}
static Mesh buildThigh(const Pal&P,const std::vector<int>&mt,int s){ Mesh M;auto tb=bodyTab(mt);uint32_t sd=P.sd+s*5;voxelize(M,V3(-9,-28,-9),V3(9,8,9),P.h,[&](V3 q)->Vox{Vox v;float f=foldn(q,sd+39,.07f,.25f);float g=.2f+1.3f*std::max(0.f,f-.5f);if(!limb(q,THIGH,6.1f+g*.4f,6.3f+g,5.4f+g,6.4f,5.8f))return v;v.m=2;v.c=jit(P.bot,hash3(ifl(q.x),ifl(q.y),ifl(q.z),sd),.2f)*(f>.5f?1.08f:.94f);v.r=.1f*hs(ifl(q.x),ifl(q.y),ifl(q.z),sd);if(std::fabs(q.z)<.9f&&q.x*s>0){v.r=-.2f;v.c=v.c*.7f;}
    if(!P.hero&&(hash3(sd,7,5)%3)==0&&q.z>4&&std::fabs(q.x)<3.5f&&in(q.y,-24,-17)){v.c=jit(P.trim,hash3(ifl(q.x),ifl(q.y),1,sd),.2f);v.r=.35f;}return v;},tb,.22f);return M; }
static Mesh buildShin(const Pal&P,const std::vector<int>&mt,int s){ Mesh M;auto tb=bodyTab(mt);uint32_t sd=P.sd+s*5+1;bool bare=barefoot(P);float cuff=bare?-14.f:-11.f;
  voxelize(M,V3(-9,-23,-9),V3(9,8,9),P.h,[&](V3 q)->Vox{Vox v;float f=foldn(q,sd+41,.07f,.25f);float g=.2f+1.3f*std::max(0.f,f-.5f);if(bare){if(q.y<cuff)return v;if(!limb(q,SHIN,5.7f+g*.5f,5.5f+g,5.0f+g,5.7f,4))return v;v.m=2;v.c=jit(P.bot,hash3(ifl(q.x),ifl(q.y),ifl(q.z),sd),.2f);v.r=.1f*hs(ifl(q.x),ifl(q.y),ifl(q.z),sd);if(q.y<cuff+1.6f){v.c=v.c*.75f;v.r=.2f;}return v;}
    if(q.y<cuff){ // boot shaft
      if(!limb(q,SHIN,6.0f,5.9f,5.5f,5.7f,5.5f))return v;v.m=3;v.c=V3(.065f,.034f,.018f)*(.8f+.4f*hsh(ifl(q.x),ifl(q.y),ifl(q.z),sd));v.r=.06f*hs(ifl(q.x),ifl(q.y),ifl(q.z),sd);if(q.z>4.6f&&std::fabs(std::fabs(q.x)-1.5f)<.8f){v.r=.3f;v.c=v.c*1.7f;}return v;}
    if(in(q.y,cuff,cuff+2.2f)){if(!limb(q,SHIN,6.8f,6.8f,6.4f,5.7f,5.5f))return v;v.m=3;v.g=5;v.c=V3(.10f,.055f,.028f);v.r=.1f;return v;}
    if(!limb(q,SHIN,5.7f+g*.5f,5.6f+g,5.2f+g,5.7f,4))return v;v.m=2;v.c=jit(P.bot,hash3(ifl(q.x),ifl(q.y),ifl(q.z),sd),.2f);v.r=.1f*hs(ifl(q.x),ifl(q.y),ifl(q.z),sd);return v;},tb,.22f);
  if(bare)voxelize(M,V3(-6,-24,-6),V3(6,-10,6),std::min(P.h,1.f),[&](V3 q)->Vox{Vox v;if(!limb(q,SHIN,3.9f,3.9f,3.6f,3,3.4f))return v;v.m=1;v.c=bodySkin(P,q);skinVox(v,q,sd+7);if(std::fabs(q.x)>3&&in(q.y,-20.5f,-18)&&std::fabs(q.z)<1.6f)v.r=.45f;if(q.z<-2.8f&&std::fabs(q.x)<1.2f)v.r=.25f;return v;},tb,.2f);
  return M; }
static Mesh buildFoot(const Pal&P,const std::vector<int>&mt,int s){ Mesh M;auto tb=bodyTab(mt);tb.push_back(mt[MT_NAIL]);uint32_t sd=P.sd+s; // origin ankle; sole at y=-ANKLE
  if(barefoot(P)){ float h=P.hero?.5f:1.f;voxelize(M,V3(-6,-4,-6),V3(6,4,11),h,[&](V3 q)->Vox{Vox v;float x=q.x*s;float w0=-4.2f,w1=4.2f;float zt=9.8f-std::max(0.f,(x+1.5f))*.55f; // big toe is inner (x<0)
      float top=q.z<2?3.0f:lerp(1.2f,-1.6f,smooth(2,7,q.z));if(q.z>6)top=-1.4f+(x<-1.6f?.5f:0);if(q.z<-5+.0f||q.z>zt||x<w0||x>w1||q.y>top)return v;if(q.z<-4&&std::fabs(x)>2.6f)return v;if(q.z<1&&q.y>0&&std::fabs(x)>3.4f)return v;
      v.m=1;v.c=bodySkin(P,q/1.5f)*(q.y<-3?V3(.9f,.72f,.62f):V3(1));handVox(v,q,sd);if(q.z>5.6f){static const float tb_[6]={-4.2f,-1.5f,.1f,1.6f,3.0f,4.3f};int t=0;while(t<4&&x>tb_[t+1])t++;float c=.5f*(tb_[t]+tb_[t+1]),hw=.5f*(tb_[t+1]-tb_[t]);if(q.z>6.2f&&std::fabs(x-c)>hw-.27f)return Vox();if(q.y>top-.6f&&q.z>zt-2.0f&&std::fabs(x-c)<hw-.45f){v.m=7;v.g=20+t;v.c=lerp(P.skin,V3(.78f,.58f,.5f),.5f);v.r=.15f;}}
      if(std::fabs(x)<3&&q.z>2&&q.z<6){float k=std::fmod(x+8,1.7f);if(std::fabs(k-.8f)<.3f)v.r=.2f;}return v;},tb,.2f);return M; }
  voxelize(M,V3(-7,-4,-7),V3(7,5,13),P.h>1.5f?1.f:P.h,[&](V3 q)->Vox{Vox v;float ax=std::fabs(q.x);float top=q.z<3?5:lerp(3.0f,.6f,smooth(3,8,q.z));float w=q.z>8?5.2f:5.8f;bool sole=q.y<-2.4f;if(sole)w+=.6f;if(ax>w||q.z>11.4f+(sole?.6f:0)||q.z<-6.2f-(sole?.4f:0)||q.y>top)return v;if(q.z>10&&ax>w-1.2f)return v;if(q.z<-5&&ax>w-1.2f)return v;if(sole&&in(q.z,-1.5f,1.5f)&&q.y<-3)return v;v.m=3;v.c=sole?V3(.028f,.018f,.012f):V3(.065f,.034f,.018f)*(.8f+.4f*hsh(ifl(q.x),ifl(q.y),ifl(q.z),sd));if(!sole&&q.z>7){v.c=v.c*1.25f;v.g=31;}v.r=sole?.05f:.06f*hs(ifl(q.x),ifl(q.y),ifl(q.z),sd)*(v.g?0:1);if(sole)v.g=32;
    if(!sole&&q.y>top-1.1f&&in(q.z,1.5f,7)&&ax<2.6f&&ifl(q.z)%2==0){v.r=.45f;v.c=V3(.16f,.11f,.06f);v.g=33+ifl(q.z);}return v;},tb,.22f);return M; }

// ================= assembly =================
static Pal makePal(const PersonStyle&st){ Pal P;P.st=st;P.sd=st.seed;P.hero=st.nightshirt;P.skin=st.skin;P.hair=st.hair;P.top=st.top;P.bot=st.bottom;P.h=P.hero?1.f:2.f;P.hh=1.f;
  if(st.nightshirt){P.top=V3(.56f,.53f,.47f);P.bot=V3(.34f,.35f,.38f);P.skin=lerp(st.skin,V3(.60f,.45f,.37f),.85f);if(lum(st.hair)<.05f)P.hair=V3(.075f,.038f,.020f);} static const V3 tr[7]={{.30f,.20f,.07f},{.10f,.17f,.12f},{.24f,.07f,.06f},{.09f,.12f,.22f},{.20f,.16f,.11f},{.30f,.27f,.20f},{.16f,.08f,.16f}};P.trim=tr[hash3(st.seed,8,25)%7];
  if(st.hairStyle==2&&lum(st.hair)<.08f)P.hair=V3(.42f,.41f,.40f); return P; }
Person addPerson(Scene&S,const PersonStyle&st){ auto mt=addCharMats(S);Person p;p.st=st;Pal P=makePal(st);
  static const int MESHN=PP_COUNT; Mesh ms[PP_COUNT];
  auto job=[&](int i){switch(i){case PP_PELVIS:ms[i]=buildPelvis(P,mt);break;case PP_BELLY:ms[i]=buildBelly(P,mt);break;case PP_CHEST:ms[i]=buildChest(P,mt);break;case PP_NECK:ms[i]=buildNeck(P,mt);break;
    case PP_HEAD:ms[i]=buildHead(P,mt);{Mesh h=buildHair(P,mt);append(ms[i],h,Xf());}break;case PP_EYEL:ms[i]=buildEye(P,mt);break;case PP_IRISL:ms[i]=buildIris(P,mt);break;case PP_LIDUL:ms[i]=buildLidU(P,mt,1);break;case PP_LIDUR:ms[i]=buildLidU(P,mt,-1);break;case PP_LIDLL:ms[i]=buildLidL(P,mt,1);break;case PP_LIDLR:ms[i]=buildLidL(P,mt,-1);break;
    case PP_BROWL:ms[i]=buildBrow(P,mt,1);break;case PP_BROWR:ms[i]=buildBrow(P,mt,-1);break;case PP_LIP:ms[i]=buildLip(P,mt);break;case PP_UARML:ms[i]=buildUArm(P,mt,1);break;case PP_UARMR:ms[i]=buildUArm(P,mt,-1);break;case PP_FARML:ms[i]=buildFArm(P,mt,1);break;case PP_FARMR:ms[i]=buildFArm(P,mt,-1);break;
    case PP_HANDL:ms[i]=buildHand(P,mt,1);break;case PP_HANDR:ms[i]=buildHand(P,mt,-1);break;case PP_FINGL:ms[i]=buildFing(P,mt,1);break;case PP_FINGR:ms[i]=buildFing(P,mt,-1);break;case PP_THIGHL:ms[i]=buildThigh(P,mt,1);break;case PP_THIGHR:ms[i]=buildThigh(P,mt,-1);break;case PP_SHINL:ms[i]=buildShin(P,mt,1);break;case PP_SHINR:ms[i]=buildShin(P,mt,-1);break;case PP_FOOTL:ms[i]=buildFoot(P,mt,1);break;case PP_FOOTR:ms[i]=buildFoot(P,mt,-1);break;}};
  for(int i=0;i<PP_COUNT;i++)job(i);
  if(getenv("CHARDBG"))for(int i=0;i<PP_COUNT;i++)printf("part %d tris %zu\n",i,ms[i].I.size()/3);
  int idm[PP_COUNT];for(int i=0;i<PP_COUNT;i++)idm[i]=ms[i].I.empty()?-1:S.addMesh(std::move(ms[i]));idm[PP_EYER]=idm[PP_EYEL];idm[PP_IRISR]=idm[PP_IRISL];
  for(int i=0;i<PP_COUNT;i++)p.parts.push_back(S.add(idm[i],Xf(),st.seed*131+i)); return p; }

struct PRig{ Xf x[PP_COUNT]; Xf headC,chestF,eyes,sh0[2]; };
static PRig solve(const Person&pn,const PersonPose&q,float t){ PRig r;float S=pn.st.scale;Xf R=q.root*scale(V3(S)); auto T=[](float x,float y,float z){return tp(x,y,z);};
  auto tr=[&](int k,float a){return q.shiver*a*(noise3(V3(t*17.f,k*7.3f,1),k+5)*2-1+.5f*(noise3(V3(t*31.f,k*3.1f,2),k+9)*2-1));};
  Xf pel=R*T(0,HIPY,0); r.x[PP_PELVIS]=pel; V3 sp=q.spine+V3(tr(1,.010f),tr(2,.008f),tr(3,.010f));
  Xf half=eul(sp*.5f); r.x[PP_BELLY]=R*T(0,WAIST,0)*half; float br=q.breath; Xf ch=R*T(0,WAIST,0)*eul(sp)*T(0,62-WAIST,0);
  r.x[PP_CHEST]=ch*translate(V3(0,.35f*br,.15f*br)*PX)*scale(V3(1+.012f*br,1+.006f*br,1+.075f*br)); Xf cr=ch*T(0,.35f*br,0);
  V3 nk=q.neck+V3(tr(4,.016f),tr(5,.014f),tr(6,.014f)); Xf nb=cr*T(0,NECKB-62-1,0); r.x[PP_NECK]=nb*eul(nk*.5f)*T(0,1,0); Xf hd=nb*eul(nk*.5f)*T(0,3.0f,0)*eul(nk*.5f)*T(0,HEADC-NECKB-2.0f,1.2f); r.x[PP_HEAD]=hd;
  // eyes
  float lid[2]={clampf(q.lidL+tr(20,.02f)*(q.lidL>.02f&&q.lidL<.98f),0,1),clampf(q.lidR+tr(21,.02f)*(q.lidR>.02f&&q.lidR<.98f),0,1)};
  for(int e=0;e<2;e++){float s=e?-1:1;Xf ec=hd*T(EYEX*s,0,EYEZ);r.x[PP_EYEL+e]=ec;float gx=clampf(q.gazeX,-1.2f,1.2f)*1.9f+tr(22,.25f),gy=clampf(q.gazeY,-1.2f,1.2f)*1.25f+tr(23,.2f);float z=.9f-.036f*gx*gx-.03f*gy*gy-.02f;r.x[PP_IRISL+e]=ec*T(gx,gy,z)*rotY(gx*.075f)*rotX(-gy*.065f);
    float L=lid[e];float yu=lerp(3.3f,-2.05f,L),yl=lerp(-3.05f,-1.75f,smooth(0,1,L));r.x[PP_LIDUL+e]=hd*T(EYEX*s,yu,13.75f+.35f*(1-L)*0);r.x[PP_LIDLL+e]=hd*T(EYEX*s,yl,13.45f);
    float bw=clampf(q.brow,-1.2f,1.4f);r.x[PP_BROWL+e]=hd*T(EYEX*s+.1f*s,5.6f+bw*1.5f-.3f*L*(bw<.1f?1:0),15.05f)*rotZ(-s*(.06f+bw*.24f)); }
  float mo=clampf(q.mouth+tr(24,.05f),0,1);r.x[PP_LIP]=hd*T(0,-9-2.9f*mo,14+.55f*smooth(0,.10f,mo))*scale(V3(1-.10f*mo,1,1));
  // arms
  for(int e=0;e<2;e++){float s=e?-1:1;V3 a=e?q.armR:q.armL;float eb=e?q.elbowR:q.elbowL;a=a+V3(tr(30+e,.012f),0,tr(32+e,.010f)); r.sh0[e]=cr*T(SHX*s,SHY-62,0); Xf sh=cr*T(SHX*s,SHY-62,0)*rotZ(s*(a.z+.045f))*rotX(-a.x)*rotY(s*a.y);r.x[PP_UARML+e]=sh;Xf el=sh*T(0,-UARM,0)*rotX(-std::max(0.f,eb+.05f));r.x[PP_FARML+e]=el;V3 w=e?q.wristR:q.wristL;Xf wr=el*T(0,-FARM,0)*rotZ(-s*w.x)*rotX(-w.y)*rotY(s*w.z);r.x[PP_HANDL+e]=wr;float fc=e?q.fingersR:q.fingersL;r.x[PP_FINGL+e]=wr*T(0,-6.4f,0)*rotZ(-s*fc); }
  // legs
  for(int e=0;e<2;e++){float s=e?-1:1;V3 a=e?q.legR:q.legL;float kb=e?q.kneeR:q.kneeL;Xf hp=pel*T(HIPX*s,0,0)*rotZ(s*a.z)*rotX(-a.x)*rotY(s*a.y);r.x[PP_THIGHL+e]=hp;Xf kn=hp*T(0,-THIGH,0)*rotX(std::max(0.f,kb));r.x[PP_SHINL+e]=kn;V3 ft=e?q.footRotR:q.footRotL;r.x[PP_FOOTL+e]=kn*T(0,-SHIN,0)*rotX(ft.x)*rotY(s*(ft.y+.10f)); }
  r.headC=hd;r.eyes=hd*T(0,0,13.5f);r.chestF=r.x[PP_CHEST]*T(0,72-62,8.2f); return r; }
static Xf unscale(Xf x){x.X=normalize(x.X);x.Y=normalize(x.Y);x.Z=normalize(x.Z);return x;}
void posePerson(Scene&S,const Person&p,const PersonPose&q,float t){ PRig r=solve(p,q,t);for(int i=0;i<PP_COUNT;i++){Instance&I=S.inst[p.parts[i]];I.xf=r.x[i];if(i>=PP_EYEL&&i<=PP_IRISR)I.tint=V3(1+q.eyeShine);} 
  S.inst[p.parts[PP_EYEL]].visible=S.inst[p.parts[PP_IRISL]].visible=q.lidL<.995f;S.inst[p.parts[PP_EYER]].visible=S.inst[p.parts[PP_IRISR]].visible=q.lidR<.995f; }
Xf personJoint(const Person&p,const PersonPose&q,const char*n){return personJointT(p,q,n,0);}
Xf personJointT(const Person&p,const PersonPose&q,const char*n,float t){ PRig r=solve(p,q,t);auto is=[&](const char*a){return !strcmp(a,n);};float U=1;(void)U;
  if(is("head"))return unscale(r.headC);if(is("chest"))return unscale(r.chestF);if(is("eyes"))return unscale(r.eyes);if(is("handL"))return unscale(r.x[PP_HANDL]*tp(0,-3.5f,0));if(is("handR"))return unscale(r.x[PP_HANDR]*tp(0,-3.5f,0));
  if(is("wristL"))return unscale(r.x[PP_HANDL]);if(is("wristR"))return unscale(r.x[PP_HANDR]);if(is("footL"))return unscale(r.x[PP_FOOTL]);if(is("footR"))return unscale(r.x[PP_FOOTR]);if(is("pelvis"))return unscale(r.x[PP_PELVIS]);if(is("neck"))return unscale(r.x[PP_NECK]);if(is("shoulderL"))return unscale(r.sh0[0]);if(is("shoulderR"))return unscale(r.sh0[1]);return unscale(r.headC); }
}
