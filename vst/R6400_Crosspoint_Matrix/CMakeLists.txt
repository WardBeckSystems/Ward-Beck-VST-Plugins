cmake_minimum_required(VERSION 3.22)
project(WBS_R6400_Crosspoint_Matrix LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(WBS_R6400_Crosspoint_Matrix STATIC
    PluginProcessor.hpp
    PluginProcessor.cpp
    PluginEditor.hpp
    PluginEditor.cpp
)

target_link_libraries(WBS_R6400_Crosspoint_Matrix PUBLIC wbs_core)
target_include_directories(WBS_R6400_Crosspoint_Matrix PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
