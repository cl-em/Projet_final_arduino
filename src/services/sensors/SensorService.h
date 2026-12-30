#ifndef SENSOR_SERVICE_H
#define SENSOR_SERVICE_H

#include <cstdint>
#include <string>
#include "../../domain/HistoryBuffer.h"
#include "../../domain/SensorTypes.h"

/**
 * @brief Interface abstraite d'un capteur physique connecte a l'ESP32.
 */
class SensorService {
public:
    virtual ~SensorService() = default;

    virtual const SensorMetadata& metadata() const = 0;
    virtual SensorReading readSensor() = 0;
    virtual const SensorReading& latestReading() const = 0;

    virtual void recordHistorySample(const std::string& isoTimestamp) = 0;
    virtual const HistoryBuffer& history() const = 0;

    virtual bool hasRecordedStats() const = 0;
    virtual float minRecorded() const = 0;
    virtual float maxRecorded() const = 0;
    virtual uint32_t validSampleCount() const = 0;
};

#endif // SENSOR_SERVICE_H
