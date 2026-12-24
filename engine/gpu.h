// GPU renderer - internal header. gpu.cpp drives the frame, a GpuDevice does the work: gpu_cuda.cpp (OptiX) or gpu_emu.cpp (same kernels on the CPU, for tests).
#pragma once
#include "core.h"
#include <stdexcept>
namespace core {
struct GMesh; struct GInst; struct GMat; struct GParams;
#define VF_KERNELS(X) X(ShadowMap) X(Fog) X(Light) X(Finish) X(Stat1) X(Stat2) X(Gather) X(Aux) X(Composite) X(Taa)
#define X(n) KN_##n,
enum GpuKernel{ VF_KERNELS(X) KN_COUNT };
#undef X
struct GpuError:std::runtime_error{ using std::runtime_error::runtime_error; };
struct GpuDevice{ virtual ~GpuDevice(){}
  virtual std::string name()=0;
  virtual void*alloc(size_t bytes)=0; virtual void free(void*)=0;
  virtual void upload(void*dst,const void*src,size_t n)=0; virtual void download(void*dst,const void*src,size_t n)=0;
  virtual void buildMeshes(const std::vector<GMesh>&m,const std::vector<size_t>&verts)=0;                      // acceleration structures, m holds device pointers
  virtual unsigned long long place(FrameState&fs,const GInst*host,const std::vector<uint8_t>&mask)=0;          // instances of this frame -> top level structure
  virtual void launch(GpuKernel k,int w,int h,GParams&p)=0;
  virtual void denoise(float*color,float*albedo,float*normal,float*out,int W,int H,int quality,float scale)=0;
  virtual void finish()=0; virtual size_t used()=0; virtual size_t avail()=0; };
std::unique_ptr<GpuDevice> newCudaDevice(const std::vector<GpuMat>&mats);   // throws GpuError when there is no usable GPU
std::unique_ptr<GpuDevice> newEmuDevice(const std::vector<GpuMat>&mats,Scene&S,const std::vector<FrameState>&probe,const std::vector<uint8_t>&dynMask,const Params&P);
struct GpuRenderer{ struct Impl; std::unique_ptr<Impl> m; GpuRenderer(Scene&S,const std::vector<FrameState>&probe,const std::vector<uint8_t>&dynMask,const Params&P,bool emulate); ~GpuRenderer();
  void render(FrameBuf&,const Params&);                                             // noisy lighting + clean G-buffer, stays on the GPU
  void clean(std::vector<FrameBuf*>&win,FrameBuf&cur,ImgF&out,const Params&);       // temporal filter, denoiser, fog and sky
  void taa(std::vector<std::pair<FrameBuf*,ImgF*>>&win,FrameBuf&cur,ImgF&curC,ImgF&out,const Params&);
  void fetch(FrameBuf&cur,ImgF&img,const Params&,bool all);                         // to main memory: colour, depth and ids (all: the whole G-buffer)
  std::string report(); };
}
