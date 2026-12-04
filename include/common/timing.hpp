#pragma once

#include <chrono>
#include <cstdint>

namespace kf::common {

class Stopwatch {
public:
    using Clock = std::chrono::steady_clock;

    Stopwatch() noexcept {
        reset();
    }

    void reset() noexcept {
        start_ = Clock::now();
    }

    double elapsed_seconds() const noexcept {
        return std::chrono::duration<double>(
            Clock::now() - start_
        ).count();
    }

    double elapsed_milliseconds() const noexcept {
        return std::chrono::duration<double, std::milli>(
            Clock::now() - start_
        ).count();
    }

    std::int64_t elapsed_microseconds() const noexcept {
        return std::chrono::duration_cast<
            std::chrono::microseconds
        >(Clock::now() - start_).count();
    }

private:
    Clock::time_point start_;
};

} // namespace kf::common
