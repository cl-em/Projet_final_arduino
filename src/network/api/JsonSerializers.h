#ifndef JSON_SERIALIZERS_H
#define JSON_SERIALIZERS_H

#ifdef ARDUINO
#include <Arduino.h>
#include <ArduinoJson.h>
#include "../../services/output/LedService.h"
#include "../../services/sensors/SensorService.h"
#include "../../services/time/ClockService.h"

namespace JsonSerializers {

    void writeClockObject(JsonObject obj, const ClockService& clock);

    void writeSensorObject(JsonObject obj,
                           const SensorService& sensor,
                           const ClockService& clock,
                           bool includeStats = false);

    void writeLedObject(JsonObject obj,
                        const LedService& ledService,
                        const ClockService& clock);

    void writeThresholdObject(JsonObject obj,
                              const LedService& ledService,
                              const ClockService& clock);

    String makeErrorJson(int httpStatus,
                         const char* errorCode,
                         const char* message);

} // namespace JsonSerializers

#endif // ARDUINO
#endif // JSON_SERIALIZERS_H
