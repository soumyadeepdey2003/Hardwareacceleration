#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace kf::detection {

struct FrameData {
    std::size_t frame_index = 0;
    double timestamp_sec = 0.0;
    int width = 0;
    int height = 0;
    int channels = 1;
    std::vector<std::uint8_t> pixels;
};

class VideoReader {
public:
    VideoReader() = default;

    bool open(const std::string& source_path, int width = 640, int height = 480, double fps = 30.0);
    bool read_next(FrameData& frame);
    void reset() noexcept;

    bool is_open() const noexcept { return is_open_; }
    std::size_t current_frame_index() const noexcept { return frame_index_; }

private:
    std::string source_path_;
    int width_ = 640;
    int height_ = 480;
    double fps_ = 30.0;
    std::size_t frame_index_ = 0;
    std::size_t max_synthetic_frames_ = 300;
    bool is_open_ = false;
    bool synthetic_mode_ = false;
};

} // namespace kf::detection
