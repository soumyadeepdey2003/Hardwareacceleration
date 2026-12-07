#include "calibration/calibration_report.hpp"

#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>

namespace kf::calibration {

std::string format_calibration_markdown(const CalibrationReport& report) {
    std::ostringstream out;
    out << "# Hardware Calibration & Crossover Report\n\n";
    out << "- **CPU Hardware Threads:** " << report.device.cpu_hardware_threads << "\n";
    out << "- **OpenMP Max Threads:** " << report.device.openmp_max_threads << "\n";
    out << "- **CUDA Available:** " << (report.device.cuda_available ? "Yes" : "No") << "\n";
    if (report.device.cuda_available) {
        out << "- **GPU Device:** " << report.device.gpu_name
            << " (" << report.device.gpu_sm_count << " SMs)\n";
    }
    out << "\n## Crossover Summary\n\n";
    out << "| Filter | CPU Parallel Crossover | GPU Kernel Crossover | GPU End-to-End Crossover | Recommendation |\n";
    out << "|---|---:|---:|---:|---|\n";

    auto append_x = [&out](const CrossoverSummary& x) {
        out << "| " << x.filter_label
            << " | " << x.cpu_parallel_crossover_batch
            << " | " << x.gpu_kernel_crossover_batch
            << " | " << x.gpu_end_to_end_crossover_batch
            << " | " << x.recommendation << " |\n";
    };
    append_x(report.lkf_original_crossover);
    append_x(report.lkf_upgraded_crossover);
    append_x(report.ekf_original_crossover);
    append_x(report.ekf_upgraded_crossover);

    out << "\n## Batch Timing Table (ms)\n\n";
    out << "| Filter | Batch | CPU Seq | CPU Parallel | GPU Kernel | GPU E2E |\n";
    out << "|---|---:|---:|---:|---:|---:|\n";
    out << std::fixed << std::setprecision(4);

    auto append_pts = [&out](const char* name, const std::vector<BatchTimingPoint>& pts) {
        for (const auto& p : pts) {
            out << "| " << name
                << " | " << p.batch_size
                << " | " << p.cpu_sequential_ms
                << " | " << p.cpu_parallel_ms
                << " | " << p.gpu_kernel_ms
                << " | " << p.gpu_end_to_end_ms << " |\n";
        }
    };
    append_pts("LKF Original", report.lkf_original_points);
    append_pts("LKF Upgraded", report.lkf_upgraded_points);
    append_pts("EKF Original", report.ekf_original_points);
    append_pts("EKF Upgraded", report.ekf_upgraded_points);

    return out.str();
}

std::string format_calibration_json(const CalibrationReport& report) {
    std::ostringstream out;
    out << std::fixed << std::setprecision(6);
    out << "{\n";
    out << "  \"device\": {\n";
    out << "    \"cpu_hardware_threads\": " << report.device.cpu_hardware_threads << ",\n";
    out << "    \"openmp_max_threads\": " << report.device.openmp_max_threads << ",\n";
    out << "    \"cuda_available\": " << (report.device.cuda_available ? "true" : "false") << ",\n";
    out << "    \"gpu_name\": \"" << report.device.gpu_name << "\",\n";
    out << "    \"gpu_sm_count\": " << report.device.gpu_sm_count << "\n";
    out << "  },\n";

    auto write_x = [&out](const char* key, const CrossoverSummary& x, bool comma) {
        out << "  \"" << key << "\": {\n";
        out << "    \"cpu_parallel_crossover_batch\": " << x.cpu_parallel_crossover_batch << ",\n";
        out << "    \"gpu_kernel_crossover_batch\": " << x.gpu_kernel_crossover_batch << ",\n";
        out << "    \"gpu_end_to_end_crossover_batch\": " << x.gpu_end_to_end_crossover_batch << ",\n";
        out << "    \"recommendation\": \"" << x.recommendation << "\"\n";
        out << "  }" << (comma ? "," : "") << "\n";
    };

    write_x("lkf_original_crossover", report.lkf_original_crossover, true);
    write_x("lkf_upgraded_crossover", report.lkf_upgraded_crossover, true);
    write_x("ekf_original_crossover", report.ekf_original_crossover, true);
    write_x("ekf_upgraded_crossover", report.ekf_upgraded_crossover, false);
    out << "}\n";
    return out.str();
}

bool write_calibration_markdown(const std::string& path, const CalibrationReport& report) {
    std::filesystem::path p(path);
    if (p.has_parent_path()) {
        std::error_code ec;
        std::filesystem::create_directories(p.parent_path(), ec);
    }
    std::ofstream f(path, std::ios::out | std::ios::trunc);
    if (!f.is_open()) return false;
    f << format_calibration_markdown(report);
    return f.good();
}

bool write_calibration_json(const std::string& path, const CalibrationReport& report) {
    std::filesystem::path p(path);
    if (p.has_parent_path()) {
        std::error_code ec;
        std::filesystem::create_directories(p.parent_path(), ec);
    }
    std::ofstream f(path, std::ios::out | std::ios::trunc);
    if (!f.is_open()) return false;
    f << format_calibration_json(report);
    return f.good();
}

} // namespace kf::calibration
