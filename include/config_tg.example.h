#pragma once

// Copy this file to `include/config_tg.h` and fill in your real credentials.
// `include/config_tg.h` is git-ignored so secrets are never committed.

#define WIFI_NAME "YOUR_WIFI_SSID"
#define WIFI_PASS "YOUR_WIFI_PASSWORD"

// Use "api.telegram.org" directly, or your Cloudflare Worker domain if Telegram is blocked
#define HOST      "api.telegram.org"
#define BOT_TOKEN "123456789:YOUR_TELEGRAM_BOT_TOKEN"
#define CHAT_ID   "YOUR_TELEGRAM_CHAT_ID"
