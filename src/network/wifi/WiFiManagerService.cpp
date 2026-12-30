#ifdef ARDUINO

#include "WiFiManagerService.h"
#include "../../config/config.h"
#include "../../config/network_defaults.h"
#include "../../services/time/ClockService.h"

#include <Arduino.h>
#include <ESPmDNS.h>
#include <WiFi.h>
#include <cstring>

WiFiManagerService::WiFiManagerService()
    : mode_(NetworkMode::Disconnected),
      mdnsStarted_(false),
      hasStaCredentials_(false),
      lastReconnectAttemptMs_(0) {}

WiFiManagerService* WiFiManagerService::getInstance() {
    static WiFiManagerService instance;
    return &instance;
}

void WiFiManagerService::startMdns() {
    if (mdnsStarted_) {
        MDNS.end();
        mdnsStarted_ = false;
    }
    if (MDNS.begin(MDNS_HOSTNAME)) {
        MDNS.addService("http", "tcp", API_PORT);
        mdnsStarted_ = true;
        Serial.printf("[mDNS] Actif : http://%s.local/\n", MDNS_HOSTNAME);
    } else {
        Serial.println("[mDNS] Echec d'initialisation mDNS");
    }
}

void WiFiManagerService::startAccessPointFallback() {
    WiFi.mode(WIFI_AP_STA);
    bool ok = false;
    if (std::strlen(WIFI_AP_PASSWORD) >= 8) {
        ok = WiFi.softAP(WIFI_AP_SSID, WIFI_AP_PASSWORD);
    } else {
        ok = WiFi.softAP(WIFI_AP_SSID);
    }

    if (ok) {
        mode_ = NetworkMode::AccessPoint;
        Serial.printf("[WiFi] Mode Point d'Acces actif | SSID: %s | IP: %s\n",
                      WIFI_AP_SSID,
                      WiFi.softAPIP().toString().c_str());
        startMdns();
    } else {
        mode_ = NetworkMode::Disconnected;
        Serial.println("[WiFi] Echec du demarrage SoftAP");
    }
}

void WiFiManagerService::begin(const std::function<void(const char*)>& onProgress) {
    const char* configuredSsid = WIFI_SSID;
    hasStaCredentials_ = (std::strlen(configuredSsid) > 0 &&
                          std::strcmp(configuredSsid, "VOTRE_SSID_WIFI_2_4GHZ") != 0);

    if (!hasStaCredentials_) {
        Serial.println("[WiFi] Aucun wifi_config.h personnel detecte -> demarrage direct en SoftAP");
        if (onProgress) onProgress("Mode AP (192.168.4.1)...");
        startAccessPointFallback();
        return;
    }

    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

    Serial.printf("[WiFi] Connexion a '%s'", WIFI_SSID);
    const unsigned long startMs = millis();
    int step = 0;

    while (WiFi.status() != WL_CONNECTED && (millis() - startMs) < WIFI_CONNECT_TIMEOUT_MS) {
        char msg[48];
        std::snprintf(msg, sizeof(msg), "WiFi STA (%lus)...", (millis() - startMs) / 1000UL);
        if (onProgress) onProgress(msg);
        delay(250);
        if ((++step % 2) == 0) Serial.print(".");
    }
    Serial.println();

    if (WiFi.status() == WL_CONNECTED) {
        mode_ = NetworkMode::Station;
        Serial.printf("[WiFi] Connecte ! IP: %s | RSSI: %d dBm\n",
                      WiFi.localIP().toString().c_str(),
                      WiFi.RSSI());
        ClockService::getInstance()->beginNtp();
        startMdns();
    } else {
        Serial.println("[WiFi] Delai depasse en Station -> repli sur Point d'Acces SoftAP");
        if (onProgress) onProgress("Repli Point d'Acces...");
        startAccessPointFallback();
    }

    lastReconnectAttemptMs_ = millis();
}

void WiFiManagerService::update() {
    if (!hasStaCredentials_) {
        return;
    }

    if (WiFi.status() == WL_CONNECTED) {
        if (mode_ != NetworkMode::Station) {
            // Reconnexion Station reussie apres un repli AP
            WiFi.softAPdisconnect(true);
            WiFi.mode(WIFI_STA);
            mode_ = NetworkMode::Station;
            Serial.printf("[WiFi] Reconnecte au WiFi STA ! Nouvelle IP: %s\n",
                          WiFi.localIP().toString().c_str());
            ClockService::getInstance()->beginNtp();
            startMdns();
        }
        return;
    }

    // Perte de connexion Station detectee
    const unsigned long nowMs = millis();
    if (mode_ == NetworkMode::Station) {
        Serial.println("[WiFi] Connexion STA perdue -> activation du SoftAP de secours");
        startAccessPointFallback();
    }

    if ((nowMs - lastReconnectAttemptMs_) >= WIFI_RECONNECT_INTERVAL_MS) {
        lastReconnectAttemptMs_ = nowMs;
        Serial.println("[WiFi] Tentative non bloquante de reconnexion STA...");
        WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    }
}

const char* WiFiManagerService::modeString() const {
    switch (mode_) {
        case NetworkMode::Station:     return "STA";
        case NetworkMode::AccessPoint: return "AP";
        default:                       return "DISCONNECTED";
    }
}

std::string WiFiManagerService::ipAddress() const {
    if (mode_ == NetworkMode::Station && WiFi.status() == WL_CONNECTED) {
        return std::string(WiFi.localIP().toString().c_str());
    }
    if (mode_ == NetworkMode::AccessPoint) {
        return std::string(WiFi.softAPIP().toString().c_str());
    }
    return "0.0.0.0";
}

std::string WiFiManagerService::ssid() const {
    if (mode_ == NetworkMode::Station && WiFi.status() == WL_CONNECTED) {
        return std::string(WiFi.SSID().c_str());
    }
    if (mode_ == NetworkMode::AccessPoint) {
        return std::string(WIFI_AP_SSID);
    }
    return "";
}

int WiFiManagerService::rssi() const {
    if (mode_ == NetworkMode::Station && WiFi.status() == WL_CONNECTED) {
        return WiFi.RSSI();
    }
    return 0;
}

#endif // ARDUINO
