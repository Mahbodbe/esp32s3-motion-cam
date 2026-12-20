# ESP32-S3 Motion Camera → Telegram (No SD Card Required)

A lightweight, modular **ESP32-S3 N16R8 (WROOM CAM)** motion-detection camera built with **PlatformIO + Arduino**.
It detects motion in **8 MB Octal PSRAM** using fast `160×120` grayscale frame differencing, then switches to **color `800×600` (`SVGA`) RGB565** capture, encodes to JPEG via `frame2jpg`, and sends the alert directly to **Telegram** over HTTPS (`multipart/form-data`) — no SD card needed.

## Hardware & Sensor Note
- **Board:** ESP32-S3-WROOM `N16R8` (16 MB Flash, 8 MB OPI PSRAM)
- **Camera Module:** `RHYX M21-45` — **GalaxyCore `GC2145` (`PID: 0x2145`)**, 2 MP sensor with raw `RGB565` / `YUV422` / `GRAYSCALE` output (no hardware JPEG encoder, so `PIXFORMAT_RGB565` + `frame2jpg()` is used).

![ESP32-S3 WROOM N16R8 with GC2145 (RHYX M21-45) Camera](docs/hardware.jpg)

## Features
- **Zero SD Card:** Uses `8 MB OPI PSRAM` (`CAMERA_FB_IN_PSRAM`) for frame buffers and motion baseline.
- **Fast Motion Detection (`include/motion.h`):** Pixel-by-pixel grayscale diff with configurable threshold (`MOTION_PIXEL_DIFF_THRESHOLD`) and changed-area percentage (`MOTION_MIN_CHANGED_PERCENT`).
- **Color SVGA (`800×600`) Capture on Motion:** Switches sensor mode on trigger, captures a color frame, encodes to JPEG, and restores grayscale monitoring.
- **Chunked HTTPS Upload (`include/telegram.h`):** Streams JPEG bytes in `1024`-byte chunks over `WiFiClientSecure` with 3× retry, response verification, and cooldown (`SEND_COOLDOWN_MS`).
- **Optional Cloudflare Worker Relay:** Works behind restricted networks by pointing `HOST` to a 5-line Cloudflare Worker.

## Sample Output

### Captured Color Alert (`800×600` SVGA via Telegram)
![Sample 800x600 color photo captured on motion](docs/sample-capture.jpg)

### Serial Monitor — Motion Detection & Telegram `200 OK`
![Serial monitor showing 42.45% motion detection and HTTP 200 OK from Telegram](docs/telegram-log.jpg)

### Serial Monitor — Idle Baseline (`0.00% – 2.88%`)
![Serial monitor idle baseline logs](docs/idle-log.png)

## Project Structure
```text
esp32s3-motion-cam/
├── docs/                     # Hardware photo, sample capture & redacted logs
├── include/
│   ├── config.h              # Motion thresholds, timeouts, cooldown
│   ├── config_tg.example.h   # Template for Wi-Fi & Telegram credentials
│   ├── camera_pins.h         # Freenove ESP32-S3 WROOM CAM pinout
│   ├── camera_mgr.h          # Camera init, PSRAM config & sensor warm-up
│   ├── motion.h              # Grayscale frame-differencing detector
│   └── telegram.h            # Chunked HTTPS multipart/form-data uploader
├── src/
│   └── main.cpp              # Non-blocking Wi-Fi & motion loop
└── platformio.ini            # 16MB Flash + qio_opi PSRAM configuration
```

## Setup
1. Copy `include/config_tg.example.h` to `include/config_tg.h` and fill in your Wi-Fi and Telegram Bot credentials (`include/config_tg.h` is git-ignored).
2. Open the folder in **VS Code + PlatformIO** and run **Build & Upload**.
3. Open **Serial Monitor** at `115200` baud to view PSRAM, sensor PID (`0x2145`), Wi-Fi IP, motion %, and Telegram responses.
