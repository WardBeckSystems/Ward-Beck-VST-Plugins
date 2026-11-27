cmake_minimum_required(VERSION 3.22)
project(WardBeckSystems2030DSP VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Optimization and Real-Time Audio Flags
if(MSVC)
    add_compile_options(/O2 /fp:fast /W4)
else()
    add_compile_options(
        -O3
        -march=x86-64-v3
        -ffast-math
        -Wall
        -Wextra
        -Wpedantic
        -Wno-unused-parameter
    )
endif()

# Include Engine Directory
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/engine)

# ==============================================================================
# Shared VST Frame Engine Library
# ==============================================================================
set(ENGINE_HEADERS
    engine/EngineTypes.hpp
    engine/BallisticsCore.hpp
    engine/OversamplingEngine.hpp
    engine/ParameterEngine.hpp
    engine/NonLinearCore.hpp
    engine/StateVariableCore.hpp
    engine/PwmChopperCore.hpp
    engine/PowerSummingEngine.hpp
    engine/SharedPluginFrame.hpp
)

add_library(wbs_engine STATIC
    ${ENGINE_HEADERS}
    engine/SharedPluginFrame.cpp
)

target_include_directories(wbs_engine PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/engine>
    $<INSTALL_INTERFACE:include>
)

# ==============================================================================
# Modular Plugin Target Definitions
# ==============================================================================
set(WBS_MODULES
    M404_M464_Filter
    M402_Stepped_EQ
    M462A_Channel_EQ
    M462B_Parametric_EQ
    M522B_ST_EQ
    M406_PWM_Compressor
    M480_Broadcast_Limiter
    M4141_Power_Summing
    POD22_Stereo_Loudness_Meter
    XTM4_Extended_Range_Meter
    MP4_Quad_Meter_Panel
    AMS8_Multichannel_Meter
    M466_Compressor_Limiter
    M467_Noise_Gate
    M466M_Meter_Tie_Module
    Console_Channel_Fader
    Master_Channel_Strip
    Modular_Composite_Container
)

# Optional JUCE Framework Integration
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/JUCE/CMakeLists.txt")
    add_subdirectory(JUCE)
    set(HAVE_JUCE TRUE)
else()
    message(STATUS "JUCE submodule not detected at ${CMAKE_CURRENT_SOURCE_DIR}/JUCE. Building headless DSP verification & benchmark targets.")
    set(HAVE_JUCE FALSE)
endif()

# Standalone Verification and Benchmark Harness
add_executable(wbs_engine_benchmark
    test/EngineBenchmark.cpp
)
target_link_libraries(wbs_engine_benchmark PRIVATE wbs_engine)

# Module Targets Registration
foreach(MODULE ${WBS_MODULES})
    if(HAVE_JUCE)
        juce_add_plugin(${MODULE}
            COMPANY_NAME "Ward-Beck Systems Preservation Society"
            PLUGIN_MANUFACTURER_CODE Wbsp
            PLUGIN_CODE ${MODULE}
            FORMATS VST3 AU Standalone
            PRODUCT_NAME "WBS ${MODULE}"
        )
        target_sources(${MODULE} PRIVATE plugins/${MODULE}Processor.cpp)
        target_link_libraries(${MODULE} PRIVATE wbs_engine)
    else()
        message(STATUS "Configuring DSP module target: ${MODULE}")
    endif()
endforeach()
