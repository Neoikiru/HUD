# import os
# # Force OpenCV's Qt window to use XWayland to prevent crashes
# os.environ["QT_QPA_PLATFORM"] = "xcb"
import cv2
import numpy as np
import socket
import struct

# --- 1. HARDWARE INTRINSICS (Put your Pi's calibrated values here!) ---
fx, fy = 470.32625, 462.44445
cx, cy = 307.40124, 232.84993
k1, k2, p1, p2 = -0.27951, -0.07980, 0.01798, -0.00179

hw_camera_matrix = np.array([[fx, 0, cx], [0, fy, cy], [0, 0, 1]], dtype=np.float64)
hw_dist_coeffs = np.array([k1, k2, p1, p2, 0], dtype=np.float64)

# Your marker size in meters
MARKER_SIZE_METERS = 0.092 
TARGET_SAMPLES = 15

# --- 2. ARUCO SETUP ---
aruco_dict = cv2.aruco.getPredefinedDictionary(cv2.aruco.DICT_6X6_250)
aruco_params = cv2.aruco.DetectorParameters()
detector = cv2.aruco.ArucoDetector(aruco_dict, aruco_params)

marker_3d_corners = np.array([
    [-MARKER_SIZE_METERS/2,  MARKER_SIZE_METERS/2, 0],
    [ MARKER_SIZE_METERS/2,  MARKER_SIZE_METERS/2, 0],
    [ MARKER_SIZE_METERS/2, -MARKER_SIZE_METERS/2, 0],
    [-MARKER_SIZE_METERS/2, -MARKER_SIZE_METERS/2, 0]
], dtype=np.float32)

# --- 3. CONNECT TO PI ---
PI_IP = "192.168.12.103" # <--- CHANGE THIS TO YOUR RASPBERRY PI'S IP ADDRESS
client = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
client.connect((PI_IP, 5000))

points_3d = []
points_2d = []

def recvall(sock, count):
    buf = b''
    while count:
        newbuf = sock.recv(count)
        if not newbuf: return None
        buf += newbuf
        count -= len(newbuf)
    return buf

print("Connected! Look through HUD, align crosshair, and press SPACE.")

while len(points_2d) < TARGET_SAMPLES:
    # 1. Read Header (8 bytes: length, x, y)
    header = recvall(client, 8)
    if not header: break
    msg_size, cross_x, cross_y = struct.unpack('<LHH', header)

    # 2. Read Image Data
    frame_data = recvall(client, msg_size)
    frame = cv2.imdecode(np.frombuffer(frame_data, dtype=np.uint8), cv2.IMREAD_COLOR)

    frame = cv2.rotate(frame, cv2.ROTATE_180)
    frame = cv2.cvtColor(frame, cv2.COLOR_RGB2BGR)

    # 3. Detect ArUco
    corners, ids, rejected = detector.detectMarkers(frame)
    if ids is not None:
        cv2.aruco.drawDetectedMarkers(frame, corners, ids)
        success, rvec, tvec = cv2.solvePnP(marker_3d_corners, corners[0], hw_camera_matrix, hw_dist_coeffs)
        if success:
            cv2.drawFrameAxes(frame, hw_camera_matrix, hw_dist_coeffs, rvec, tvec, 0.05)

    cv2.putText(frame, f"Captured: {len(points_2d)}/{TARGET_SAMPLES}", (10, 30), cv2.FONT_HERSHEY_SIMPLEX, 1, (0,255,0), 2)
    cv2.imshow("PC Monitor - Pi Camera Feed", frame)

    key = cv2.waitKey(1) & 0xFF
    if key == 27: # ESC to quit
        break
    elif key == 32: # SPACEBAR
        if ids is not None and success:
            points_3d.append(tvec.flatten())
            points_2d.append([cross_x, cross_y])
            print(f"Point {len(points_2d)} Captured! Marker Z-Depth: {tvec[2][0]:.3f}m")
            
            # Tell Pi to move the crosshair
            client.sendall(b"NEXT")
        else:
            print("ArUco marker not visible to the camera! Try again.")

client.close()
cv2.destroyAllWindows()

# --- 4. CALCULATE CALIBRATION ---
if len(points_2d) == TARGET_SAMPLES:
    print("\nCalculating Eye Offset and Optical FOV...")

    obj_points = np.array([points_3d], dtype=np.float32)
    img_points = np.array([points_2d], dtype=np.float32)

    # 1. Provide an initial guess for the Display (Roughly 240x240 resolution)
    initial_matrix = np.array([
        [240.0, 0.0, 120.0],
        [0.0, 240.0, 120.0],
        [0.0, 0.0, 1.0]
    ], dtype=np.float32)

    # 2. Tell OpenCV to use our guess, and force all distortion coefficients to ZERO
    # (Because the HUD OLED is perfectly flat!)
    flags = (cv2.CALIB_USE_INTRINSIC_GUESS |
             cv2.CALIB_ZERO_TANGENT_DIST |
             cv2.CALIB_FIX_K1 | cv2.CALIB_FIX_K2 | cv2.CALIB_FIX_K3)

    ret, eye_matrix, eye_dist, rvecs, tvecs = cv2.calibrateCamera(
        obj_points, img_points, (240, 240), initial_matrix, None, flags=flags)

    print("\n================ CALIBRATION RESULTS ================")
    print("\n1. OPTICAL DISPLAY FOV (For your glm Projection Matrix):")
    print(f"fx: {eye_matrix[0][0]:.2f}")
    print(f"fy: {eye_matrix[1][1]:.2f}")

    print("\n2. EYE OFFSET (Camera to Eye Translation in meters):")
    # tvecs[0] maps the 3D origin (the hardware camera) to the new camera (your eye)
    print(f"X Offset: {tvecs[0][0][0]:.4f} m")
    print(f"Y Offset: {tvecs[0][1][0]:.4f} m")
    print(f"Z Offset: {tvecs[0][2][0]:.4f} m")
    print("=====================================================")
