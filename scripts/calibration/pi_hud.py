import os
os.environ["SDL_VIDEODRIVER"] = "kmsdrm"

import cv2
import socket
import struct
import random
import pygame
import threading

# --- THE FIX: Use the Pi's native camera library ---
from picamera2 import Picamera2

pygame.init()
pygame.mouse.set_visible(False)
screen = pygame.display.set_mode((240, 240))

cross_x, cross_y = 120, 120

def draw_hud():
    screen.fill((0, 0, 0))
    pygame.draw.line(screen, (0, 255, 0), (cross_x - 10, cross_y), (cross_x + 10, cross_y), 2)
    pygame.draw.line(screen, (0, 255, 0), (cross_x, cross_y - 10), (cross_x, cross_y + 10), 2)
    pygame.display.flip()

# --- 2. SETUP NATIVE PICAMERA2 ---
picam2 = Picamera2()
# Configure it to spit out 640x480 frames in OpenCV's native BGR format
config = picam2.create_preview_configuration(main={"size": (640, 480), "format": "BGR888"})
picam2.configure(config)
picam2.start()

# --- 3. SETUP TCP SERVER ---
server = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
server.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
server.bind(('0.0.0.0', 5000))
server.listen(1)
print("Waiting for PC to connect...")
conn, addr = server.accept()
print(f"PC Connected from {addr}")
needs_redraw = False
def receive_commands():
    global cross_x, cross_y, needs_redraw
    while True:
        try:
            data = conn.recv(1024)
            if b"NEXT" in data:
                cross_x = random.randint(40, 200)
                cross_y = random.randint(40, 200)
                needs_redraw = True # Set the flag instead of drawing!
        except:
            break

threading.Thread(target=receive_commands, daemon=True).start()

# --- 4. MAIN STREAMING LOOP ---
draw_hud()
frame_count = 0

try:
    while True:
        if needs_redraw:
            draw_hud()
            needs_redraw = False
        # Grab frame directly from the hardware ISP
        frame = picam2.capture_array()

        # Compress and send
        _, encoded = cv2.imencode('.jpg', frame, [cv2.IMWRITE_JPEG_QUALITY, 80])
        data = encoded.tobytes()

        header = struct.pack('<LHH', len(data), cross_x, cross_y)
        conn.sendall(header + data)

        # Print to console so we know it's actually working!
        frame_count += 1
        if frame_count % 30 == 0:
            print(f"Streaming... sent {frame_count} frames to PC")

except Exception as e:
    print(f"Disconnected or Error: {e}")

picam2.stop()
pygame.quit()