#include "detector.hpp"

#include <algorithm>
#include <queue>
#include <utility>

namespace kf::detection {

std::vector<Detection2D> ObjectDetector::detect(const FrameData& frame) const {
    std::vector<Detection2D> detections;
    if (frame.width <= 0 || frame.height <= 0 || frame.pixels.empty()) {
        return detections;
    }

    const std::size_t total = static_cast<std::size_t>(frame.width * frame.height);
    if (frame.pixels.size() < total) {
        return detections;
    }

    std::vector<std::uint8_t> visited(total, 0u);
    std::queue<std::pair<int, int>> frontier;

    for (int y = 0; y < frame.height; ++y) {
        for (int x = 0; x < frame.width; ++x) {
            const std::size_t idx = static_cast<std::size_t>(y * frame.width + x);
            if (visited[idx] || frame.pixels[idx] < config_.intensity_threshold) {
                continue;
            }

            visited[idx] = 1u;
            frontier.emplace(x, y);

            double sum_w = 0.0;
            double sum_wx = 0.0;
            double sum_wy = 0.0;
            int min_x = x, max_x = x;
            int min_y = y, max_y = y;
            std::size_t count = 0;
            std::uint8_t peak = 0u;

            while (!frontier.empty()) {
                const auto [cx, cy] = frontier.front();
                frontier.pop();

                const std::size_t cidx = static_cast<std::size_t>(cy * frame.width + cx);
                const std::uint8_t val = frame.pixels[cidx];
                const double w = static_cast<double>(val);

                sum_w += w;
                sum_wx += w * static_cast<double>(cx);
                sum_wy += w * static_cast<double>(cy);
                min_x = std::min(min_x, cx);
                max_x = std::max(max_x, cx);
                min_y = std::min(min_y, cy);
                max_y = std::max(max_y, cy);
                peak = std::max(peak, val);
                ++count;

                for (int ny = cy - 1; ny <= cy + 1; ++ny) {
                    if (ny < 0 || ny >= frame.height) continue;
                    for (int nx = cx - 1; nx <= cx + 1; ++nx) {
                        if (nx < 0 || nx >= frame.width) continue;
                        const std::size_t nidx = static_cast<std::size_t>(ny * frame.width + nx);
                        if (!visited[nidx] && frame.pixels[nidx] >= config_.intensity_threshold) {
                            visited[nidx] = 1u;
                            frontier.emplace(nx, ny);
                        }
                    }
                }
            }

            if (count >= config_.min_cluster_pixels && sum_w > 0.0) {
                Detection2D det{};
                det.frame_index = frame.frame_index;
                det.timestamp_sec = frame.timestamp_sec;
                det.u = sum_wx / sum_w;
                det.v = sum_wy / sum_w;
                det.bbox_width = static_cast<double>(max_x - min_x + 1);
                det.bbox_height = static_cast<double>(max_y - min_y + 1);
                det.confidence = static_cast<double>(peak) / 255.0;
                detections.push_back(det);
            }
        }
    }

    return detections;
}

} // namespace kf::detection
