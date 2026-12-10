#pragma once

#include <cstddef>
#include <string>

namespace kf::calibration {

struct DeviceProfile {
    int openmp_max_threads = 1;
    std::string cpu_name = "Host CPU";
    unsigned int cpu_hardware_threads = 1;
    bool openmp_enabled = false;

    bool cuda_available = false;
    int cuda_device_count = 0;
    std::string gpu_name = "Unavailable";
    int gpu_sm_count = 0;
    std::size_t gpu_global_memory_bytes = 0;
    int gpu_compute_major = 0;
    int gpu_compute_minor = 0;
};

DeviceProfile detect_device_profile() noexcept;

} // namespace kf::calibration
