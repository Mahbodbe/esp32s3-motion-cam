#pragma once

#include <Arduino.h>
#include "esp_camera.h"
#include "WiFi.h"
#include <WiFiClientSecure.h>
#include "img_converters.h"
#include "config.h"

struct TelegramJob { 
    uint8_t* jpgBuf; 
    size_t jpgLen; 
};

inline QueueHandle_t tgQueue = nullptr;
inline volatile bool systemArmed = true;
inline volatile int tgCmdAction = 0; // 1 = /arm, -1 = /disarm
static long lastUpdateId = 0;

/*
// --- Old SendPhotoToTelegram (kept commented per request) ---
bool SendPhotoToTelegram(camera_fb_t* fb) {
    if (!fb || !fb->buf || fb->len == 0) {
        Serial.println("Invalid frame buffer");
        return false;
    }

    uint8_t* jpgBuf = nullptr;
    size_t jpgLen = 0;
    bool needFree = false;

    if (fb->format == PIXFORMAT_JPEG) {
        jpgBuf = fb->buf;
        jpgLen = fb->len;
    } else {
        if (!frame2jpg(fb, 80, &jpgBuf, &jpgLen) || !jpgBuf || jpgLen == 0) {
            Serial.println("Failed to convert frame to JPEG");
            if (jpgBuf) free(jpgBuf);
            return false;
        }
        needFree = true;
    }

    Serial.printf("JPEG size: %u bytes | Free heap: %lu bytes\n", jpgLen, (unsigned long)ESP.getFreeHeap());

    WiFiClientSecure client;
    client.setInsecure();
    client.setTimeout(15000);
    client.setHandshakeTimeout(15);

    bool connected = false;
    for (int attempt = 1; attempt <= 3; attempt++) {
        if (client.connect(TG_HOST, TG_PORT)) {
            connected = true;
            break;
        }
        Serial.printf("Connect attempt %d failed\n", attempt);
        client.stop();
        delay(500);
    }

    if (!connected) {
        char err[100];
        client.lastError(err, sizeof(err));
        Serial.printf("Connection failed! TLS lastError: %s\n", err);
        if (needFree) free(jpgBuf);
        return false;
    }

    String boundary = "----ESP32CamBoundary";
    String head = "--" + boundary + "\r\n";
    head += "Content-Disposition: form-data; name=\"chat_id\"\r\n\r\n";
    head += String(TG_CHAT_ID) + "\r\n";

    String filePart = "--" + boundary + "\r\n";
    filePart += "Content-Disposition: form-data; name=\"photo\"; filename=\"photo.jpg\"\r\n";
    filePart += "Content-Type: image/jpeg\r\n\r\n";

    String tail = "\r\n--" + boundary + "--\r\n";
    size_t totalLen = head.length() + filePart.length() + jpgLen + tail.length();

    client.print("POST /bot" + String(TG_BOT_TOKEN) + "/sendPhoto HTTP/1.1\r\n");
    client.print("Host: " + String(TG_HOST) + "\r\n");
    client.print("Content-Type: multipart/form-data; boundary=" + boundary + "\r\n");
    client.print("Content-Length: " + String(totalLen) + "\r\n");
    client.print("Connection: close\r\n\r\n");

    client.print(head);
    client.print(filePart);

    size_t offset = 0;
    uint32_t lastWrite = millis();
    while (offset < jpgLen) {
        size_t remaining = jpgLen - offset;
        size_t chunk = (remaining > 1024) ? 1024 : remaining;
        size_t written = client.write(jpgBuf + offset, chunk);
        if (written > 0) {
            offset += written;
            lastWrite = millis();
        } else {
            if (!client.connected() || millis() - lastWrite > 5000) {
                Serial.printf("Write aborted at %u / %u bytes\n", offset, jpgLen);
                break;
            }
            delay(10);
        }
    }

    client.print(tail);
    client.flush();

    uint32_t waitStart = millis();
    while (client.connected() && !client.available() && millis() - waitStart < 15000) {
        delay(20);
    }

    String response = "";
    uint32_t readStart = millis();
    while ((client.connected() || client.available()) && millis() - readStart < 5000) {
        while (client.available()) {
            char c = client.read();
            response += c;
            readStart = millis();
        }
        delay(5);
    }

    Serial.println("Telegram response:");
    if (response.length() > 0) {
        Serial.println(response);
    } else {
        char err[100];
        client.lastError(err, sizeof(err));
        Serial.printf("<EMPTY RESPONSE> connected=%d | TLS lastError=%s\n", client.connected(), err);
    }

    client.stop();
    if (needFree) {
        free(jpgBuf);
    }

    bool ok = (offset == jpgLen) && (response.indexOf("\"ok\":true") != -1 || response.indexOf("200 OK") != -1);
    return ok;
}
*/

