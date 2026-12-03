#ifndef KF_ADAPTIVE_CALIBRATION_DATABASE_HPP
#define KF_ADAPTIVE_CALIBRATION_DATABASE_HPP

#include "adaptive/adaptive_types.hpp"
#include "adaptive/workload_signature.hpp"

#include <cstddef>
#include <mutex>
#include <vector>

namespace kf {
namespace adaptive {

struct CalibrationRecord {
    WorkloadSignature signature;

    PerformanceObservation observation;

    bool valid = false;
};

class CalibrationDatabase {
public:

    explicit CalibrationDatabase(
        std::size_t maximum_records = 20000
    );

    bool record(
        const WorkloadSignature& signature,
        const PerformanceObservation& observation
    );

    bool estimate(
        const WorkloadSignature& signature,
        ExecutionDevice device,
        double& predicted_ms,
        double& confidence
    ) const;

    std::size_t size() const;

    void clear();

private:

    std::size_t maximum_records_;

    mutable std::mutex mutex_;

    std::vector<CalibrationRecord> records_;

};

}
}

#endif