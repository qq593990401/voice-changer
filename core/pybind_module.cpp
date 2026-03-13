#include <pybind11/pybind11.h>
#include <pybind11/stl.h>
#include <pybind11/functional.h>
#include <memory>

#include "audio_engine.h"
#include "voice_processor.h"

namespace py = pybind11;

PYBIND11_MODULE(voice_engine, m) {
    m.doc() = "Voice Changer Core - Low latency audio processing engine";

    // VoiceProfile struct
    py::class_<VoiceProfile>(m, "VoiceProfile")
        .def(py::init<>())
        .def_readwrite("name", &VoiceProfile::name)
        .def_readwrite("pitch_offset", &VoiceProfile::pitch_offset)
        .def_readwrite("formant_shift", &VoiceProfile::formant_shift)
        .def_readwrite("volume", &VoiceProfile::volume)
        .def_readwrite("enable_reverb", &VoiceProfile::enable_reverb)
        .def_readwrite("enable_echo", &VoiceProfile::enable_echo)
        .def_readwrite("reverb_room_size", &VoiceProfile::reverb_room_size)
        .def_readwrite("echo_delay", &VoiceProfile::echo_delay)
        .def_readwrite("echo_feedback", &VoiceProfile::echo_feedback);

    // VoiceProcessor class
    py::class_<VoiceProcessor>(m, "VoiceProcessor")
        .def(py::init<>())
        .def("process", &VoiceProcessor::process,
             py::arg("input"), py::arg("output"), py::arg("frame_count"))
        .def("load_profile", &VoiceProcessor::load_profile)
        .def("get_profile", &VoiceProcessor::get_profile)
        .def("set_pitch", &VoiceProcessor::set_pitch, py::arg("semitones"))
        .def("set_volume", &VoiceProcessor::set_volume, py::arg("volume"))
        .def("set_reverb", &VoiceProcessor::set_reverb,
             py::arg("enabled"), py::arg("room_size") = 0.5f)
        .def("set_echo", &VoiceProcessor::set_echo,
             py::arg("enabled"), py::arg("delay") = 0.3f, py::arg("feedback") = 0.5f)
        .def("set_noise_reduction", &VoiceProcessor::set_noise_reduction,
             py::arg("enabled"), py::arg("strength") = 0.5f);

    // AudioEngine class
    py::class_<AudioEngine>(m, "AudioEngine")
        .def(py::init<>())
        .def("initialize", &AudioEngine::initialize,
             py::arg("sample_rate") = 48000, py::arg("buffer_size") = 256)
        .def("start", &AudioEngine::start)
        .def("stop", &AudioEngine::stop)
        .def("is_running", &AudioEngine::is_running)
        .def("set_callback", &AudioEngine::set_callback)
        .def("get_input_level", &AudioEngine::get_input_level)
        .def("get_output_level", &AudioEngine::get_output_level)
        .def_static("get_input_devices", &AudioEngine::get_input_devices)
        .def_static("get_output_devices", &AudioEngine::get_output_devices)
        .def("set_input_device", &AudioEngine::set_input_device, py::arg("device_name"))
        .def("set_output_device", &AudioEngine::set_output_device, py::arg("device_name"));

    // Convenience function to create a complete voice changer
    m.def("create_voice_changer", []() {
        struct VoiceChanger {
            std::unique_ptr<AudioEngine> engine;
            std::unique_ptr<VoiceProcessor> processor;
            bool initialized = false;
            bool running = false;
        };

        auto vc = std::make_shared<VoiceChanger>();
        vc->engine = std::make_unique<AudioEngine>();
        vc->processor = std::make_unique<VoiceProcessor>();

        return vc;
    }, "Create a new voice changer instance");
}
