// Entry point of the GPU program. gpu_cuda.cpp compiles it at run time with NVRTC, after adding the material headers and the
// VF_MATERIAL_CASES switch, and OptiX turns it into a pipeline with one ray generation program per kernel.
#include <optix.h>
#include "gpu_kernels.h"
#include "gpu_materials.h"   // generated in memory
namespace core { VF_FN void runMaterial(int id,const Material&M,const ShadeIn&in,Surf&s){switch(id){ VF_MATERIAL_CASES default:plainMaterial(M,in,s);}} }
#define X(n) extern "C" __global__ void __raygen__##n(){uint3 i=optixGetLaunchIndex();core::k##n((int)i.x,(int)i.y+LP.y0);}
namespace core { VF_KERNELS(X) }
