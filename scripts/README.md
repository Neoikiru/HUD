# Utility Scripts

## `calibration/`
Optical calibration utilities used to measure display intrinsics (`fx, fy, cx, cy`) and camera-to-eye extrinsics for the Raspberry Pi 5 HUD:
- `pi_hud.py` — Runs on the Pi 5 (KMSDRM + `picamera2`) to display calibration targets and stream frames.
- `pc_calibrator.py` — Runs on a host PC to compute intrinsics/extrinsics from captured ArUco markers.

## Local-Only Scripts (Gitignored)
- `scripts/deploy.sh` — Local SSH/SCP deployment helper for pushing `build-pi/hud` to a Pi 5.
- `scripts/scratch/` — One-off local experiment scripts.
