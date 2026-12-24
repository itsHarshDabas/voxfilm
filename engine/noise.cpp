#include "vf.h"
#define VF_NOISE
namespace vf{
std::vector<Shot>& shots(){static std::vector<Shot> s;return s;}
std::vector<GpuMat>& gpuMaterials(){static std::vector<GpuMat> m;return m;}
#include "noise.inl"
}
