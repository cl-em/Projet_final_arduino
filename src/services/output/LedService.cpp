#ifdef ARDUINO

#include "LedService.h"
#include "../../config/config.h"
#include "../time/ClockService.h"

#include <Arduino.h>

LedService::LedService() : pin_(LED_PIN), controller_() {}

LedService* LedService::getInstance() {
    static LedService instance;
    return &instance;
}

void LedService::begin() {
    pinMode(pin_, OUTPUT);
    controller_.reset();
    applyHardwarePin();
}

void LedService::applyHardwarePin() {
    digitalWrite(pin_, controller_.isOn() ? HIGH : LOW);
}

void LedService::turnOn(LedChangeSource source) {
    controller_.turnOn(source, ClockService::getInstance()->uptimeMs());
    applyHardwarePin();
}

void LedService::turnOff(LedChangeSource source) {
    controller_.turnOff(source, ClockService::getInstance()->uptimeMs());
    applyHardwarePin();
}

void LedService::toggle(LedChangeSource source) {
    controller_.toggle(source, ClockService::getInstance()->uptimeMs());
    applyHardwarePin();
}

void LedService::setManualState(bool on, LedChangeSource source) {
    controller_.setManualState(on, source, ClockService::getInstance()->uptimeMs());
    applyHardwarePin();
}

void LedService::configureThreshold(int sensorId,
                                    float thresholdValue,
                                    ThresholdCondition condition,
                                    bool enabled,
                                    float hysteresis) {
    controller_.configureThreshold(sensorId,
                                   thresholdValue,
                                   condition,
                                   enabled,
                                   hysteresis,
                                   ClockService::getInstance()->uptimeMs());
}

bool LedService::setAutoModeEnabled(bool enabled) {
    return controller_.setAutoModeEnabled(enabled, ClockService::getInstance()->uptimeMs());
}

void LedService::clearThreshold() {
    controller_.clearThreshold(ClockService::getInstance()->uptimeMs());
}

bool LedService::evaluateSensor(const SensorReading& reading) {
    const bool changed = controller_.evaluateSensorReading(reading, ClockService::getInstance()->uptimeMs());
    if (changed) {
        applyHardwarePin();
    }
    return changed;
}

#endif // ARDUINO
