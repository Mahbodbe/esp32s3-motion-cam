# ESP32-S3 Motion Camera → Telegram (No SD Card Required)

A lightweight, modular **ESP32-S3 N16R8 (WROOM CAM)** motion-detection camera built with **PlatformIO + Arduino**.
It detects motion in **8 MB Octal PSRAM** using fast `160×120` grayscale frame differencing, then switches to color capture and sends a JPEG alert directly to **Telegram** over HTTPS (`multipart/form-data`) — no SD card needed.

## Features
- **Zero SD Card:** Uses `8 MB OPI PSRAM` (`CAMERA_FB_IN_PSRAM`) for frame buffers and motion baseline.
- **Fast Motion Detection (`include/motion.h`):** Pixel-by-pixel grayscale diff with configurable threshold (`MOTION_PIXEL_DIFF_THRESHOLD`) and changed-area percentage (`MOTION_MIN_CHANGED_PERCENT`).
- **Color Capture on Motion:** Switches sensor mode on trigger, captures a color frame, and restores grayscale monitoring.
- **Chunked HTTPS Upload (`include/telegram.h`):** Streams JPEG bytes in `1024`-byte chunks over `WiFiClientSecure` with retry & cooldown (`SEND_COOLDOWN_MS`).
- **Optional Cloudflare Worker Relay:** Works behind restricted networks by pointing `HOST` to a 5-line Cloudflare Worker.

## Sample Output
<!-- TODO: Replace with your captured Telegram alert screenshot -->
_Screenshot coming soon._

## Project Structure
```text
esp32s3-motion-cam/
├── include/
│   ├── config.h              # Motion thresholds, timeouts, cooldown
│   ├── config_tg.example.h   # Template for Wi-Fi & Telegram credentials
│   ├── camera_pins.h         # Freenove ESP32-S3 WROOM CAM (OV2640) pinout
│   ├── camera_mgr.h          # Camera init, PSRAM config & sensor warm-up
│   ├── motion.h              # Grayscale frame-differencing detector
│   └── telegram.h            # Chunked HTTPS multipart/form-data uploader
├── src/
│   └── main.cpp              # Non-blocking Wi-Fi & motion loop
└── platformio.ini            # 16MB Flash + qio_opi PSRAM configuration
```

## Setup
1. Copy `include/config_tg.example.h` to `include/config_tg.h` and fill in your Wi-Fi and Telegram Bot credentials.
2. Open the folder in **VS Code + PlatformIO** and run **Build & Upload**.
3. Open **Serial Monitor** at `115200` baud to view PSRAM, Wi-Fi IP, motion %, and Telegram responses.
