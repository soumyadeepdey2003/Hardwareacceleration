#include "adaptive/switching_policy.hpp"

#include <cmath>

namespace kf {
namespace adaptive {

SwitchingPolicy::SwitchingPolicy(
    double switching_margin
)
    : switching_margin_(0.10),
      current_device_(ExecutionDevice::UNAVAILABLE) {

    configure(switching_margin);
}

bool SwitchingPolicy::configure(
    double switching_margin
) noexcept {

    if (!std::isfinite(switching_margin) ||
        switching_margin < 0.0 ||
        switching_margin >= 1.0) {
        return false;
    }

    switching_margin_ = switching_margin;
    return true;
}

ExecutionDevice SwitchingPolicy::choose(
    const DeviceCost& cpu_cost,
    const DeviceCost& gpu_cost
) noexcept {

    if (!cpu_cost.valid && !gpu_cost.valid) {
        return ExecutionDevice::UNAVAILABLE;
    }

    if (!cpu_cost.valid) {
        current_device_ = ExecutionDevice::GPU;
        return current_device_;
    }

    if (!gpu_cost.valid) {
        current_device_ = ExecutionDevice::CPU;
        return current_device_;
    }

    const double cpu =
        cpu_cost.estimated_total_ms;

    const double gpu =
        gpu_cost.estimated_total_ms;

    if (!std::isfinite(cpu) ||
        !std::isfinite(gpu) ||
        cpu < 0.0 ||
        gpu < 0.0) {
        return ExecutionDevice::UNAVAILABLE;
    }

    // Initial decision: select the lower estimated cost.
    if (current_device_ == ExecutionDevice::UNAVAILABLE) {

        current_device_ =
            (gpu < cpu)
            ? ExecutionDevice::GPU
            : ExecutionDevice::CPU;

        return current_device_;
    }

    // Switch CPU -> GPU only when GPU offers
    // sufficient predicted improvement.
    if (current_device_ == ExecutionDevice::CPU) {

        if (gpu < (1.0 - switching_margin_) * cpu) {
            current_device_ = ExecutionDevice::GPU;
        }

        return current_device_;
    }

    // Switch GPU -> CPU only when CPU offers
    // sufficient predicted improvement.
    if (current_device_ == ExecutionDevice::GPU) {

        if (cpu < (1.0 - switching_margin_) * gpu) {
            current_device_ = ExecutionDevice::CPU;
        }

        return current_device_;
    }

    return ExecutionDevice::UNAVAILABLE;
}

ExecutionDevice SwitchingPolicy::current_device() const noexcept {
    return current_device_;
}

void SwitchingPolicy::reset() noexcept {
    current_device_ = ExecutionDevice::UNAVAILABLE;
}

} // namespace adaptive
} // namespace kf
