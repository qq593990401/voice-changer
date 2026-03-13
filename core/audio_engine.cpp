#include "audio_engine.h"
#include <thread>
#include <cstring>
#include <algorithm>

// Helper class to manage COM initialization
class COMInitializer {
public:
    COMInitializer() { CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED); }
    ~COMInitializer() { CoUninitialize(); }
};

AudioEngine::AudioEngine()
    : input_buffer_(48000 * 2)  // 2 seconds buffer
    , output_buffer_(48000 * 2) {
}

AudioEngine::~AudioEngine() {
    stop();

    if (capture_client_) capture_client_->Release();
    if (render_client_) render_client_->Release();
    if (input_client_) input_client_->Release();
    if (output_client_) output_client_->Release();
    if (input_device_) input_device_->Release();
    if (output_device_) output_device_) output_device_->Release();
    if (enumerator_) enumerator_->Release();

    if (stop_event_) CloseHandle(stop_event_);
    if (audio_thread_handle_) CloseHandle(audio_thread_handle_);
}

bool AudioEngine::initialize(int sample_rate, int buffer_size) {
    sample_rate_ = sample_rate;
    buffer_size_ = buffer_size;

    COMInitializer com_init;

    // Create device enumerator
    HRESULT hr = CoCreateInstance(
        __uuidof(MMDeviceEnumerator),
        nullptr,
        CLSCTX_ALL,
        __uuidof(IMMDeviceEnumerator),
        (void**)&enumerator_
    );

    if (FAILED(hr)) {
        return false;
    }

    stop_event_ = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    if (!stop_event_) {
        return false;
    }

    return true;
}

bool AudioEngine::init_wasapi() {
    COMInitializer com_init;

    // Get default input device
    if (!input_device_) {
        HRESULT hr = enumerator_->GetDefaultAudioEndpoint(
            eCapture,
            eCommunications,
            &input_device_
        );
        if (FAILED(hr)) return false;
    }

    // Get default output device
    if (!output_device_) {
        HRESULT hr = enumerator_->GetDefaultAudioEndpoint(
            eRender,
            eConsole,
            &output_device_
        );
        if (FAILED(hr)) return false;
    }

    // Activate input client
    IAudioClient* temp_client = nullptr;
    HRESULT hr = input_device_->Activate(
        __uuidof(IAudioClient),
        CLSCTX_ALL,
        nullptr,
        (void**)&temp_client
    );
    if (FAILED(hr)) return false;
    input_client_ = temp_client;

    // Activate output client
    hr = output_device_->Activate(
        __uuidof(IAudioClient),
        CLSCTX_ALL,
        nullptr,
        (void**)&temp_client
    );
    if (FAILED(hr)) return false;
    output_client_ = temp_client;

    // Configure input format
    WAVEFORMATEX format_input = {};
    format_input.wFormatTag = WAVE_FORMAT_IEEE_FLOAT;
    format_input.nChannels = channels_;
    format_input.nSamplesPerSec = sample_rate_;
    format_input.nAvgBytesPerSec = sample_rate_ * channels_ * sizeof(float);
    format_input.nBlockAlign = channels_ * sizeof(float);
    format_input.wBitsPerSample = sizeof(float) * 8;

    // Initialize input
    hr = input_client_->Initialize(
        AUDCLNT_SHAREMODE_SHARED,
        AUDCLNT_STREAMFLAGS_LOOPBACK | AUDCLNT_STREAMFLAGS_EVENTCALLBACK,
        10000000,  // 1 second buffer duration (in 100ns units)
        0,
        &format_input,
        nullptr
    );
    if (FAILED(hr)) return false;

    // Initialize output (same format)
    hr = output_client_->Initialize(
        AUDCLNT_SHAREMODE_SHARED,
        AUDCLNT_STREAMFLAGS_EVENTCALLBACK,
        10000000,
        0,
        &format_input,
        nullptr
    );
    if (FAILED(hr)) return false;

    // Get capture client
    hr = input_client_->GetService(
        __uuidof(IAudioCaptureClient),
        (void**)&capture_client_
    );
    if (FAILED(hr)) return false;

    // Get render client
    hr = output_client_->GetService(
        __uuidof(IAudioRenderClient),
        (void**)&render_client_
    );
    if (FAILED(hr)) return false;

    // Set event handles for callbacks
    HANDLE input_event = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    HANDLE output_event = CreateEventW(nullptr, FALSE, FALSE, nullptr);

    input_client_->SetEventHandle(input_event);
    output_client_->SetEventHandle(output_event);

    return true;
}

