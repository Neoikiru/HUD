cmake_minimum_required(VERSION 3.16)
project(HUD C CXX)

# Standard Settings
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Target platform selection: RPI5 (cross-compiled) or DESKTOP (native x86_64)
if(CMAKE_CROSSCOMPILING)
    set(HUD_DEFAULT_PLATFORM "RPI5")
    set(HUD_DEFAULT_TESTS OFF)
else()
    set(HUD_DEFAULT_PLATFORM "DESKTOP")
    set(HUD_DEFAULT_TESTS ON)
endif()

set(HUD_TARGET_PLATFORM "${HUD_DEFAULT_PLATFORM}" CACHE STRING "Target platform (RPI5 or DESKTOP)")
set_property(CACHE HUD_TARGET_PLATFORM PROPERTY STRINGS "RPI5" "DESKTOP")
option(HUD_BUILD_TESTS "Build GoogleTest unit tests" ${HUD_DEFAULT_TESTS})

message(STATUS "HUD_TARGET_PLATFORM = ${HUD_TARGET_PLATFORM}")
message(STATUS "HUD_BUILD_TESTS     = ${HUD_BUILD_TESTS}")

# Configure SDL3 Options *BEFORE* FetchContent
if(HUD_TARGET_PLATFORM STREQUAL "RPI5")
    set(SDL_UNIX_CONSOLE_BUILD ON  CACHE BOOL "Allow building without X11/Wayland" FORCE)
    set(SDL_X11                OFF CACHE BOOL "Disable X11" FORCE)
    set(SDL_WAYLAND            OFF CACHE BOOL "Disable Wayland" FORCE)
    set(SDL_OPENGL             OFF CACHE BOOL "Disable Legacy OpenGL" FORCE)
    set(SDL_KMSDRM             ON  CACHE BOOL "Enable KMSDRM (Direct to Display)" FORCE)
    set(SDL_OPENGLES           ON  CACHE BOOL "Enable OpenGL ES (for Pi GPU)" FORCE)
    set(SDL_RPI                ON  CACHE BOOL "Enable RPi Specifics" FORCE)
else()
    set(SDL_X11                ON  CACHE BOOL "Enable X11" FORCE)
    set(SDL_WAYLAND            ON  CACHE BOOL "Enable Wayland" FORCE)
    set(SDL_OPENGL             ON  CACHE BOOL "Enable OpenGL" FORCE)
    set(SDL_OPENGLES           ON  CACHE BOOL "Enable OpenGL ES" FORCE)
    set(SDL_KMSDRM             OFF CACHE BOOL "Disable KMSDRM on Desktop" FORCE)
    set(SDL_RPI                OFF CACHE BOOL "Disable RPi Specifics on Desktop" FORCE)
endif()
set(SDL_SHARED OFF CACHE BOOL "Build Static" FORCE)
set(SDL_STATIC ON  CACHE BOOL "Build Static" FORCE)
set(SDL_AUDIO  OFF CACHE BOOL "Disable SDL Audio" FORCE)
set(SDL_CAMERA OFF CACHE BOOL "Disable SDL Camera" FORCE)
set(SDL_TEST   OFF CACHE BOOL "Disable SDL Tests" FORCE)

include(FetchContent)

# Fetch SDL3
FetchContent_Declare(
    SDL3
    GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
    GIT_TAG        release-3.2.0
)
FetchContent_MakeAvailable(SDL3)

# Fetch GLM
FetchContent_Declare(
    glm
    GIT_REPOSITORY https://github.com/g-truc/glm.git
    GIT_TAG        1.0.3
)
FetchContent_MakeAvailable(glm)

# Fetch Dear ImGui
FetchContent_Declare(
    imgui
    GIT_REPOSITORY https://github.com/ocornut/imgui.git
    GIT_TAG        v1.92.8
)
FetchContent_MakeAvailable(imgui)

# Create a static library out of the ImGui sources and the SDL3/OpenGL3 backends
add_library(imgui STATIC
    ${imgui_SOURCE_DIR}/imgui.cpp
    ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp
    ${imgui_SOURCE_DIR}/imgui_demo.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_sdl3.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp
)

