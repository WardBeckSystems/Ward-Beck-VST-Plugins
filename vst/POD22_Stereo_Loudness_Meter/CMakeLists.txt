cmake_minimum_required(VERSION 3.22)
project(WBS_POD22_Stereo_Loudness_Meter LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(WBS_POD22_Stereo_Loudness_Meter STATIC
    PluginProcessor.hpp
    PluginProcessor.cpp
    PluginEditor.hpp
    PluginEditor.cpp
)

target_link_libraries(WBS_POD22_Stereo_Loudness_Meter PUBLIC wbs_core)
target_include_directories(WBS_POD22_Stereo_Loudness_Meter PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