// Sends an already-encoded JPEG buffer to Telegram (caller frees jpgBuf!).
bool SendJpegToTelegram(uint8_t* jpgBuf, size_t jpgLen) {
    if (!jpgBuf || jpgLen == 0) {
        Serial.println("Invalid JPEG buffer");
        return false;
    }

    Serial.printf("JPEG size: %u bytes | Free heap: %lu bytes\n", jpgLen, (unsigned long)ESP.getFreeHeap());

    WiFiClientSecure client;
    client.setInsecure();
    client.setTimeout(15000);
    client.setHandshakeTimeout(15);

    bool connected = false;
    for (int attempt = 1; attempt <= 3; attempt++) {
        if (client.connect(TG_HOST, TG_PORT)) {
            connected = true;
            break;
        }
        Serial.printf("Connect attempt %d failed\n", attempt);
        client.stop();
        delay(500);
    }

    if (!connected) {
        IPAddress ip;
        Serial.printf("Host: [%s] | DNS=%d -> %s\n", TG_HOST, WiFi.hostByName(TG_HOST, ip), ip.toString().c_str());
        char err[100];
        client.lastError(err, sizeof(err));
        Serial.printf("Connection failed! TLS lastError: %s\n", err);
        return false;
    }

    String boundary = "----ESP32CamBoundary";
    String head = "--" + boundary + "\r\n";
    head += "Content-Disposition: form-data; name=\"chat_id\"\r\n\r\n";
    head += String(TG_CHAT_ID) + "\r\n";

    String filePart = "--" + boundary + "\r\n";
    filePart += "Content-Disposition: form-data; name=\"photo\"; filename=\"photo.jpg\"\r\n";
    filePart += "Content-Type: image/jpeg\r\n\r\n";

    String tail = "\r\n--" + boundary + "--\r\n";
    size_t totalLen = head.length() + filePart.length() + jpgLen + tail.length();

    client.print("POST /bot" + String(TG_BOT_TOKEN) + "/sendPhoto HTTP/1.1\r\n");
    client.print("Host: " + String(TG_HOST) + "\r\n");
    client.print("Content-Type: multipart/form-data; boundary=" + boundary + "\r\n");
    client.print("Content-Length: " + String(totalLen) + "\r\n");
    client.print("Connection: close\r\n\r\n");

    client.print(head);
    client.print(filePart);

    size_t offset = 0;
    uint32_t lastWrite = millis();
    while (offset < jpgLen) {
        size_t remaining = jpgLen - offset;
        size_t chunk = (remaining > 1024) ? 1024 : remaining;
        size_t written = client.write(jpgBuf + offset, chunk);
        if (written > 0) {
            offset += written;
            lastWrite = millis();
        } else {
            if (!client.connected() || millis() - lastWrite > 5000) {
                Serial.printf("Write aborted at %u / %u bytes\n", offset, jpgLen);
                break;
            }
            delay(10);
        }
    }

    client.print(tail);
    client.flush();

    uint32_t waitStart = millis();
    while (client.connected() && !client.available() && millis() - waitStart < 15000) {
        delay(20);
    }

    String response = "";
    uint32_t readStart = millis();
    while ((client.connected() || client.available()) && millis() - readStart < 5000) {
        while (client.available()) {
            char c = client.read();
            response += c;
            readStart = millis();
        }
        delay(5);
    }

    Serial.println("Telegram response:");
    if (response.length() > 0) {
        Serial.println(response);
    } else {
        char err[100];
        client.lastError(err, sizeof(err));
        Serial.printf("<EMPTY RESPONSE> connected=%d | TLS lastError=%s\n", client.connected(), err);
    }

    client.stop();
    return (offset == jpgLen) && (response.indexOf("\"ok\":true") != -1 || response.indexOf("200 OK") != -1);
}

// Convenience wrapper if you want to send a camera_fb_t directly.
bool SendPhotoToTelegram(camera_fb_t* fb) {
    if (!fb || !fb->buf || fb->len == 0) return false;
    if (fb->format == PIXFORMAT_JPEG) {
        return SendJpegToTelegram(fb->buf, fb->len);
    }
    uint8_t* jpgBuf = nullptr;
    size_t jpgLen = 0;
    if (!frame2jpg(fb, 85, &jpgBuf, &jpgLen) || !jpgBuf || jpgLen == 0) {
        if (jpgBuf) free(jpgBuf);
        return false;
    }
    bool ok = SendJpegToTelegram(jpgBuf, jpgLen);
    free(jpgBuf);
    return ok;
}

