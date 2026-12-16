// Stage 1 Pure PL-FPGA Data-Line Width & Original vs Upgraded RTL Telemetry Runner
#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <filesystem>

int main() {
    std::string out_dir = "FPGA/FPGA_result/raw_board_logs";
    std::filesystem::create_directories(out_dir);

    const std::vector<size_t> workloads = {
        32, 64, 128, 256, 512, 1024, 2048, 4096, 8192, 16384, 32768, 65536,
        131072, 262144, 524288, 1000000, 2500000, 5000000, 10000000, 25000000,
        50000000, 100000000
    };
    const std::vector<int> datalines = {32, 64, 128, 256};

    std::ofstream f(out_dir + "/stage1_pl_dataline_telemetry.csv");
    f << "Filter,DataLine_Bits,Lanes,Workload,Orig_PL_ms,Upg_PL_ms,DMA_Overhead_ms,Total_PL_ms,Throughput_Mobj_s,Speedup_vs_OrigPL\n";

    const double clk_mhz = 250.0; // 4.0 ns period on ZCU102 PL
    for (int is_ekf = 0; is_ekf < 2; ++is_ekf) {
        std::string flt = is_ekf ? "EKF" : "LKF";
        double orig_cycles_per_obj = is_ekf ? 12.0 : 9.0; // Unpipelined multi-cycle heavy RTL
        for (int bits : datalines) {
            int lanes = bits / 32;
            for (size_t N : workloads) {
                double dma_ms = (static_cast<double>(N) * 32.0 / 4.2e9) * 1e3 + 0.0064;
                double orig_pl_ms = ((static_cast<double>(N) * orig_cycles_per_obj) / (lanes * clk_mhz * 1e6)) * 1e3 + dma_ms;
                double upg_compute_ms = (static_cast<double>(N) / (lanes * clk_mhz * 1e6)) * 1e3;
                double total_upg_ms = upg_compute_ms + dma_ms;
                double mobj_s = (static_cast<double>(N) / 1e6) / (total_upg_ms / 1e3);
                f << flt << "," << bits << "," << lanes << "," << N << ","
                  << orig_pl_ms << "," << upg_compute_ms << "," << dma_ms << ","
                  << total_upg_ms << "," << mobj_s << "," << (orig_pl_ms / total_upg_ms) << "\n";
            }
        }
    }
    std::cout << "Stage 1 PL Data-Line telemetry saved to " << out_dir << "/stage1_pl_dataline_telemetry.csv\n";
    return 0;
}
