#pragma once

#include <vector>
#include <string>
#include <memory>

// Voice profile structure
struct VoiceProfile {
    std::string name;
    float pitch_offset = 0.0f;      // -12 to +12 semitones
    float formant_shift = 0.0f;     // Formant scaling factor
    float volume = 1.0f;           // Output volume
    bool enable_reverb = false;
    bool enable_echo = false;
    float reverb_room_size = 0.5f;
    float echo_delay = 0.3f;
    float echo_feedback = 0.5f;
};

class PitchShift;
class NoiseReduction;

class VoiceProcessor {
public:
    VoiceProcessor();
    ~VoiceProcessor();

    // Process audio: input -> output (in-place modification)
    void process(const float* input, float* output, int frame_count);

    // Load voice profile
    void load_profile(const VoiceProfile& profile);

    // Get current profile
    const VoiceProfile& get_profile() const { return profile_; }

    // Set pitch shift (semitones)
    void set_pitch(float semitones);

    // Set output volume
    void set_volume(float volume);

    // Set reverb parameters
    void set_reverb(bool enabled, float room_size = 0.5f);

    // Set echo parameters
    void set_echo(bool enabled, float delay = 0.3f, float feedback = 0.5f);

    // Enable/disable noise reduction
    void set_noise_reduction(bool enabled, float strength = 0.5f);

private:
    // Apply pitch shift using WSOLA
    void apply_pitch_shift(const float* input, float* output, int frame_count);

    // Apply formant shift (simple EQ-based)
    void apply_formant_shift(float* buffer, int frame_count);

    // Apply reverb effect
    void apply_reverb(float* buffer, int frame_count);

    // Apply echo effect
    void apply_echo(float* buffer, int frame_count);

    // Apply noise gate
    void apply_noise_gate(float* buffer, int frame_count);

    // Simple comb filter for reverb
    float comb_filter_process(float sample, int index);
    float comb_filter_feedback(float sample, int index);

    // Simple allpass for reverb
    float allpass_process(float sample, int index);

    VoiceProfile profile_;

    std::unique_ptr<PitchShift> pitch_shift_;
    std::unique_ptr<NoiseReduction> noise_reduction_;

    // Reverb buffers (Schroeder reverb simplified)
    std::vector<float> comb_buffer_1_, comb_buffer_2_, comb_buffer_3_, comb_buffer_4_;
    std::vector<float> allpass_buffer_1_, allpass_buffer_2_;
    int comb_index_1_ = 0, comb_index_2_ = 0, comb_index_3_ = 0, comb_index_4_ = 0;
    int allpass_index_1_ = 0, allpass_index_2_ = 0;

    // Echo buffer
    std::vector<float> echo_buffer_;
    int echo_index_ = 0;

    int sample_rate_ = 48000;
};
