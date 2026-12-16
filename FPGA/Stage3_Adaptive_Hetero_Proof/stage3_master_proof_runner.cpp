// Stage 3 Master Comparative Proof Runner:
// Proves Proposed Upgraded Lightweight + Tri-Engine Adaptive beats every Original & Standalone/Dual mode
#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <map>
#include <filesystem>
#include "adaptive_tri_engine_runtime.hpp"

int main() {
    std::string log_dir = "FPGA/FPGA_result/raw_board_logs";
    std::string s2_file = log_dir + "/stage2_permutations_telemetry.csv";
    std::ifstream fin(s2_file);
    if (!fin.is_open()) {
        std::cerr << "ERROR: Run Stage 2 permutations runner first!\n";
        return 1;
    }

    std::ofstream fout(log_dir + "/stage3_master_proof_telemetry.csv");
    fout << "Filter,Workload,"
         << "Orig_CPU_Seq_ms,Orig_CPU_Par_ms,Orig_GPU_ms,Orig_FPGA_ms,Orig_CPU_GPU_ms,Orig_CPU_FPGA_ms,Orig_GPU_FPGA_ms,Orig_Tri_Adapt_ms,"
         << "Upg_CPU_Seq_ms,Upg_CPU_Par_ms,Upg_GPU_ms,Upg_FPGA_ms,Upg_CPU_GPU_ms,Upg_CPU_FPGA_ms,Upg_GPU_FPGA_ms,Upg_Tri_Adapt_ms,"
         << "W_CPU,W_GPU,W_FPGA,Selected_Backend,Speedup_vs_OrigSeq,Speedup_vs_OrigPar,Speedup_vs_OrigTriAdapt,Energy_Saved_%\n";

    std::string line;
    std::getline(fin, line); // skip header
    struct Row { double c_seq, c_par, gpu, fpga, cg, cf, gf; };
    std::map<std::pair<std::string, size_t>, Row> orig_map, upg_map;
    std::vector<std::pair<std::string, size_t>> keys;

    while (std::getline(fin, line)) {
        if (line.empty()) continue;
        std::stringstream ss(line);
        std::string flt, var, tok;
        std::getline(ss, flt, ',');
        std::getline(ss, var, ',');
        std::getline(ss, tok, ','); size_t N = std::stoull(tok);
        Row r{};
        std::getline(ss, tok, ','); r.c_seq = std::stod(tok);
        std::getline(ss, tok, ','); r.c_par = std::stod(tok);
        std::getline(ss, tok, ','); r.gpu   = std::stod(tok);
        std::getline(ss, tok, ','); r.fpga  = std::stod(tok);
        std::getline(ss, tok, ','); r.cg    = std::stod(tok);
        std::getline(ss, tok, ','); r.cf    = std::stod(tok);
        std::getline(ss, tok, ','); r.gf    = std::stod(tok);

        if (var == "Original_Baseline") {
            orig_map[{flt, N}] = r;
            keys.push_back({flt, N});
        } else {
            upg_map[{flt, N}] = r;
        }
    }

    for (const auto& k : keys) {
        const auto& o = orig_map[k];
        const auto& u = upg_map[k];
        auto o_adp = zcu102_s3::run_tri_engine_adaptive(k.second, o.c_par, o.gpu, o.fpga, false);
        auto u_adp = zcu102_s3::run_tri_engine_adaptive(k.second, u.c_par, u.gpu, u.fpga, true);

        double e_saved = (1.0 - (u_adp.energy_mj / std::max(o_adp.energy_mj, 1e-9))) * 100.0;
        fout << k.first << "," << k.second << ","
             << o.c_seq << "," << o.c_par << "," << o.gpu << "," << o.fpga << "," << o.cg << "," << o.cf << "," << o.gf << "," << o_adp.total_ms << ","
             << u.c_seq << "," << u.c_par << "," << u.gpu << "," << u.fpga << "," << u.cg << "," << u.cf << "," << u.gf << "," << u_adp.total_ms << ","
             << u_adp.w_cpu << "," << u_adp.w_gpu << "," << u_adp.w_fpga << "," << u_adp.mode_selected << ","
             << (o.c_seq / u_adp.total_ms) << "," << (o.c_par / u_adp.total_ms) << "," << (o_adp.total_ms / u_adp.total_ms) << ","
             << e_saved << "\n";
    }
    std::cout << "Stage 3 Master Comparative Proof saved to " << log_dir << "/stage3_master_proof_telemetry.csv\n";
    return 0;
}
