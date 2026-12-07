#include "measurement_exporter.hpp"

#include <fstream>
#include <iomanip>

namespace kf::detection {

bool MeasurementExporter::export_csv(
    const std::string& output_path,
    const std::vector<ExportRecord>& records
) {
    std::ofstream out(output_path, std::ios::out | std::ios::trunc);
    if (!out.is_open()) {
        return false;
    }

    out << "frame_index,timestamp_sec,x,y,z,range,azimuth,elevation\n";
    out << std::fixed << std::setprecision(8);

    for (const auto& r : records) {
        out << r.frame_index << ','
            << r.timestamp_sec << ','
            << r.lkf_measurement.position[0] << ','
            << r.lkf_measurement.position[1] << ','
            << r.lkf_measurement.position[2] << ','
            << r.ekf_measurement.value[0] << ','
            << r.ekf_measurement.value[1] << ','
            << r.ekf_measurement.value[2] << '\n';
    }

    return out.good();
}

} // namespace kf::detection