bool AudioEngine::start() {
    if (running_.load()) return true;

    if (!init_wasapi()) {
        return false;
    }

    // Start capture and render
    HRESULT hr = input_client_->Start();
    if (FAILED(hr)) return false;

    hr = output_client_->Start();
    if (FAILED(hr)) {
        input_client_->Stop();
        return false;
    }

    running_ = true;

    // Start audio processing thread
    audio_thread_handle_ = CreateThread(
        nullptr,
        0,
        [](LPVOID param) -> DWORD {
            static_cast<AudioEngine*>(param)->audio_thread();
            return 0;
        },
        this,
        0,
        nullptr
    );

    return true;
}

void AudioEngine::stop() {
    if (!running_.load()) return;

    running_ = false;
    SetEvent(stop_event_);

    if (audio_thread_handle_) {
        WaitForSingleObject(audio_thread_handle_, INFINITE);
        CloseHandle(audio_thread_handle_);
        audio_thread_handle_ = nullptr;
    }

    if (input_client_) input_client_->Stop();
    if (output_client_) output_client_->Stop();

    // Release clients
    if (capture_client_) {
        capture_client_->Release();
        capture_client_ = nullptr;
    }
    if (render_client_) {
        render_client_->Release();
        render_client_ = nullptr;
    }
    if (input_client_) {
        input_client_->Release();
        input_client_ = nullptr;
    }
    if (output_client_) {
        output_client_->Release();
        output_client_ = nullptr;
    }
    if (input_device_) {
        input_device_->Release();
        input_device_ = nullptr;
    }
    if (output_device_) {
        output_device_->Release();
        output_device_ = nullptr;
    }
}

void AudioEngine::audio_thread() {
    // Wait buffers
    HANDLE events[2] = { stop_event_, nullptr };

    while (running_.load()) {
        // Process audio data
        UINT32 frames_available = 0;
        HRESULT hr = capture_client_->GetNextPacketSize(&frames_available);

        if (SUCCEEDED(hr) && frames_available > 0) {
            // Get input data
            float* input_data = nullptr;
            UINT32 frames_read = 0;
            DWORD flags = 0;

            hr = capture_client_->GetBuffer(
                (BYTE**)&input_data,
                &frames_read,
                &flags,
                nullptr,
                nullptr
            );

            if (SUCCEEDED(hr) && frames_read > 0) {
                // Calculate input level
                input_level_ = calculate_level(input_data, frames_read);

                // Prepare output buffer
                float* output_data = nullptr;
                hr = render_client_->GetBuffer(frames_read, (BYTE**)&output_data);

                if (SUCCEEDED(hr)) {
                    // Process audio through callback (or pass through)
                    if (callback_) {
                        callback_(input_data, output_data, frames_read);
                    } else {
                        // Direct pass-through (bypass)
                        std::memcpy(output_data, input_data, frames_read * sizeof(float));
                    }

                    // Calculate output level
                    output_level_ = calculate_level(output_data, frames_read);

                    render_client_->ReleaseBuffer(frames_read, 0);
                }

                capture_client_->ReleaseBuffer(frames_read);
            }
        }

        // Small sleep to prevent busy waiting
        std::this_thread::sleep_for(std::chrono::microseconds(500));
    }
}

