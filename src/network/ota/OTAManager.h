#ifndef OTA_MANAGER_H
#define OTA_MANAGER_H

#include <cstdint>

class OTAManager {
private:
    const char* hostname_;
    const char* password_;
    uint16_t port_;
    bool initialized_;

public:
    explicit OTAManager(const char* hostname);

    void setPassword(const char* password) { password_ = password; }
    void setPort(uint16_t port) { port_ = port; }

    bool begin();
    void handle();
};

#endif // OTA_MANAGER_H
