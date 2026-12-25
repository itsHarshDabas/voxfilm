// VOXFILM renderer core - internal header; kits and shots only need vf.h
#pragma once
#include "vf.h"
#include "shade.h"
#include "cel.h"
#include <embree4/rtcore.h>
#include "avx512_compat.h"
#include "win_compat.h"
#include <memory>
#include <cstring>
#include <chrono>
#include <string>
namespace core {
using namespace vf;
typedef _Float16 half;
using clk=std::chrono::steady_clock;
inline double since(clk::time_point a){return std::chrono::duration<double>(clk::now()-a).count();}
double cpuTime();
// uninitialised aligned array (first touch happens in the parallel loops)
template<class T> struct Buf{ T*p=nullptr; size_t n=0; Buf(){} Buf(const Buf&)=delete; Buf&operator=(const Buf&)=delete; ~Buf(){alignedFree(p);}
  void alloc(size_t m){ if(m==n)return; alignedFree(p); p=(T*)alignedAlloc(64,(m*sizeof(T)+127)/64*64); n=m; } void zero(){memset((void*)p,0,n*sizeof(T));}
  T&operator[](size_t i){return p[i];} const T&operator[](size_t i)const{return p[i];} };
constexpr uint32_t NONE=0xffffffffu;
struct Params{ int W=360,H=640; int aa=4, spp=2, nee=2, bounces=3; int R=0, R2=0; int oidnQ=1; /*0 fast 1 balanced 2 high*/ bool denoise=true, fog=true, dof=true, mblur=true; float rr=1.6f, despike=2.5f, ao=.5f, giClamp=4.f; int fogM=6; std::string dbg; int verbose=1; bool lod=true, taa=true, adapt=true, sortGI=false; float shutter=.5f; };
Cam makeCam(const Camera&,int W,int H);
// ---- everything animate() may change, captured per frame
struct FrameState{ int f=0; float t=0; std::vector<Xf> xf; std::vector<uint8_t> vis; std::vector<V3> tint; std::vector<Light> lights; Env env; Post post; Cel cel; Cam cam; };
// ---- shadow maps (ray cast with Embree; static layer cached, dynamic layer rebuilt per frame)
struct ShadowMap{ int kind=0; /*0 none,1 ortho,2 octahedral cube-equivalent,3 spot perspective*/ int n=0; V3 pos,X,Y,Z; float ext=1, tanA=1; std::vector<float> stat,d; bool valid=false; bool dynUsed=false;
  bool uvd(V3 P,float&u,float&v,float&dist)const; float vis(V3 P,float bias)const; /*bilinear PCF*/ float visNearest(V3 P,float bias)const; };
struct LightRT{ int idx; int type; V3 pos,dir; float radius; V3 power; float lumP,cosIn,cosOut,volume; float sinA; const ShadowMap*sm; };
struct LightSoA{ int n=0; alignas(64) float x[64],y[64],z[64],dx[64],dy[64],dz[64],r[64],r2[64],lp[64],cOut[64],iCone[64],sun[64],sA[64]; };
// ---- fog: camera froxels, integrated front to back
struct Fog{ int nx=0,ny=0,nz=0; float zn=.25f,zf=90,ln=1; Buf<float> S; /*rgb + transmittance at slice boundaries, 4 floats*/ bool on=false;
  void lookup(float u,float v,float z,V3&s,float&t)const; }; // u,v in 0..1
// ---- set-up shared by the CPU and GPU renderers (core_scene.cpp)
void sunRegion(const std::vector<FrameState>&probe,V3 bbLo,V3 bbHi,V3&smC,float&smR); // part of the scene the sun shadow map covers: what the camera can see (<=34 blocks) over the whole shot
void gatherLights(const FrameState&,std::vector<LightRT>&);
ShadowMap mapLayout(const LightRT&,const Params&,V3 smC,float smR);
void fogGrid(const Params&,Fog&); void fogNoiseTable(Buf<uint8_t>&);
// ---- per-frame image buffers
struct FrameBuf{ int f=-1; int spp=1; FrameState st; Cam cam;
  Buf<half> Ld,Ls;            // demodulated diffuse radiance, specular radiance (3 each)
  Buf<half> A,Nr,E;           // AA'd albedo, normal (world), fog+sky+emission composite (3 each)
  Buf<half> T,Sa;             // fog transmittance on the lit surfaces; specular reflectance (denoiser aux only)
  Buf<float> z; Buf<uint32_t> id; Buf<uint32_t> nr; // centre sample: view depth, instance, packed normal(8:8:8)+roughness
  Buf<float> q;               // quarter-res (mean, variance of mean) of lighting luminance, for change detection
  int qw=0,qh=0; void alloc(int W,int H); std::shared_ptr<void> dev; /*the same images on the GPU*/ };
struct ImgF{ int f=-1; Buf<float> c; std::shared_ptr<void> dev; }; // 3 floats / px
// ---- persistent ray tracing scene
struct SceneRT{ Scene*S=nullptr; RTCDevice dev=nullptr; std::vector<RTCScene> ms; std::vector<float> mrad; std::vector<V3> mctr; RTCScene top=nullptr,dyn=nullptr,stat=nullptr,topL=nullptr;
  std::vector<Mesh> px; std::vector<const Mesh*> lm; std::vector<RTCScene> msL; std::vector<RTCGeometry> gl; bool lod=true; RTCScene merged=nullptr; std::vector<V3> mP[2]; std::vector<uint32_t> mI[2]; struct MRef{uint32_t inst,prim;}; std::vector<MRef> mR[2]; uint32_t MERGED=0; // simplified proxies for diffuse rays beyond the contact range
  std::vector<RTCGeometry> g; std::vector<Xf> cur,inv; std::vector<uint8_t> curVis,isDyn,curDynVis; std::vector<RTCGeometry> gd; std::vector<V3> tint; std::vector<ShadowMap> sm; std::vector<LightRT> L; LightSoA ls; Fog fog; FrameState*fs=nullptr;
  V3 smC{0}; float smR=20; V3 bbLo,bbHi; // sun map region
  Buf<uint8_t> noise; // tileable 64^3 fog noise
  size_t tris=0; int dynN=0; double tTop=0,tSM=0,tFog=0;
  void init(Scene&S,const std::vector<FrameState>&probe,const std::vector<uint8_t>&dynMask); void setFrame(FrameState&fs,const Params&P); private: void maps(const Params&); void fogVolume(const Params&); void setInst(size_t i); };
void renderFrame(SceneRT&,FrameBuf&,const Params&);          // noisy lighting + clean G-buffer
void temporalGather(std::vector<FrameBuf*>&win,FrameBuf&cur,ImgF&outColor,const Params&); // -> noisy colour (albedo re-applied), ready for OIDN
void composite(FrameBuf&fb,ImgF&col,const Params&);          // * fog transmittance + fog/sky/emission
void taaGather(std::vector<std::pair<FrameBuf*,ImgF*>>&win,FrameBuf&cur,ImgF&curC,ImgF&out,const Params&);
struct Denoiser{ struct Impl; std::unique_ptr<Impl> m; Denoiser(); ~Denoiser(); void run(ImgF&col,FrameBuf&fb,const Params&,float scale); };
void postChain(FrameBuf&fb,const FrameState*prev,const FrameState*next,ImgF&col,std::vector<uint8_t>&rgb,const Params&);
bool writeImage(const std::string&fn,const uint8_t*rgb,int W,int H);
}
