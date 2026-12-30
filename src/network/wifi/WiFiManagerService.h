#ifndef WIFI_MANAGER_SERVICE_H
#define WIFI_MANAGER_SERVICE_H

#include <functional>
#include <string>

enum class NetworkMode {
    Disconnected,
    Station,
    AccessPoint
};

/**
 * @brief Gestionnaire reseau resilient (Annexe §2) :
 * - Tente la connexion Station (routeur / partage telephone) avec timeout borne (15 s).
 * - Bascule automatiquement en Point d'Acces autonome (SoftAP 192.168.4.1) si non configure ou en echec,
 *   evitant tout blocage infini au demarrage.
 * - Annonce le nom mDNS `ttgo.local` sur le port HTTP 80.
 * - Gere la reconnexion periodique non bloquante.
 */
class WiFiManagerService {
private:
    NetworkMode mode_;
    bool mdnsStarted_;
    bool hasStaCredentials_;
    unsigned long lastReconnectAttemptMs_;

    WiFiManagerService();
    void startMdns();
    void startAccessPointFallback();

public:
    WiFiManagerService(const WiFiManagerService&) = delete;
    WiFiManagerService& operator=(const WiFiManagerService&) = delete;

    static WiFiManagerService* getInstance();

    void begin(const std::function<void(const char*)>& onProgress = nullptr);
    void update();

    NetworkMode mode() const { return mode_; }
    const char* modeString() const;
    std::string ipAddress() const;
    std::string ssid() const;
    int rssi() const;
    bool isMdnsActive() const { return mdnsStarted_; }
};

#endif // WIFI_MANAGER_SERVICE_H
