#ifndef LED_SERVICE_H
#define LED_SERVICE_H

#include "../../domain/LedController.h"
#include "../../domain/SensorTypes.h"

class LedService {
private:
    int pin_;
    LedController controller_;

    LedService();
    void applyHardwarePin();

public:
    LedService(const LedService&) = delete;
    LedService& operator=(const LedService&) = delete;

    static LedService* getInstance();

    void begin();

    void turnOn(LedChangeSource source);
    void turnOff(LedChangeSource source);
    void toggle(LedChangeSource source);
    void setManualState(bool on, LedChangeSource source);

    void configureThreshold(int sensorId,
                            float thresholdValue,
                            ThresholdCondition condition,
                            bool enabled,
                            float hysteresis);
    bool setAutoModeEnabled(bool enabled);
    void clearThreshold();

    bool evaluateSensor(const SensorReading& reading);

    int pin() const { return pin_; }
    const LedController& controller() const { return controller_; }
};

#endif // LED_SERVICE_H
