#include "video_reader.hpp"

#include <cmath>
#include <fstream>

namespace kf::detection {

bool VideoReader::open(const std::string& source_path, int width, int height, double fps) {
    if (width <= 0 || height <= 0 || fps <= 0.0) {
        return false;
    }

    source_path_ = source_path;
    width_ = width;
    height_ = height;
    fps_ = fps;
    frame_index_ = 0;

    std::ifstream probe(source_path_, std::ios::binary);
    synthetic_mode_ = !probe.good() || source_path_.empty() || source_path_ == "synthetic";
    is_open_ = true;
    return true;
}

bool VideoReader::read_next(FrameData& frame) {
    if (!is_open_) {
        return false;
    }

    if (synthetic_mode_ && frame_index_ >= max_synthetic_frames_) {
        return false;
    }

    frame.frame_index = frame_index_;
    frame.timestamp_sec = static_cast<double>(frame_index_) / fps_;
    frame.width = width_;
    frame.height = height_;
    frame.channels = 1;
    frame.pixels.assign(static_cast<std::size_t>(width_ * height_), 10u);

    // Render deterministic moving target blobs for detection pipeline verification
    const double t = frame.timestamp_sec;
    const int cx = static_cast<int>(width_ * 0.25 + 45.0 * t) % width_;
    const int cy = static_cast<int>(height_ * 0.35 + 22.0 * std::sin(t * 1.5) + height_) % height_;

    for (int dy = -3; dy <= 3; ++dy) {
        for (int dx = -3; dx <= 3; ++dx) {
            const int px = cx + dx;
            const int py = cy + dy;
            if (px >= 0 && px < width_ && py >= 0 && py < height_) {
                frame.pixels[static_cast<std::size_t>(py * width_ + px)] = 245u;
            }
        }
    }

    ++frame_index_;
    return true;
}

void VideoReader::reset() noexcept {
    frame_index_ = 0;
}

} // namespace kf::detection
