#include "voice_processor.h"
#include "pitch_shift.h"
#include <cmath>
#include <algorithm>
#include <cstring>

VoiceProcessor::VoiceProcessor()
    : comb_buffer_1_(48000 * 0.0297f)   // ~30ms
    , comb_buffer_2_(48000 * 0.0371f)   // ~37ms
    , comb_buffer_3_(48000 * 0.0411f)   // ~41ms
    , comb_buffer_4_(48000 * 0.0437f)   // ~44ms
    , allpass_buffer_1_(48000 * 0.005f) // ~5ms
    , allpass_buffer_2_(48000 * 0.0017f)// ~1.7ms
    , echo_buffer_(48000 * 2)           // 2 seconds max echo
{
    pitch_shift_ = std::make_unique<PitchShift>(48000);
    noise_reduction_ = std::make_unique<NoiseReduction>(48000);
}

VoiceProcessor::~VoiceProcessor() = default;

void VoiceProcessor::process(const float* input, float* output, int frame_count) {
    // Copy input to output for in-place processing
    std::memcpy(output, input, frame_count * sizeof(float));

    // Apply noise reduction first
    if (noise_reduction_->is_enabled()) {
        noise_reduction_->process(output, frame_count);
    }

    // Apply pitch shift
    if (std::abs(profile_.pitch_offset) > 0.01f) {
        apply_pitch_shift(input, output, frame_count);
    }

    // Apply formant shift
    if (std::abs(profile_.formant_shift) > 0.01f) {
        apply_formant_shift(output, frame_count);
    }

    // Apply reverb
    if (profile_.enable_reverb) {
        apply_reverb(output, frame_count);
    }

    // Apply echo
    if (profile_.enable_echo) {
        apply_echo(output, frame_count);
    }

    // Apply volume
    if (std::abs(profile_.volume - 1.0f) > 0.01f) {
        for (int i = 0; i < frame_count; ++i) {
            output[i] *= profile_.volume;
        }
    }

    // Soft clipping to prevent harsh distortion
    for (int i = 0; i < frame_count; ++i) {
        float sample = output[i];
        if (sample > 1.0f) {
            output[i] = 1.0f - std::expf(-(sample - 1.0f));
        } else if (sample < -1.0f) {
            output[i] = -1.0f + std::expf(-(-sample - 1.0f));
        }
    }
}

void VoiceProcessor::load_profile(const VoiceProfile& profile) {
    profile_ = profile;
    pitch_shift_->set_pitch(profile.pitch_offset);
    noise_reduction_->set_enabled(profile_.volume > 0);
}

void VoiceProcessor::set_pitch(float semitones) {
    profile_.pitch_offset = std::clamp(semitones, -12.0f, 12.0f);
    pitch_shift_->set_pitch(profile_.pitch_offset);
}

void VoiceProcessor::set_volume(float volume) {
    profile_.volume = std::clamp(volume, 0.0f, 2.0f);
}

void VoiceProcessor::set_reverb(bool enabled, float room_size) {
    profile_.enable_reverb = enabled;
    profile_.reverb_room_size = std::clamp(room_size, 0.0f, 1.0f);
}

void VoiceProcessor::set_echo(bool enabled, float delay, float feedback) {
    profile_.enable_echo = enabled;
    profile_.echo_delay = std::clamp(delay, 0.0f, 1.0f);
    profile_.echo_feedback = std::clamp(feedback, 0.0f, 0.95f);
}

void VoiceProcessor::set_noise_reduction(bool enabled, float strength) {
    noise_reduction_->set_enabled(enabled);
    noise_reduction_->set_strength(strength);
}

void VoiceProcessor::apply_pitch_shift(const float* input, float* output, int frame_count) {
    pitch_shift_->process(input, output, frame_count);
}

void VoiceProcessor::apply_formant_shift(float* buffer, int frame_count) {
    // Simple formant shift using frequency scaling
    // This is a simplified version - real implementation would use LPC
    float shift_factor = std::pow(2.0f, profile_.formant_shift / 12.0f);

    // Apply simple high-shelf EQ to simulate formant change
    float alpha = 0.5f * (1.0f - shift_factor);

    for (int i = 1; i < frame_count; ++i) {
        buffer[i] = buffer[i] + alpha * (buffer[i] - buffer[i-1]);
    }
}

void VoiceProcessor::apply_reverb(float* buffer, int frame_count) {
    float decay = 0.28f + profile_.reverb_room_size * 0.4f;

    for (int i = 0; i < frame_count; ++i) {
        float sample = buffer[i];

        // Parallel comb filters
        float comb_out = comb_filter_process(sample, 0) +
                        comb_filter_process(sample, 1) +
                        comb_filter_process(sample, 2) +
                        comb_filter_process(sample, 3);

        // Series allpass filters
        comb_out = allpass_process(comb_out, 0);
        comb_out = allpass_process(comb_out, 1);

        buffer[i] = sample + comb_out * decay * 0.25f;
    }
}

float VoiceProcessor::comb_filter_process(float sample, int index) {
    float* buffer;
    int* comb_index;
    int buffer_size;

    switch (index) {
        case 0: buffer = comb_buffer_1_.data(); comb_index = &comb_index_1_; buffer_size = comb_buffer_1_.size(); break;
        case 1: buffer = comb_buffer_2_.data(); comb_index = &comb_index_2_; buffer_size = comb_buffer_2_.size(); break;
        case 2: buffer = comb_buffer_3_.data(); comb_index = &comb_index_3_; buffer_size = comb_buffer_3_.size(); break;
        default: buffer = comb_buffer_4_.data(); comb_index = &comb_index_4_; buffer_size = comb_buffer_4_.size(); break;
    }

    float output = buffer[*comb_index];
    float filtered = output * 0.7f;  // Feedback factor

    buffer[*comb_index] = sample + filtered;

    *comb_index = (*comb_index + 1) % buffer_size;
    return output;
}

float VoiceProcessor::allpass_process(float sample, int index) {
    float* buffer;
    int* allpass_index;
    int buffer_size;

    if (index == 0) {
        buffer = allpass_buffer_1_.data();
        allpass_index = &allpass_index_1_;
        buffer_size = allpass_buffer_1_.size();
    } else {
        buffer = allpass_buffer_2_.data();
        allpass_index = &allpass_index_2_;
        buffer_size = allpass_buffer_2_.size();
    }

    float buffer_out = buffer[*allpass_index];
    float output = -sample + buffer_out;

    buffer[*allpass_index] = sample + buffer_out * 0.5f;

    *allpass_index = (*allpass_index + 1) % buffer_size;
    return output;
}

void VoiceProcessor::apply_echo(float* buffer, int frame_count) {
    int delay_samples = static_cast<int>(profile_.echo_delay * sample_rate_);
    float feedback = profile_.echo_feedback;

    for (int i = 0; i < frame_count; ++i) {
        int read_index = (echo_index_ - delay_samples + echo_buffer_.size()) % echo_buffer_.size();
        float delayed = echo_buffer_[read_index];

        echo_buffer_[echo_index_] = buffer[i] + delayed * feedback;
        buffer[i] += delayed * 0.5f;

        echo_index_ = (echo_index_ + 1) % echo_buffer_.size();
    }
}

void VoiceProcessor::apply_noise_gate(float* buffer, int frame_count) {
    // Simple noise gate
    float threshold = 0.01f;

    for (int i = 0; i < frame_count; ++i) {
        if (std::abs(buffer[i]) < threshold) {
            buffer[i] = 0.0f;
        }
    }
}
