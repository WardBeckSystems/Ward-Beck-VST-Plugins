cmake_minimum_required(VERSION 3.22)
project(WBS_VST_Suite VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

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

include_directories(
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# 1. Core VST Shared Framework
add_subdirectory(core)

# 2. Modular Plugin Subdirectories
add_subdirectory(M404_M464_Filter)
add_subdirectory(M402_Stepped_EQ)
add_subdirectory(M462A_Channel_EQ)
add_subdirectory(M462B_Parametric_EQ)
add_subdirectory(M522B_ST_Console_EQ)
add_subdirectory(M406_PWM_Compressor)
add_subdirectory(M480_Broadcast_Limiter)
add_subdirectory(M4141_Power_Summing)
add_subdirectory(POD22_Stereo_Loudness_Meter)
add_subdirectory(Master_Channel_Strip)
add_subdirectory(M7880_Intercom_Panel)
add_subdirectory(M467_Noise_Gate)
add_subdirectory(XTM4_Extended_Test_Meter)
add_subdirectory(XTM_5_1_Surround_Meter)
add_subdirectory(R6400_Crosspoint_Matrix)
add_subdirectory(M466_Compressor_Limiter)
add_subdirectory(M468_De_Esser)
add_subdirectory(XTM32_Matrix_Meter)
add_subdirectory(XTM64_Matrix_Meter)
add_subdirectory(R257_Announce_Turret)
add_subdirectory(M405D_Extended_Range_Meter)

# All DSP module targets
set(ALL_WBS_DSP_LIBS
    wbs_core
    WBS_M404_M464_Filter
    WBS_M402_Stepped_EQ
    WBS_M462A_Channel_EQ
    WBS_M462B_Parametric_EQ
    WBS_M522B_ST_Console_EQ
    WBS_M406_PWM_Compressor
    WBS_M480_Broadcast_Limiter
    WBS_M4141_Power_Summing
    WBS_POD22_Stereo_Loudness_Meter
    WBS_Master_Channel_Strip
    WBS_M7880_Intercom_Panel
    WBS_M467_Noise_Gate
    WBS_XTM4_Extended_Test_Meter
    WBS_XTM_5_1_Surround_Meter
    WBS_R6400_Crosspoint_Matrix
    WBS_M466_Compressor_Limiter
    WBS_M468_De_Esser
    WBS_XTM32_Matrix_Meter
    WBS_XTM64_Matrix_Meter
    WBS_R257_Announce_Turret
    WBS_M405D_Extended_Range_Meter
)

# 3. Master Test & Verification Executable
add_executable(wbs_vst_suite_test
    test_all_plugins.cpp
)
target_link_libraries(wbs_vst_suite_test PRIVATE ${ALL_WBS_DSP_LIBS})

# 4. CLAP Plugin Framework Shared Objects
add_library(wbs_clap_framework STATIC
    clap_wrapper/ClapPluginAdapter.cpp
    clap_wrapper/ClapModuleRegistry.cpp
    clap_wrapper/ClapGuiAdapter.cpp
)
target_link_libraries(wbs_clap_framework PUBLIC ${ALL_WBS_DSP_LIBS})
target_include_directories(wbs_clap_framework PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}
)

# 5. Unified CLAP Multi-Plugin Suite (All 11 modules in one bundle)
add_library(wbs_vst_suite SHARED
    clap_wrapper/ClapSuiteEntry.cpp
)
target_link_libraries(wbs_vst_suite PRIVATE wbs_clap_framework)
set_target_properties(wbs_vst_suite PROPERTIES
    PREFIX ""
    SUFFIX ".clap"
    OUTPUT_NAME "wbs_vst_suite"
)

# 6. Individual Dedicated CLAP Plugins
set(INDIVIDUAL_PLUGINS
    "wbs_m404_m464_filter:0"
    "wbs_m402_stepped_eq:1"
    "wbs_m462a_channel_eq:2"
    "wbs_m462b_parametric_eq:3"
    "wbs_m522b_st_console_eq:4"
    "wbs_m406_pwm_compressor:5"
    "wbs_m480_broadcast_limiter:6"
    "wbs_m4141_power_summing:7"
    "wbs_pod22_loudness_meter:8"
    "wbs_master_channel_strip:9"
    "wbs_m7880_intercom_panel:10"
    "wbs_m467_noise_gate:11"
    "wbs_xtm4_test_meter:12"
    "wbs_xtm51_surround_meter:13"
    "wbs_r6400_crosspoint_matrix:14"
    "wbs_m466_compressor_limiter:15"
    "wbs_m468_de_esser:16"
    "wbs_xtm32_matrix_meter:17"
    "wbs_xtm64_matrix_meter:18"
    "wbs_r257_announce_turret:19"
    "wbs_m405d_extended_range_meter:20"
)

foreach(PLUGIN_SPEC ${INDIVIDUAL_PLUGINS})
    string(REPLACE ":" ";" PLUGIN_INFO ${PLUGIN_SPEC})
    list(GET PLUGIN_INFO 0 TARGET_NAME)
    list(GET PLUGIN_INFO 1 MODULE_IDX)

    add_library(${TARGET_NAME} SHARED
        clap_wrapper/ClapSingleEntry.cpp
    )
    target_compile_definitions(${TARGET_NAME} PRIVATE WBS_SINGLE_MODULE_INDEX=${MODULE_IDX})
    target_link_libraries(${TARGET_NAME} PRIVATE wbs_clap_framework)
    set_target_properties(${TARGET_NAME} PROPERTIES
        PREFIX ""
        SUFFIX ".clap"
        OUTPUT_NAME ${TARGET_NAME}
    )
endforeach()

# 7. Standalone Audio Application (Direct ALSA I/O + Cairo/X11 GUI)
find_package(ALSA REQUIRED)

add_executable(wbs_standalone
    standalone/wbs_standalone.cpp
)
target_link_libraries(wbs_standalone PRIVATE
    wbs_clap_framework
    ${ALL_WBS_DSP_LIBS}
    ${ALSA_LIBRARIES}
    pthread
)
target_include_directories(wbs_standalone PRIVATE
    ${ALSA_INCLUDE_DIRS}
)

# 8. Interactive Audio Shell (Real-Time ALSA Sound Card + All Plugins DSP Rack)
add_executable(wbs_shell
    standalone/wbs_shell.cpp
)
target_link_libraries(wbs_shell PRIVATE
    wbs_clap_framework
    ${ALL_WBS_DSP_LIBS}
    ${ALSA_LIBRARIES}
    pthread
)
target_include_directories(wbs_shell PRIVATE
    ${ALSA_INCLUDE_DIRS}
)

# 9. MXL Real-Time DSP Micro-Server Host (Dynamic Media Facility - Media Exchange Layer)
add_executable(wbs_mxl_host
    standalone/wbs_mxl_host.cpp
)
target_link_libraries(wbs_mxl_host PRIVATE
    wbs_clap_framework
    ${ALL_WBS_DSP_LIBS}
    pthread
)

# 10. MXL Pipeline & Flow Integration Test Suite
add_executable(test_mxl_pipeline
    standalone/test_mxl_pipeline.cpp
)
target_link_libraries(test_mxl_pipeline PRIVATE
    wbs_clap_framework
    ${ALL_WBS_DSP_LIBS}
    pthread
)

# 11. SVG Exporter for Web & Documentation Single-Source Geometry
add_executable(wbs_export_svg
    standalone/wbs_export_svg.cpp
)
target_link_libraries(wbs_export_svg PRIVATE
    wbs_core
    pthread
)


