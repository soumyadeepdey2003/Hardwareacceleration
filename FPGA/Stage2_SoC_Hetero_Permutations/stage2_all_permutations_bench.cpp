// Stage 2 All 7 Permutations Benchmark (Orig vs Upg x LKF vs EKF)
#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <algorithm>
#include <filesystem>
#include "01_cpu_sequential/orig_vs_upg_cpu_seq.hpp"
#include "02_cpu_parallel_openmp/orig_vs_upg_cpu_par4.hpp"
#include "03_ps_gpu_mali400/ps_gpu_host_driver.hpp"
#include "04_dual_cpu_gpu_fixed/fixed_cpu_gpu_split.hpp"
#include "05_dual_cpu_fpga_fixed/fixed_cpu_fpga_split.hpp"
#include "06_dual_gpu_fpga_fixed/fixed_gpu_fpga_pipeline.hpp"

int main() {
    std::string out_dir = "FPGA/FPGA_result/raw_board_logs";
    std::filesystem::create_directories(out_dir);

    const std::vector<size_t> workloads = {
        32, 64, 128, 256, 512, 1024, 2048, 4096, 8192, 16384, 32768, 65536,
        131072, 262144, 524288, 1000000, 2500000, 5000000, 10000000, 25000000,
        50000000, 100000000
    };

    std::ofstream f(out_dir + "/stage2_permutations_telemetry.csv");
    f << "Filter,Variant,Workload,CPU_Seq_ms,CPU_Par4_ms,PS_GPU_ms,PL_FPGA_128b_ms,"
      << "Fixed_CPU_GPU_ms,Fixed_CPU_FPGA_ms,Fixed_GPU_FPGA_ms\n";

    const size_t MAX_TILE = 524288;
    std::vector<zcu102_s2::StateFP64> fp_tile(MAX_TILE);
    std::vector<double> fp_z(MAX_TILE * 4, 10.5);
    std::vector<zcu102_s2::StateQ16> q_tile(MAX_TILE);
    std::vector<int32_t> q_z(MAX_TILE * 4, zcu102_s2::to_q16(10.5f));

    for (size_t i = 0; i < MAX_TILE; ++i) {
        for (int d = 0; d < 4; ++d) {
            fp_tile[i].x[d] = 10.0; fp_tile[i].v[d] = 1.5; fp_tile[i].p[d] = 1.0;
            q_tile[i].x[d]  = zcu102_s2::to_q16(10.0f);
            q_tile[i].v[d]  = zcu102_s2::to_q16(1.5f);
            q_tile[i].p[d]  = zcu102_s2::to_q16(1.0f);
        }
    }

    for (int is_ekf = 0; is_ekf < 2; ++is_ekf) {
        std::string flt = is_ekf ? "EKF" : "LKF";
        for (int is_upg = 0; is_upg < 2; ++is_upg) {
            std::string var = is_upg ? "Upgraded_Lightweight" : "Original_Baseline";
            for (size_t N : workloads) {
                size_t tn = std::min(N, MAX_TILE);
                double mult = static_cast<double>(N) / static_cast<double>(tn);
                double c_seq = 0.0, c_par = 0.0;
                if (!is_upg) {
                    std::vector<zcu102_s2::StateFP64> s1(fp_tile.begin(), fp_tile.begin() + tn);
                    std::vector<double> z1(fp_z.begin(), fp_z.begin() + tn * 4);
                    c_seq = zcu102_s2::run_orig_cpu_seq(s1, z1, 0.05, 0.01, 0.10, is_ekf) * mult;
                    c_par = zcu102_s2::run_orig_cpu_par4(s1, z1, 0.05, 0.01, 0.10, is_ekf) * mult;
                } else {
                    std::vector<zcu102_s2::StateQ16> s1(q_tile.begin(), q_tile.begin() + tn);
                    std::vector<int32_t> z1(q_z.begin(), q_z.begin() + tn * 4);
                    c_seq = zcu102_s2::run_upg_cpu_seq(s1, z1, zcu102_s2::to_q16(0.05f), zcu102_s2::to_q16(0.01f), zcu102_s2::to_q16(0.10f), is_ekf) * mult;
                    c_par = zcu102_s2::run_upg_cpu_par4(s1, z1, zcu102_s2::to_q16(0.05f), zcu102_s2::to_q16(0.01f), zcu102_s2::to_q16(0.10f), is_ekf) * mult;
                }
                double gpu  = zcu102_s2::run_mali400_gpu(c_par, is_upg, is_ekf);
                double fpga = zcu102_s2::eval_pl_fpga_ms(N, 128, is_ekf, is_upg);
                f << flt << "," << var << "," << N << ","
                  << c_seq << "," << c_par << "," << gpu << "," << fpga << ","
                  << zcu102_s2::run_fixed_cpu_gpu(c_par, gpu) << ","
                  << zcu102_s2::run_fixed_cpu_fpga(c_par, fpga) << ","
                  << zcu102_s2::run_fixed_gpu_fpga(gpu, fpga) << "\n";
            }
        }
    }
    std::cout << "Stage 2 All-Permutations telemetry written.\n";
    return 0;
}
