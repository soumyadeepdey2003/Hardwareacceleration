#pragma once
#include "types.hpp"

namespace reference_lkf {
double& at(Covariance& a, int r, int c);
double at(const Covariance& a, int r, int c);
bool finite(const Track& t);
bool invert3(const Matrix3& a, Matrix3& inverse);
}