# ESP32-S3 Motion Camera → Live Stream & Telegram (No SD Card Required)

A lightweight, modular **ESP32-S3 N16R8 (WROOM CAM)** security camera built with **PlatformIO + Arduino**.
It runs a **live local MJPEG video stream** (`http://<ESP32_IP>/`) alongside **real-time motion detection** and **Telegram HTTPS photo alerts** — all in **8 MB Octal PSRAM** with no SD card required.

## Hardware & Sensor Note
- **Board:** ESP32-S3-WROOM `N16R8` (16 MB Flash, 8 MB OPI PSRAM)
- **Camera Module:** `RHYX M21-45` — **GalaxyCore `GC2145` (`PID: 0x2145`)**, 2 MP sensor with raw `RGB565` / `YUV422` / `GRAYSCALE` output (no hardware JPEG encoder, so `PIXFORMAT_RGB565` + `frame2jpg()` is used).

![ESP32-S3 WROOM N16R8 with GC2145 (RHYX M21-45) Camera](docs/hardware.jpg)

## Features
- **Live Local Video Stream (`include/stream_server.h`):** Built-in `esp_http_server` serving `multipart/x-mixed-replace` MJPEG video at `http://<ESP32_IP>/` and `/stream` on your local Wi-Fi.
- **Zero `deinit` Unified Mode:** Fixed `PIXFORMAT_RGB565` (`320×240` `QVGA`) shared safely across the stream server and motion detector using a **FreeRTOS Mutex (`cameraMutex`)**.
- **Fast Motion Detection (`include/motion.h`):** 4× subsampled green-channel luminance differencing with **Big-Endian → Little-Endian byte-swap** for `RGB565` (`GC2145`).
- **Non-Blocking Telegram Upload (`include/telegram.h`):** Encodes JPEG inside the Mutex, **releases the camera lock immediately**, and uploads chunked `1024`-byte HTTPS `multipart/form-data` with 3× retry, response verification, and cooldown (`SEND_COOLDOWN_MS`) so the live stream never freezes during uploads.
- **Optional Cloudflare Worker Relay:** Works behind restricted networks by pointing `HOST` to a 5-line Cloudflare Worker.

## Sample Output

### Live MJPEG Stream + Motion Alerts Demo (4× Speed)
![Live MJPEG stream and simultaneous Telegram motion alerts demo](docs/demo.gif)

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
│   ├── camera_mgr.h          # Camera init, PSRAM config, Mutex & warm-up
│   ├── motion.h              # Byte-swapped RGB565 frame-differencing detector
│   ├── stream_server.h       # Local MJPEG HTTP server (/ and /stream)
│   └── telegram.h            # Chunked HTTPS multipart/form-data uploader
├── src/
│   └── main.cpp              # Non-blocking Wi-Fi, stream & motion loop
└── platformio.ini            # 16MB Flash + qio_opi PSRAM configuration
```

## Setup
1. Copy `include/config_tg.example.h` to `include/config_tg.h` and fill in your Wi-Fi and Telegram Bot credentials (`include/config_tg.h` is git-ignored).
2. Open the folder in **VS Code + PlatformIO** and run **Build & Upload**.
3. Open **Serial Monitor** at `115200` baud to view PSRAM, sensor PID (`0x2145`), Wi-Fi IP, motion %, and Telegram responses.
4. Open `http://<ESP32_IP>/` in your browser (same Wi-Fi) to watch the live camera feed.
