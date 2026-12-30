#ifdef ARDUINO

#include "LightService.h"
#include "../../domain/SensorMath.h"
#include "../time/ClockService.h"

#include <Arduino.h>

LightService::LightService()
    : meta_{0, "light", "Luminosite", "lux", LIGHT_PIN, LIGHT_MIN_VALID_LUX, LIGHT_MAX_VALID_LUX},
      latest_{},
      history_(HISTORY_BUFFER_CAPACITY),
      hasStats_(false),
      minVal_(0.0f),
      maxVal_(0.0f),
      validCount_(0) {
    pinMode(LIGHT_PIN, INPUT);
}

LightService* LightService::getInstance() {
    static LightService instance;
    return &instance;
}

SensorReading LightService::readSensor() {
    int samples[ADC_SAMPLES_COUNT];
    for (int i = 0; i < ADC_SAMPLES_COUNT; ++i) {
        samples[i] = analogRead(meta_.pin);
    }

    const int filteredRaw = SensorMath::filterAdcSamples(samples, ADC_SAMPLES_COUNT);
    const uint64_t nowMs = ClockService::getInstance()->uptimeMs();
    latest_ = SensorMath::convertLightAdc(filteredRaw, nowMs);

    if (latest_.valid) {
        if (!hasStats_) {
            minVal_ = latest_.value;
            maxVal_ = latest_.value;
            hasStats_ = true;
        } else {
            if (latest_.value < minVal_) minVal_ = latest_.value;
            if (latest_.value > maxVal_) maxVal_ = latest_.value;
        }
        ++validCount_;
    }

    return latest_;
}

void LightService::recordHistorySample(const std::string& isoTimestamp) {
    HistoryPoint pt;
    pt.value = latest_.value;
    pt.valid = latest_.valid;
    pt.measuredAtMs = latest_.measuredAtMs;
    pt.isoTimestamp = isoTimestamp;
    history_.push(pt);
}

#endif // ARDUINO
