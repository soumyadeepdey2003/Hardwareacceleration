#include "calibration/device_profile.hpp"
#include "lkf/lkf_original_gpu.hpp"

#include <thread>

#ifdef _OPENMP
#include <omp.h>
#endif

#ifdef LKF_EKF_HAS_CUDA
#include <cuda_runtime.h>
#endif

namespace kf::calibration {

DeviceProfile detect_device_profile() noexcept {
    DeviceProfile profile{};
    const unsigned int hw = std::thread::hardware_concurrency();
    profile.cpu_hardware_threads = hw > 0 ? hw : 1u;

#ifdef _OPENMP
    profile.openmp_enabled = true;
    profile.cpu_name = "OpenMP Multi-Core CPU";
#else
    profile.openmp_enabled = false;
    profile.cpu_name = "Single-Threaded Host CPU";
#endif

#ifdef LKF_EKF_HAS_CUDA
    int device_count = 0;
    if (cudaGetDeviceCount(&device_count) == cudaSuccess && device_count > 0) {
        profile.cuda_available = true;
        profile.cuda_device_count = device_count;
        cudaDeviceProp prop{};
        if (cudaGetDeviceProperties(&prop, 0) == cudaSuccess) {
            profile.gpu_name = prop.name;
            profile.gpu_sm_count = prop.multiProcessorCount;
            profile.gpu_global_memory_bytes = prop.totalGlobalMem;
            profile.gpu_compute_major = prop.major;
            profile.gpu_compute_minor = prop.minor;
        }
    }
#else
    profile.cuda_available = kf::lkf::original::original_cuda_available();
    profile.cuda_device_count = profile.cuda_available ? 1 : 0;
#endif

    #ifdef _OPENMP
    profile.openmp_max_threads = omp_get_max_threads();
#else
    profile.openmp_max_threads = 1;
#endif
    return profile;
}

} // namespace kf::calibration
