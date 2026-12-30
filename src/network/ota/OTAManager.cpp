#ifdef ARDUINO

#include "OTAManager.h"

#include <Arduino.h>
#include <ArduinoOTA.h>
#include <WiFi.h>
#include <cstring>

OTAManager::OTAManager(const char* hostname)
    : hostname_(hostname),
      password_(nullptr),
      port_(3232),
      initialized_(false) {}

bool OTAManager::begin() {
    if (WiFi.getMode() == WIFI_OFF) {
        return false;
    }

    ArduinoOTA.setHostname(hostname_);
    ArduinoOTA.setPort(port_);

    if (password_ != nullptr && std::strlen(password_) > 0) {
        ArduinoOTA.setPassword(password_);
    }

    ArduinoOTA.onStart([]() {
        Serial.println("[OTA] Debut de mise a jour firmware...");
    });
    ArduinoOTA.onEnd([]() {
        Serial.println("\n[OTA] Mise a jour terminee !");
    });
    ArduinoOTA.onProgress([](unsigned int progress, unsigned int total) {
        if (total > 0) {
            Serial.printf("[OTA] %u%%\r", (progress * 100U) / total);
        }
    });
    ArduinoOTA.onError([](ota_error_t error) {
        Serial.printf("[OTA] Code erreur %u\n", static_cast<unsigned int>(error));
    });

    ArduinoOTA.begin();
    initialized_ = true;
    return true;
}

void OTAManager::handle() {
    if (initialized_) {
        ArduinoOTA.handle();
    }
}

#endif // ARDUINO
