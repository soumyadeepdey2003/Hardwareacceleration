#include "detector.hpp"
#include "measurement_converter.hpp"
#include "measurement_exporter.hpp"
#include "video_reader.hpp"
#include "lkf/upgraded/lkf_upgraded.hpp"
#include "ekf/upgraded/ekf_upgraded.hpp"

#include <cmath>
#include <filesystem>
#include <iostream>
#include <vector>

int main() {
    kf::detection::VideoReader reader;
    if (!reader.open("synthetic", 640, 480, 30.0)) {
        std::cerr << "[FAIL] VideoReader failed to open synthetic stream\n";
        return 1;
    }

    kf::detection::ObjectDetector detector;
    kf::detection::MeasurementConverter converter;
    std::vector<kf::detection::ExportRecord> records;

    kf::lkf::upgraded::Track lkf_track{};
    kf::common::EkfTrack ekf_track{};
    bool initialized = false;

    const kf::lkf::upgraded::Parameters lkf_params{1.0 / 30.0, 1.5};
    const kf::ekf::upgraded::Parameters ekf_params{1.0 / 30.0, 1.5};

    kf::detection::FrameData frame;
    for (int f = 0; f < 30; ++f) {
        if (!reader.read_next(frame)) {
            std::cerr << "[FAIL] VideoReader ended early at frame " << f << "\n";
            return 1;
        }
        const auto dets = detector.detect(frame);
        if (dets.empty()) {
            std::cerr << "[FAIL] ObjectDetector missed synthetic target at frame " << f << "\n";
            return 1;
        }

        const auto& det = dets.front();
        const auto lkf_m = converter.to_lkf_measurement(det);
        const auto ekf_m = converter.to_ekf_measurement(det);

        if (!initialized) {
            lkf_track.state.x = {lkf_m.position[0], lkf_m.position[1], lkf_m.position[2], 0.0, 0.0, 0.0};
            lkf_track.covariance.A = {1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0};
            lkf_track.covariance.D = {4.0, 0.0, 0.0, 0.0, 4.0, 0.0, 0.0, 0.0, 4.0};

            ekf_track.state.value = lkf_track.state.x;
            ekf_track.covariance = lkf_track.covariance;
            initialized = true;
        } else {
            if (!kf::lkf::upgraded::upgraded_sequential_step(lkf_track, lkf_m, lkf_params)) {
                std::cerr << "[FAIL] LKF step failed on detected measurement\n";
                return 1;
            }
            if (!kf::ekf::upgraded::upgraded_sequential_step(ekf_track, ekf_m, ekf_params)) {
                std::cerr << "[FAIL] EKF step failed on detected measurement\n";
                return 1;
            }
        }

        records.push_back({det.frame_index, det.timestamp_sec, lkf_m, ekf_m});
    }

    const std::string csv_path = "results/test_detection_output.csv";
    std::filesystem::create_directories("results");
    if (!kf::detection::MeasurementExporter::export_csv(csv_path, records)) {
        std::cerr << "[FAIL] MeasurementExporter failed to write CSV\n";
        return 1;
    }

    const double pos_diff = std::hypot(
        lkf_track.state.x[0] - ekf_track.state.value[0],
        lkf_track.state.x[1] - ekf_track.state.value[1]);
    if (!std::isfinite(pos_diff) || pos_diff > 1.0) {
        std::cerr << "[FAIL] LKF vs EKF trajectory divergence on detection pipeline: " << pos_diff << "\n";
        return 1;
    }

    std::cout << "[PASS] End-to-end Detection -> Measurement -> LKF/EKF pipeline verified (frames="
              << records.size() << ", LKF/EKF agreement=" << pos_diff << " m)\n";
    return 0;
}
