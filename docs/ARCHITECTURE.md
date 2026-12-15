# Project HUD — Architecture & Build Guide

## 1. Target & Module Layout

Project HUD is split into a platform-independent core library plus swappable hardware/simulator backends:

| CMake Target | Platform | Contents | Dependencies |
| :--- | :--- | :--- | :--- |
| `hud_core` | Both | `Engine`, `AppConfig`, `HomeAssistantClient`, `SharedState`, `InteractionBridge`, `ARCamera`, `DisplayManager`, `SpatialUIManager`, `AtlasAllocator`, `SpatialPanel`, widgets, `OneEuroFilter`, `PinchDetector`, `Logger`, `ThreadUtils` | `SDL3` (static), `glm`, `imgui`, `glad` |
| `hud_hw_rpi` | `RPI5` | `BNO08xDriver` + Hillcrest `sh2`, `CameraDriver` (`libcamera`), `GpioButton` (`libgpiod`), `PerceptionService`, `HandTracker` (`ncnn` + MediaPipe models), `LensDistortion`, `RpiSensorBackend` | `hud_core`, `libcamera`, `libgpiod`, `ncnn`, `opencv4` |
| `hud_hw_desktop` | `DESKTOP` | `DesktopButton`, `DesktopSensorBackend` (pure mouse/keyboard simulation, zero CV/NCNN deps) | `hud_core` |
| `hud` | Both | Thin `src/main.cpp` wiring `AppConfig`, `SharedState`, `Engine`, and the active platform backend | `hud_core` + active hw lib |
| `hud_unit_tests` | `DESKTOP` | GoogleTest suites in `tests/` run via `ctest` | `hud_core`, `hud_hw_desktop`, `GTest` |

### Directory Map
- `include/Core/`, `src/Core/` — Engine loop, `SharedState`, `AppConfig`, `HomeAssistantClient`, `InteractionBridge`, hardware interfaces (`IActionButton`, `ISensorBackend`).
- `include/Rendering/`, `src/Rendering/` — `DisplayManager` (with optional `240x240` offscreen FBO + nearest-blit), `ARCamera`, `SpatialUIManager`, `AtlasAllocator`.
- `include/UI/`, `src/UI/` — `SpatialWindow`, `SpatialPanel`, `DemoCubeWindow`, `HandTrackingWindow`, and widgets (`include/UI/Widgets/`).
- `include/Drivers/`, `src/Drivers/` — Raspberry Pi 5 hardware drivers (`BNO08xDriver` + `sh2`, `CameraDriver`, `GpioButton`, `RpiSensorBackend`).
- `include/Perception/`, `src/Perception/` — `PerceptionService` (Core 1) and `HandTracker` (Core 2).
- `include/Desktop/`, `src/Desktop/` — Desktop mouse/keyboard simulator backends.
- `include/Utils/`, `src/Utils/` — `OneEuroFilter`, `PinchDetector`, `LensDistortion`, `Logger`.
- `tests/` — GoogleTest unit tests.

---

## 2. Threading Model (Raspberry Pi 5)

All threads communicate through `Core::SharedState` (mutex-guarded structs + atomics):
- **Core 0 (`Engine`)**: SDL3 event loop, `InteractionBridge`, ImGui Master Atlas (`2048x2048` FBO), OpenGL ES 3.0 rendering.
- **Core 1 (`PerceptionService`)**: BNO08x IMU polling over I2C (`sh2_service`) + `libcamera` IMX296 frame capture & undistortion.
- **Core 2 (`HandTracker`)**: NCNN palm + 21-landmark inference, 1€ temporal smoothing, scale-invariant pinch detection with hysteresis, world-space 21-joint `worldSkeleton` projection.
- **Core 3 *(Reserved)***: 6DOF SLAM / VIO feeding `SharedState::slamPosition`.

---

## 3. Coordinate & Lock-Mode Conventions

- **World Space**: Right-handed OpenGL (`+X` right, `+Y` up, `-Z` forward), units in **meters**.
- **Lock Modes** (`UI::LockMode`):
  - `World`: Anchored to room (`SLAM translation + IMU rotation`).
  - `Body`: Follows translation, rotates with head (`IMU rotation only`).
  - `Head`: Orthographic HUD glued to the display (`no SLAM, no IMU`).

---

## 4. Building & Running

### Native x86_64 (Desktop Simulator + Unit Tests)

Uses `HUD_TARGET_PLATFORM=DESKTOP` and `HUD_BUILD_TESTS=ON` via `CMakePresets.json`:

```bash
# Configure (fetches SDL3, GLM, ImGui automatically; uses system GTest if installed)
cmake --preset desktop-debug

# Build both the desktop simulator (./build-desktop/hud) and unit tests
cmake --build build-desktop -j

# Run GoogleTest suite
ctest --preset desktop-debug --output-on-failure

# Launch the local desktop simulator (renders 240x240 HUD nearest-blitted to 720x720)
./build-desktop/hud
```

**Simulator Controls:**
- **Right-click + drag**: rotate head (simulated IMU)
- **`W/A/S/D` + `Q/E`**: move 6DOF position (simulated SLAM)
- **Mouse cursor**: aim 3D hand pointer & 21-joint skeleton
- **Left-click**: pinch / click floating UI widgets
- **`R`**: recenter / tare `ARCamera`
- **`Esc`**: quit

### Raspberry Pi 5 Cross-Compile (ARM64 via Docker)

Uses `docker/Dockerfile` (Debian Bookworm + `aarch64-linux-gnu` toolchain + cross-compiled `libcamera`, `libgpiod`, `opencv4`, `ncnn`):

```bash
# Build Docker image and cross-compile Release binary into build-pi/hud
./docker/build.sh
```

Or run a preset directly inside the container:

```bash
docker run --rm -v "$(pwd):/project" -w /project rpi5-cross-builder \
  bash -c "cmake --preset rpi5-cross-release && cmake --build cmake-build-release-rpi5 --parallel"
```

---

## 5. Configuration & Secrets

`Core::AppConfig::Load()` reads optional `hud.conf` (gitignored) and overrides with environment variables:
- `HUD_HA_URL` — Home Assistant base URL (e.g., `http://192.168.12.100:8123`)
- `HUD_HA_TOKEN` — Home Assistant long-lived access token
- `HUD_HA_DRY_RUN` — `true` / `false` (defaults to `true` when URL/token are unset)

---

## 6. Formatting & CI

- Local formatting check (mirrors `.github/workflows/lint.yml`):
  ```bash
  find include src tests -type f \( -name '*.hpp' -o -name '*.cpp' \) \
    ! -path 'src/Drivers/sh2/*' ! -path 'include/glad/*' ! -path 'include/KHR/*' \
    -exec clang-format --dry-run --Werror {} +
  ```
- GitHub Actions runs three checks automatically:
  1. `clang-format` lint (`.github/workflows/lint.yml`)
  2. `desktop-build-and-test` on Ubuntu x86_64 (`.github/workflows/ci.yml`)
  3. `rpi5-cross-build` inside the ARM64 Docker image (`.github/workflows/ci.yml`)
