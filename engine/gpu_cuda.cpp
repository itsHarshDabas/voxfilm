// The graphics card: CUDA driver for memory, OptiX for ray tracing, NVRTC to compile the kernels, Open Image Denoise on the same card.
// Everything NVIDIA is loaded at run time, so the program still starts (and uses the CPU) on machines without it.
#include "gpu.h"
#include <cstdio>
#ifndef VF_GPU
namespace core{static const char*WHY="built without GPU support, run setup_gpu.sh and build again";
std::unique_ptr<GpuDevice> newCudaDevice(const std::vector<GpuMat>&){throw GpuError(WHY);}
int gpuCheck(const std::vector<GpuMat>&){puts(WHY);return 1;}}
#else
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#else
#include <dlfcn.h>
#endif
// ---- the parts of cuda.h that are used
typedef int CUresult;typedef int CUdevice;typedef struct CUctx_st*CUcontext;typedef struct CUstream_st*CUstream;typedef unsigned long long CUdeviceptr;struct float2{float x,y;};struct float3{float x,y,z;};
#define OPTIX_DONT_INCLUDE_CUDA
#include <optix.h>
#include <optix_function_table_definition.h>
#include <optix_stubs.h>
#include <OpenImageDenoise/oidn.hpp>
#include <fstream>
#include <sstream>
#include <map>
#include <set>
namespace core {
#ifdef _WIN32
#define CUAPI __stdcall
static void*openLib(const std::string&n){bool path=n.find_first_of("/\\")!=std::string::npos;std::string s=n;for(char&c:s)if(c=='/')c='\\';return (void*)LoadLibraryExA(s.c_str(),nullptr,path?LOAD_WITH_ALTERED_SEARCH_PATH:0);}
static void*sym(void*h,const char*n){return (void*)GetProcAddress((HMODULE)h,n);}
static const char*CUDA_LIB="nvcuda.dll",*NVRTC_LIB="nvrtc64_120_0.dll";
#else
#define CUAPI
static void*openLib(const std::string&n){return dlopen(n.c_str(),RTLD_NOW|RTLD_LOCAL);}
static void*sym(void*h,const char*n){return dlsym(h,n);}
static const char*CUDA_LIB="libcuda.so.1",*NVRTC_LIB="libnvrtc.so.12";
#endif
#define CU_FUNCS(F) F(cuInit,"cuInit",(unsigned)) F(cuDeviceGetCount,"cuDeviceGetCount",(int*)) F(cuDeviceGet,"cuDeviceGet",(CUdevice*,int)) F(cuDeviceGetName,"cuDeviceGetName",(char*,int,CUdevice)) \
  F(cuPrimaryRetain,"cuDevicePrimaryCtxRetain",(CUcontext*,CUdevice)) F(cuCtxSetCurrent,"cuCtxSetCurrent",(CUcontext)) F(cuStreamCreate,"cuStreamCreate",(CUstream*,unsigned)) F(cuStreamSynchronize,"cuStreamSynchronize",(CUstream)) \
  F(cuMemAlloc,"cuMemAlloc_v2",(CUdeviceptr*,size_t)) F(cuMemFree,"cuMemFree_v2",(CUdeviceptr)) F(cuHtoD,"cuMemcpyHtoD_v2",(CUdeviceptr,const void*,size_t)) F(cuDtoH,"cuMemcpyDtoH_v2",(void*,CUdeviceptr,size_t)) \
  F(cuHtoDAsync,"cuMemcpyHtoDAsync_v2",(CUdeviceptr,const void*,size_t,CUstream)) F(cuMemGetInfo,"cuMemGetInfo_v2",(size_t*,size_t*)) F(cuErrorName,"cuGetErrorName",(CUresult,const char**))
#define F(v,n,a) static CUresult(CUAPI*v)a;
CU_FUNCS(F)
#undef F
static void cu(CUresult r,const char*what){if(!r)return;const char*n="?";if(cuErrorName)cuErrorName(r,&n);throw GpuError(std::string(what)+" failed: "+n);}
static void ox(OptixResult r,const char*what){if(r!=OPTIX_SUCCESS)throw GpuError(std::string(what)+" failed: OptiX error "+std::to_string((int)r)+(r==OPTIX_ERROR_UNSUPPORTED_ABI_VERSION?" (the NVIDIA driver is too old, update it)":""));}
// ------------------------------------------------------------------ compiling the kernels
static std::string slurp(const std::string&f){std::ifstream i(f,std::ios::binary);std::stringstream s;s<<i.rdbuf();return s.str();}
struct Program{ std::string source,materials; std::vector<std::string> opts; std::string cache; };
static Program program(const std::vector<GpuMat>&mats){Program p;std::string root=VF_ROOT;std::set<std::string> files;std::string cases;for(size_t i=0;i<mats.size();i++){std::string f=mats[i].file;for(char&c:f)if(c=='\\')c='/';files.insert(f);cases+="case "+std::to_string(i)+": ::"+mats[i].name+"(M,in,s);break; ";}
  for(auto&f:files)p.materials+="#include \""+f+"\"\n";p.materials+="#define VF_MATERIAL_CASES "+cases+"\n";p.source=slurp(root+"/engine/gpu_device.cu");
  p.opts={"-optix-ir","--std=c++20","--gpu-architecture=compute_75","--use_fast_math","-default-device","--relocatable-device-code=true","-DVF_DEVICE","-w","-I"+root+"/third/optix/include","-I"+root+"/engine","-I"+root+"/kits"};if(const char*e=getenv("VF_SER"))p.opts.push_back(std::string("-DVF_SER=")+e);
  uint64_t h=1469598103934665603ull;auto mix=[&](const std::string&s){for(unsigned char c:s){h^=c;h*=1099511628211ull;}h^=s.size();h*=1099511628211ull;};mix(p.source);mix(p.materials);for(auto&o:p.opts)mix(o);
  for(auto f:{"gpu_kernels.h","gpu_types.h","gpu_trace.inl","gpu_std.h","shade.h","cel.h","vf.h","noise.inl"})mix(slurp(root+"/engine/"+f));mix(slurp(root+"/kits/chars_math.h"));mix(slurp(root+"/kits/chars_cracks.h"));for(auto&f:files)mix(slurp(f));
  char b[32];snprintf(b,32,"%016llx",(unsigned long long)h);p.cache=root+"/obj/gpu/"+b+".optixir";return p;}
static std::string compile(const Program&p){typedef void*Prog;std::string root=VF_ROOT;void*l=openLib(root+"/third/nvrtc/"+NVRTC_LIB);if(!l)l=openLib(NVRTC_LIB);if(!l)throw GpuError(std::string("cannot load ")+NVRTC_LIB+", run setup_gpu.sh");
  auto create=(int(*)(Prog*,const char*,const char*,int,const char*const*,const char*const*))sym(l,"nvrtcCreateProgram");auto comp=(int(*)(Prog,int,const char*const*))sym(l,"nvrtcCompileProgram");auto irs=(int(*)(Prog,size_t*))sym(l,"nvrtcGetOptiXIRSize");auto ir=(int(*)(Prog,char*))sym(l,"nvrtcGetOptiXIR");auto logs=(int(*)(Prog,size_t*))sym(l,"nvrtcGetProgramLogSize");auto log=(int(*)(Prog,char*))sym(l,"nvrtcGetProgramLog");
  if(!create||!comp||!irs||!ir||!logs||!log)throw GpuError("unexpected NVRTC version");Prog q;const char*hs[]={p.materials.c_str()},*hn[]={"gpu_materials.h"};if(create(&q,p.source.c_str(),"gpu_device.cu",1,hs,hn))throw GpuError("NVRTC refused the program");
  std::vector<const char*> o;for(auto&s:p.opts)o.push_back(s.c_str());int r=comp(q,(int)o.size(),o.data());if(r){size_t n=0;logs(q,&n);std::string s(n,0);log(q,s.data());throw GpuError("the GPU program does not compile:\n"+s);}
  size_t n=0;irs(q,&n);std::string s(n,0);if(ir(q,s.data())||!n)throw GpuError("NVRTC gave no OptiX code");return s;}
static std::string kernels(const std::vector<GpuMat>&mats){Program p=program(mats);std::string s=slurp(p.cache);if(s.size())return s;printf("compiling the GPU program (only after a change)...\n");fflush(stdout);s=compile(p);std::string d=std::string(VF_ROOT)+"/obj";makeDir(d.c_str());makeDir((d+"/gpu").c_str());std::ofstream(p.cache,std::ios::binary).write(s.data(),s.size());return s;}
int gpuCheck(const std::vector<GpuMat>&mats){try{auto t0=clk::now();std::string s=compile(program(mats));printf("GPU program compiles: %zu materials, %zu KB, %.1fs\n",mats.size(),s.size()/1024,since(t0));return 0;}catch(const GpuError&e){printf("%s\n",e.what());return 1;}}
// ------------------------------------------------------------------ device
struct alignas(OPTIX_SBT_RECORD_ALIGNMENT) Record{ char header[OPTIX_SBT_RECORD_HEADER_SIZE]; };
struct CudaDevice:GpuDevice{ CUdevice dev=0; CUcontext ctx=nullptr; CUstream st=nullptr; OptixDeviceContext oc=nullptr; OptixPipeline pipe=nullptr; std::string nm; std::map<void*,size_t> sz; size_t mem=0; OptixShaderBindingTable sbt[KN_COUNT]={}; void*params=nullptr; int slot=0;
  std::vector<OptixTraversableHandle> gas; void*ias=nullptr,*iasTmp=nullptr,*iasIn=nullptr; size_t iasN=0,iasTmpN=0,iasInN=0; int bands=8; oidn::DeviceRef od; oidn::FilterRef of; bool odGpu=false; void*lastC=nullptr,*lastO=nullptr;
  static constexpr int SLOTS=64; static constexpr size_t PS=(sizeof(GParams)+255)/256*256;
  static void logCb(unsigned l,const char*t,const char*m,void*){if(l<=3)printf("OptiX %s: %s\n",t,m);}
  static CUdeviceptr D(const void*p){return (CUdeviceptr)p;}
  CudaDevice(const std::vector<GpuMat>&mats){void*l=openLib(CUDA_LIB);if(!l)throw GpuError("no NVIDIA driver found");
#define F(v,n,a) v=(CUresult(CUAPI*)a)sym(l,n);if(!v)throw GpuError("the NVIDIA driver has no " n);
    CU_FUNCS(F)
#undef F
    cu(cuInit(0),"cuInit");int n=0;cu(cuDeviceGetCount(&n),"cuDeviceGetCount");if(!n)throw GpuError("no NVIDIA GPU found");cu(cuDeviceGet(&dev,0),"cuDeviceGet");char b[128]="GPU";cuDeviceGetName(b,128,dev);nm=b;
    cu(cuPrimaryRetain(&ctx,dev),"cuDevicePrimaryCtxRetain");cu(cuCtxSetCurrent(ctx),"cuCtxSetCurrent");cu(cuStreamCreate(&st,0),"cuStreamCreate");
    ox(optixInit(),"optixInit");OptixDeviceContextOptions co={};co.logCallbackFunction=logCb;co.logCallbackLevel=3;ox(optixDeviceContextCreate(ctx,&co,&oc),"optixDeviceContextCreate");
    std::string code=kernels(mats),cd=std::string(VF_ROOT)+"/obj/gpu";optixDeviceContextSetCacheLocation(oc,cd.c_str()); // keep the driver's compile cache next to the build
    OptixModuleCompileOptions mo={};mo.optLevel=OPTIX_COMPILE_OPTIMIZATION_LEVEL_3;mo.debugLevel=OPTIX_COMPILE_DEBUG_LEVEL_NONE;OptixPipelineCompileOptions po={};po.traversableGraphFlags=OPTIX_TRAVERSABLE_GRAPH_FLAG_ALLOW_SINGLE_LEVEL_INSTANCING;po.numPayloadValues=0;po.numAttributeValues=2;po.exceptionFlags=OPTIX_EXCEPTION_FLAG_NONE;po.pipelineLaunchParamsVariableName="vfLP";po.usesPrimitiveTypeFlags=OPTIX_PRIMITIVE_TYPE_FLAGS_TRIANGLE;
    char log[4096];size_t ln=sizeof log;OptixModule mod=nullptr;OptixResult r=optixModuleCreate(oc,&mo,&po,code.data(),code.size(),log,&ln,&mod);if(r)printf("%s\n",log);ox(r,"optixModuleCreate");
    static const char*names[]={
#define X(n) "__raygen__" #n,
      VF_KERNELS(X)
#undef X
    };
    std::vector<OptixProgramGroup> pg(KN_COUNT+2);OptixProgramGroupOptions go={};for(int i=0;i<KN_COUNT+2;i++){OptixProgramGroupDesc d={};d.kind=i<KN_COUNT?OPTIX_PROGRAM_GROUP_KIND_RAYGEN:i==KN_COUNT?OPTIX_PROGRAM_GROUP_KIND_MISS:OPTIX_PROGRAM_GROUP_KIND_HITGROUP;if(i<KN_COUNT){d.raygen.module=mod;d.raygen.entryFunctionName=names[i];}ln=sizeof log;r=optixProgramGroupCreate(oc,&d,1,&go,log,&ln,&pg[i]);if(r)printf("%s\n",log);ox(r,"optixProgramGroupCreate");}
    OptixPipelineLinkOptions lo={};lo.maxTraceDepth=1;ln=sizeof log;r=optixPipelineCreate(oc,&po,&lo,pg.data(),(unsigned)pg.size(),log,&ln,&pipe);if(r)printf("%s\n",log);ox(r,"optixPipelineCreate");
    unsigned css=0;for(auto g:pg){OptixStackSizes s={};ox(optixProgramGroupGetStackSize(g,&s,pipe),"optixProgramGroupGetStackSize");css=std::max(css,std::max(s.cssRG,s.cssMS)+s.cssCH);}ox(optixPipelineSetStackSize(pipe,0,0,css,2),"optixPipelineSetStackSize");
    std::vector<Record> rec(KN_COUNT+2);for(int i=0;i<KN_COUNT+2;i++)ox(optixSbtRecordPackHeader(pg[i],&rec[i]),"optixSbtRecordPackHeader");char*t=(char*)alloc(rec.size()*sizeof(Record));upload(t,rec.data(),rec.size()*sizeof(Record));
    for(int i=0;i<KN_COUNT;i++){auto&s=sbt[i];s.raygenRecord=D(t+i*sizeof(Record));s.missRecordBase=D(t+KN_COUNT*sizeof(Record));s.missRecordStrideInBytes=sizeof(Record);s.missRecordCount=1;s.hitgroupRecordBase=D(t+(KN_COUNT+1)*sizeof(Record));s.hitgroupRecordStrideInBytes=sizeof(Record);s.hitgroupRecordCount=1;}
    params=alloc(PS*SLOTS);
    try{od=oidn::newCUDADevice(0,(cudaStream_t)st);if(od){od.commit();const char*e;odGpu=od.getError(e)==oidn::Error::None;}}catch(...){}
    if(!odGpu){printf("note: no GPU version of Open Image Denoise found, denoising on the CPU\n");od=oidn::newDevice(oidn::DeviceType::CPU);od.commit();}}
  std::string name()override{return nm;}
  void*alloc(size_t n)override{CUdeviceptr p=0;CUresult r=cuMemAlloc(&p,n);if(r){char b[128];snprintf(b,128,"out of video memory (%.2f GB in use, %.2f GB more needed)",mem/1073741824.,n/1073741824.);throw GpuError(b);}sz[(void*)p]=n;mem+=n;return (void*)p;}
  void free(void*p)override{if(!p)return;cuStreamSynchronize(st);auto i=sz.find(p);if(i==sz.end())return;mem-=i->second;sz.erase(i);cuMemFree(D(p));}
  void upload(void*d,const void*s,size_t n)override{if(n)cu(cuHtoD(D(d),s,n),"upload");} void download(void*d,const void*s,size_t n)override{cu(cuStreamSynchronize(st),"rendering");if(n)cu(cuDtoH(d,D(s),n),"download");}
  size_t used()override{return mem;} size_t avail()override{size_t f=0,t=0;cu(cuMemGetInfo(&f,&t),"cuMemGetInfo");return f;}
  // one structure per mesh, built in batches and then compacted into tightly packed blocks
  void buildMeshes(const std::vector<GMesh>&m,const std::vector<size_t>&nv)override{size_t n=m.size();gas.assign(n,0);const unsigned gf=OPTIX_GEOMETRY_FLAG_DISABLE_ANYHIT;OptixAccelBuildOptions bo={};bo.buildFlags=OPTIX_BUILD_FLAG_ALLOW_COMPACTION|OPTIX_BUILD_FLAG_PREFER_FAST_TRACE;bo.operation=OPTIX_BUILD_OPERATION_BUILD;bo.motionOptions.numKeys=1;
    auto up=[](size_t b){return (b+127)/128*128;};std::vector<OptixBuildInput> in(n);std::vector<CUdeviceptr> vb(n);std::vector<OptixAccelBufferSizes> bs(n);for(size_t i=0;i<n;i++){if(!m[i].nT)continue;vb[i]=D(m[i].P);auto&b=in[i];b={};b.type=OPTIX_BUILD_INPUT_TYPE_TRIANGLES;auto&t=b.triangleArray;t.vertexFormat=OPTIX_VERTEX_FORMAT_FLOAT3;t.vertexStrideInBytes=12;t.numVertices=(unsigned)nv[i];t.vertexBuffers=&vb[i];t.indexFormat=OPTIX_INDICES_FORMAT_UNSIGNED_INT3;t.indexStrideInBytes=12;t.numIndexTriplets=m[i].nT;t.indexBuffer=D(m[i].I);t.flags=&gf;t.numSbtRecords=1;ox(optixAccelComputeMemoryUsage(oc,&bo,&b,1,&bs[i]),"optixAccelComputeMemoryUsage");}
    const size_t BATCH=256u<<20;for(size_t a=0;a<n;){size_t out=0,tmp=0,e=a;while(e<n&&(e==a||out+up(bs[e].outputSizeInBytes)<=BATCH)){if(m[e].nT){out+=up(bs[e].outputSizeInBytes);tmp=std::max(tmp,(size_t)bs[e].tempSizeInBytes);}e++;}if(!out){a=e;continue;}
      char*o=(char*)alloc(out),*t=(char*)alloc(tmp),*cs=(char*)alloc((e-a)*8);std::vector<OptixTraversableHandle> h(e-a,0);size_t at=0;for(size_t i=a;i<e;i++){if(!m[i].nT)continue;OptixAccelEmitDesc em={};em.type=OPTIX_PROPERTY_TYPE_COMPACTED_SIZE;em.result=D(cs+(i-a)*8);ox(optixAccelBuild(oc,st,&bo,&in[i],1,D(t),tmp,D(o+at),bs[i].outputSizeInBytes,&h[i-a],&em,1),"optixAccelBuild");at+=up(bs[i].outputSizeInBytes);}
      std::vector<uint64_t> c(e-a,0);download(c.data(),cs,(e-a)*8);size_t tot=0;for(size_t i=a;i<e;i++)if(m[i].nT)tot+=up(c[i-a]);free(t);char*k=(char*)alloc(tot);at=0;for(size_t i=a;i<e;i++)if(m[i].nT){ox(optixAccelCompact(oc,st,h[i-a],D(k+at),up(c[i-a]),&gas[i]),"optixAccelCompact");at+=up(c[i-a]);}
      cu(cuStreamSynchronize(st),"compaction");free(o);free(cs);a=e;}}
  void grow(void*&p,size_t&cap,size_t n){if(n<=cap)return;free(p);p=nullptr;cap=0;p=alloc(n+n/4);cap=n+n/4;}
  unsigned long long place(FrameState&fs,const GInst*,const std::vector<uint8_t>&mask,const std::vector<int>&mesh)override{std::vector<OptixInstance> v;v.reserve(mask.size());for(size_t i=0;i<mask.size();i++){if(!mask[i]||!gas[mesh[i]])continue;OptixInstance o={};const Xf&x=fs.xf[i];float t[12]={x.X.x,x.Y.x,x.Z.x,x.T.x,x.X.y,x.Y.y,x.Z.y,x.T.y,x.X.z,x.Y.z,x.Z.z,x.T.z};memcpy(o.transform,t,48);o.instanceId=(unsigned)i;o.visibilityMask=mask[i];o.traversableHandle=gas[mesh[i]];v.push_back(o);}
    if(v.empty())return 0;cu(cuStreamSynchronize(st),"rendering");grow(iasIn,iasInN,v.size()*sizeof(OptixInstance));upload(iasIn,v.data(),v.size()*sizeof(OptixInstance));OptixBuildInput in={};in.type=OPTIX_BUILD_INPUT_TYPE_INSTANCES;in.instanceArray.instances=D(iasIn);in.instanceArray.numInstances=(unsigned)v.size();
    OptixAccelBuildOptions bo={};bo.buildFlags=OPTIX_BUILD_FLAG_PREFER_FAST_TRACE;bo.operation=OPTIX_BUILD_OPERATION_BUILD;bo.motionOptions.numKeys=1;OptixAccelBufferSizes b;ox(optixAccelComputeMemoryUsage(oc,&bo,&in,1,&b),"optixAccelComputeMemoryUsage");grow(iasTmp,iasTmpN,b.tempSizeInBytes);grow(ias,iasN,b.outputSizeInBytes);OptixTraversableHandle h=0;ox(optixAccelBuild(oc,st,&bo,&in,1,D(iasTmp),iasTmpN,D(ias),iasN,&h,nullptr,0),"optixAccelBuild");return h;}
  // Windows stops a program whose GPU job runs for more than about two seconds, so the heavy kernel goes out in bands sized to stay well below that
  void launch(GpuKernel k,int w,int h,GParams&p)override{int nb=k==KN_Light?std::min(bands,h):1;double worst=0;for(int b=0;b<nb;b++){int y0=(int)((long long)h*b/nb),y1=(int)((long long)h*(b+1)/nb);p.y0=y0;CUdeviceptr at=D((char*)params+PS*slot);if(++slot==SLOTS){slot=0;cu(cuStreamSynchronize(st),"rendering");}
      cu(cuHtoDAsync(at,&p,sizeof p,st),"upload");auto t0=clk::now();ox(optixLaunch(pipe,st,at,sizeof p,&sbt[k],w,y1-y0,1),"optixLaunch");if(k==KN_Light){cu(cuStreamSynchronize(st),"rendering");worst=std::max(worst,since(t0));}}
    p.y0=0;if(k==KN_Light&&p.pn==std::min(GCHUNK,p.cur.spp)){double want=nb*worst/.35;bands=std::clamp((int)std::ceil(want),std::max(1,nb/2),64);}}
  void denoise(float*c,float*a,float*n,float*o,int W,int H,int q,float scale)override{size_t B=(size_t)W*H*12;static Buf<float> hc,ha,hn,ho;float*C=c,*A=a,*N=n,*O=o;if(!odGpu){for(auto*x:{&hc,&ha,&hn,&ho})x->alloc((size_t)W*H*3);download(hc.p,c,B);download(ha.p,a,B);download(hn.p,n,B);C=hc.p;A=ha.p;N=hn.p;O=ho.p;}
    if(!of){of=od.newFilter("RT");of.set("hdr",true);of.set("cleanAux",true);of.set("quality",q==0?oidn::Quality::Fast:q==1?oidn::Quality::Balanced:oidn::Quality::High);of.set("maxMemoryMB",1500);}
    auto F3=oidn::Format::Float3;of.setImage("color",C,F3,W,H);of.setImage("albedo",A,F3,W,H);of.setImage("normal",N,F3,W,H);of.setImage("output",O,F3,W,H);of.set("inputScale",scale);of.commit();of.execute();const char*e;if(od.getError(e)!=oidn::Error::None)throw GpuError(std::string("denoiser: ")+e);if(!odGpu)upload(o,ho.p,B);}
  void finish()override{cu(cuStreamSynchronize(st),"rendering");} };
std::unique_ptr<GpuDevice> newCudaDevice(const std::vector<GpuMat>&mats){return std::make_unique<CudaDevice>(mats);}
}
#endif
