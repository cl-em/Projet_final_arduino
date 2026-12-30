#ifndef SENSOR_TYPES_H
#define SENSOR_TYPES_H

#include <cstdint>
#include <string>

enum class SensorStatus {
    Initializing,
    Ok,
    Disconnected,
    OutOfRange
};

struct SensorReading {
    float value = 0.0f;
    bool valid = false;
    SensorStatus status = SensorStatus::Initializing;
    uint64_t measuredAtMs = 0;
    int rawAdc = -1;
};

struct SensorMetadata {
    int id = 0;
    std::string type;
    std::string name;
    std::string unit;
    int pin = 0;
    float minThreshold = 0.0f;
    float maxThreshold = 100.0f;
};

#endif // SENSOR_TYPES_H
