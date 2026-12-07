#pragma once

#include "video_reader.hpp"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace kf::detection {

struct Detection2D {
    std::size_t frame_index = 0;
    double timestamp_sec = 0.0;
    double u = 0.0;
    double v = 0.0;
    double bbox_width = 0.0;
    double bbox_height = 0.0;
    double confidence = 0.0;
};

struct DetectorConfig {
    std::uint8_t intensity_threshold = 180u;
    std::size_t min_cluster_pixels = 4;
    double assumed_target_radius_m = 0.5;
};

class ObjectDetector {
public:
    explicit ObjectDetector(const DetectorConfig& config = {}) noexcept
        : config_(config) {}

    std::vector<Detection2D> detect(const FrameData& frame) const;

private:
    DetectorConfig config_{};
};

} // namespace kf::detection
