#include "common/error_handling.hpp"

namespace kf::common {

void throw_if_invalid_argument(bool condition, const std::string& message) {
    if (!condition) {
        throw InvalidArgumentError(message);
    }
}

void throw_if_numerical_failure(bool condition, const std::string& message) {
    if (!condition) {
        throw NumericalError(message);
    }
}

void throw_if_singular_matrix(bool condition, const std::string& message) {
    if (!condition) {
        throw SingularMatrixError(message);
    }
}

} // namespace kf::common
