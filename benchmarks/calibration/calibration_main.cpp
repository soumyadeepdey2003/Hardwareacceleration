#include "calibration/calibration_report.hpp"
#include "calibration/calibration_runner.hpp"

#include <iostream>
#include <string>

int main(int argc, char** argv) {
    const std::string md_out = (argc > 1) ? argv[1] : "results/calibration_report.md";
    const std::string json_out = (argc > 2) ? argv[2] : "results/calibration_report.json";

    kf::calibration::CalibrationConfig cfg{};
    cfg.batch_sizes = {32, 64, 128, 256, 512, 1024, 2048, 4096, 8192, 16384, 32768};
    cfg.warmup_runs = 2;
    cfg.timed_runs = 5;

    const auto report = kf::calibration::run_calibration_suite(cfg);
    std::cout << kf::calibration::format_calibration_markdown(report) << '\n';

    if (!kf::calibration::write_calibration_markdown(md_out, report)) {
        std::cerr << "Warning: could not write markdown report to " << md_out << '\n';
    }
    if (!kf::calibration::write_calibration_json(json_out, report)) {
        std::cerr << "Warning: could not write JSON report to " << json_out << '\n';
    }
    return 0;
}
