#pragma once

#include <stdexcept>
#include <string>

namespace kf::common {

class KalmanFilterError : public std::runtime_error {
public:
    explicit KalmanFilterError(const std::string& message)
        : std::runtime_error(message) {}
};

class InvalidArgumentError : public KalmanFilterError {
public:
    explicit InvalidArgumentError(const std::string& message)
        : KalmanFilterError(message) {}
};

class NumericalError : public KalmanFilterError {
public:
    explicit NumericalError(const std::string& message)
        : KalmanFilterError(message) {}
};

class SingularMatrixError : public NumericalError {
public:
    explicit SingularMatrixError(const std::string& message)
        : NumericalError(message) {}
};

} // namespace kf::common
