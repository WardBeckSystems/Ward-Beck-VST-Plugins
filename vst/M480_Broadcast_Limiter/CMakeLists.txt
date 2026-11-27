cmake_minimum_required(VERSION 3.22)
project(WBS_M480_Broadcast_Limiter LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(WBS_M480_Broadcast_Limiter STATIC
    PluginProcessor.hpp
    PluginProcessor.cpp
    PluginEditor.hpp
    PluginEditor.cpp
)

target_link_libraries(WBS_M480_Broadcast_Limiter PUBLIC wbs_core)
target_include_directories(WBS_M480_Broadcast_Limiter PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
