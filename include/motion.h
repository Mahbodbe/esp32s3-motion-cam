#pragma once
#include <Arduino.h>
#include "esp_camera.h"
#include <cstdlib>
#include "config.h"
#include <cstring>

static uint8_t* prevFrame = nullptr;
static size_t prevLen = 0;

bool detectMotion(const camera_fb_t* fb, float& changedPercent) {
    if (!fb || !fb->buf || fb->len == 0) {
        Serial.println("Invalid frame buffer");
        changedPercent = 0.0f;
        return false;
    }

    if (prevFrame == nullptr || prevLen != fb->len) {
        if (prevFrame) free(prevFrame);
        prevFrame = (uint8_t*)ps_malloc(fb->len);
        if (!prevFrame) return false;
        memcpy(prevFrame, fb->buf, fb->len);
        prevLen = fb->len;
        changedPercent = 0.0f;
        return false;

    }

    size_t changedCount = 0;
    for (size_t i = 0; i < fb->len; ++i) {
        int diff = abs((int)fb->buf[i] - (int)prevFrame[i]);
        if(diff >= MOTION_PIXEL_DIFF_THRESHOLD)
            changedCount++;
    }

    memcpy(prevFrame, fb->buf, fb->len);
    changedPercent = (100.0f * changedCount) / fb->len;
    return changedPercent >= MOTION_MIN_CHANGED_PERCENT;


}