#include <Arduino.h>
#include <WiFi.h>
#include "config.h"
#include "camera_mgr.h"
#include "motion.h"
#include "telegram.h"
#include "stream_server.h"


// put function declarations here:
bool connectWiFi();

void setup() {
  // put your setup code here, to run once:
  Serial.begin(115200);
  delay(500);
  Serial.println("Starting ESP32 Motion Camera...");
  Serial.println("Psram is found?");
  Serial.println(psramFound() ? "Found" : "Not Found");
  Serial.println("Psram size:");
  Serial.println(ESP.getPsramSize());
  Serial.println("connecting to wifi...");
  Serial.println("Wifi is");
  Serial.println(connectWiFi() ? "Connected" : "Failed to connect");

  Serial.println("Camera Check:");
  Serial.println(initCamera() ? "Camera initialized successfully" : "Camera initialization failed");
  camera_fb_t *fb = esp_camera_fb_get();
  if (!fb) {
    Serial.println("Camera capture failed");
  } else {
    Serial.printf("Camera capture successful: %dx%d\n", fb->width, fb->height);
    esp_camera_fb_return(fb);
  }

  tgQueue = xQueueCreate(1, sizeof(TelegramJob));
  xTaskCreatePinnedToCore(telegramTask, "tgTask", 8192, nullptr, 1, nullptr, 0);

  Serial.println("Starting stream server...");
  startStreamServer();
  Serial.println("Stream server started. Access the stream at http://<ESP32_IP_ADDRESS>/stream");
}

void loop() {
  // put your main code here, to run repeatedly:
  static uint32_t lastCheck = 0;
  if (millis() - lastCheck > 10000) {
    if (WiFi.status() != WL_CONNECTED) {
      Serial.println("WiFi disconnected. Attempting to reconnect...");
      connectWiFi();
    }
    lastCheck = millis();
  }

  // static uint32_t lastMotionCheck = 0;
  // if (millis() - lastMotionCheck > 1000) {
  //   camera_fb_t *fb = esp_camera_fb_get();
  //   if (!fb) {
  //     Serial.println("Camera capture failed");
  //   } else {
  //     float changedPercent = 0.0f;
  //     bool motionDetected = detectMotion(fb, changedPercent);
  //     static uint32_t lastSendTime = 0;

  //     if (motionDetected && (millis() - lastSendTime >= SEND_COOLDOWN_MS) && (WiFi.status() == WL_CONNECTED)) {
  //       Serial.printf("Motion detected! Changed Percent: %.2f%%\n", changedPercent);

  //       esp_camera_fb_return(fb);
  //       fb = nullptr;

  //       // esp_camera_deinit();
  //       if (initCamera(PIXFORMAT_RGB565, FRAMESIZE_SVGA)) {
  //         camera_fb_t *hdFb = esp_camera_fb_get();
  //         if (hdFb) {
  //           if (SendPhotoToTelegram(hdFb)) {
  //             lastSendTime = millis();
  //           } else {
  //             Serial.println("Send failed! Will retry on next motion.");
  //           }
  //           esp_camera_fb_return(hdFb);
  //         } else {
  //           Serial.println("HD capture failed!");
  //         }
  //         // esp_camera_deinit();
  //       } else {
  //         Serial.println("Failed to switch camera to HD JPEG mode!");
  //       }

  //       if (!initCamera(PIXFORMAT_GRAYSCALE, FRAMESIZE_QQVGA)) {
  //         Serial.println("Failed to restore camera to GRAYSCALE mode!");
  //       }
  //     } else {
  //       if (!motionDetected) {
  //         Serial.printf("No motion detected. Changed Percent: %.2f%%\n", changedPercent);
  //         Serial.println(fb->buf[500]);
  //       }
  //       esp_camera_fb_return(fb);
  //     }
  //   }
  //   lastMotionCheck = millis();
  // }


  static uint32_t lastMotionCheck = 0;
  static uint32_t lastSendTime = 0;
  if (millis() - lastMotionCheck > 500) {
    uint8_t* pendingJpg = nullptr;
    size_t pendingLen = 0;
    if (cameraMutex && xSemaphoreTake(cameraMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
      camera_fb_t *fb = esp_camera_fb_get();
      
      if (!fb) {
        Serial.println("Camera capture failed");
      } else {
        float changedPercent = 0.0f;
        bool motionDetected = detectMotion(fb, changedPercent);
        if (systemArmed && motionDetected && (millis() - lastSendTime >= SEND_COOLDOWN_MS) && (WiFi.status() == WL_CONNECTED)) {
          Serial.printf("Motion detected! Changed Percent: %.2f%%\n", changedPercent);
          if (!frame2jpg(fb, 85, &pendingJpg, &pendingLen)) {
            Serial.println("frame2jpg failed!");
            if (pendingJpg) { free(pendingJpg); pendingJpg = nullptr; }
          }
        } else if (!motionDetected) {
          Serial.printf("No motion detected. Changed Percent: %.2f%%\n", changedPercent);
        }

        esp_camera_fb_return(fb);
      }
      xSemaphoreGive(cameraMutex);
    }
    lastMotionCheck = millis();
    // if(pendingJpg != nullptr) {
    //   if(SendJpegToTelegram(pendingJpg, pendingLen)) {
    //     Serial.println("JPEG sent successfully!");
    //     lastSendTime = millis();
    //   } else {
    //     Serial.println("Failed to send JPEG!");
    //   }
    //   free(pendingJpg);
    // }
    if(pendingJpg != nullptr) {
    TelegramJob job = { pendingJpg, pendingLen };
    if (tgQueue && xQueueSend(tgQueue, &job, 0) == pdTRUE) 
      lastSendTime = millis();
    else
      free(pendingJpg);
    }
  }
}

// put function definitions here:
bool connectWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Connecting to WiFi");
  uint32_t start = millis();

  while (WiFi.status() != WL_CONNECTED && millis() - start < WIFI_TIMEOUT_MS) {
    Serial.print(".");
    delay(500);
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nConnected to WiFi!");
    Serial.print("IP Address: ");
    Serial.println(WiFi.localIP());
    return true;
  } else {
    Serial.println("\nFailed to connect to WiFi.");
    return false;
  }
}