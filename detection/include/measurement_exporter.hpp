#pragma once

#include "detector.hpp"
#include "common/lkf_types.hpp"
#include "ekf/ekf_types.hpp"

#include <string>
#include <vector>

namespace kf::detection {

struct ExportRecord {
    std::size_t frame_index = 0;
    double timestamp_sec = 0.0;
    kf::common::LkfMeasurement lkf_measurement{};
    kf::common::EkfMeasurement ekf_measurement{};
};

class MeasurementExporter {
public:
    static bool export_csv(
        const std::string& output_path,
        const std::vector<ExportRecord>& records
    );
};

} // namespace kf::detection
