// The GPU kernels on the CPU, with Embree tracing the rays. Slow; it exists so that `gpu=emu` can check the GPU code anywhere.
#include "gpu.h"
#include "gpu_kernels.h"
#include <OpenImageDenoise/oidn.hpp>
#include <omp.h>
#include <cstdio>
#include <cstdlib>
#include <map>
namespace core {
struct EmuDevice:GpuDevice{ SceneRT R; Params P; std::vector<MatFn> fns; oidn::DeviceRef od; size_t mem=0; std::map<void*,size_t> sz;
  EmuDevice(const std::vector<GpuMat>&mats,Scene&S,const std::vector<FrameState>&probe,const std::vector<uint8_t>&dm,const Params&p):P(p){for(auto&m:mats)fns.push_back(m.fn);P.fog=false;P.lod=false;R.lod=false;R.init(S,probe,dm);od=oidn::newDevice(oidn::DeviceType::CPU);od.set("setAffinity",false);od.commit();}
  std::string name()override{return "the emulated GPU";}
  void*alloc(size_t n)override{void*p=alignedAlloc(64,(n+63)/64*64);sz[p]=n;mem+=n;return p;} void free(void*p)override{mem-=sz[p];sz.erase(p);alignedFree(p);}
  void upload(void*d,const void*s,size_t n)override{memcpy(d,s,n);} void download(void*d,const void*s,size_t n)override{memcpy(d,s,n);}
  void buildMeshes(const std::vector<GMesh>&,const std::vector<size_t>&)override{}
  unsigned long long place(FrameState&fs,const GInst*,const std::vector<uint8_t>&,const std::vector<int>&)override{R.setFrame(fs,P);return 0;}
  int failAt=getenv("VF_EMU_FAIL")?atoi(getenv("VF_EMU_FAIL")):0,launches=0; // tests: pretend the card is lost at this launch
  void launch(GpuKernel k,int w,int h,GParams&p)override{if(failAt&&++launches>=failAt)throw GpuError("failure asked for by VF_EMU_FAIL");LP=p;emuTop=R.top;emuFns=&fns;
    #pragma omp parallel for schedule(dynamic,4)
    for(int y=0;y<h;y++)for(int x=0;x<w;x++)switch(k){
#define X(n) case KN_##n:k##n(x,y);break;
      VF_KERNELS(X)
#undef X
      default:break;
    }}
  void denoise(float*c,float*a,float*n,float*o,int W,int H,int q,float scale)override{auto f=od.newFilter("RT");auto F3=oidn::Format::Float3;f.setImage("color",c,F3,W,H);f.setImage("albedo",a,F3,W,H);f.setImage("normal",n,F3,W,H);f.setImage("output",o,F3,W,H);f.set("hdr",true);f.set("cleanAux",true);f.set("inputScale",scale);f.set("quality",q==0?oidn::Quality::Fast:q==1?oidn::Quality::Balanced:oidn::Quality::High);f.commit();f.execute();const char*e;if(od.getError(e)!=oidn::Error::None)printf("OIDN: %s\n",e);}
  void finish()override{} size_t used()override{return mem;} size_t avail()override{return (size_t)1<<40;} };
std::unique_ptr<GpuDevice> newEmuDevice(const std::vector<GpuMat>&mats,Scene&S,const std::vector<FrameState>&probe,const std::vector<uint8_t>&dm,const Params&P){return std::make_unique<EmuDevice>(mats,S,probe,dm,P);}
}
