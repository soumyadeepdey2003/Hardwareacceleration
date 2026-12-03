#include "adaptive/device_selector.hpp"

#include <cmath>

namespace kf {
namespace adaptive {

DeviceSelector::DeviceSelector(
    double switching_margin
)
    : switching_policy_(switching_margin) {
}

bool DeviceSelector::select(
    const DeviceCost& cpu_cost,
    const DeviceCost& gpu_cost,
    ExecutionDecision& output
) {

    output = ExecutionDecision{};

    const ExecutionDevice selected =
        switching_policy_.choose(cpu_cost, gpu_cost);

    if (selected == ExecutionDevice::UNAVAILABLE) {
        return false;
    }

    double predicted_ms = 0.0;

    if (selected == ExecutionDevice::CPU) {
        predicted_ms = cpu_cost.estimated_total_ms;
    } else {
        predicted_ms = gpu_cost.estimated_total_ms;
    }

    if (!std::isfinite(predicted_ms) ||
        predicted_ms < 0.0) {
        return false;
    }

    output.selected_device = selected;

    // One backend executes the complete batch.
    // This is intentional: arbitrary CPU/GPU partitioning
    // is not part of this initial adaptive implementation.
    output.cpu_tracks = 0;
    output.gpu_tracks = 0;

    output.predicted_execution_ms = predicted_ms;
    output.valid = true;

    return true;
}

ExecutionDevice DeviceSelector::current_device() const noexcept {
    return switching_policy_.current_device();
}

void DeviceSelector::reset() noexcept {
    switching_policy_.reset();
}

} // namespace adaptive
} // namespace kf
