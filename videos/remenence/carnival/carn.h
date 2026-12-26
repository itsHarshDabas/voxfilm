// REMENENCE carnival set builders (T03-T06, T09-T11). Owner: carnival sequence.
#pragma once
#include "rem_int.h"
namespace carn {
using namespace rem;
inline V3 sx(float x){return V3(x);}
int paint(Scene&,V3 col,float rough=.75f,float coat=0);
int glowm(Scene&,V3 col,float k);                 // emissive, no ink
int flat(Scene&,V3 col);                          // no-ink paint
int put(Scene&,Mesh&&,const Xf& x=Xf(),uint32_t seed=0);
Mesh tube(V3 a,V3 b,float r,int mat,int n=10);    // straight tube a->b
struct Bulbs{ int m[4]; int sm; };                // warm, teal, magenta, cream bulb materials
Bulbs bulbMats(Scene&,float k=1);
void addBulb(Mesh& M,const Bulbs&,V3 p,float r,int colour);
// catenary of bulbs a->b (wire + bulbs appended to M)
void stringLights(Scene&,Mesh& M,const Bulbs&,V3 a,V3 b,float sag,int n,float r=.045f,int wireMat=-1,int phase=0);
// ---- Ferris wheel
struct Wheel{ int wheel=-1; std::vector<int> gond; V3 C; float R=8; int n=14; Xf frame; float hz=.6f; };
Wheel addWheel(Scene&,const Xf& frame /*hub at frame origin, wheel plane = frame XY*/,float R,int ng,const Bulbs&,float groundY /*world y of ground below hub*/,bool gondolas=true);
void poseWheel(Scene&,Wheel&,float ang,float t);
V3 wheelPivot(const Wheel&,int i,float ang);      // world pivot of gondola i
// ---- carousel
struct Carousel{ int spin=-1; std::vector<int> horse; std::vector<float> a0; std::vector<V3> off; Xf base; float R=3.2f; };
Carousel addCarousel(Scene&,V3 pos,float R,int nh,const Bulbs&);
void poseCarousel(Scene&,Carousel&,float ang,float t);
// ---- booth with striped awning; local frame: front counter at z=0 facing +Z, depth towards -Z
struct BoothStyle{ float w=3.2f,d=2.0f,h=2.55f; uint32_t colA=0xD7263D,colB=0xF4E9D0; bool back=true; bool counter=true; bool prizes=true; bool roof=true; };
void addBooth(Scene&,const Xf&,const BoothStyle&,const Bulbs&,uint32_t seed=1);
int bottleMesh(Scene&,int mat);                   // bottle, base at y=0, height .3
void addRifle(Scene&,Mesh&);                      // cork rifle: grip at origin, barrel +Z, top +Y
// striped cone tent
void addTent(Scene&,V3 pos,float r,float h,uint32_t colA,uint32_t colB,const Bulbs&);
void addMirrorPool(Scene&);                       // T11 dark-red reflective pool around the origin
// ---- people
struct Walker{ Actor a; V3 p0; V3 vel; float phase=0; uint32_t seed=1; float yaw=0; bool idle=false; };
Walker addWalker(Scene&,uint32_t seed,V3 p0,V3 vel,float yaw=0);   // vel zero => idles facing yaw
void poseWalker(Scene&,Walker&,float t,std::function<float(float,float)> ground=nullptr);
// place a pose so that its pelvis lands at world point P (root already carries yaw)
void seatAt(const Actor&,PersonPose&,V3 P);
// deterministic 2-bone arm solve: move grip of side 'L'/'R' to world target
void reach(const Actor&,PersonPose&,char side,V3 target,float t,float wElbowOut=0);
}
