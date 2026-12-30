#ifdef ARDUINO

#include "DisplayService.h"
#include "../../config/config.h"
#include "../../domain/SensorMath.h"
#include "../../network/wifi/WiFiManagerService.h"
#include "../output/LedService.h"
#include "../sensors/SensorManager.h"

#include <Arduino.h>
#include <cstdio>

static constexpr uint16_t COL_BG        = 0x0861; // Bleu nuit profond
static constexpr uint16_t COL_BAR       = 0x10E3; // Barre sombre
static constexpr uint16_t COL_ACCENT    = 0x05FF; // Cyan vif
static constexpr uint16_t COL_OK        = 0x2668; // Vert emeraude
static constexpr uint16_t COL_WARN      = 0xFD20; // Ambre
static constexpr uint16_t COL_ERR       = 0xF986; // Rouge corail
static constexpr uint16_t COL_MUTED     = 0xAD55; // Gris clair

namespace {

template <typename Surface>
void renderSplashOn(Surface& g, int w, const char* statusLine) {
    g.fillScreen(COL_BG);
    g.fillRect(0, 0, w, 24, COL_BAR);
    g.setTextColor(COL_ACCENT, COL_BAR);
    g.setTextSize(1);
    g.setCursor(8, 8);
    g.print("HAI912I - TTGO IoT Supervision");

    g.setTextColor(TFT_WHITE, COL_BG);
    g.setTextSize(2);
    g.setCursor(12, 48);
    g.print("Initialisation");

    g.setTextColor(COL_WARN, COL_BG);
    g.setTextSize(1);
    g.setCursor(12, 84);
    g.print(statusLine ? statusLine : "Demarrage...");
}

template <typename Surface>
void drawHeaderOn(Surface& g, int w, int pageIndex, int totalPages) {
    g.fillRect(0, 0, w, 22, COL_BAR);

    const auto* wifi = WiFiManagerService::getInstance();
    const auto& led = LedService::getInstance()->controller();

    g.setTextSize(1);
    g.setTextColor(COL_ACCENT, COL_BAR);
    g.setCursor(6, 7);
    g.printf("%s %s", wifi->modeString(), wifi->ipAddress().c_str());

    const bool isAuto = (led.mode() == LedControlMode::Auto);
    const uint16_t modeColor = isAuto ? COL_WARN : COL_MUTED;
    g.setTextColor(modeColor, COL_BAR);
    g.setCursor(154, 7);
    g.print(isAuto ? "AUTO" : "MAN");

    const uint16_t ledBg = led.isOn() ? COL_OK : COL_ERR;
    g.fillRoundRect(184, 3, 28, 15, 3, ledBg);
    g.setTextColor(TFT_BLACK, ledBg);
    g.setCursor(189, 7);
    g.print(led.isOn() ? "ON" : "OFF");

    g.setTextColor(COL_MUTED, COL_BAR);
    g.setCursor(218, 7);
    g.printf("%d/%d", pageIndex + 1, totalPages);
}

template <typename Surface>
void drawFooterOn(Surface& g, int w, int h, const char* hint) {
    g.fillRect(0, h - 16, w, 16, COL_BAR);
    g.setTextSize(1);
    g.setTextColor(COL_MUTED, COL_BAR);
    g.setCursor(6, h - 12);
    g.print(hint);
}

template <typename Surface>
void renderOverviewOn(Surface& g) {
    const auto* wifi = WiFiManagerService::getInstance();
    const auto* sensors = SensorManager::getInstance();

    g.setTextSize(1);
    g.setTextColor(COL_ACCENT, COL_BG);
    g.setCursor(8, 28);
    g.printf("Reseau : %s (http://%s.local)", wifi->ssid().c_str(), MDNS_HOSTNAME);

    g.setTextColor(TFT_WHITE, COL_BG);
    g.setCursor(8, 42);
    g.printf("API    : http://%s/", wifi->ipAddress().c_str());

    int y = 60;
    for (const SensorService* s : sensors->getAllSensors()) {
        if (!s) continue;
        const auto& meta = s->metadata();
        const auto& r = s->latestReading();
        const char* label = (meta.id == 0) ? "Luminosite" : "Temperature";
        const char* unitAscii = (meta.id == 0) ? "lux" : "C";

        g.setTextColor(COL_MUTED, COL_BG);
        g.setCursor(8, y);
        g.printf("%-11s:", label);

        if (r.valid) {
            g.setTextColor(COL_OK, COL_BG);
            g.setCursor(86, y);
            g.printf("%.1f %s", r.value, unitAscii);
        } else {
            g.setTextColor(COL_ERR, COL_BG);
            g.setCursor(86, y);
            g.print("Pas de mesure");
        }
        y += 18;
    }

    const auto& th = LedService::getInstance()->controller().thresholdConfig();
    g.setTextColor(COL_MUTED, COL_BG);
    g.setCursor(8, 98);
    if (th.configured) {
        g.printf("Seuil : C%d %s %.1f (%s)",
                 th.sensorId,
                 LedController::conditionToString(th.condition),
                 th.threshold,
                 th.enabled ? "actif" : "pause");
    } else {
        g.print("Seuil : Aucun seuil configure");
    }
}

template <typename Surface>
void renderSensorOn(Surface& g, int sensorId) {
    const SensorService* sensor = SensorManager::getInstance()->getSensorById(sensorId);
    if (!sensor) {
        g.setTextColor(COL_ERR, COL_BG);
        g.setTextSize(2);
        g.setCursor(10, 55);
        g.print("Capteur absent");
        return;
    }

    const auto& meta = sensor->metadata();
    const auto& r = sensor->latestReading();
    const char* title = (meta.id == 0) ? "Capteur Luminosite" : "Capteur Temperature";
    const char* unitAscii = (meta.id == 0) ? "lux" : "deg C";

    g.setTextSize(1);
    g.setTextColor(COL_ACCENT, COL_BG);
    g.setCursor(8, 28);
    g.printf("%s (ID %d | GPIO %d)", title, meta.id, meta.pin);

    if (r.valid) {
        g.setTextSize(3);
        g.setTextColor(TFT_WHITE, COL_BG);
        g.setCursor(10, 48);
        g.printf("%.1f", r.value);

        g.setTextSize(2);
        g.setTextColor(COL_ACCENT, COL_BG);
        g.print(" ");
        g.print(unitAscii);

        if (sensor->hasRecordedStats()) {
            g.setTextSize(1);
            g.setTextColor(COL_MUTED, COL_BG);
            g.setCursor(10, 88);
            g.printf("Min: %.1f | Max: %.1f | N=%lu",
                     sensor->minRecorded(),
                     sensor->maxRecorded(),
                     static_cast<unsigned long>(sensor->validSampleCount()));
        }

        float norm = (meta.id == 0) ? (r.value / 2000.0f) : (r.value / 50.0f);
        if (norm < 0.0f) norm = 0.0f;
        if (norm > 1.0f) norm = 1.0f;

        g.drawRoundRect(10, 102, 220, 10, 3, COL_MUTED);
        const int fillW = static_cast<int>(216.0f * norm);
        if (fillW > 0) {
            g.fillRoundRect(12, 104, fillW, 6, 2, COL_OK);
        }
    } else {
        g.setTextSize(2);
        g.setTextColor(COL_ERR, COL_BG);
        g.setCursor(10, 52);
        g.print("PAS DE MESURE");

        g.setTextSize(1);
        g.setTextColor(COL_WARN, COL_BG);
        g.setCursor(10, 84);
        g.printf("Etat: %s (ADC=%d)", SensorMath::statusToString(r.status), r.rawAdc);
    }
}

template <typename Surface>
void renderLedOn(Surface& g) {
    const auto* ledSvc = LedService::getInstance();
    const auto& ctrl = ledSvc->controller();

    g.setTextSize(1);
    g.setTextColor(COL_ACCENT, COL_BG);
    g.setCursor(8, 28);
    g.printf("Sortie LED (GPIO %d)", ledSvc->pin());

    g.setTextSize(3);
    g.setTextColor(ctrl.isOn() ? COL_OK : COL_ERR, COL_BG);
    g.setCursor(10, 48);
    g.print(ctrl.isOn() ? "ALLUMEE" : "ETEINTE");

    g.setTextSize(1);
    g.setTextColor(TFT_WHITE, COL_BG);
    g.setCursor(10, 84);
    g.printf("Mode pilotage : %s",
             ctrl.mode() == LedControlMode::Auto ? "AUTOMATIQUE (seuil)" : "MANUEL");

    g.setTextColor(COL_MUTED, COL_BG);
    g.setCursor(10, 98);
    g.printf("Derniere source : %s", LedController::sourceToString(ctrl.lastSource()));
}

template <typename Surface>
void renderThresholdOn(Surface& g) {
    const auto& ctrl = LedService::getInstance()->controller();
    const auto& th = ctrl.thresholdConfig();

    g.setTextSize(1);
    g.setTextColor(COL_ACCENT, COL_BG);
    g.setCursor(8, 28);
    g.print("Configuration Seuil Automatique");

    if (!th.configured) {
        g.setTextSize(2);
        g.setTextColor(COL_MUTED, COL_BG);
        g.setCursor(10, 56);
        g.print("Aucun seuil");
        g.setTextSize(1);
        g.setCursor(10, 86);
        g.print("Configurez via PUT /api/threshold");
        return;
    }

    const char* sName = (th.sensorId == 0) ? "Luminosite" : ((th.sensorId == 1) ? "Temperature" : "Inconnu");
    const char* sUnit = (th.sensorId == 0) ? "lux" : "C";

    g.setTextColor(TFT_WHITE, COL_BG);
    g.setCursor(10, 46);
    g.printf("Capteur   : %s (ID %d)", sName, th.sensorId);

    const char* condLabel = "Superieur (>)";
    if (th.condition == ThresholdCondition::LessThan) condLabel = "Inferieur (<)";
    else if (th.condition == ThresholdCondition::Cross) condLabel = "Bascule (cross)";

    g.setCursor(10, 62);
    g.printf("Condition : %s", condLabel);

    g.setTextColor(COL_WARN, COL_BG);
    g.setCursor(10, 78);
    g.printf("Seuil     : %.1f %s (hyst %.1f)", th.threshold, sUnit, th.hysteresis);

    g.setTextColor(th.enabled ? COL_OK : COL_ERR, COL_BG);
    g.setCursor(10, 94);
    g.printf("Statut    : %s", th.enabled ? "ACTIF (Mode AUTO)" : "EN PAUSE (Mode MANUEL)");
}

template <typename Surface>
void renderFullPageOn(Surface& g, int w, int h, int pageIndex, int totalPages) {
    g.fillScreen(COL_BG);
    drawHeaderOn(g, w, pageIndex, totalPages);

    switch (pageIndex) {
        case 0:
            renderOverviewOn(g);
            drawFooterOn(g, w, h, "< G/D: Page | Long D: Toggle LED >");
            break;
        case 1:
            renderSensorOn(g, 0);
            drawFooterOn(g, w, h, "< G/D: Page | Capteur Luminosite >");
            break;
        case 2:
            renderSensorOn(g, 1);
            drawFooterOn(g, w, h, "< G/D: Page | Capteur Temperature >");
            break;
        case 3:
            renderLedOn(g);
            drawFooterOn(g, w, h, "< Long D: Inverser LED manuellement >");
            break;
        case 4:
            renderThresholdOn(g);
            drawFooterOn(g, w, h, "< Long G: Activer/Pause Mode AUTO >");
            break;
        default:
            renderOverviewOn(g);
            drawFooterOn(g, w, h, "< G/D: Navigation >");
            break;
    }
}

} // namespace

