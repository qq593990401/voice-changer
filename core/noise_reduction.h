#pragma once

#include <vector>
#include <atomic>

// Simple noise reduction using spectral gating
class NoiseReduction {
public:
    NoiseReduction(int sample_rate = 48000);
    ~NoiseReduction();

    // Process audio buffer in-place
    void process(float* buffer, int frame_count);

    // Enable/disable noise reduction
    void set_enabled(bool enabled) { enabled_.store(enabled); }
    bool is_enabled() const { return enabled_.load(); }

    // Set noise reduction strength (0.0 - 1.0)
    void set_strength(float strength);

    // Estimate noise floor from buffer
    void update_noise_floor(const float* buffer, int frame_count);

private:
    // Apply simple gate
    void apply_gate(float* buffer, int frame_count);

    int sample_rate_;
    int frame_size_ = 2048;
    float threshold_ = 0.02f;
    std::atomic<bool> enabled_{false};

    float noise_floor_ = 0.001f;
    std::vector<float> buffer_;
};
