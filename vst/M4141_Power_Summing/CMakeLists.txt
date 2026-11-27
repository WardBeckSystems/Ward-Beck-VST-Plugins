cmake_minimum_required(VERSION 3.22)
project(WBS_M4141_Power_Summing LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(WBS_M4141_Power_Summing STATIC
    PluginProcessor.hpp
    PluginProcessor.cpp
    PluginEditor.hpp
    PluginEditor.cpp
)

target_link_libraries(WBS_M4141_Power_Summing PUBLIC wbs_core)
target_include_directories(WBS_M4141_Power_Summing PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