void AudioEngine::set_callback(AudioCallback callback) {
    callback_ = std::move(callback);
}

float AudioEngine::calculate_level(const float* buffer, int frames) {
    if (!buffer || frames <= 0) return 0.0f;

    float sum = 0.0f;
    for (int i = 0; i < frames; ++i) {
        sum += buffer[i] * buffer[i];
    }

    float rms = std::sqrt(sum / frames);
    // Convert to dB-like scale (0-1 range for UI)
    float db = 20.0f * std::log10(rms + 0.0001f);
    float normalized = (db + 60.0f) / 60.0f;  // -60dB to 0dB range
    return std::clamp(normalized, 0.0f, 1.0f);
}

std::vector<std::pair<std::wstring, std::wstring>> AudioEngine::get_input_devices() {
    std::vector<std::pair<std::wstring, std::wstring>> devices;

    COMInitializer com_init;
    IMMDeviceEnumerator* enumerator = nullptr;

    HRESULT hr = CoCreateInstance(
        __uuidof(MMDeviceEnumerator),
        nullptr,
        CLSCTX_ALL,
        __uuidof(IMMDeviceEnumerator),
        (void**)&enumerator
    );

    if (FAILED(hr) || !enumerator) return devices;

    IMMDeviceCollection* collection = nullptr;
    hr = enumerator->EnumAudioEndpoints(eCapture, DEVICE_STATE_ACTIVE, &collection);

    if (SUCCEEDED(hr) && collection) {
        UINT count = 0;
        collection->GetCount(&count);

        for (UINT i = 0; i < count; ++i) {
            IMMDevice* device = nullptr;
            if (SUCCEEDED(collection->Item(i, &device))) {
                IPropertyStore* props = nullptr;
                if (SUCCEEDED(device->OpenPropertyStore(STGM_READ, &props))) {
                    PROPVARIANT var;
                    PropVariantInit(&var);

                    if (SUCCEEDED(props->GetValue(PKEY_Device_FriendlyName, &var))) {
                        devices.push_back({var.pwszVal, L""});
                    }

                    PropVariantClear(&var);
                    props->Release();
                }
                device->Release();
            }
        }
        collection->Release();
    }

    enumerator->Release();
    return devices;
}

std::vector<std::wstring> AudioEngine::get_output_devices() {
    std::vector<std::wstring> devices;

    COMInitializer com_init;
    IMMDeviceEnumerator* enumerator = nullptr;

    HRESULT hr = CoCreateInstance(
        __uuidof(MMDeviceEnumerator),
        nullptr,
        CLSCTX_ALL,
        __uuidof(IMMDeviceEnumerator),
        (void**)&enumerator
    );

    if (FAILED(hr) || !enumerator) return devices;

    IMMDeviceCollection* collection = nullptr;
    hr = enumerator->EnumAudioEndpoints(eRender, DEVICE_STATE_ACTIVE, &collection);

    if (SUCCEEDED(hr) && collection) {
        UINT count = 0;
        collection->GetCount(&count);

        for (UINT i = 0; i < count; ++i) {
            IMMDevice* device = nullptr;
            if (SUCCEEDED(collection->Item(i, &device))) {
                IPropertyStore* props = nullptr;
                if (SUCCEEDED(device->OpenPropertyStore(STGM_READ, &props))) {
                    PROPVARIANT var;
                    PropVariantInit(&var);

                    if (SUCCEEDED(props->GetValue(PKEY_Device_FriendlyName, &var))) {
                        devices.push_back(var.pwszVal);
                    }

                    PropVariantClear(&var);
                    props->Release();
                }
                device->Release();
            }
        }
        collection->Release();
    }

    enumerator->Release();
    return devices;
}

bool AudioEngine::set_input_device(const std::wstring& device_name) {
    // Implementation for device selection
    return true;
}

bool AudioEngine::set_output_device(const std::wstring& device_name) {
    // Implementation for device selection
    return true;
}
