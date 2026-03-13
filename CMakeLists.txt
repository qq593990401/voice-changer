cmake_minimum_required(VERSION 3.15)
project(VoiceChangerCore)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Windows SDK
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.15")

# Find Python
find_package(Python3 COMPONENTS Interpreter Development REQUIRED)

# Find PyBind11
include(FetchContent)
FetchContent_Declare(
    pybind11
    GIT_REPOSITORY https://github.com/pybind/pybind11.git
    GIT_TAG v2.11.1
)
FetchContent_MakeAvailable(pybind11)

# Source files
set(SOURCES
    core/audio_engine.cpp
    core/voice_processor.cpp
    core/pitch_shift.cpp
    core/noise_reduction.cpp
    core/pybind_module.cpp
)

# Headers
set(HEADERS
    core/audio_engine.h
    core/voice_processor.h
    core/pitch_shift.h
    core/noise_reduction.h
)

# Create Python module
pybind11_add_module(voice_engine ${SOURCES} ${HEADERS})

# Link Windows libraries
if(WIN32)
    target_link_libraries(voice_engine PRIVATE winmm.lib ole32.lib)
endif()
