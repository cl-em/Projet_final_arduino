#ifdef ARDUINO

#include "Application.h"
#include "../config/config.h"
#include "../config/network_defaults.h"

#include <Arduino.h>

Application::Application()
    : clock_(nullptr),
      display_(nullptr),
      buttons_(nullptr),
      leds_(nullptr),
      sensors_(nullptr),
      wifi_(nullptr),
      handlers_(nullptr),
      apiServer_(nullptr),
      ota_(nullptr),
      pageIndex_(0),
      lastSensorMs_(0),
      lastLedEvalMs_(0),
      lastDisplayMs_(0),
      lastHistoryMs_(0) {}

Application::~Application() {
    delete apiServer_;
    delete handlers_;
    delete ota_;
}

void Application::initialize() {
    Serial.begin(115200);
    delay(200);
    analogReadResolution(12);
    analogSetAttenuation(ADC_11db);

    Serial.printf("\n=== %s v%s ===\n", FIRMWARE_NAME, FIRMWARE_VERSION);

    clock_ = ClockService::getInstance();
    display_ = DisplayService::getInstance();
    display_->begin();
    display_->showBootSplash("Initialisation materielle...");

    buttons_ = ButtonService::getInstance();
    buttons_->begin();

    leds_ = LedService::getInstance();
    leds_->begin();

    sensors_ = SensorManager::getInstance();
    // Premiere lecture immediate afin que l'API dispose de mesures des la premiere milliseconde
    sensors_->sampleAll();

    wifi_ = WiFiManagerService::getInstance();
    wifi_->begin([this](const char* msg) {
        if (display_) {
            display_->showBootSplash(msg);
        }
    });

    ota_ = new OTAManager(FIRMWARE_NAME);
    ota_->setPassword(OTA_PASSWORD);
    ota_->begin();

    handlers_ = new HandlerList();
    apiServer_ = new APIServer(API_PORT, handlers_);
    apiServer_->begin();

    // Premier point d'historique apres connexion reseau/NTP
    sensors_->recordAllHistory(*clock_);

    const unsigned long nowMs = millis();
    lastSensorMs_ = nowMs;
    lastLedEvalMs_ = nowMs;
    lastHistoryMs_ = nowMs;
    updateDisplay(nowMs, true);
}

void Application::update() {
    if (apiServer_) apiServer_->handleClient();
    if (ota_) ota_->handle();
    if (wifi_) wifi_->update();

    const unsigned long nowMs = millis();
    handleButtons();
    updateSensors(nowMs);
    updateThresholdEvaluation(nowMs);
    updateHistory(nowMs);
    updateDisplay(nowMs, false);
}

void Application::handleButtons() {
    if (!buttons_) return;
    const ButtonEvent evt = buttons_->poll();
    if (evt == BUTTON_NONE) return;

    switch (evt) {
        case BUTTON_LEFT_SHORT:
            pageIndex_ = (pageIndex_ - 1 + TOTAL_PAGES) % TOTAL_PAGES;
            break;
        case BUTTON_RIGHT_SHORT:
            pageIndex_ = (pageIndex_ + 1) % TOTAL_PAGES;
            break;
        case BUTTON_RIGHT_LONG:
            // Permet de tester la resynchronisation B2 suite a une action physique sur la carte !
            if (leds_) {
                leds_->toggle(LedChangeSource::Button);
                Serial.printf("[Bouton] Basculement manuel LED -> %s\n",
                              leds_->controller().isOn() ? "ON" : "OFF");
            }
            break;
        case BUTTON_LEFT_LONG:
            if (leds_) {
                const bool currentlyAuto = (leds_->controller().mode() == LedControlMode::Auto);
                if (leds_->setAutoModeEnabled(!currentlyAuto)) {
                    Serial.printf("[Bouton] Mode automatique -> %s\n", !currentlyAuto ? "ACTIF" : "PAUSE");
                }
            }
            break;
        default:
            break;
    }

    updateDisplay(millis(), true);
}

void Application::updateSensors(unsigned long nowMs) {
    if (!sensors_) return;
    if ((nowMs - lastSensorMs_) >= SENSOR_UPDATE_INTERVAL_MS) {
        lastSensorMs_ = nowMs;
        sensors_->sampleAll();
    }
}

void Application::updateThresholdEvaluation(unsigned long nowMs) {
    if (!leds_ || !sensors_) return;
    if ((nowMs - lastLedEvalMs_) >= LED_EVAL_INTERVAL_MS) {
        lastLedEvalMs_ = nowMs;
        const auto& th = leds_->controller().thresholdConfig();
        if (!th.configured || !th.enabled) {
            return;
        }
        const SensorService* target = sensors_->getSensorById(th.sensorId);
        if (target) {
            leds_->evaluateSensor(target->latestReading());
        }
    }
}

void Application::updateHistory(unsigned long nowMs) {
    if (!sensors_ || !clock_) return;
    if ((nowMs - lastHistoryMs_) >= HISTORY_SAMPLE_INTERVAL_MS) {
        lastHistoryMs_ = nowMs;
        sensors_->recordAllHistory(*clock_);
    }
}

void Application::updateDisplay(unsigned long nowMs, bool force) {
    if (!display_) return;
    if (force || (nowMs - lastDisplayMs_) >= DISPLAY_UPDATE_INTERVAL_MS) {
        lastDisplayMs_ = nowMs;
        display_->renderPage(pageIndex_, TOTAL_PAGES);
    }
}

#endif // ARDUINO
