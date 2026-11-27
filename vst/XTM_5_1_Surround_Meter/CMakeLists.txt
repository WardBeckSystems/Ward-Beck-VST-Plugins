cmake_minimum_required(VERSION 3.20)
project(WBS_XTM_5_1_Surround_Meter LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(WBS_XTM_5_1_Surround_Meter STATIC
    PluginProcessor.cpp
    PluginEditor.cpp
)

target_link_libraries(WBS_XTM_5_1_Surround_Meter PUBLIC wbs_core)
target_include_directories(WBS_XTM_5_1_Surround_Meter PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