target_include_directories(imgui PUBLIC
    ${imgui_SOURCE_DIR}
    ${imgui_SOURCE_DIR}/backends
)

target_link_libraries(imgui PRIVATE SDL3::SDL3-static)

# --- Platform-independent Core Library ---
add_library(hud_core STATIC
    src/glad.c

    src/Core/AppConfig.cpp
    src/Core/Engine.cpp
    src/Core/HomeAssistantClient.cpp
    src/Core/InteractionBridge.cpp
    src/Core/ThreadUtils.cpp

    src/Rendering/DisplayManager.cpp
    src/Rendering/ARCamera.cpp
    src/Rendering/SpatialUIManager.cpp

    src/UI/DemoCube.cpp
    src/UI/HandVisualizer.cpp
    src/UI/PanelManager.cpp
    src/UI/PanelRegistry.cpp
    src/UI/SpatialPanel.cpp

    src/Utils/OneEuroFilter.cpp
    src/Utils/Logger.cpp
)

target_include_directories(hud_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/assets
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(hud_core PUBLIC
    SDL3::SDL3-static
    glm::glm
    imgui
)

if(MSVC)
    target_compile_options(hud_core PRIVATE /W4)
else()
    target_compile_options(hud_core PRIVATE -Wall -Wextra -pedantic)
endif()

# --- Auto-registered Panel Apps (OBJECT library so static registrars are never stripped) ---
file(GLOB HUD_PANEL_SOURCES CONFIGURE_DEPENDS "src/UI/Panels/*.cpp")
add_library(hud_panels OBJECT ${HUD_PANEL_SOURCES})
target_link_libraries(hud_panels PRIVATE hud_core)
if(MSVC)
    target_compile_options(hud_panels PRIVATE /W4)
else()
    target_compile_options(hud_panels PRIVATE -Wall -Wextra -pedantic)
endif()

# --- Raspberry Pi 5 Hardware & Perception Target ---
if(HUD_TARGET_PLATFORM STREQUAL "RPI5")
    # Fetch ncnn
    set(NCNN_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(NCNN_BUILD_TOOLS    OFF CACHE BOOL "" FORCE)
    set(NCNN_BUILD_TESTS    OFF CACHE BOOL "" FORCE)
    set(NCNN_OPENMP         OFF CACHE BOOL "Disable OpenMP for NCNN" FORCE)
    set(NCNN_VULKAN         ON  CACHE BOOL "Enable Vulkan GPU acceleration" FORCE)
    set(NCNN_SYSTEM_GLSLANG OFF CACHE BOOL "Build internal glslang" FORCE)

    FetchContent_Declare(
        ncnn
        GIT_REPOSITORY https://github.com/Tencent/ncnn.git
        GIT_TAG        20260526
    )
    FetchContent_MakeAvailable(ncnn)

    find_package(PkgConfig REQUIRED)
    pkg_check_modules(GPIOD REQUIRED IMPORTED_TARGET libgpiod)
    pkg_check_modules(OPENCV4 REQUIRED IMPORTED_TARGET opencv4)
    message(STATUS "---- OPENCV PATH: ${OPENCV4_INCLUDE_DIRS} ----")

    # Manual Libcamera Find (Docker ARM64 sysroot)
    find_path(LIBCAMERA_INCLUDE_DIR
        NAMES libcamera/camera.h
        PATHS /usr/aarch64-linux-gnu/include/libcamera
        NO_DEFAULT_PATH
        NO_CMAKE_FIND_ROOT_PATH
    )
    find_library(LIBCAMERA_LIBRARY
        NAMES camera libcamera
        PATHS /usr/aarch64-linux-gnu/lib
        NO_DEFAULT_PATH
        NO_CMAKE_FIND_ROOT_PATH
    )
    find_library(LIBCAMERA_BASE_LIBRARY
        NAMES camera-base libcamera-base
        PATHS /usr/aarch64-linux-gnu/lib
        NO_DEFAULT_PATH
        NO_CMAKE_FIND_ROOT_PATH
    )

    if(LIBCAMERA_INCLUDE_DIR AND LIBCAMERA_LIBRARY AND LIBCAMERA_BASE_LIBRARY)
        add_library(LibCamera::LibCamera UNKNOWN IMPORTED)
        set_target_properties(LibCamera::LibCamera PROPERTIES
            IMPORTED_LOCATION "${LIBCAMERA_LIBRARY}"
            INTERFACE_INCLUDE_DIRECTORIES "${LIBCAMERA_INCLUDE_DIR}"
            INTERFACE_LINK_LIBRARIES "${LIBCAMERA_BASE_LIBRARY}"
        )
        message(STATUS "Found LibCamera: ${LIBCAMERA_LIBRARY}")
        message(STATUS "Found LibCamera Base: ${LIBCAMERA_BASE_LIBRARY}")
    else()
        message(FATAL_ERROR "LibCamera not found in /usr/aarch64-linux-gnu! Check Docker build.")
    endif()

    file(GLOB SH2_SOURCES "src/Drivers/sh2/*.c" "src/Drivers/sh2/*.cpp")

    add_library(hud_hw_rpi STATIC
        src/Perception/PerceptionService.cpp
        src/Perception/HandTracking/HandTracking.cpp
        src/Perception/HandTracking/hand.cpp
        src/Perception/HandTracking/landmark.cpp
        src/Drivers/BNO08xDriver.cpp
        src/Drivers/GpioButton.cpp
        src/Drivers/CameraDriver.cpp
        src/Drivers/RpiSensorBackend.cpp
        src/Utils/LensDistortion.cpp
        ${SH2_SOURCES}
    )

    target_compile_definitions(hud_core PUBLIC HUD_PLATFORM_RPI5)

    target_include_directories(hud_hw_rpi PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/src/Drivers/sh2
        ${GPIOD_INCLUDE_DIRS}
        ${OPENCV4_INCLUDE_DIRS}
    )

    target_link_libraries(hud_hw_rpi PUBLIC
        hud_core
        PkgConfig::GPIOD
        LibCamera::LibCamera
        ncnn
        PkgConfig::OPENCV4
    )

    add_executable(hud
        src/main.cpp
        $<TARGET_OBJECTS:hud_panels>
    )

    target_link_libraries(hud PRIVATE
        hud_core
        hud_hw_rpi
    )

    if(MSVC)
        target_compile_options(hud PRIVATE /W4)
    else()
        target_compile_options(hud PRIVATE -Wall -Wextra -pedantic)
    endif()
else()
    # --- Desktop Simulation Target (Pure Mouse/Keyboard Mock) ---
    add_library(hud_hw_desktop STATIC
        src/Desktop/DesktopButton.cpp
        src/Desktop/DesktopSensorBackend.cpp
    )

    target_link_libraries(hud_hw_desktop PUBLIC
        hud_core
    )

    if(MSVC)
        target_compile_options(hud_hw_desktop PRIVATE /W4)
    else()
        target_compile_options(hud_hw_desktop PRIVATE -Wall -Wextra -pedantic)
    endif()

    add_executable(hud
        src/main.cpp
        $<TARGET_OBJECTS:hud_panels>
    )

    target_link_libraries(hud PRIVATE
        hud_core
        hud_hw_desktop
    )

    if(MSVC)
        target_compile_options(hud PRIVATE /W4)
    else()
        target_compile_options(hud PRIVATE -Wall -Wextra -pedantic)
    endif()
endif()

# --- Unit Tests ---
if(HUD_BUILD_TESTS)
    enable_testing()
    find_package(GTest QUIET)
    if(NOT GTest_FOUND)
        FetchContent_Declare(
            googletest
            GIT_REPOSITORY https://github.com/google/googletest.git
            GIT_TAG        v1.15.2
        )
        set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
        FetchContent_MakeAvailable(googletest)
    endif()
    add_subdirectory(tests)
endif()
