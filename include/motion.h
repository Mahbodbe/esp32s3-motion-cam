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

    if(fb->format != PIXFORMAT_RGB565) {
        Serial.println("Unsupported pixel format for motion detection. Please use PIXFORMAT_RGB565.");
        return false;
    }

    size_t totalPixels = fb->width * fb->height;
    size_t sampleCount = totalPixels / 4;
    const uint16_t* pixels = (const uint16_t*)fb->buf;

    // if (prevFrame == nullptr || prevLen != fb->len) {
    //     if (prevFrame) free(prevFrame);
    //     prevFrame = (uint8_t*)ps_malloc(fb->len);
    //     if (!prevFrame) return false;
    //     memcpy(prevFrame, fb->buf, fb->len);
    //     prevLen = fb->len;
    //     changedPercent = 0.0f;
    //     return false;

    // }
    if (prevFrame == nullptr || prevLen != sampleCount) {
        if (prevFrame) free(prevFrame);
        prevFrame = (uint8_t*)ps_malloc(sampleCount);
        if (!prevFrame) return false;
        for (size_t i = 0; i < sampleCount; ++i) {
            uint16_t px = pixels[i * 4];
            px = (px >> 8) | (px << 8);
            uint8_t luma = ((px >> 5) & 0x3F) << 2;
            prevFrame[i] = luma;
        }
        prevLen = sampleCount;
        changedPercent = 0.0f;
        return false;
    }

    // size_t changedCount = 0;
    // for (size_t i = 0; i < fb->len; ++i) {
    //     int diff = abs((int)fb->buf[i] - (int)prevFrame[i]);
    //     if(diff >= MOTION_PIXEL_DIFF_THRESHOLD)
    //         changedCount++;
    // }
    size_t changedCount = 0;
    for (size_t i = 0; i < sampleCount; ++i) {
        uint16_t px = pixels[i * 4];
        px = (px >> 8) | (px << 8);
        uint8_t luma = ((px >> 5) & 0x3F) << 2;
        if (abs((int)luma - (int)prevFrame[i]) >= MOTION_PIXEL_DIFF_THRESHOLD) {
            changedCount++;
        }
        prevFrame[i] = luma;
    }

    changedPercent = (100.0f * changedCount) / sampleCount;
    return changedPercent >= MOTION_MIN_CHANGED_PERCENT;
    // memcpy(prevFrame, fb->buf, fb->len);
    // changedPercent = (100.0f * changedCount) / fb->len;
    // return changedPercent >= MOTION_MIN_CHANGED_PERCENT;


}