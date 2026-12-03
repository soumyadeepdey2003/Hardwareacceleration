#include "adaptive/calibration_database.hpp"

#include <algorithm>
#include <cmath>

namespace kf {
namespace adaptive {

CalibrationDatabase::CalibrationDatabase(
    std::size_t maximum_records
)
    : maximum_records_(
        maximum_records == 0 ? 1 : maximum_records
      ) {
}

bool CalibrationDatabase::record(
    const WorkloadSignature& signature,
    const PerformanceObservation& observation
) {

    if (!WorkloadSignatureModel::validate(signature))
        return false;

    if (!observation.valid ||
        observation.track_count == 0 ||
        observation.execution_ms <= 0.0 ||
        !std::isfinite(observation.execution_ms) ||
        observation.device == ExecutionDevice::UNAVAILABLE ||
        observation.device == ExecutionDevice::HYBRID) {
        return false;
    }

    CalibrationRecord record;

    record.signature = signature;
    record.observation = observation;
    record.valid = true;

    std::lock_guard<std::mutex> lock(mutex_);

    records_.push_back(record);

    if (records_.size() > maximum_records_) {

        records_.erase(
            records_.begin(),
            records_.begin() +
            (records_.size() - maximum_records_)
        );
    }

    return true;
}

bool CalibrationDatabase::estimate(
    const WorkloadSignature& signature,
    ExecutionDevice device,
    double& predicted_ms,
    double& confidence
) const {

    predicted_ms = 0.0;
    confidence = 0.0;

    if (!WorkloadSignatureModel::validate(signature))
        return false;

    if (device != ExecutionDevice::CPU &&
        device != ExecutionDevice::GPU)
        return false;

    std::lock_guard<std::mutex> lock(mutex_);

    double weighted_time = 0.0;
    double total_weight = 0.0;

    std::size_t matches = 0;

    for (const auto& record : records_) {

        if (!record.valid ||
            record.observation.device != device)
            continue;

        if (!WorkloadSignatureModel::compatible(
                signature,
                record.signature))
            continue;

        const double ratio =
            WorkloadSignatureModel::workload_ratio(
                signature,
                record.signature
            );

        if (!std::isfinite(ratio) || ratio <= 0.0)
            continue;

        // Extrapolation is deliberately restricted.
        // Very distant measurements should not be trusted.
        if (ratio < 0.25 || ratio > 4.0)
            continue;

        const double estimate =
            record.observation.execution_ms * ratio;

        const double distance =
            std::abs(std::log(ratio));

        const double weight =
            1.0 / (1.0 + distance);

        weighted_time += estimate * weight;
        total_weight += weight;

        ++matches;
    }

    if (matches == 0 || total_weight <= 0.0)
        return false;

    predicted_ms = weighted_time / total_weight;

    // Confidence is based on the number of compatible
    // observations, not a claim of statistical certainty.
    confidence =
        std::min(0.95, 0.25 + 0.10 * matches);

    return std::isfinite(predicted_ms) &&
           predicted_ms > 0.0;
}

std::size_t CalibrationDatabase::size() const {

    std::lock_guard<std::mutex> lock(mutex_);

    return records_.size();
}

void CalibrationDatabase::clear() {

    std::lock_guard<std::mutex> lock(mutex_);

    records_.clear();
}

}
}