bool sendTextToTelegram(const String& text) {
     WiFiClientSecure client;
    client.setInsecure();
    client.setTimeout(15000);
    client.setHandshakeTimeout(15);

    bool connected = false;
    for (int attempt = 1; attempt <= 3; attempt++) {
        if (client.connect(TG_HOST, TG_PORT)) {
            connected = true;
            break;
        }
        Serial.printf("Connect attempt %d failed\n", attempt);
        client.stop();
        delay(500);
    }

    if (!connected) {
        IPAddress ip;
        Serial.printf("Host: [%s] | DNS=%d -> %s\n", TG_HOST, WiFi.hostByName(TG_HOST, ip), ip.toString().c_str());
        char err[100];
        client.lastError(err, sizeof(err));
        Serial.printf("Connection failed! TLS lastError: %s\n", err);
        return false;
    }

    String body = "{\"chat_id\":\"" + String(TG_CHAT_ID) + "\",\"text\":\"" + text + "\"}";
    client.print("POST /bot" + String(TG_BOT_TOKEN) + "/sendMessage HTTP/1.1\r\n");
    client.print("Host: " + String(TG_HOST) + "\r\n");
    client.print("Content-Type: application/json\r\n");
    client.print("Content-Length: " + String(body.length()) + "\r\n");
    client.print("Connection: close\r\n\r\n");
    client.print(body);
    client.flush();

    uint32_t waitStart = millis();
    while (client.connected() && !client.available() && millis() - waitStart < 5000) {
        delay(20);
    }
    String resp = "";
    while (client.available()) {
        resp += (char)client.read();
    }
    if (resp.indexOf("\"ok\":true") == -1) {
        Serial.println("sendTextToTelegram failed: " + resp);
    }

    client.stop();
    return true;
}

void pollTelegramCommands() {
    if(WiFi.status() != WL_CONNECTED) {
        Serial.println("WiFi not connected. Skipping Telegram command polling.");
        return;
    }
    WiFiClientSecure client;
    client.setInsecure();
    client.setTimeout(15000);
    client.setHandshakeTimeout(15);

    bool connected = false;
    for (int attempt = 1; attempt <= 3; attempt++) {
        if (client.connect(TG_HOST, TG_PORT)) {
            connected = true;
            break;
        }
        Serial.printf("Connect attempt %d failed\n", attempt);
        client.stop();
        delay(500);
    }

    if (!connected) {
        IPAddress ip;
        Serial.printf("Host: [%s] | DNS=%d -> %s\n", TG_HOST, WiFi.hostByName(TG_HOST, ip), ip.toString().c_str());
        char err[100];
        client.lastError(err, sizeof(err));
        Serial.printf("Connection failed! TLS lastError: %s\n", err);
        return;
    }

    client.print("GET /bot" + String(TG_BOT_TOKEN) + "/getUpdates?offset=" + String(lastUpdateId + 1) + "&limit=1&timeout=0 HTTP/1.1\r\n");
    client.print("Host: " + String(TG_HOST) + "\r\n");
    client.print("Connection: close\r\n\r\n");
    

    String response = "";
    uint32_t readStart = millis();
    while ((client.connected() || client.available()) && millis() - readStart < 5000) {
        while (client.available()) {
            char c = client.read();
            response += c;  
        }
        delay(5);
    }

    client.stop();
    if (response.indexOf("\"result\":[]") == -1) {
        Serial.println("TG Updates:");
        Serial.println(response);
    }


    int uidIdx = response.indexOf("\"update_id\":");
    if (uidIdx != -1) {
        long uid = atol(response.c_str() + uidIdx + 12);
        if (uid > lastUpdateId) lastUpdateId = uid;
    }
    if (response.indexOf("\"id\":" + String(TG_CHAT_ID)) == -1) return;

    if (response.indexOf("\"/arm\"") != -1) {
        systemArmed = true;
        tgCmdAction = 1;
        sendTextToTelegram("System ARMED ✅");
    }
    else if (response.indexOf("\"/disarm\"") != -1) {
        systemArmed = false;
        tgCmdAction = -1;
        sendTextToTelegram("System DISARMED ❌");
    }
    if (response.indexOf("\"/photo\"") != -1) {
        uint8_t* jpgBuf = nullptr;
        size_t jpgLen = 0;
        if (cameraMutex && xSemaphoreTake(cameraMutex, pdMS_TO_TICKS(200)) == pdTRUE) {
            camera_fb_t* fb = esp_camera_fb_get();
            if (!fb) {
                Serial.println("Camera capture failed");
            } else {
                if (!frame2jpg(fb, 85, &jpgBuf, &jpgLen)) {
                    Serial.println("frame2jpg failed!");
                    if (jpgBuf) { free(jpgBuf); jpgBuf = nullptr; }
                }
                esp_camera_fb_return(fb);
            }
            xSemaphoreGive(cameraMutex);
        }

        if (jpgBuf && jpgLen > 0) {
            if (!SendJpegToTelegram(jpgBuf, jpgLen)) {
                sendTextToTelegram("Failed to send photo ❌");
            }
            free(jpgBuf);
        } else {
            sendTextToTelegram("Camera capture failed ❌");
        }
    }

}

void telegramTask(void* param) {
    TelegramJob job;
    while (true) {
        if (xQueueReceive(tgQueue, &job, pdMS_TO_TICKS(3000)) == pdTRUE) {
            if (job.jpgBuf && job.jpgLen > 0) {
                SendJpegToTelegram(job.jpgBuf, job.jpgLen);
            }
            if (job.jpgBuf) {
                free(job.jpgBuf);
            }
        }
        pollTelegramCommands();
    }
}