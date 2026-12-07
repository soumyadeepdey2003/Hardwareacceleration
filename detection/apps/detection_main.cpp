#include "detector.hpp"
#include "measurement_converter.hpp"
#include "measurement_exporter.hpp"
#include "video_reader.hpp"

#include <iostream>
#include <string>
#include <vector>

int main(int argc, char** argv) {
    const std::string source = (argc > 1) ? argv[1] : "synthetic";
    const std::string output_csv = (argc > 2) ? argv[2] : "results/detected_measurements.csv";

    kf::detection::VideoReader reader;
    if (!reader.open(source, 640, 480, 30.0)) {
        std::cerr << "Failed to open video source: " << source << '\n';
        return 1;
    }

    kf::detection::ObjectDetector detector;
    kf::detection::MeasurementConverter converter;
    std::vector<kf::detection::ExportRecord> records;

    kf::detection::FrameData frame;
    while (reader.read_next(frame)) {
        const auto detections = detector.detect(frame);
        for (const auto& det : detections) {
            kf::detection::ExportRecord rec{};
            rec.frame_index = det.frame_index;
            rec.timestamp_sec = det.timestamp_sec;
            rec.lkf_measurement = converter.to_lkf_measurement(det);
            rec.ekf_measurement = converter.to_ekf_measurement(det);
            records.push_back(rec);
        }
    }

    if (!kf::detection::MeasurementExporter::export_csv(output_csv, records)) {
        std::cerr << "Failed to export measurements to: " << output_csv << '\n';
        return 1;
    }

    std::cout << "Exported " << records.size() << " detections to " << output_csv << '\n';
    return 0;
}
