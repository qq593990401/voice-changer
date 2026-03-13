#pragma once

#include <windows.h>
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <vector>
#include <functional>
#include <atomic>
#include <memory>

// Audio callback type: input_buffer, output_buffer, frame_count
using AudioCallback = std::function<void(const float*, float*, int)>;

class AudioEngine {
public:
    AudioEngine();
    ~AudioEngine();

    // Initialize with sample rate and buffer size
    bool initialize(int sample_rate = 48000, int buffer_size = 256);

    // Start audio capture and playback
    bool start();

    // Stop audio processing
    void stop();

    // Check if running
    bool is_running() const { return running_.load(); }

    // Set audio processing callback
    void set_callback(AudioCallback callback);

    // Get available input devices
    static std::vector<std::pair<std::wstring, std::wstring>> get_input_devices();

    // Get available output devices
    static std::vector<std::wstring> get_output_devices();

    // Set input device by name
    bool set_input_device(const std::wstring& device_name);

    // Set output device by name
    bool set_output_device(const std::wstring& device_name);

    // Get current audio levels (for UI visualization)
    float get_input_level() const { return input_level_.load(); }
    float get_output_level() const { return output_level_.load(); }

private:
    // WASAPI initialization
    bool init_wasapi();

    // Audio processing thread
    void audio_thread();

    // Calculate RMS level
    static float calculate_level(const float* buffer, int frames);

    IMMDeviceEnumerator* enumerator_ = nullptr;
    IMMDevice* input_device_ = nullptr;
    IMMDevice* output_device_ = nullptr;
    IAudioClient* input_client_ = nullptr;
    IAudioClient* output_client_ = nullptr;
    IAudioCaptureClient* capture_client_ = nullptr;
    IAudioRenderClient* render_client_ = nullptr;

    int sample_rate_ = 48000;
    int buffer_size_ = 256;
    int channels_ = 1;  // Mono for voice

    std::atomic<bool> running_{false};
    std::atomic<float> input_level_{0.0f};
    std::atomic<float> output_level_{0.0f};

    AudioCallback callback_;

    HANDLE audio_thread_handle_ = nullptr;
    HANDLE stop_event_ = nullptr;

    // Ring buffer for audio data
    std::vector<float> input_buffer_;
    std::vector<float> output_buffer_;
};
