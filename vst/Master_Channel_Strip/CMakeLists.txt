cmake_minimum_required(VERSION 3.22)
project(WBS_Master_Channel_Strip LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(WBS_Master_Channel_Strip STATIC
    PluginProcessor.hpp
    PluginProcessor.cpp
    PluginEditor.hpp
    PluginEditor.cpp
)

target_link_libraries(WBS_Master_Channel_Strip PUBLIC wbs_core)
target_include_directories(WBS_Master_Channel_Strip PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
