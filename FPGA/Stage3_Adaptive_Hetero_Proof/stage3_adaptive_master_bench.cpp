// Stage 3 Master Comparative Proof Runner (All 11 Execution Modes x Orig/Upg x LKF/EKF)
#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <map>
#include <filesystem>
#include "01_adaptive_cpu_gpu/adaptive_cpu_gpu_scheduler.hpp"
#include "02_adaptive_cpu_fpga/adaptive_cpu_fpga_scheduler.hpp"
#include "03_adaptive_gpu_fpga/adaptive_gpu_fpga_scheduler.hpp"
#include "04_adaptive_tri_cpu_gpu_fpga/adaptive_tri_engine_scheduler.hpp"

int main() {
    std::string log_dir = "FPGA/FPGA_result/raw_board_logs";
    std::ifstream fin(log_dir + "/stage2_permutations_telemetry.csv");
    if (!fin.is_open()) { std::cerr << "Run Stage 2 first!\n"; return 1; }

    std::ofstream fout(log_dir + "/stage3_master_proof_telemetry.csv");
    fout << "Filter,Variant,Workload,CPU_Seq_ms,CPU_Par4_ms,PS_GPU_ms,PL_FPGA_ms,"
         << "Fixed_CPU_GPU_ms,Fixed_CPU_FPGA_ms,Fixed_GPU_FPGA_ms,"
         << "Adapt_CPU_GPU_ms,Adapt_CPU_FPGA_ms,Adapt_GPU_FPGA_ms,Adapt_Tri_CPU_GPU_FPGA_ms,"
         << "W_CPU,W_GPU,W_FPGA,Active_Backend,Energy_mJ\n";

    std::string line; std::getline(fin, line);
    while (std::getline(fin, line)) {
        if (line.empty()) continue;
        std::stringstream ss(line);
        std::string flt, var, tok;
        std::getline(ss, flt, ','); std::getline(ss, var, ',');
        std::getline(ss, tok, ','); size_t N = std::stoull(tok);
        double cs, cp, g, fp, fcg, fcf, fgf;
        std::getline(ss, tok, ','); cs  = std::stod(tok);
        std::getline(ss, tok, ','); cp  = std::stod(tok);
        std::getline(ss, tok, ','); g   = std::stod(tok);
        std::getline(ss, tok, ','); fp  = std::stod(tok);
        std::getline(ss, tok, ','); fcg = std::stod(tok);
        std::getline(ss, tok, ','); fcf = std::stod(tok);
        std::getline(ss, tok, ','); fgf = std::stod(tok);

        bool is_upg = (var == "Upgraded_Lightweight");
        double acg = zcu102_s3::run_adaptive_cpu_gpu(N, cp, g);
        double acf = zcu102_s3::run_adaptive_cpu_fpga(N, cp, fp);
        double agf = zcu102_s3::run_adaptive_gpu_fpga(N, g, fp);
        auto tri   = zcu102_s3::run_adaptive_tri_engine(N, cp, g, fp, is_upg);

        fout << flt << "," << var << "," << N << ","
             << cs << "," << cp << "," << g << "," << fp << ","
             << fcg << "," << fcf << "," << fgf << ","
             << acg << "," << acf << "," << agf << "," << tri.latency_ms << ","
             << tri.w_cpu << "," << tri.w_gpu << "," << tri.w_fpga << ","
             << tri.backend << "," << tri.energy_mj << "\n";
    }
    std::cout << "Stage 3 Master Proof telemetry written.\n";
    return 0;
}
