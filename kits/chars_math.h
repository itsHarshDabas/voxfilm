// Small helpers shared by the character meshes and materials (CPU and GPU).
#pragma once
#include "vf.h"
namespace vf{ namespace ck{
constexpr float PX=1.f/64.f;
inline float hsh(int a,int b=0,int c=0,uint32_t s=0){return h01(hash3(a,b,c,s));}
inline float hs(int a,int b=0,int c=0,uint32_t s=0){return hsh(a,b,c,s)*2-1;}
inline int ifl(float x){return (int)std::floor(x);}
inline float maxc(V3 v){return std::max(v.x,std::max(v.y,v.z));}
inline V3 vabs(V3 v){return{std::fabs(v.x),std::fabs(v.y),std::fabs(v.z)};}
}}
