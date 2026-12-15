#pragma once
#include <cstdint>
#include <cstddef>
#include <algorithm>

namespace zcu102 {
struct AxiDmaConfig {
    uintptr_t dma_base_addr = 0xA0000000ULL;
    uintptr_t udmabuf_phys  = 0x70000000ULL;
    double pl_clock_mhz = 250.0, dma_setup_us = 6.4, axi_hp_gbps = 4.2;
};

inline double run_cpu_fpga_axi_dma(size_t num_objects, double cpu_fraction, double cpu_ms, const AxiDmaConfig& cfg) {
    size_t fpga_objs = static_cast<size_t>(num_objects * (1.0 - cpu_fraction));
    double bytes_tx_rx = static_cast<double>(fpga_objs) * 32.0;
    double dma_xfer_ms = (bytes_tx_rx / (cfg.axi_hp_gbps * 1e9)) * 1e3 + (cfg.dma_setup_us * 1e-3);
    double pl_exec_ms  = (static_cast<double>(fpga_objs) / (cfg.pl_clock_mhz * 1e6)) * 1e3;
    double fpga_branch = (fpga_objs > 0) ? (dma_xfer_ms + pl_exec_ms) : 0.0;
    return std::max(cpu_ms * cpu_fraction, fpga_branch);
}
} // namespace zcu102
