#include "noise_reduction.h"
#include <cmath>
#include <algorithm>
#include <cstring>

NoiseReduction::NoiseReduction(int sample_rate)
    : sample_rate_(sample_rate)
    , buffer_(frame_size_ * 2) {
}

NoiseReduction::~NoiseReduction() = default;

void NoiseReduction::process(float* buffer, int frame_count) {
    if (!enabled_.load()) return;

    // Simple spectral-like gating (time-domain approximation)
    for (int i = 0; i < frame_count; ++i) {
        float sample = buffer[i];

        // Soft gate
        float envelope = std::abs(sample);
        float gain = (envelope > threshold_) ? 1.0f : 0.3f;

        buffer[i] = sample * gain;
    }
}

void NoiseReduction::set_strength(float strength) {
    threshold_ = 0.001f + (1.0f - strength) * 0.05f;
}

void NoiseReduction::update_noise_floor(const float* buffer, int frame_count) {
    float sum = 0.0f;
    for (int i = 0; i < frame_count; ++i) {
        sum += std::abs(buffer[i]);
    }
    noise_floor_ = sum / frame_count;
}
