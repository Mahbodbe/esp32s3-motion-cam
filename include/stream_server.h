#pragma once

#include <Arduino.h>
#include "esp_camera.h"
#include "esp_http_server.h"
#include "img_converters.h"
#include "camera_mgr.h"

static httpd_handle_t streamHttpd = nullptr;
#define STREAM_BOUNDARY_STR "frame"
#define STREAM_CONTENT_TYPE "multipart/x-mixed-replace;boundary=frame"
#define STREAM_BOUNDARY "\r\n--frame\r\n"
#define STREAM_PART "Content-Type: image/jpeg\r\nContent-Length: %u\r\n\r\n"

static esp_err_t indexHandler(httpd_req_t* req) {
    httpd_resp_set_type(req, "text/html; charset=utf-8");
    httpd_resp_send(req, "<html><body><h1>ESP32 Camera Stream</h1><img src=\"/stream\" /></body></html>", HTTPD_RESP_USE_STRLEN);
    return ESP_OK;
}

static esp_err_t streamHandler(httpd_req_t* req) {
    if(httpd_resp_set_type(req, STREAM_CONTENT_TYPE) != ESP_OK) {
        return ESP_FAIL;
    }
    while(1){
        if (!cameraMutex || xSemaphoreTake(cameraMutex, pdMS_TO_TICKS(100)) != pdTRUE) { vTaskDelay(pdMS_TO_TICKS(10)); continue; }
        camera_fb_t* fb = esp_camera_fb_get();
        if (!fb) {
            xSemaphoreGive(cameraMutex);
            continue;
        }
        uint8_t* jpgBuf = nullptr;
        size_t jpgLen = 0;
        if(!frame2jpg(fb, 50, &jpgBuf, &jpgLen)) {
            esp_camera_fb_return(fb);
            xSemaphoreGive(cameraMutex);
            continue;
        }
        esp_camera_fb_return(fb);
        xSemaphoreGive(cameraMutex);
        if(httpd_resp_send_chunk(req, STREAM_BOUNDARY, strlen(STREAM_BOUNDARY)) != ESP_OK) {
            free(jpgBuf);
            return ESP_FAIL;
        }
        char partBuf[64];
        int hlen = snprintf(partBuf, sizeof(partBuf), STREAM_PART, jpgLen);
        if(httpd_resp_send_chunk(req, partBuf, hlen) != ESP_OK) {
            free(jpgBuf);
            return ESP_FAIL;
        }
        if(httpd_resp_send_chunk(req, (const char*)jpgBuf, jpgLen) != ESP_OK) {
            free(jpgBuf);
            return ESP_FAIL;
        }
        free(jpgBuf);
        vTaskDelay(pdMS_TO_TICKS(5));
    }
    return ESP_OK;
}

void startStreamServer() {
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.server_port = 80;
    if (httpd_start(&streamHttpd, &config) == ESP_OK) {
        httpd_uri_t indexUri = {
            .uri = "/",
            .method = HTTP_GET,
            .handler = indexHandler,
            .user_ctx = nullptr
        };
        httpd_register_uri_handler(streamHttpd, &indexUri);

        httpd_uri_t streamUri = {
            .uri = "/stream",
            .method = HTTP_GET,
            .handler = streamHandler,
            .user_ctx = nullptr
        };
        httpd_register_uri_handler(streamHttpd, &streamUri);
    }
}