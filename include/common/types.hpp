#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>

namespace kf::common {

using Scalar = double;
using Index = std::size_t;

template <Index N>
using Vector = std::array<Scalar, N>;

using StateVector = Vector<6>;
using PositionVector = Vector<3>;
using MeasurementVector = Vector<3>;
using Matrix3 = std::array<Scalar, 9>;
using Matrix6 = std::array<Scalar, 36>;

enum class ExecutionDevice {
    CPU,
    GPU,
    Heterogeneous
};

enum class FilterKind {
    LKF,
    EKF
};

enum class NumericalStatus {
    Success,
    SingularMatrix,
    NonFiniteInput,
    InvalidArgument,
    NumericalFailure
};

struct OperationResult {
    NumericalStatus status = NumericalStatus::Success;

    constexpr explicit operator bool() const noexcept {
        return status == NumericalStatus::Success;
    }
};

} // namespace kf::common
