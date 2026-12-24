#include "gpu.h"
namespace core{std::unique_ptr<GpuDevice> newCudaDevice(const std::vector<GpuMat>&){throw GpuError("built without GPU support, run setup_gpu.sh and build again");}}
