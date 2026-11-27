cmake_minimum_required(VERSION 3.20)
project(WBS_M468_De_Esser LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(WBS_M468_De_Esser STATIC
    PluginProcessor.cpp
    PluginEditor.cpp
)

target_link_libraries(WBS_M468_De_Esser PUBLIC wbs_core)
target_include_directories(WBS_M468_De_Esser PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
