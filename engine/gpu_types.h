// Data the CPU hands to the GPU kernels. Pointers are addresses in GPU memory.
#pragma once
#include "shade.h"
#include "cel.h"
#ifdef VF_DEVICE
#define VF_FN __device__ inline
#else
#define VF_FN static inline
#endif
namespace core {
#ifdef VF_DEVICE
typedef unsigned short h16;
VF_FN float fromH(h16 h){float f;asm("cvt.f32.f16 %0, %1;":"=f"(f):"h"(h));return f;}
VF_FN h16 toH(float f){h16 h;asm("cvt.rn.f16.f32 %0, %1;":"=h"(h):"f"(f));return h;}
#else
typedef _Float16 h16;
VF_FN float fromH(h16 h){return (float)h;}
VF_FN h16 toH(float f){return (h16)f;}
#endif
// every kernel k<Name>(x,y) in gpu_kernels.h
#define VF_KERNELS(X) X(ShadowMap) X(Fog) X(Light) X(Finish) X(Stat1) X(Stat2) X(Gather) X(Aux) X(Composite) X(Taa)
constexpr uint32_t GNONE=0xffffffffu;
constexpr int GCHUNK=4;   // light samples per pixel per launch
constexpr int GWIN=33;    // most frames the temporal filters can look at
struct GMesh{ const V3*P,*N,*C; const float*K; const uint32_t*I; const uint16_t*M; uint32_t nT,pad; };           // N,C,K may be null
struct GInst{ Xf xf,inv; V3 tint; uint32_t mesh,seed; uint8_t vis,dyn,pad[2]; };
struct GMat{ Material m; int id,pad; };                                                                           // id: index into the generated material switch, -1 plain
struct GLight{ int type; V3 pos,dir; float radius; V3 power; float lumP,cosIn,cosOut,volume,sinA,range; int map,idx; };
struct GMap{ int kind,n; V3 pos,X,Y,Z; float ext,tanA,tn; float*d; };
struct GFrame{ h16*Ld,*Ls,*A,*Nr,*E,*T,*Sa; float*z; uint32_t*id,*nr; float*q; const GInst*inst; const float*img; Cam cam; int f,spp; float w; }; // one frame's images; same layout as FrameBuf
struct GHit{ uint32_t inst,prim; float u,v,t; };
struct GParams{ unsigned long long top; int W,H,qw,qh,y0; int aa,nee,bounces,adapt; float rr,ao,giClamp,despike; int p0,pn; float t,expo; Env env; Cel cel;
  GFrame cur,win[GWIN]; int nWin,nL,nMat,fogM; const GMesh*mesh; const GMat*mat; const GLight*L; const GMap*maps; GMap sm;
  int fx,fy,fz,fogOn; float zn,zf,ln; float*fogS; const uint8_t*noise; V3*accD,*accS; float*tmp,*img,*out,*aux,*nrm; };
}
