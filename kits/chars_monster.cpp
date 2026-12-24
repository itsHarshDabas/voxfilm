// The Listener. Geometry in p units (1/64 block). Head cube 52 p (.81 block).
#include "chars.h"
#include "meshkit_chars.h"
#include "chars_cracks.h"
#include <cstring>
#include <cstdio>
#include <cstdlib>
namespace vf{ using namespace ck;
static constexpr int GL=40; // grin levels
enum{ MP_PELVIS,MP_S1,MP_S2,MP_S3,MP_S4,MP_N1,MP_N2,MP_N3,MP_CRAN,MP_MAND,MP_TONGUE,MP_FAN0,MP_FAN1,MP_FAN2,
      MP_CLAVL,MP_CLAVR,MP_UARML,MP_UARMR,MP_FARML,MP_FARMR,MP_PALML,MP_PALMR,MP_F0, MP_FEND=MP_F0+30, // 2 hands x 5 digits x 3 phalanges
      MP_THIGHL=MP_FEND,MP_THIGHR,MP_SHINL,MP_SHINR,MP_FOOTL,MP_FOOTR,MP_ST0,MP_TEU=MP_ST0+6,MP_TEL,MP_GRU,MP_GRL=MP_GRU+GL,MP_COUNT=MP_GRL+GL };
static constexpr float PELH=98,SEG=17,NSEG=11,HIPX=8.5f,THIGH=50,SHIN=47,ANK=5,SHX=17.5f,SHY=9,UA=50,FA=52,PALM=6.5f;
static constexpr float R=26,MY=-9,HZ=-23; // half head, mouth line y, hinge z
static const V3 HIDE(.034f,.032f,.036f), PORC(.76f,.72f,.64f), GUM(.105f,.026f,.027f), THROAT(.050f,.010f,.011f), TOOTH(.68f,.63f,.52f), BONE(.52f,.47f,.38f);
static void hide(Vox&v,V3 q,uint32_t s,float am=.15f){ int X=ifl((q.x+200)/2+.5f*hsh(ifl(q.y/7+90),ifl(q.z/2+90),s)),Z=ifl((q.z+200)/2+.5f*hsh(ifl(q.y/7+90),ifl(q.x/2+90),s+2));int Y=ifl((q.y+200+13*hsh(X,Z,s))/(5+6*hsh(X,Z,s+1)));uint32_t g=hash3(X,Y,Z,s);v.m=1;v.g=g|1;v.r=am*(h01(hashu(g))*2-1);v.gr=.13f;float k=.62f+.75f*h01(hashu(g+7));v.c=HIDE*k; }
static bool rbox(float x,float z,float w,float d,float c=2.f){x=std::fabs(x);z=std::fabs(z);return x<w&&z<d&&(x+z)<w+d-c;}
// ================= TORSO =================
static float torW(float Y){ // half width by height above pelvis centre
  static const float y[]={-10,-4,3,9,20,30,38,48,58,68,74},w[]={7,11,12.2f,8.5f,6.4f,7.2f,11.5f,13.6f,15,15.5f,10};int i=0;while(i<9&&Y>y[i+1])i++;return lerp(w[i],w[i+1],clampf((Y-y[i])/(y[i+1]-y[i]),0,1));}
static float torD(float Y){static const float y[]={-10,-4,3,9,20,30,38,48,58,68,74},w[]={5,7,7,5.5f,4.6f,5.0f,8.0f,9.6f,10,8.6f,6};int i=0;while(i<9&&Y>y[i+1])i++;return lerp(w[i],w[i+1],clampf((Y-y[i])/(y[i+1]-y[i]),0,1));}
static Mesh buildTorso(const std::vector<int>&mt,float y0,float y1,float org,float ov){ Mesh M;std::vector<int> tb={mt[MT_WET],mt[MT_BONE]}; // slice [y0,y1] with shrinking overlap plugs ov beyond both ends
  voxelize(M,V3(-22,y0-ov-1-org,-22),V3(22,y1+ov+1-org,16),1.f,[&](V3 q0)->Vox{Vox v;V3 q=q0+V3(0,org,0);float Y=q.y,ax=std::fabs(q.x);float over=std::max(y0-Y,Y-y1);if(over>ov)return v;float sh=over>0?std::sqrt(1-(over/ov)*(over/ov)*.75f)*.97f-.02f:1;float W=torW(Y)*sh,D=torD(Y)*sh;
      // vertebrae: a ridge of blocky spinous plates
      float vy=std::fmod(Y+60,8.5f)-4.25f; float zb=-D; if(over<=0.5f&&ax<1.6f+(std::fabs(vy)<1.5f?1.f:0)&&q.z<zb+3&&q.z>zb-(std::fabs(vy)<2.7f?(4.6f-ax*.8f-(vy>1.2f?1.6f:0)):.8f)){hide(v,q,3,.1f);v.g=hash3(ifl((Y+60)/8.5f),ifl(ax>1.6f?q.x:0),3)|1;v.c=HIDE*(std::fabs(vy)<2.7f?2.3f:.7f);v.r=0;return v;}
      float g=0; bool rib=false; if(Y>31&&Y<67){ float front=q.z>0?1.f:-.7f;float yy=Y+front*(ax*.34f)-(q.z>0?0:3);float ph=std::fmod(yy+60,7.f);rib=ph<4.1f&&!(q.z>0&&ax<2.2f);g=rib?1.0f:-1.15f; if(q.z>0&&Y<43-(0)&&ax<(43-Y)*.95f){rib=false;g=-2.4f-(43-Y)*.05f;} } // costal arch over a sunken belly
      if(q.z>0&&ax<2.2f&&Y>42&&Y<66)g=.6f-(std::fmod(Y,6.f)<1?1.2f:0); // sternum
      if(Y>8&&Y<31&&q.z>0){ g-=1.5f*(1-ax/10); if(std::fabs(ax-3.2f)<1.f)g+=1.6f; }
      if(Y>-4&&Y<8){ float cr=std::fabs(ax-9.6f)<2.6f?1.f:0;g+=cr*(q.z>0?1.9f:.8f)*(Y>1?1:0);if(q.z>0&&ax<6)g-=1.8f; } // iliac crests
      if(q.z<0&&Y>50&&Y<68){float sx=(ax-8.5f)/5.2f,sy=(Y-59)/8.5f;if(std::fabs(sx)+std::fabs(sy)*.75f<1)g=std::max(g,2.4f-1.2f*std::fabs(sx));} // shoulder blades
      if(Y>65&&q.z>1&&ax>2&&std::fabs(Y-(70.5f-ax*.12f))<1.4f)g+=1.6f; // collar bones
      if(!rbox(q.x,q.z,W+g,D+g,W*.42f+1))return v; hide(v,q,1);if(rib){v.c=v.c*1.9f;v.r=.12f;v.g=hash3(ifl((Y+(q.z>0?1.f:-.7f)*ax*.34f+60-(q.z>0?0:3))/7),ifl(q.x/3+50),ifl(q.z/3+50),5)|1;}else if(g<-.9f)v.c=v.c*.55f;if(g>1.2f)v.c=v.c*1.5f;return v;},tb,.24f);return M; }
static Mesh buildNeckSeg(const std::vector<int>&mt,int k){ Mesh M;std::vector<int> tb={mt[MT_WET]};float w0=6.2f-k*.35f; voxelize(M,V3(-11,-5,-12),V3(11,NSEG+5,10),1.f,[&](V3 q)->Vox{Vox v;float Y=q.y;float over=std::max(-Y,Y-NSEG);if(over>4.4f)return v;float sh=over>0?std::sqrt(1-over*over/24):1;float ax=std::fabs(q.x);float w=w0*sh,d=(w0-.6f)*sh;float g=0;float a=std::atan2(q.x,q.z);float as=std::fabs(a); // tendons (sternocleidomastoid) and throat rings
      if(std::fabs(as-.75f-(k*11+Y)*.012f)<.20f)g=1.7f;else if(as<.35f)g=.6f+(std::fmod(Y+22,3.7f)<1.8f?.8f:-.3f);else if(std::fabs(as-1.9f)<.25f)g=1.0f;else g=-.5f;
      float vy=std::fmod(Y+55,NSEG*1.f)-5.5f;if(q.z<0&&ax<2.6f&&std::fabs(vy)<2.6f&&q.z>-d-4.2f+ax*.6f&&over<1){hide(v,q,3,.1f);v.c=HIDE*2.2f;v.g=hash3(k,(int)(q.x>0),9)|1;v.r=0;return v;}
      if(length(V3(q.x/(w+g),0,q.z/(d+g)))>1)return v;hide(v,q,11+k);if(g>.9f)v.c=v.c*1.6f;return v;},tb,.24f);return M; }
// ================= LIMBS (upper joint at origin, runs to -Y) =================
static Mesh buildBoneLimb(const std::vector<int>&mt,float L,float a0,float am,float a1,float k0,float k1,uint32_t sd,int s,bool two){ Mesh M;std::vector<int> tb={mt[MT_WET]};float B=std::max(k0,k1)+3; // radii: a0 near top, am mid, a1 near bottom; k0,k1 joint knob half sizes
  voxelize(M,V3(-B,-L-k1-1,-B),V3(B,k0+1,B),1.f,[&](V3 q)->Vox{Vox v;float y=-q.y;float t=clampf(y/L,0,1);float r=t<.4f?lerp(a0,am,smooth(0,.4f,t)):lerp(am,a1,smooth(.4f,.95f,t));float ax=std::fabs(q.x),az=std::fabs(q.z);
      auto knob=[&](float cy,float k){float dy=std::fabs(y-cy);return ax<k&&az<k&&dy<k&&(ax+az<k*1.62f)&&(ax+dy<k*1.62f)&&(az+dy<k*1.62f);};
      bool kn=knob(0,k0)||knob(L,k1);float g=0;float an=std::atan2(q.x*s,q.z)+t*1.1f;if(std::cos(an*3)>.72f)g=.9f;else if(std::cos(an*3)<-.5f)g=-.5f;if(two&&az<1.1f&&t>.25f)g-=1.5f; // twisted tendons, radius/ulna groove
      bool sh=y>-1&&y<L+1&&ax<r+g&&az<r+g&&ax+az<(r+g)*1.55f;if(!kn&&!sh)return v;hide(v,q,sd);if(kn){v.c=v.c*1.7f;v.r*=.7f;}else if(g>.5f)v.c=v.c*1.55f;else if(g<-.4f)v.c=v.c*.6f;return v;},tb,.24f);return M; }
// hand frame: fingers along -Y, back of hand +Z, width along X; thumb at -X*s for the left (s=+1)
static Mesh buildPalm(const std::vector<int>&mt,int s){ Mesh M;std::vector<int> tb={mt[MT_WET],mt[MT_BONE]};voxelize(M,V3(-9,-9,-6),V3(9,9,7),.5f,[&](V3 q)->Vox{Vox v;float y=q.y;float w=lerp(6.8f,3.6f,smooth(-2,7,y));float d=lerp(2.4f,3.0f,smooth(-4,6,y));if(y>8||y<-7)return v;float ax=std::fabs(q.x);float g=0;if(q.z>0){float k=std::fmod(q.x+20.f,3.5f)-1.75f;if(std::fabs(k)<.55f)g=1.0f;if(y<-4.8f&&std::fabs(k)<1.3f)g=1.7f;}else{ if(std::fabs(y-(-1+q.x*.2f))<.4f||std::fabs(y-(-4-q.x*.12f))<.4f)g=-.7f; if(q.x*-s>1.5f&&y<4)g=.8f;}
      if(ax>w||q.z>d+g||q.z<-d-(q.z<0?g:0)||(ax>w-1&&std::fabs(q.z)>d-1))return v;hide(v,q*.8f,21+s,.15f);v.c=v.c*(g>.8f?1.8f:g<-.5f?.5f:1.1f);if(y<-4.8f&&q.z>0&&g>1.5f)v.c=lerp(v.c,BONE,.22f);return v;},tb,.24f);return M; }
static const float PHL[3]={14,12,11.5f}; // finger phalanx lengths, thumb scaled
static Mesh buildPhal(const std::vector<int>&mt,int k,bool thumb){ Mesh M;std::vector<int> tb={mt[MT_WET],mt[MT_BONE]};float L=PHL[k]*(thumb?.80f:1.f);float w=(k==0?1.75f:k==1?1.55f:1.4f)*(thumb?1.15f:1.f),kn=w+.65f-(k==2?.1f:0);
  voxelize(M,V3(-3.5f,-L-3,-3.5f),V3(3.5f,3.5f,3.5f),.5f,[&](V3 q)->Vox{Vox v;float y=-q.y;float ax=std::fabs(q.x),az=std::fabs(q.z);float t=clampf(y/L,0,1);bool knb=ax<kn&&az<kn&&std::fabs(y)<kn&&ax+std::fabs(y)<kn*1.6f&&az+std::fabs(y)<kn*1.6f&&ax+az<kn*1.7f;
      float ww=w*(1-.10f*std::sin(t*PI));float wz=ww;float zc=0;if(k==2){float tt=smooth(.35f,1,t);ww=lerp(w,.78f,tt);wz=lerp(w,.70f,tt);zc=-.55f*tt*tt;}
      bool sh=y>-.5f&&y<L&&ax<ww&&std::fabs(q.z-zc)<wz&&ax+std::fabs(q.z-zc)<(ww+wz)*.86f;if(!knb&&!sh)return v;hide(v,q*.8f,31+k,.14f);
      float pale=k==2?smooth(-.05f,.38f,t+.12f*hs(ifl(q.x*2),ifl(q.z*2),k)):k==1?.16f*smooth(.5f,1,t):0;if(knb&&k<2)pale=std::max(pale,k==0?.05f:.12f); // charcoal hide thins to exposed bone at the tip
      if(pale>.55f){v.m=2;v.g=hash3(ifl(q.x*1+30),ifl((y+1.3f*hsh(ifl(q.x+30),3))/4),ifl(q.z*1+30))|1;v.r=.10f*hs(v.g&1023);v.gr=.07f;v.c=BONE*(.85f+.25f*h01(hashu(v.g)))*lerp(1.12f,.62f,smooth(.82f,1.f,t));}else v.c=lerp(v.c,BONE*.45f,pale*1.1f);return v;},tb,.24f);return M; }
static Mesh buildFoot(const std::vector<int>&mt,int s){ Mesh M;std::vector<int> tb={mt[MT_WET],mt[MT_BONE]};voxelize(M,V3(-9,-ANK,-10),V3(9,7,24),1.f,[&](V3 q)->Vox{Vox v;float x=q.x*s,ax=std::fabs(x);float z=q.z,y=q.y;bool heel=z<2&&z>-7&&ax<4&&y<5-(z<-3?2:0);float top=lerp(4.5f,-.5f,smooth(-1,12,z));float w=lerp(3.8f,6.6f,smooth(0,11,z));bool mid=z>=-2&&z<12&&ax<w&&y<top;int t=ifl((x+7.2f)/4.8f);float c=-7.2f+(t+.5f)*4.8f;float len=22.5f-1.7f*t;float dx=std::fabs(x-c);float a=(z-10)/(len-10);float tt=1.2f+(std::fabs(a-.35f)<.16f?1.4f:0)-2.6f*smooth(.6f,1,a);bool toe=z>=10&&z<len&&t>=0&&t<3&&dx<1.9f-(a>.75f?.8f:0)&&y<tt;
      if(!heel&&!mid&&!toe)return v;hide(v,q,41);if(mid&&std::fabs(std::fmod(x+20,3.2f)-1.6f)<.6f&&y>top-1.2f)v.c=v.c*1.9f;if(toe&&a>.55f){v.m=2;v.g=60+t;v.c=BONE*.8f;v.r=.05f;}return v;},tb,.24f);return M; }

// ================= HEAD =================
static float maskEdge(float a,uint32_t s){ // how far the porcelain reaches back along sides/top (z limit)
  return 6.f-7.f*noise3(V3(a*.17f,3.3f,(float)s),7)-3.5f*(hsh(ifl(a/3+70),(int)s,5)>.55f?1:0)+2.f*hs(ifl(a/2+90),(int)s,9);}
static bool isMask(V3 q){ float ax=std::fabs(q.x);if(q.z>R-7)return true; if(ax>=q.y-0.f&&ax>-q.y)return q.z>maskEdge(q.y,q.x>0?1:2); if(q.y>0)return q.z>maskEdge(q.x,3)+3; return q.z>maskEdge(q.x,4)+9; }
static float dent(float x,float y){ float ax=std::fabs(x); auto b=[](float t){t=clampf(t,0,1);t=1-t*t;return t*t;}; float d=-6.2f*b(length(V3((ax-11.8f)/9.4f,(y-8.2f)/7.6f,0))); // where eyes should be
  d+=1.5f*b(length(V3((ax-11)/13,(y-15.5f)/5,0)))+1.1f*b(length(V3((ax-15.5f)/8,(y+3.5f)/6,0))); d+=.9f*b(std::fabs(x)/5)*b(std::fabs(y-3)/13); return d; } // brow, cheekbone, a hint of where a nose never grew
static V3 headWarp(V3 q){ float f=smooth(R-9,R-1,q.z);float ff=std::max(0.f,1-std::pow(std::fabs(q.x)/R,6.f));if(f>0)q.z+=f*ff*dent(q.x,q.y);
  float ax=std::fabs(q.x);float side=smooth(R-9,R-1,ax)*smooth(R+4,R-12,q.z);q.x-=(q.x>0?1:-1)*side*(1.6f*std::pow(std::sin(clampf((q.y+4)/26,0,1)*PI),2.f)); // temples sink a little
  return q; }
static void porcVox0(Vox&v,V3 q);
static void porcVox(Vox&v,V3 q){ porcVox0(v,q);v.c.z=0; } // z of the baked colour carries the grin stretch, see fPorc
static void porcVox0(Vox&v,V3 q){ v.m=2;uint32_t g=hash3(ifl(q.x/4+50),ifl(q.y/4+50),ifl(q.z/4+50),77);v.g=g|1;v.r=.035f*(h01(hashu(g))*2-1);v.gr=.022f;v.c=PORC*(.96f+.07f*h01(hashu(g+3)));
  float cd=crackDist(q);if(cd<.50f){v.g=0;v.r=-.44f;v.gr=.10f;v.c=PORC*V3(.16f,.12f,.095f);}
  float dk=1;{float ax=std::fabs(q.x);float d=length(V3((ax-11.8f)/7.5f,(q.y-7.8f)/5.9f,0));if(q.z>R-6)dk*=lerp(.36f,1.f,smooth(.10f,1.20f,d));} v.c=v.c*V3(dk,dk*lerp(.93f,1.f,dk),dk*lerp(.88f,1.f,dk)); }
static bool cube(V3 q,float r=R){V3 a=vabs(q);if(maxc(a)>r)return false;int e=(a.x>r-1)+(a.y>r-1)+(a.z>r-1);if(e>=2)return false;e=(a.x>r-2)+(a.y>r-2)+(a.z>r-2);return e<3;}
static bool shard(V3 q){ // broken-out piece at the temple
  float d=std::fabs(q.x-15.5f)*.8f+std::fabs(q.y-18.5f)+(R-q.z)*.0f;return q.z>R-3&&d<3.6f+1.2f*hs(ifl(q.x+40),ifl(q.y+40),6); }
static constexpr float BU=14,BL=11.5f; // heights of the moving lip bands
static float per(V3 q){float ax=std::fabs(q.x);return (q.z>ax-0.001f||q.z>R-5)?ax:R+(R-q.z);} // distance along the mouth from the centre of the face
static float dentalR(){return 5.f;}
struct Tooth{V3 c;V3 out;float w,h,d;int row;};
// teeth: arcs following the cube. inset = distance behind the face surface
static void teethRow(Mesh&M,const std::vector<int>&tb,bool upper,float inset,float hgt,float wF,float zEnd,uint32_t sd,float base){ // blocky human teeth on an arc that follows the cube. base = y of the gum end
  bool d3=hgt>9.5f;float zf=R-inset,xs=R-inset-(upper?1.6f:2.6f); int n0=std::max(2,(int)std::lround((xs+.6f)/wF)); auto one=[&](V3 c,float ang,float w,float h,int k,float d){ Mesh T;float tilt=.045f*hs(k,sd,1),tw=.09f*hs(k,sd,2);float hh=h*(1+.07f*hs(k,sd,3));V3 stain=lerp(V3(.80f,.70f,.54f),V3(1.04f,1.02f,.98f),hsh(k,sd,4));
      float W2=std::floor(w)*.5f; // half width in p on the .5 grid
      voxelize(T,V3(-W2,-1,-d*.5f),V3(W2,std::ceil(hh*2)*.5f,d*.5f),.5f,[&](V3 q)->Vox{Vox v;float ax=std::fabs(q.x),az=std::fabs(q.z);float top=std::ceil(hh*2)*.5f;int e=(ax>W2-.5f)+(q.y>top-.5f)+(az>d*.5f-.5f);if(e>=2)return v;if(ax>W2-1.f&&q.y>top-.5f)return v;float t=clampf(q.y/top,0,1);v.m=3;v.g=1;v.c=TOOTH*stain*lerp(V3(.42f,.27f,.18f),V3(1),smooth(.22f,.62f,t))*lerp(1.f,.86f,smooth(.90f,1,t));return v;},tb,.42f,[&](V3 q){float t=clampf(q.y/hh,0,1);float kx=lerp(.80f,.985f,smooth(0,.55f,t))*(1-(k%40>n0&&d3?.26f:.05f)*smooth(.62f,1,t))*w*.5f/W2;q.x*=kx;float x=q.x/(w*.5f);q.z=q.z*lerp(1.05f,.50f,t*t)+.75f*(1-x*x)*std::sin(PI*clampf(.15f+t*.8f,0,1))*(q.z>0?1:-.6f);return q;});
      if(d>3)voxelize(T,V3(-std::ceil(w*.5f),-.5f,-d*.5f-.5f),V3(std::ceil(w*.5f),hh*.5f,d*.5f+.5f),.5f,[&](V3 q)->Vox{Vox v;float ax=std::fabs(q.x)/(w*.5f);if(ax>1.02f)return v;float gum=hh*(.20f+.26f*ax*ax*ax);if(q.y>gum)return v;v.m=4;v.c=GUM*(1.0f+.6f*hsh(ifl(q.x*2+20),ifl(q.y*2+9),k));v.g=2;return v;},tb,.42f,[&](V3 q){float x=q.x/(w*.5f);float t=clampf(q.y/(hh*.4f),0,1);q.z*=1.02f-.12f*t;q.z+=.5f*(1-x*x)*(q.z>0?1:-1);return q;}); // scalloped gum
      append(M,T,translate(c*PX)*rotY(ang)*rotZ(tilt+(upper?PI:0))*rotY(tw)*rotX(upper?.03f:-.03f)); };
  int n=std::max(2,(int)std::lround((xs+.6f)/wF));float w=(xs+.6f)/n;for(int k=0;k<n;k++){float x=(k+.5f)*w;float h=hgt*(k==2?1.10f:k==1?.94f:1.f);one(V3(x,base,zf),0,w,h,k,3.6f);one(V3(-x,base,zf),0,w,h,k+40,3.6f);}
  int k=n;for(float z=zf-w*.55f;z>zEnd;z-=w*1.12f){k++;static const float lv[4]={1.0f,1.20f,.92f,1.10f};float h=hgt*.94f*(d3?lv[k&3]:1.f);one(V3(xs,base,z),PI/2,w*1.12f,h,k,3.8f);one(V3(-xs,base,z),-PI/2,w*1.12f,h,k+40,3.8f);} }
static std::vector<int> headTab(const std::vector<int>&mt){return {mt[MT_WET],mt[MT_PORC],mt[MT_TEETH],mt[MT_FLESH]};}
static bool cavity(V3 q,float in_){float ax=std::fabs(q.x);return ax<R-in_&&q.z<R-in_&&q.z>-17;}
static Mesh buildCran(const std::vector<int>&mt){ Mesh M;auto tb=headTab(mt); // everything above the mouth line except the lip band
  voxelize(M,V3(-28,MY,-28),V3(28,30,28),1.f,[&](V3 q)->Vox{Vox v;bool mask=isMask(q);float r=mask?R:R-1.4f+.9f*(noise3(q*.22f,5)>.5f?1:0);if(!cube(q,r)){return v;}if(mask&&shard(q)&&q.z>R-2.2f)return v;
      bool shell=q.z>R-4||(std::fabs(q.x)>R-4&&q.z>HZ+3);if(q.y<MY+BU&&shell){if(q.y>MY+BU-1){if(mask)porcVox(v,q);else hide(v,q,51,.15f);v.m=GHOST;}return v;} // room for the lip band
      float dome=4.5f+3.5f*std::cos(clampf(q.x/22,-1,1)*PI/2)-(std::fmod(q.z+40,5.f)<2.2f?1.3f:0);if(q.y<dome&&cavity(q,8))return v; if(cavity(q,8.01f-1.5f)&&q.y<dome+3){v.m=4;v.c=lerp(GUM,THROAT,smooth(6,-14,q.z))*(std::fmod(q.z+40,5.f)<2.2f?1.35f:.8f);v.g=0;v.r=.2f*hs(ifl(q.x+50),ifl(q.y+50),ifl(q.z+50));return v;}
      if(q.y<MY+BU&&q.z>-19){v.m=4;v.c=GUM*(.8f+.4f*hsh(ifl(q.x+50),ifl(q.z+50)));v.g=0;v.r=.18f*hs(ifl(q.x+50),ifl(q.y+50),ifl(q.z+50));if(shell)return Vox();if(q.z>R-10||std::fabs(q.x)>R-10)return Vox();return v;}
      if(mask){porcVox(v,q);if(shard(V3(q.x,q.y,R-1)))v={1,HIDE*.4f,0.f,0,.1f};}else hide(v,q,51,.15f);return v;},tb,.2f,headWarp);
  auto post=[&](Mesh&M,float y0,float y1){for(int sx=-1;sx<=1;sx+=2)voxelize(M,V3(sx>0?R-8:-R+4.6f,y0,R-8),V3(sx>0?R-4.6f:-R+8,y1,R-4.6f),.85f,[&](V3 q)->Vox{Vox v;v.m=4;v.c=THROAT*(.8f+.6f*hsh(ifl(q.x*2+90),ifl(q.y),ifl(q.z*2)));v.r=.2f*hs(ifl(q.x*2+90),ifl(q.y),ifl(q.z*2));return v;},tb,.3f);};post(M,MY-.2f,MY+11);
  return M; }
static Mesh buildMand(const std::vector<int>&mt){ Mesh M;auto tb=headTab(mt);
  voxelize(M,V3(-28,-30,-29),V3(28,MY+4,28),1.f,[&](V3 q)->Vox{Vox v;bool mask=isMask(q);float r=mask?R:R-1.4f+.9f*(noise3(q*.22f,5)>.5f?1:0);bool back=q.z<HZ+2;if(q.y>MY)return v;if(!cube(q,r))return v;
      bool shell=q.z>R-4||(std::fabs(q.x)>R-4&&q.z>HZ+3);if(q.y>MY-BL&&shell){if(q.y<MY-BL+1){if(mask)porcVox(v,q);else hide(v,q,52,.15f);v.m=GHOST;}return v;}
      float th=length(V3(q.x*.85f,0,q.z+6));float floor_=-19.5f+1.2f*(std::fmod(length(V3(q.x,0,q.z+6))+40,4.f)<2?1:0)-smooth(13,9,th)*9;
      if(q.y>floor_&&cavity(q,8)&&!back)return v;if(cavity(q,6.5f)&&q.y>floor_-3){v.m=4;v.c=lerp(GUM,THROAT*.18f,smooth(17,9,th))*(.8f+.4f*hsh(ifl(q.x+50),ifl(q.z+50)));v.r=.2f*hs(ifl(q.x+50),ifl(q.y+50),ifl(q.z+50));return v;}
      if(q.y>MY-BL&&!back){if(q.y>MY-9.0f&&(q.z>R-10||std::fabs(q.x)>R-10))return v;v.m=4;v.c=GUM*(.8f+.4f*hsh(ifl(q.x+50),ifl(q.z+50)));v.r=.18f*hs(ifl(q.x+50),ifl(q.y+50),ifl(q.z+50));return v;}
      if(mask)porcVox(v,q);else hide(v,q,52,.15f);return v;},tb,.2f,headWarp);
  for(int sx=-1;sx<=1;sx+=2)voxelize(M,V3(sx>0?R-8.2f:-R+4.8f,MY-10,R-8.2f),V3(sx>0?R-4.8f:-R+8.2f,MY-.3f,R-4.8f),.85f,[&](V3 q)->Vox{Vox v;v.m=4;v.c=THROAT*(.8f+.6f*hsh(ifl(q.x*2+90),ifl(q.y+90),ifl(q.z*2)));v.r=.2f*hs(ifl(q.x*2+90),ifl(q.y+90),ifl(q.z*2));return v;},tb,.3f);
  return M; }
static Mesh buildTeeth(const std::vector<int>&mt,bool upper){ Mesh M;auto tb=headTab(mt);if(upper){
  teethRow(M,tb,true,7.6f,11.8f,4.6f,-16,7,MY+11.4f); teethRow(M,tb,true,13.6f,8.5f,4.0f,-12,8,MY+9.5f); teethRow(M,tb,true,18.f,6.5f,3.4f,-8,9,MY+9.5f);
  }else{
  teethRow(M,tb,false,8.0f,10.0f,4.2f,-16,17,MY-10.3f); teethRow(M,tb,false,14.0f,6.8f,3.8f,-12,18,MY-9.0f); teethRow(M,tb,false,18.5f,5.0f,3.4f,-8,19,MY-9.0f);
  }return M; }
static void lipCurve(float s,float g,float&u,float&l){ // vertical displacement (p) of the upper and lower lip edge at distance s from the centre
  float se=lerp(24,60,smooth(0,.85f,g)),a=s/se;float yc=8.6f*g;auto U=[&](float a){return g*lerp(4.6f,9.8f,smooth(.05f,.62f,a))-g*1.2f*smooth(.7f,1,a);};
  if(a<1){u=U(a);l=lerp(-5.4f*g*(1-.25f*a),yc,std::pow(a,2.6f));l=std::min(l,u);}else{float d=smooth(lerp(60,72,g),se,s);u=l=yc*d;}
  float line=.36f*smooth(74,50,s)+.06f;u+=line;l-=line; }
static Mesh buildBand0(const std::vector<int>&mt,bool upper,float g,bool flat){ Mesh M;auto tb=headTab(mt);float H=upper?BU:BL;float y0=upper?MY:MY-BL;
  voxelize(M,V3(-27,y0-(upper?0:1),HZ+3),V3(27,y0+H+(upper?1:0),27),1.f,[&](V3 q)->Vox{Vox v;if(q.y>y0+H||q.y<y0){if(cube(q,isMask(q)?R:R-1.4f+.9f*(noise3(q*.22f,5)>.5f?1:0))){if(isMask(q))porcVox(v,q);else hide(v,q,upper?51:52,.15f);}v.m=GHOST;return v;}bool mask=isMask(q);float r=mask?R:R-1.4f+.9f*(noise3(V3(q.x,q.y,q.z)*.22f,5)>.5f?1:0);if(!cube(q,r))return v;bool shell=q.z>R-4||(std::fabs(q.x)>R-4&&q.z>HZ+3);if(!shell){v.m=GHOST;return v;}
      float d=upper?q.y-MY:MY-q.y;if(mask){porcVox(v,q);float hd=hsh(ifl(q.x+70),ifl(q.z+70),3);float dl=upper?1.3f+1.6f*hd:1.4f+9.5f*hd*hd*hd*hd;float gr=smooth(dl,dl*.35f,d);v.c=v.c*lerp(V3(1),V3(.27f,.205f,.165f),gr*.88f);if(d<1){v.r=-.06f;v.c=v.c*.62f;}v.c.z=0;}else{hide(v,q,upper?51:52,.15f);if(d<1.2f)v.c=lerp(v.c,GUM*.8f,.6f);}return v;},tb,.24f,[&](V3 q){if(flat)return q;
      float s=per(q),u,l;lipCurve(s,g,u,l);float t=upper?clampf(1-(q.y-MY)/BU,0,1):clampf(1-(MY-q.y)/BL,0,1);float disp=upper?u:l;V3 o=headWarp(q);float bun=std::fabs(disp)*.15f*std::sin(PI*clampf(t*.92f,0,1))*(t>0&&t<1?1:0);float e=std::pow(t,1.35f);o.y+=disp*e;float ax=std::fabs(q.x); // flesh-like bunching of the porcelain
      if(q.z>R-5)o.z+=bun+0;if(ax>R-5)o.x+=(q.x>0?1:-1)*(bun*.9f+0);return o;});
  return M; }
static Mesh buildBand(const std::vector<int>&mt,bool upper,float g,const Mesh&base){ Mesh M=buildBand0(mt,upper,g,false);std::vector<uint8_t> pv(M.P.size(),0);for(size_t i=0;i<M.M.size();i++)if(M.M[i]==mt[MT_PORC])for(int k=0;k<3;k++)pv[M.I[i*3+k]]=1;for(size_t i=0;i<M.P.size();i++)if(pv[i])M.C[i].z=(M.P[i].y-base.P[i].y)*64.f;return M; }
static Mesh buildTongue(const std::vector<int>&mt){ Mesh M;std::vector<int> tb={mt[MT_FLESH]};voxelize(M,V3(-9,-5,0),V3(9,6,34),1.f,[&](V3 q)->Vox{Vox v;float t=q.z/30;if(t>1)return v;float w=lerp(8.4f,5.6f,t)*std::sqrt(std::max(0.f,1-std::pow(std::max(0.f,(t-.72f)/.28f),2.f)*.75f));float h=lerp(3.6f,2.0f,t);float g=std::fabs(q.x)<1?-1.1f:(std::fmod(q.z,3.f)<1?-.35f:0);if(std::fabs(q.x)>w||std::fabs(q.y)>h+(q.y>0?g:0))return v;if(std::fabs(q.x)>w-1&&std::fabs(q.y)>h-1)return v;v.m=1;v.c=V3(.15f,.040f,.042f)*(.8f+.4f*hsh(ifl(q.x+30),ifl(q.z)));v.r=.25f*hs(ifl(q.x+30),ifl(q.y+30),ifl(q.z));return v;},tb,.3f,[](V3 q){float t=q.z/30;q.y+=4*std::sin(t*PI)-2.0f*t;return q;});return M; }
static Mesh buildFan(const std::vector<int>&mt,int k){ Mesh M;std::vector<int> tb={mt[MT_FLESH],mt[MT_WET]};float w=R-3.2f-k*.7f;voxelize(M,V3(-26,-5,-3),V3(26,5,26),1.f,[&](V3 q)->Vox{Vox v;float ax=std::fabs(q.x);float L=lerp(6,20-2.f*k,smooth(w-9,w,ax));if(ax>w)return v;if(q.z>L-2.f*hsh(ifl(q.x+40),k)||std::fabs(q.y)>3.2f-q.z*.07f)return v;if(q.z<0&&q.z*q.z+q.y*q.y>8)return v;v.m=ax>w-1.6f?2:1;v.c=v.m==2?HIDE*1.2f:lerp(GUM,THROAT,.75f)*(.7f+.6f*hsh(ifl(q.x/2+40),k,3));v.g=v.m==1?(hash3(ifl(q.x/2+40),k,5)|1):0;v.r=.25f*hs(ifl(q.x/2+40),k,6);return v;},tb,.3f);return M; }

static Mesh buildString(const std::vector<int>&mt){ Mesh M;std::vector<int> tb={mt[MT_FLESH]};voxelize(M,V3(-1,-32,-1),V3(1,32,1),.5f,[&](V3 q)->Vox{Vox v;if(std::fabs(q.x)>.5f||std::fabs(q.z)>.5f)return v;v.m=1;v.g=1;v.c=V3(.50f,.46f,.42f);return v;},tb,.45f,[](V3 q){float t=std::fabs(q.y)/32;float k=.28f+.9f*std::pow(t,5.f);q.x*=k;q.z*=k;return q;});return M; } // 64 p long, thick at both ends
// ================= assembly =================
Monster addMonster(Scene&S){ auto mt=addCharMats(S);Monster m;std::vector<Mesh> ms(MP_COUNT);
  ms[MP_PELVIS]=buildTorso(mt,-10,7,0,3);ms[MP_S1]=buildTorso(mt,7,20,6,6);ms[MP_S2]=buildTorso(mt,20,37,6+SEG-3,6);ms[MP_S3]=buildTorso(mt,33,52,6+2*SEG-3,6);ms[MP_S4]=buildTorso(mt,50,74,6+3*SEG-3,7);
  for(int k=0;k<3;k++){ms[MP_N1+k]=buildNeckSeg(mt,k);ms[MP_FAN0+k]=buildFan(mt,k);} ms[MP_CRAN]=buildCran(mt);ms[MP_MAND]=buildMand(mt);ms[MP_TONGUE]=buildTongue(mt);ms[MP_TEU]=buildTeeth(mt,true);ms[MP_TEL]=buildTeeth(mt,false);
  for(int e=0;e<2;e++){int s=e?-1:1;ms[MP_CLAVL+e]=buildBoneLimb(mt,14,3.6f,4.2f,4,4.5f,6.4f,61+e,s,false);ms[MP_UARML+e]=buildBoneLimb(mt,UA,4.6f,4.4f,3.3f,6.0f,5.3f,63+e,s,false);ms[MP_FARML+e]=buildBoneLimb(mt,FA,4.0f,4.3f,2.7f,4.9f,3.7f,65+e,s,true);ms[MP_PALML+e]=buildPalm(mt,s);
    ms[MP_THIGHL+e]=buildBoneLimb(mt,THIGH,5.6f,5.4f,3.8f,7.0f,6.0f,67+e,s,false);ms[MP_SHINL+e]=buildBoneLimb(mt,SHIN,4.6f,4.8f,3.0f,5.4f,4.4f,69+e,s,true);ms[MP_FOOTL+e]=buildFoot(mt,s);}
  int ph[2][3];for(int th=0;th<2;th++)for(int k=0;k<3;k++){Mesh p=buildPhal(mt,k,th);ph[th][k]=S.addMesh(std::move(p));}
  int strId=S.addMesh(buildString(mt));
  Mesh base[2]={buildBand0(mt,true,0,true),buildBand0(mt,false,0,true)};
  #pragma omp parallel for schedule(dynamic,1)
  for(int i=0;i<2*GL;i++){bool up=i<GL;int k=up?i:i-GL;ms[(up?MP_GRU:MP_GRL)+k]=buildBand(mt,up,k/float(GL-1),base[up?0:1]);}
  size_t tot=0,grin=0;for(int i=0;i<MP_COUNT;i++){int id;if(i>=MP_ST0&&i<MP_TEU)id=strId;else if(i>=MP_F0&&i<MP_FEND){int j=i-MP_F0;id=ph[(j/3)%5==4][j%3];}else{size_t n=ms[i].I.size()/3;tot+=n;if(i>=MP_GRU)grin+=n;if(getenv("CHARDBG")&&i<=MP_GRU)printf("mpart %d tris %zu\n",i,n);id=S.addMesh(std::move(ms[i]));}int in_=S.add(id,Xf(),7000+i);if(i>=MP_GRU)S.inst[in_].visible=false;m.parts.push_back(in_);}
  if(getenv("CHARDBG"))printf("monster %zu tris (%zu in %d grin levels)\n",tot,grin,2*GL); return m; }

static float jerk(float t,int k,float rate=7.f){float a=0;for(int j=0;j<2;j++){float x=t*rate*(1+.37f*j)+k*3.71f+j*1.3f;int i=ifl(x);float f=x-i;if(hsh(i,k,j,91)<.34f)a+=hs(i,k,j,92)*smooth(0,.12f,f)*std::exp(-3.2f*f);}return a;}
struct MRig{ Xf x[MP_GRU]; Xf head,palm[2],chest,neck,pel,sh[2],tip[2],pin[2]; };
static void ik(V3 a,V3 target,V3 pole,float l1,float l2,V3&mid,V3&end){V3 d=target-a;float D=length(d);float mx=(l1+l2)*.9985f;V3 n=D>1e-5f?d/D:V3(0,-1,0);float L=clampf(D,std::fabs(l1-l2)+.02f,mx);end=a+n*L;V3 p=pole-n*dot(pole,n);if(length(p)<1e-4f){p=cross(n,V3(1,0,0));if(length(p)<1e-3f)p=cross(n,V3(0,0,1));}p=normalize(p);float x=(l1*l1-l2*l2+L*L)/(2*L);float h=std::sqrt(std::max(0.f,l1*l1-x*x));mid=a+n*x+p*h;}
static MRig solve(const MonsterPose&q,float t){ MRig r;auto T=[](float x,float y,float z){return tp(x,y,z);};float tw=q.twitch;auto J=[&](int k,float a){return tw>0?tw*a*jerk(t,k):0.f;};
  Xf R0=q.root;float idle=q.breath; Xf pel=R0*T(J(1,1.5f),PELH*q.height+4*0,0)*eul(q.pelvis);r.pel=pel;r.x[MP_PELVIS]=pel;
  static const float w[4]={.20f,.24f,.28f,.28f};Xf f=pel*T(0,6,0);for(int i=0;i<4;i++){V3 e=q.spine*w[i]+V3(J(2+i,.05f),J(6+i,.06f),J(10+i,.05f));f=f*eul(e);r.x[MP_S1+i]=f;if(i<3)f=f*T(0,i==0?SEG-3:SEG,0);}
  Xf s4=f;r.x[MP_S4]=s4*scale(V3(1+.02f*idle,1+.01f*idle,1+.09f*idle));r.x[MP_S3]=r.x[MP_S3]*scale(V3(1+.02f*idle,1,1+.07f*idle));r.chest=s4*T(0,10,10); // sternum
  Xf n=s4*T(0,16.5f,-1.5f);r.neck=n;V3 ne=q.neck+V3(J(14,.10f),J(15,.12f),J(16,.10f));for(int i=0;i<3;i++){n=n*eul(ne*(1/3.f));r.x[MP_N1+i]=n;n=n*T(0,NSEG,0);}
  Xf hj=n*eul(q.head+V3(J(17,.12f),J(18,.16f),J(19,.18f)));Xf h=hj*T(0,17,15);r.head=h; // neck enters low at the back of the cube
  float j=clampf(q.jaw,0,1);float up=-1.22f*j,dn=.26f*j;Xf hz=h*T(0,MY,HZ);Xf cr=hz*rotX(up)*T(0,-MY,-HZ),md=hz*rotX(dn)*T(0,-MY,-HZ);r.x[MP_CRAN]=cr;r.x[MP_MAND]=md;float ex=smooth(.12f,.95f,j);Xf tu=cr*T(0,-5.5f*ex,.0f),tl=md*T(0,3.5f*ex,0);r.x[MP_TEU]=tu;r.x[MP_TEL]=tl; /* teeth slide out of the gums as it opens */for(int k=0;k<3;k++)r.x[MP_FAN0+k]=hz*rotX(lerp(up,dn,(k+1)/4.f));
  { static const V3 su[6]={{-15,-10,19},{-5.5f,-10,19.6f},{9.5f,-10,19.4f},{17.8f,-10,8},{-17.8f,-10,2},{2.5f,-9,13}};static const V3 sl[6]={{-13.5f,-9,18.6f},{-6.5f,-9,19},{11,-9,18.8f},{17,-9,6},{-17,-9,3.5f},{4,-10,12.6f}}; // saliva
    for(int k=0;k<6;k++){V3 a=tu.p(su[k]*PX),b=tl.p(sl[k]*PX);float L=length(a-b)+1e-4f;float th=clampf(.62f/(L*2.2f+.25f),.25f,1.1f)*(.7f+.12f*(k%4));Xf x=frameYZ(a-b,h.Z,(a+b)*.5f);x.X=x.X*th;x.Z=x.Z*th;x.Y=x.Y*L;r.x[MP_ST0+k]=x;} }
  float to=clampf(q.tongue,0,1);r.x[MP_TONGUE]=md*T(0,-18.5f+4.5f*j+5*to,-15+17*to)*rotX(-.10f-.16f*j+.22f*to+.03f*std::sin(t*2.3f)*j)*rotY(.08f*j*std::sin(t*1.7f)); 
  for(int e=0;e<2;e++){ float s=e?-1:1;V3 tg=e?q.handR:q.handL,dir=normalize(e?q.handRdir:q.handLdir),upv=e?q.handRup:q.handLup;Xf hand=frameYZ(-dir,upv,V3(0));V3 wt=tg+hand.Y*(PALM*PX); // hand frame: -Y fingers, +Z back of the hand
    V3 cb=s4.p(V3(5.5f*s,SHY+1.5f,1.5f)*PX),s0=s4.p(V3(SHX*s,SHY+J(20+e,2.f),0)*PX);V3 td=wt-s0;float tl=length(td);V3 so=s0+(tl>1e-4f?td/tl:V3(0))*(5.5f*PX*smooth(.6f,1.6f,tl)); // clavicle reaches after the hand
    V3 cd=normalize(so-cb);so=cb+cd*std::max(length(so-cb),13*PX);r.x[MP_CLAVL+e]=frameYZ(-cd,s4.Z,cb);r.sh[e]=translate(so);
    V3 mid,end;ik(so,wt,R0.v(e?q.elbowR:q.elbowL),UA*PX,FA*PX,mid,end);V3 fz=R0.v(V3(0,0,1));V3 pl=normalize(cross(normalize(mid-so),normalize(end-mid)+V3(1e-4f,0,0)));V3 ua=normalize(so-mid),fa=normalize(mid-end);r.x[MP_UARML+e]=frameYZ(ua,cross(pl,ua)*-1.f+fz*.001f,so);r.x[MP_FARML+e]=frameYZ(fa,(cross(pl,fa)*-1.f)*.5f+hand.Z*.6f,mid);
    hand.T=end-hand.Y*(PALM*PX);r.x[MP_PALML+e]=hand;r.palm[e]=hand;
    float cu=e?q.curlR:q.curlL,pt=e?q.pointR:q.pointL,pi=e?q.pinchR:q.pinchL;float spl=.13f*smooth(.45f,.05f,cu);
    for(int d=0;d<5;d++){ bool th=d==4;Xf b;float c=clampf(cu+J(30+e*5+d,.35f)+.05f*(d-1.5f)*(1-cu),-.2f,1.1f);float a0,a1,a2,sp=0; // d 0 index .. 3 little, 4 thumb. index is on the thumb side
      if(!th){ float x=-s*(5.1f-d*3.4f);if(d==0)c=lerp(c,-.06f,pt);a0=c*1.35f;a1=c*1.75f;a2=c*.75f+.06f;sp=s*(1.5f-d)*spl*-1.f;if(pi>0){if(d==0){a0=lerp(a0,.62f,pi);a1=lerp(a1,.95f,pi);a2=lerp(a2,.35f,pi);sp=lerp(sp,s*.10f,pi);}else{a0=lerp(a0,-.10f+.12f*d,pi);a1=lerp(a1,.30f+.10f*d,pi);a2=lerp(a2,.25f,pi);}}
        b=hand*T(x,-6.2f+(d==3?1.2f:d==0?.6f:0),0)*rotZ(sp)*rotX(a0); }
      else { a0=lerp(.25f+.7f*c,.72f,pi);a1=lerp(.15f+.9f*c,.42f,pi);a2=lerp(.12f+.7f*c,.30f,pi);b=hand*T(-s*5.6f,1.0f,-1.0f)*rotZ(-s*lerp(.85f-.45f*c,.40f,pi))*rotY(-s*lerp(-.5f,-.35f,pi)*-1.f)*rotX(a0); }
      float k=th?.80f:1.f;float lf=(d==1?1.06f:d==3?.86f:1.f);Xf sc=scale(V3(1,lf,1));int o=MP_F0+e*15+d*3;r.x[o]=b*sc;Xf b1=b*T(0,-PHL[0]*k*lf,0)*rotX(a1);r.x[o+1]=b1*sc;Xf b2=b1*T(0,-PHL[1]*k*lf,0)*rotX(a2);r.x[o+2]=b2*sc;if(d==0)r.tip[e]=b2*T(0,-PHL[2]*lf,0);if(d==4){V3 a=r.tip[e].T,c2=(b2*T(0,-PHL[2]*k,0)).T;r.pin[e]=hand;r.pin[e].T=(a+c2)*.5f;} } }
  for(int e=0;e<2;e++){ float s=e?-1:1;V3 fp=e?q.footR:q.footL;V3 an=R0.p(fp+V3(0,ANK*PX,0));V3 hip=pel.p(V3(HIPX*s,-3,0)*PX),mid,end;ik(hip,an,R0.v(e?q.kneeR:q.kneeL),THIGH*PX,SHIN*PX,mid,end);V3 a=normalize(hip-mid),b=normalize(mid-end);V3 fz=R0.v(V3(0,0,1));r.x[MP_THIGHL+e]=frameYZ(a,fz+R0.Y*.01f,hip);r.x[MP_SHINL+e]=frameYZ(b,fz+R0.Y*.01f,mid);Xf ft=R0;ft.X=normalize(ft.X);ft.Y=normalize(ft.Y);ft.Z=normalize(ft.Z);ft.T=end;float lift=clampf(fp.y*2.2f,0,.9f);r.x[MP_FOOTL+e]=ft*rotY(s*.20f)*rotX(lift); }
  return r; }
void poseMonster(Scene&S,const Monster&m,const MonsterPose&q,float t){ MRig r=solve(q,t);for(int i=0;i<MP_GRU;i++)S.inst[m.parts[i]].xf=r.x[i];
  int lv=(int)std::lround(clampf(q.grin,0,1)*(GL-1));for(int k=0;k<GL;k++){Instance&u=S.inst[m.parts[MP_GRU+k]],&l=S.inst[m.parts[MP_GRL+k]];u.visible=l.visible=k==lv;u.xf=r.x[MP_CRAN];l.xf=r.x[MP_MAND];}
  bool open=q.jaw>.002f;for(int k=0;k<3;k++)S.inst[m.parts[MP_FAN0+k]].visible=open;for(int k=0;k<6;k++)S.inst[m.parts[MP_ST0+k]].visible=q.jaw>.03f&&q.jaw<.42f+.13f*((k*5)%6); }
Xf monsterJoint(const Monster&m,const MonsterPose&q,const char*n){return monsterJointT(m,q,n,0);}
Xf monsterJointT(const Monster&,const MonsterPose&q,const char*n,float t){ MRig r=solve(q,t);auto is=[&](const char*a){return !strcmp(a,n);};if(is("head"))return r.head;if(is("palmL"))return r.palm[0];if(is("palmR"))return r.palm[1];if(is("neck"))return r.neck;if(is("pelvis"))return r.pel;if(is("chest"))return r.chest;if(is("shoulderL"))return r.sh[0];if(is("shoulderR"))return r.sh[1];if(is("tipL"))return r.tip[0];if(is("tipR"))return r.tip[1];if(is("pinchL"))return r.pin[0];if(is("pinchR"))return r.pin[1];return r.head; }
}
