// lookdev internal helpers shared by rem_*.cpp (not part of the public API)
#pragma once
#include "rem.h"
#include "rem_geo.h"
#include "rem_mats.h"
namespace rem {
inline int mkMat(Scene&S,MatFn f,V3 a,V3 b=V3(0),float emit=0,float rough=.8f,float p0=0,float p1=0,float p2=0,V3 c=V3(0)){Material m;m.fn=f;m.a=a;m.b=b;m.c=c;m.emit=emit;m.rough=rough;m.p0=p0;m.p1=p1;m.p2=p2;return S.addMat(m);}
inline float rnd(uint32_t s,int k){return h01(hash3((int)s,k,77,1234));}           // 0..1
inline float rnds(uint32_t s,int k){return rnd(s,k)*2-1;}                          // -1..1
inline Xf unscaleXf(Xf x){x.X=normalize(x.X);x.Y=normalize(x.Y);x.Z=normalize(x.Z);return x;}
inline float ease(float x){x=clampf(x,0,1);return x*x*(3-2*x);}
}
