cmake_minimum_required(VERSION 3.22)
project(WBS_Core_Engine LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(wbs_core STATIC
    EngineTypes.hpp
    BallisticsCore.hpp
    OversamplingEngine.hpp
    ParameterEngine.hpp
    NonLinearCore.hpp
    StateVariableCore.hpp
    PwmChopperCore.hpp
    PowerSummingEngine.hpp
    SharedPluginFrame.hpp
    SharedPluginFrame.cpp
    GuiTypes.hpp
    CircuitDiagramDefinitions.hpp
    ModuleGuiLayouts.hpp
    SharedGraphicsCore.hpp
    SharedGraphicsCore.cpp
    PluginTelemetryShm.hpp
    EmbeddedWebServer.hpp
    EmbeddedWebServer.cpp
)

find_package(PkgConfig REQUIRED)
pkg_check_modules(CAIRO REQUIRED cairo)
pkg_check_modules(X11 REQUIRED x11)

target_include_directories(wbs_core PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
    $<INSTALL_INTERFACE:include>
    ${CAIRO_INCLUDE_DIRS}
    ${X11_INCLUDE_DIRS}
)

target_link_libraries(wbs_core PUBLIC
    ${CAIRO_LIBRARIES}
    ${X11_LIBRARIES}
)

if(NOT MSVC)
    target_compile_options(wbs_core PRIVATE -O3 -march=x86-64-v3 -ffast-math -Wall -Wextra)
endif()
