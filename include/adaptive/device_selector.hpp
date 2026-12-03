#ifndef KF_ADAPTIVE_DEVICE_SELECTOR_HPP
#define KF_ADAPTIVE_DEVICE_SELECTOR_HPP

#include "adaptive/adaptive_types.hpp"
#include "adaptive/switching_policy.hpp"

namespace kf {
namespace adaptive {

class DeviceSelector {
public:

    explicit DeviceSelector(
        double switching_margin = 0.10
    );

    bool select(
        const DeviceCost& cpu_cost,
        const DeviceCost& gpu_cost,
        ExecutionDecision& output
    );

    ExecutionDevice current_device() const noexcept;

    void reset() noexcept;

private:

    SwitchingPolicy switching_policy_;

};

} // namespace adaptive
} // namespace kf

#endif
