#ifdef ARDUINO

#include "SensorManager.h"
#include "LightService.h"
#include "TempService.h"

SensorManager::SensorManager() {
    registerSensor(LightService::getInstance());
    registerSensor(TempService::getInstance());
}

SensorManager* SensorManager::getInstance() {
    static SensorManager instance;
    return &instance;
}

void SensorManager::registerSensor(SensorService* sensor) {
    if (sensor) {
        sensors_.push_back(sensor);
    }
}

SensorService* SensorManager::getSensorById(int id) const {
    for (SensorService* sensor : sensors_) {
        if (sensor && sensor->metadata().id == id) {
            return sensor;
        }
    }
    return nullptr;
}

std::vector<SensorService*> SensorManager::getSensorsByIds(const std::vector<int>& ids) const {
    std::vector<SensorService*> found;
    for (int id : ids) {
        SensorService* sensor = getSensorById(id);
        if (sensor) {
            found.push_back(sensor);
        }
    }
    return found;
}

std::vector<SensorMetadata> SensorManager::getAllMetadata() const {
    std::vector<SensorMetadata> list;
    list.reserve(sensors_.size());
    for (const SensorService* sensor : sensors_) {
        if (sensor) {
            list.push_back(sensor->metadata());
        }
    }
    return list;
}

void SensorManager::sampleAll() {
    for (SensorService* sensor : sensors_) {
        if (sensor) {
            sensor->readSensor();
        }
    }
}

void SensorManager::recordAllHistory(const ClockService& clock) {
    for (SensorService* sensor : sensors_) {
        if (sensor) {
            const std::string iso = clock.isoUtcForUptimeMs(sensor->latestReading().measuredAtMs);
            sensor->recordHistorySample(iso);
        }
    }
}

#endif // ARDUINO