DisplayService::DisplayService()
    : tft_(TFT_eSPI()),
      canvas_(&tft_),
      spriteReady_(false) {}

DisplayService* DisplayService::getInstance() {
    static DisplayService instance;
    return &instance;
}

void DisplayService::begin() {
    tft_.init();
    tft_.setRotation(1); // Paysage 240x135
    tft_.fillScreen(COL_BG);

    pinMode(TFT_BL_PIN, OUTPUT);
    digitalWrite(TFT_BL_PIN, HIGH);

    canvas_.setColorDepth(16);
    spriteReady_ = (canvas_.createSprite(SCREEN_W, SCREEN_H) != nullptr);
}

void DisplayService::showBootSplash(const char* statusLine) {
    if (spriteReady_) {
        renderSplashOn(canvas_, SCREEN_W, statusLine);
        canvas_.pushSprite(0, 0);
    } else {
        renderSplashOn(tft_, SCREEN_W, statusLine);
    }
}

void DisplayService::renderPage(int pageIndex, int totalPages) {
    if (spriteReady_) {
        renderFullPageOn(canvas_, SCREEN_W, SCREEN_H, pageIndex, totalPages);
        canvas_.pushSprite(0, 0);
    } else {
        renderFullPageOn(tft_, SCREEN_W, SCREEN_H, pageIndex, totalPages);
    }
}

#endif // ARDUINO
