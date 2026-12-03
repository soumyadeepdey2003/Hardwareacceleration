#ifndef KF_ADAPTIVE_SWITCHING_POLICY_HPP
#define KF_ADAPTIVE_SWITCHING_POLICY_HPP

#include "adaptive/adaptive_types.hpp"

namespace kf {
namespace adaptive {

class SwitchingPolicy {
public:

    explicit SwitchingPolicy(
        double switching_margin = 0.10
    );

    bool configure(
        double switching_margin
    ) noexcept;

    ExecutionDevice choose(
        const DeviceCost& cpu_cost,
        const DeviceCost& gpu_cost
    ) noexcept;

    ExecutionDevice current_device() const noexcept;

    void reset() noexcept;

private:

    double switching_margin_;

    ExecutionDevice current_device_;

};

} // namespace adaptive
} // namespace kf

#endif
