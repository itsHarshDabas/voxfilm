// HOME set pieces: only what the cameras see. Coordinates: hallway x in [-1.1,1.1], z in [-6,0]; front door in the wall at z=0; porch +Z; street further +Z.
#pragma once
#include "rem.h"
#include "rem_geo.h"
#include "rem_mats.h"
#include "home_mats.h"
namespace home {
using namespace rem;
inline int mat(Scene&S,MatFn f,V3 a,V3 b=V3(0),float emit=0,float rough=.8f,float p0=0,float p1=0,float p2=0){Material m;m.fn=f;m.a=a;m.b=b;m.emit=emit;m.rough=rough;m.p0=p0;m.p1=p1;m.p2=p2;return S.addMat(m);}
inline int pnt(Scene&S,uint32_t c,float rough=.8f,float coat=0){return mat(S,remm::paint,hex(c),V3(0),0,rough,coat);}
inline int glw(Scene&S,V3 col,float emit){return mat(S,remm::glow,V3(1),col,emit);}
inline int put(Scene&S,Mesh m,const Xf&x){return S.add(S.addMesh(std::move(m)),x);}
inline int bx(Scene&S,int m,V3 lo,V3 hi){return put(S,box((hi-lo)*.5f,m),translate((lo+hi)*.5f));}
inline int rb(Scene&S,int m,V3 c,V3 half,float round=.85f){return put(S,rbox(half,round,m,5),translate(c));}
inline int cyl(Scene&S,int m,V3 base,float r,float h){return put(S,cylinder(r,h,m,24),translate(base));}

struct HallMats{int floor,wall,wains,trim,ceil,door,brass,dark,wood;};
inline HallMats hallMats(Scene&S){HallMats H;
  H.floor=mat(S,homem::planks,hex(0x7A4A2C),hex(0x9C6A40),0,.35f,.15f,0,.3f);
  H.wall=mat(S,homem::paper,hex(0x8C8676),hex(0x827C6E),0,.9f,.22f);
  H.wains=pnt(S,0x4F4038,.6f);H.trim=pnt(S,0xC9B99C,.5f);H.ceil=pnt(S,0xA79C8C,.9f);H.door=pnt(S,0x5A2E22,.35f,.4f);H.brass=pnt(S,0xC9A55A,.25f,.8f);H.dark=pnt(S,0x14100F,.6f);H.wood=pnt(S,0x6A4128,.45f,.2f);return H;}

// picture frame on a wall whose normal is +-X
inline void frameX(Scene&S,const HallMats&H,float x,float y,float z,float w,float h,float nx,uint32_t art){
  bx(S,H.dark,V3(x-.012f,y-h,z-w),V3(x+.012f,y+h,z+w));bx(S,pnt(S,art,.7f),V3(x+nx*.010f-.005f,y-h+.035f,z-w+.035f),V3(x+nx*.010f+.005f,y+h-.035f,z+w-.035f));}

// hallway from the front wall (z=0) to the kitchen wall (z=-6). ceiling optional.
inline void hallway(Scene&S,const HallMats&H,bool ceiling=true,bool props=true){
  bx(S,H.floor,V3(-1.6f,-.1f,-8.6f),V3(1.6f,0,0));
  for(int s=-1;s<=1;s+=2){float x=s*1.1f;bx(S,H.wall,V3(x-(s<0?.15f:0),0,-6),V3(x+(s>0?.15f:0),2.7f,0));
    bx(S,H.wains,V3(x-.02f,0,-6),V3(x+.02f,.92f,0));bx(S,H.trim,V3(x-.035f,.92f,-6),V3(x+.035f,.98f,0));bx(S,H.trim,V3(x-.035f,0,-6),V3(x+.035f,.12f,0));bx(S,H.trim,V3(x-.04f,2.62f,-6),V3(x+.04f,2.7f,0));}
  if(ceiling)bx(S,H.ceil,V3(-1.25f,2.7f,-6),V3(1.25f,2.8f,0));
  // kitchen wall with doorway
  bx(S,H.wall,V3(-1.25f,0,-6.12f),V3(-.56f,2.7f,-6));bx(S,H.wall,V3(.56f,0,-6.12f),V3(1.25f,2.7f,-6));bx(S,H.wall,V3(-.56f,2.2f,-6.12f),V3(.56f,2.7f,-6));
  bx(S,H.trim,V3(-.64f,0,-6.02f),V3(-.56f,2.28f,-5.97f));bx(S,H.trim,V3(.56f,0,-6.02f),V3(.64f,2.28f,-5.97f));bx(S,H.trim,V3(-.64f,2.2f,-6.02f),V3(.64f,2.28f,-5.97f));
  // kitchen beyond
  bx(S,pnt(S,0xC9A06A,.8f),V3(-1.8f,0,-8.7f),V3(1.8f,2.7f,-8.6f));bx(S,H.wall,V3(-1.9f,0,-8.6f),V3(-1.8f,2.7f,-6.12f));bx(S,H.wall,V3(1.8f,0,-8.6f),V3(1.9f,2.7f,-6.12f));
  bx(S,H.ceil,V3(-1.9f,2.7f,-8.6f),V3(1.9f,2.8f,-6.12f));
  int cab=pnt(S,0x7A8A86,.5f);rb(S,cab,V3(.75f,.45f,-8.3f),V3(.75f,.45f,.28f),.95f);rb(S,H.wood,V3(.75f,.93f,-8.3f),V3(.80f,.03f,.32f),.95f);rb(S,cab,V3(.85f,1.95f,-8.45f),V3(.6f,.35f,.16f),.95f);
  rb(S,pnt(S,0xD8D6D0,.3f,.5f),V3(-1.2f,.95f,-8.2f),V3(.42f,.95f,.34f),.85f);
  rb(S,H.wood,V3(-.15f,.76f,-7.4f),V3(.45f,.03f,.3f),.9f);for(int i=0;i<4;i++)cyl(S,H.dark,V3(-.15f+(i&1?.38f:-.38f),0,-7.4f+(i&2?.24f:-.24f)),.025f,.75f);
  cyl(S,H.dark,V3(0,2.25f,-7.3f),.008f,.45f);put(S,lathe({{.02f,.14f,0},{.19f,0,0},{.18f,-.005f,0},{.02f,.11f,0}},H.dark,32),translate(V3(0,2.13f,-7.3f)));put(S,sphere(.055f,glw(S,hex(0xFFD9A0),14),20),translate(V3(0,2.14f,-7.3f)));
  if(!props)return;
  // side table with an unlit lamp, pictures, coat hooks, a doorframe on the left wall
  rb(S,H.wood,V3(.90f,.74f,-4.6f),V3(.18f,.025f,.42f),.9f);for(int i=0;i<4;i++)cyl(S,H.wood,V3(.90f+(i&1?.13f:-.13f),0,-4.6f+(i&2?.36f:-.36f)),.02f,.72f);
  put(S,lathe({{.001f,0,0},{.07f,0,0},{.05f,.03f,0},{.02f,.10f,0},{.02f,.24f,0},{.001f,.25f,0}},H.brass,24),translate(V3(.90f,.765f,-4.75f)));put(S,lathe({{.14f,0,0},{.08f,.18f,0},{.075f,.18f,0},{.13f,0,0}},H.trim,32),translate(V3(.90f,.96f,-4.75f)));
  frameX(S,H,1.085f,1.65f,-3.6f,.22f,.28f,-1,0x6E8FA8);frameX(S,H,1.085f,1.52f,-2.95f,.14f,.18f,-1,0xB58A5A);frameX(S,H,-1.085f,1.70f,-5.0f,.30f,.22f,1,0x708A68);
}

// front wall at z=0 with a door opening x in [-.5,.5], and its hinged door (returns instance; pose with doorPose)
inline int frontWall(Scene&S,const HallMats&H,int exterior){
  bx(S,H.wall,V3(-1.25f,0,-.02f),V3(-.52f,2.7f,.04f));bx(S,H.wall,V3(.52f,0,-.02f),V3(1.25f,2.7f,.04f));bx(S,H.wall,V3(-.52f,2.18f,-.02f),V3(.52f,2.7f,.04f));
  bx(S,exterior,V3(-4.f,0,.04f),V3(-.52f,3.0f,.14f));bx(S,exterior,V3(.52f,0,.04f),V3(4.f,3.0f,.14f));bx(S,exterior,V3(-.52f,2.18f,.04f),V3(.52f,3.0f,.14f));
  for(int s=-1;s<=1;s+=2)bx(S,H.trim,V3(s*.52f-.05f,0,-.05f),V3(s*.52f+.05f,2.20f,.17f));bx(S,H.trim,V3(-.60f,2.16f,-.05f),V3(.60f,2.28f,.17f));
  Mesh d;append(d,box(V3(.48f,1.07f,.025f),H.door),translate(V3(.48f,1.08f,0)));
  for(int sd=-1;sd<=1;sd+=2){for(int c=0;c<2;c++)for(int r=0;r<3;r++){float y=r==0?.45f:r==1?1.18f:1.80f,hh=r==0?.30f:r==1?.32f:.18f;append(d,rbox(V3(.15f,hh,.012f),.9f,H.door,5),translate(V3(.27f+.42f*c,y,sd*.028f)));}
    append(d,sphere(.035f,H.brass,16),translate(V3(.87f,1.02f,sd*.065f)));append(d,rbox(V3(.02f,.06f,.008f),.8f,H.brass,4),translate(V3(.87f,1.02f,sd*.03f)));}
  return put(S,d,translate(V3(-.48f,0,.0f)));}
inline void doorPose(Scene&S,int door,float a){S.inst[door].xf=translate(V3(-.49f,0,.0f))*rotY(a);} // a>0 swings inward (-Z)

// hero pistol (readable silhouette, painted highlight): grip frame, barrel +Y, top +Z
inline int heroPistol(Scene&S){Mesh M;int body=pnt(S,0x6A7282,.25f,.8f),hi=mat(S,remm::paint,hex(0xC4CCDA),V3(0),0,.2f,.8f),dk=pnt(S,0x2A2C34,.4f);
  append(M,rbox(V3(.016f,.105f,.020f),.92f,body,5),translate(V3(0,.045f,.048f)));append(M,box(V3(.0095f,.098f,.0035f),hi),translate(V3(0,.046f,.069f)));
  append(M,rbox(V3(.015f,.085f,.010f),.85f,dk,5),translate(V3(0,.040f,.022f)));append(M,rbox(V3(.015f,.022f,.052f),.8f,dk,5),translate(V3(0,-.004f,-.010f))*rotX(.22f));
  append(M,torus(.017f,.0035f,body,20),translate(V3(0,.030f,.006f))*rotZ(PI/2));append(M,cylinder(.0075f,.010f,dk,12),translate(V3(0,.146f,.048f)));
  append(M,box(V3(.003f,.005f,.006f),dk),translate(V3(0,.135f,.076f)));return put(S,M,Xf());}
inline void holdPistol(Scene&S,int id,const Actor&a,const PersonPose&p,float t,float k,bool on){Xf g=actorJoint(a,p,"gripR",t);g.X=g.X*k;g.Y=g.Y*k;g.Z=g.Z*k;S.inst[id].xf=g;S.inst[id].visible=on;}
struct Car{int red=-1,blue=-1;V3 bar;};
// police cruiser, length along X, centred at c (ground point)
inline Car policeCar(Scene&S,V3 c){Car C;int blk=pnt(S,0x14161E,.2f,.9f),wht=pnt(S,0xE8E8EC,.25f,.8f),glass=pnt(S,0x223044,.06f,1.f),tyre=pnt(S,0x0A0A0C,.8f),hub=pnt(S,0xA8ACB4,.3f,.7f);
  put(S,loft({{.30f,2.05f,.80f},{.36f,2.22f,.90f},{.62f,2.26f,.93f},{.86f,2.20f,.90f},{.94f,2.02f,.82f},{.97f,1.4f,.6f}},blk,64,5),translate(c));
  put(S,loft({{.40f,.98f,.93f},{.44f,1.02f,.945f},{.90f,1.02f,.925f},{.93f,.96f,.88f}},wht,48,6),translate(c+V3(-.05f,0,0)));
  put(S,loft({{.90f,1.38f,.82f,0,-.20f},{.98f,1.32f,.83f,0,-.20f},{1.40f,.90f,.72f,0,-.28f},{1.46f,.80f,.66f,0,-.28f},{1.49f,.4f,.3f,0,-.28f}},wht,48,4.5f),translate(c));
  put(S,loft({{1.0f,1.22f,.845f,0,-.21f},{1.37f,.91f,.755f,0,-.27f}},glass,48,5),translate(c));
  for(float dx:{-.95f,-.28f,.42f})bx(S,wht,c+V3(dx-.035f,.98f,-.855f),c+V3(dx+.035f,1.40f,.855f));
  for(int i=0;i<4;i++){V3 w=c+V3(i&1?1.42f:-1.42f,.34f,i&2?.84f:-.84f);put(S,torus(.24f,.11f,tyre,40),translate(w)*rotX(PI/2));put(S,ellipsoid(V3(.19f,.19f,.09f),hub,24),translate(w+V3(0,0,i&2?.05f:-.05f)));}
  bx(S,blk,c+V3(-.82f,1.47f,-.30f),c+V3(.28f,1.53f,.30f));
  C.red=glw(S,hex(0xFF2B3D),30);C.blue=glw(S,hex(0x2B6BFF),45);C.bar=c+V3(-.27f,1.60f,0);
  C.red=put(S,rbox(V3(.24f,.075f,.20f),.7f,C.red,5),translate(C.bar+V3(-.29f,0,0)));C.blue=put(S,rbox(V3(.24f,.075f,.20f),.7f,C.blue,5),translate(C.bar+V3(.29f,0,0)));
  put(S,rbox(V3(.05f,.07f,.19f),.7f,hub,4),translate(C.bar));
  int hl=glw(S,hex(0xFFF2D0),5),tl=glw(S,hex(0xFF2030),6);for(int s=-1;s<=1;s+=2){rb(S,hl,c+V3(2.23f,.68f,s*.62f),V3(.03f,.07f,.14f));rb(S,tl,c+V3(-2.23f,.70f,s*.62f),V3(.03f,.07f,.14f));}
  return C;}
// bar lamps flash in turn
inline void barPulse(Scene&S,const Car&C,float t){float r=std::sin(t*13.f)>0?1.f:.12f,b=r>.5f?.12f:1.f;S.inst[C.red].tint=V3(r);S.inst[C.blue].tint=V3(b);}

inline Mesh gable(float w,float h,float d,int m){Mesh g;V3 p[6]={{-w,0,d},{w,0,d},{0,h,d},{-w,0,-d},{w,0,-d},{0,h,-d}};int f[8][3]={{0,1,2},{4,3,5},{0,2,5},{0,5,3},{1,4,5},{1,5,2},{0,3,4},{0,4,1}};
  for(auto&t:f){uint32_t b=g.P.size();V3 n=normalize(cross(p[t[1]]-p[t[0]],p[t[2]]-p[t[0]]));for(int k=0;k<3;k++){g.P.push_back(p[t[k]]);g.N.push_back(n);g.I.push_back(b+k);}g.M.push_back(m);}return g;}
// porch, lawn, street and the houses across it
inline void outside(Scene&S,const HallMats&H){
  int boards=mat(S,homem::planks,hex(0x4A4038),hex(0x5C5046),0,.5f,.18f,1,.2f);
  bx(S,boards,V3(-2.6f,-.12f,.04f),V3(2.6f,0,1.9f));bx(S,H.wains,V3(-2.6f,-.45f,1.55f),V3(2.6f,-.12f,1.62f));
  for(int s=-1;s<=1;s+=2){bx(S,H.trim,V3(s*1.55f-.07f,0,1.72f),V3(s*1.55f+.07f,2.75f,1.86f));bx(S,H.trim,V3(std::min(s*1.55f,s*2.6f),.85f,1.76f),V3(std::max(s*1.55f,s*2.6f),.93f,1.82f));
    for(float x=1.72f;x<2.6f;x+=.17f)bx(S,H.trim,V3(s*x-.02f,0,1.77f),V3(s*x+.02f,.86f,1.81f));}
  bx(S,H.wains,V3(-2.8f,2.72f,.1f),V3(2.8f,2.95f,2.0f));
  bx(S,mat(S,homem::ground,hex(0x1A2418),hex(0x2A3822),0,.95f,14),V3(-20,-.6f,1.6f),V3(20,-.45f,5.4f));
  bx(S,mat(S,homem::ground,hex(0x17181C),hex(0x2A2C32),0,.55f,30),V3(-22,-.6f,5.4f),V3(22,-.47f,13.5f));
  bx(S,pnt(S,0x6A6A70,.9f),V3(-20,-.55f,5.25f),V3(20,-.40f,5.45f));bx(S,mat(S,homem::ground,hex(0x151C16),hex(0x222C1E),0,.95f,9),V3(-22,-.6f,13.5f),V3(22,-.44f,30));
  int hw=pnt(S,0x2A3148,.9f),roof=pnt(S,0x141826,.9f),win=glw(S,hex(0xFFC070),1.6f),winD=pnt(S,0x0C101C,.2f,.8f);
  for(int i=-2;i<=2;i++){float x=i*6.4f+1.1f,hh=2.6f+.7f*h01(hashu(i+40));bx(S,hw,V3(x-2.3f,-.45f,18),V3(x+2.3f,hh,19));put(S,gable(2.6f,1.5f,1.0f,roof),translate(V3(x,hh,18.5f)));
    for(int k=0;k<3;k++){float wx=x-1.4f+k*1.4f;bool lit=h01(hashu(i*7+k+90))<.3f;bx(S,lit?win:winD,V3(wx-.3f,.9f,17.96f),V3(wx+.3f,1.7f,18));bx(S,H.wains,V3(wx-.025f,.9f,17.93f),V3(wx+.025f,1.7f,17.96f));}}
  int bark=pnt(S,0x100E12,.9f),leaf=pnt(S,0x101A18,.95f);for(float x:{-6.8f,4.7f,10.5f}){cyl(S,bark,V3(x,-.45f,15.5f),.18f,2.6f);for(int k=0;k<7;k++)put(S,ellipsoid(V3(.9f,.75f,.8f),leaf,20),translate(V3(x+std::sin(k*2.4f)*.9f,2.6f+std::cos(k*1.7f)*.55f+(k==0?.6f:0),15.5f+std::cos(k*3.f)*.4f)));}
}
}
