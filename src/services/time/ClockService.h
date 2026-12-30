#ifndef CLOCK_SERVICE_H
#define CLOCK_SERVICE_H

#include <cstdint>
#include <string>

/**
 * @brief Service d'horodatage hybride (horloge monotone 64 bits + synchronisation NTP UTC).
 * Repond directement au critere A3 : fournit une date ISO-8601 UTC quand le reseau offre
 * un acces NTP, et garantit dans tous les cas un age monotone exact en millisecondes.
 */
class ClockService {
private:
    bool ntpConfigured_;
    ClockService();

public:
    ClockService(const ClockService&) = delete;
    ClockService& operator=(const ClockService&) = delete;

    static ClockService* getInstance();

    void beginNtp();
    uint64_t uptimeMs() const;
    bool isClockSynced() const;
    std::string currentIsoUtc() const;
    std::string isoUtcForUptimeMs(uint64_t eventUptimeMs) const;
};

#endif // CLOCK_SERVICE_H
