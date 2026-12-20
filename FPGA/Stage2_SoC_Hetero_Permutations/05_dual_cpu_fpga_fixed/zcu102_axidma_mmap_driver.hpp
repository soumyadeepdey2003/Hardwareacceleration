#pragma once
#include <cstdint>
#include <cstddef>
#include <iostream>
#ifdef __linux__
#include <fcntl.h>
#include <sys/mman.h>
#include <unistd.h>
#endif

namespace zcu102_hw {
// Default ZCU102 Vivado AXI4-Lite control base address & register offsets
// Matches FPGA/Stage1_Pure_PL_FPGA/rtl/01_axi4_lite_ctrl_regs.v
constexpr uintptr_t CTRL_BASE_ADDR = 0xA0000000;
constexpr size_t    CTRL_MAP_SIZE  = 0x1000;
constexpr uint32_t  REG_CTRL       = 0x00; // bit0: start, bit1: done
constexpr uint32_t  REG_MODE_DL    = 0x04; // [1:0] mode_sel, [3:2] dataline_sel
constexpr uint32_t  REG_DT         = 0x08;
constexpr uint32_t  REG_Q          = 0x0C;
constexpr uint32_t  REG_R          = 0x10;
constexpr uint32_t  REG_OBJ_COUNT  = 0x14;
constexpr uint32_t  REG_CYCLE_CNT  = 0x18;

class AxiLiteCtrl {
public:
    bool open_device() {
#ifdef __linux__
        fd_ = ::open("/dev/mem", O_RDWR | O_SYNC);
        if (fd_ < 0) return false;
        void* p = ::mmap(nullptr, CTRL_MAP_SIZE, PROT_READ | PROT_WRITE, MAP_SHARED, fd_, CTRL_BASE_ADDR);
        if (p == MAP_FAILED) { ::close(fd_); fd_ = -1; return false; }
        regs_ = static_cast<volatile uint32_t*>(p);
        return true;
#else
        return false;
#endif
    }
    void write_reg(uint32_t offset, uint32_t val) {
        if (regs_) regs_[offset / 4] = val;
    }
    uint32_t read_reg(uint32_t offset) const {
        return regs_ ? regs_[offset / 4] : 0u;
    }
    ~AxiLiteCtrl() {
#ifdef __linux__
        if (regs_) ::munmap(const_cast<uint32_t*>(regs_), CTRL_MAP_SIZE);
        if (fd_ >= 0) ::close(fd_);
#endif
    }
private:
    int fd_ = -1;
    volatile uint32_t* regs_ = nullptr;
};
} // namespace zcu102_hw
