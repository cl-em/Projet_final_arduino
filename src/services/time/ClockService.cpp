#ifdef ARDUINO

#include "ClockService.h"
#include "../../config/config.h"

#include <Arduino.h>
#include <cstdio>
#include <ctime>
#include <esp_timer.h>

ClockService::ClockService() : ntpConfigured_(false) {}

ClockService* ClockService::getInstance() {
    static ClockService instance;
    return &instance;
}

void ClockService::beginNtp() {
    configTime(0, 0, NTP_SERVER_1, NTP_SERVER_2);
    ntpConfigured_ = true;
}

uint64_t ClockService::uptimeMs() const {
    return static_cast<uint64_t>(esp_timer_get_time() / 1000ULL);
}

bool ClockService::isClockSynced() const {
    if (!ntpConfigured_) {
        return false;
    }
    const std::time_t now = std::time(nullptr);
    // Epoch > 2023-11-14T22:13:20Z indique une synchronisation NTP reussie
    return now > 1700000000;
}

static std::string formatEpochIsoUtc(std::time_t epochSec) {
    std::tm utcTm{};
    gmtime_r(&epochSec, &utcTm);
    char buf[32];
    std::snprintf(buf,
                  sizeof(buf),
                  "%04d-%02d-%02dT%02d:%02d:%02dZ",
                  utcTm.tm_year + 1900,
                  utcTm.tm_mon + 1,
                  utcTm.tm_mday,
                  utcTm.tm_hour,
                  utcTm.tm_min,
                  utcTm.tm_sec);
    return std::string(buf);
}

std::string ClockService::currentIsoUtc() const {
    if (!isClockSynced()) {
        return "";
    }
    return formatEpochIsoUtc(std::time(nullptr));
}

std::string ClockService::isoUtcForUptimeMs(uint64_t eventUptimeMs) const {
    if (!isClockSynced()) {
        return "";
    }
    const uint64_t nowMs = uptimeMs();
    const uint64_t deltaSec = (nowMs >= eventUptimeMs) ? ((nowMs - eventUptimeMs) / 1000ULL) : 0ULL;
    const std::time_t nowEpoch = std::time(nullptr);
    const std::time_t eventEpoch = nowEpoch - static_cast<std::time_t>(deltaSec);
    return formatEpochIsoUtc(eventEpoch);
}

#endif // ARDUINO
