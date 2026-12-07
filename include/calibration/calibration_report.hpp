#pragma once

#include "calibration/calibration_runner.hpp"
#include <string>

namespace kf::calibration {

std::string format_calibration_markdown(const CalibrationReport& report);
std::string format_calibration_json(const CalibrationReport& report);

bool write_calibration_markdown(const std::string& path, const CalibrationReport& report);
bool write_calibration_json(const std::string& path, const CalibrationReport& report);

} // namespace kf::calibration
