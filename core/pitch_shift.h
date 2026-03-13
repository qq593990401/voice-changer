#pragma once

#include <vector>
#include <cstdint>

// WSOLA-based pitch shifting implementation
class PitchShift {
public:
    PitchShift(int sample_rate = 48000);
    ~PitchShift();

    // Process audio: input -> output
    // Note: output buffer may need to be larger due to pitch shifting
    void process(const float* input, float* output, int frame_count);

    // Set pitch shift in semitones (-12 to +12)
    void set_pitch(float semitones);

    // Get current pitch offset
    float get_pitch() const { return pitch_; }

    // Set window size for WSOLA
    void set_window_size(int size);

private:
    // Generate Hann window
    void generate_window();

    // WSOLA overlap-add
    void wsola_process(const float* input, float* output, int input_frames);

    int sample_rate_;
    int window_size_ = 1024;
    int hop_size_ = 256;
    float pitch_ = 0.0f;
    float pitch_ratio_ = 1.0f;

    std::vector<float> window_;
    std::vector<float> input_buffer_;
    std::vector<float> output_buffer_;
    std::vector<float> temp_buffer_;
};
