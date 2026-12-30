#ifndef SENSOR_MANAGER_H
#define SENSOR_MANAGER_H

#include <vector>
#include "SensorService.h"
#include "../time/ClockService.h"

class SensorManager {
private:
    std::vector<SensorService*> sensors_;
    SensorManager();

public:
    SensorManager(const SensorManager&) = delete;
    SensorManager& operator=(const SensorManager&) = delete;

    static SensorManager* getInstance();

    void registerSensor(SensorService* sensor);
    const std::vector<SensorService*>& getAllSensors() const { return sensors_; }
    SensorService* getSensorById(int id) const;
    std::vector<SensorService*> getSensorsByIds(const std::vector<int>& ids) const;
    std::vector<SensorMetadata> getAllMetadata() const;

    void sampleAll();
    void recordAllHistory(const ClockService& clock);
};

#endif // SENSOR_MANAGER_H
