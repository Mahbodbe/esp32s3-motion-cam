#pragma once
#include <stdint.h>
#include "config_tg.h"

constexpr const char* WIFI_SSID = WIFI_NAME;
constexpr const char* WIFI_PASSWORD = WIFI_PASS;
constexpr uint32_t WIFI_TIMEOUT_MS = 15000; 

// constexpr const char* TG_HOST = "api.telegram.org";
constexpr const char* TG_BOT_TOKEN = BOT_TOKEN;
constexpr const char* TG_HOST = HOST;
constexpr const char* TG_CHAT_ID = CHAT_ID;
constexpr uint16_t TG_PORT = 443;

constexpr int MOTION_PIXEL_DIFF_THRESHOLD = 20;
constexpr float  MOTION_MIN_CHANGED_PERCENT = 5.0f;

constexpr uint32_t SEND_COOLDOWN_MS = 15000;