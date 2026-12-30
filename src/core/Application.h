#ifndef APPLICATION_H
#define APPLICATION_H

#ifdef ARDUINO
#include "../network/api/APIServer.h"
#include "../network/api/HandlerList.h"
#include "../network/ota/OTAManager.h"
#include "../network/wifi/WiFiManagerService.h"
#include "../services/display/DisplayService.h"
#include "../services/input/ButtonService.h"
#include "../services/output/LedService.h"
#include "../services/sensors/SensorManager.h"
#include "../services/time/ClockService.h"

class Application {
private:
    ClockService* clock_;
    DisplayService* display_;
    ButtonService* buttons_;
    LedService* leds_;
    SensorManager* sensors_;
    WiFiManagerService* wifi_;
    HandlerList* handlers_;
    APIServer* apiServer_;
    OTAManager* ota_;

    int pageIndex_;
    static constexpr int TOTAL_PAGES = 5;

    unsigned long lastSensorMs_;
    unsigned long lastLedEvalMs_;
    unsigned long lastDisplayMs_;
    unsigned long lastHistoryMs_;

    void handleButtons();
    void updateSensors(unsigned long nowMs);
    void updateThresholdEvaluation(unsigned long nowMs);
    void updateHistory(unsigned long nowMs);
    void updateDisplay(unsigned long nowMs, bool force = false);

public:
    Application();
    ~Application();

    void initialize();
    void update();
};

#endif // ARDUINO
#endif // APPLICATION_H
