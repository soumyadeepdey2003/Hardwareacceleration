#pragma once

#include <cstddef>

namespace kf::ekf::upgraded::detail {

enum class AtomicOperation : unsigned char {
    Add,
    Subtract,
    Multiply,
    Divide,
    SquareRoot,
    Sine,
    Cosine,
    ArcTangent2
};

struct AtomicTask {
    AtomicOperation operation{};
    std::size_t input_a{};
    std::size_t input_b{};
    std::size_t output{};
};

} // namespace kf::ekf::upgraded::detail
