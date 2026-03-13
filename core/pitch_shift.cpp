#include "pitch_shift.h"
#include <cmath>
#include <algorithm>
#include <cstring>

PitchShift::PitchShift(int sample_rate)
    : sample_rate_(sample_rate)
    , window_(window_size_)
    , input_buffer_(window_size_ * 4)
    , output_buffer_(window_size_ * 4)
    , temp_buffer_(window_size_ * 2)
{
    generate_window();
}

PitchShift::~PitchShift() = default;

void PitchShift::generate_window() {
    window_.resize(window_size_);
    for (int i = 0; i < window_size_; ++i) {
        float n = static_cast<float>(i) / (window_size_ - 1);
        window_[i] = 0.5f * (1.0f - std::cos(2.0f * 3.14159f * n));  // Hann window
    }
}

void PitchShift::set_pitch(float semitones) {
    pitch_ = std::clamp(semitones, -12.0f, 12.0f);
    pitch_ratio_ = std::pow(2.0f, pitch_ / 12.0f);
}

void PitchShift::set_window_size(int size) {
    window_size_ = size;
    hop_size_ = size / 4;
    window_.resize(window_size_);
    input_buffer_.resize(window_size_ * 4);
    output_buffer_.resize(window_size_ * 4);
    temp_buffer_.resize(window_size_ * 2);
    generate_window();
}

void PitchShift::process(const float* input, float* output, int frame_count) {
    if (std::abs(pitch_ - 0.0f) < 0.01f) {
        // No pitch shift, just copy
        std::memcpy(output, input, frame_count * sizeof(float));
        return;
    }

    wsola_process(input, output, frame_count);
}

void PitchShift::wsola_process(const float* input, float* output, int input_frames) {
    int out_frames = static_cast<int>(input_frames / pitch_ratio_);

    // Ensure buffers are large enough
    if (input_buffer_.size() < input_frames + window_size_) {
        input_buffer_.resize(input_frames + window_size_ * 2);
    }
    if (output_buffer_.size() < out_frames + window_size_) {
        output_buffer_.resize(out_frames + window_size_ * 2);
    }

    // Copy input to buffer with some overlap
    int input_len = input_frames;
    int output_len = out_frames;

    // WSOLA parameters
    int search_range = window_size_ / 2;
    float nominal_hop = static_cast<float>(hop_size_);

    int in_offset = 0;
    int out_offset = 0;

    // Process in overlapping windows
    while (in_offset + window_size_ < input_len && out_offset + window_size_ < output_len) {
        // Calculate output position in input time
        float out_time = out_offset / pitch_ratio_;

        // Find best input window position using cross-correlation
        int target_in = static_cast<int>(out_time);
        if (target_in + window_size_ > input_len) break;

        // Simple search for best overlap position
        int best_offset = 0;
        float best_corr = -1e10f;

        for (int delta = -search_range; delta <= search_range; delta += 4) {
            int search_pos = target_in + delta;
            if (search_pos < 0 || search_pos + window_size_ > input_len) continue;

            // Calculate correlation
            float corr = 0.0f;
            for (int i = 0; i < window_size_; i += 4) {
                corr += input[search_pos + i] * input[target_in + i];
            }

            if (corr > best_corr) {
                best_corr = corr;
                best_offset = delta;
            }
        }

        int src_pos = target_in + best_offset;

        // Window and add to output
        for (int i = 0; i < window_size_; ++i) {
            if (out_offset + i < output_len && src_pos + i < input_len) {
                float w = window_[i];
                output[out_offset + i] += input[src_pos + i] * w;
            }
        }

        // Advance by hop size (adjusted for pitch)
        int actual_hop = static_cast<int>(nominal_hop / pitch_ratio_);
        in_offset += actual_hop;
        out_offset += hop_size_;
    }
}
