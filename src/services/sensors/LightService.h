#ifndef LIGHT_SERVICE_H
#define LIGHT_SERVICE_H

#include "SensorService.h"
#include "../../config/config.h"

class LightService : public SensorService {
private:
    SensorMetadata meta_;
    SensorReading latest_;
    HistoryBuffer history_;
    bool hasStats_;
    float minVal_;
    float maxVal_;
    uint32_t validCount_;

    LightService();

public:
    LightService(const LightService&) = delete;
    LightService& operator=(const LightService&) = delete;

    static LightService* getInstance();

    const SensorMetadata& metadata() const override { return meta_; }
    SensorReading readSensor() override;
    const SensorReading& latestReading() const override { return latest_; }

    void recordHistorySample(const std::string& isoTimestamp) override;
    const HistoryBuffer& history() const override { return history_; }

    bool hasRecordedStats() const override { return hasStats_; }
    float minRecorded() const override { return minVal_; }
    float maxRecorded() const override { return maxVal_; }
    uint32_t validSampleCount() const override { return validCount_; }
};

#endif // LIGHT_SERVICE_H
