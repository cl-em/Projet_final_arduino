#ifdef ARDUINO

#include "ButtonService.h"
#include "../../config/config.h"

#include <Arduino.h>

ButtonService::ButtonService()
    : left_{BUTTON_LEFT_PIN, true, true, false, 0, 0},
      right_{BUTTON_RIGHT_PIN, true, true, false, 0, 0} {}

ButtonService* ButtonService::getInstance() {
    static ButtonService instance;
    return &instance;
}

void ButtonService::begin() {
    pinMode(BUTTON_LEFT_PIN, INPUT_PULLUP);
    // GPIO 35 dispose d'une resistance de tirage externe sur le TTGO T-Display
    pinMode(BUTTON_RIGHT_PIN, INPUT);
}

ButtonEvent ButtonService::pollOne(ButtonState& btn,
                                   unsigned long nowMs,
                                   ButtonEvent shortEvt,
                                   ButtonEvent longEvt) {
    const bool rawHigh = (digitalRead(btn.pin) == HIGH);

    if (rawHigh != btn.lastRawLevel) {
        btn.lastTransitionMs = nowMs;
        btn.lastRawLevel = rawHigh;
    }

    if ((nowMs - btn.lastTransitionMs) >= DEBOUNCE_MS) {
        if (rawHigh != btn.stableLevel) {
            btn.stableLevel = rawHigh;
            if (!btn.stableLevel) {
                // Appui detecte (actif bas)
                btn.pressStartMs = nowMs;
                btn.longHandled = false;
            } else {
                // Relachement
                if (!btn.longHandled && btn.pressStartMs > 0) {
                    btn.pressStartMs = 0;
                    return shortEvt;
                }
                btn.pressStartMs = 0;
            }
        } else if (!btn.stableLevel && !btn.longHandled && btn.pressStartMs > 0) {
            if ((nowMs - btn.pressStartMs) >= LONG_PRESS_MS) {
                btn.longHandled = true;
                return longEvt;
            }
        }
    }

    return BUTTON_NONE;
}

ButtonEvent ButtonService::poll() {
    const unsigned long nowMs = millis();
    const ButtonEvent leftEvt = pollOne(left_, nowMs, BUTTON_LEFT_SHORT, BUTTON_LEFT_LONG);
    if (leftEvt != BUTTON_NONE) {
        return leftEvt;
    }
    return pollOne(right_, nowMs, BUTTON_RIGHT_SHORT, BUTTON_RIGHT_LONG);
}

#endif // ARDUINO
