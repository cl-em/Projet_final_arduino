#ifndef BUTTON_SERVICE_H
#define BUTTON_SERVICE_H

enum ButtonEvent {
    BUTTON_NONE = 0,
    BUTTON_LEFT_SHORT,
    BUTTON_RIGHT_SHORT,
    BUTTON_LEFT_LONG,
    BUTTON_RIGHT_LONG
};

/**
 * @brief Gestion non bloquante des deux boutons physiques du TTGO T-Display
 * avec anti-rebond (50 ms) et detection d'appui long (800 ms) declenchee
 * des que la duree est atteinte (sans attendre le relachement).
 */
class ButtonService {
private:
    struct ButtonState {
        int pin;
        bool lastRawLevel;
        bool stableLevel;
        bool longHandled;
        unsigned long lastTransitionMs;
        unsigned long pressStartMs;
    };

    ButtonState left_;
    ButtonState right_;

    static constexpr unsigned long DEBOUNCE_MS = 50UL;
    static constexpr unsigned long LONG_PRESS_MS = 800UL;

    ButtonService();
    ButtonEvent pollOne(ButtonState& btn,
                        unsigned long nowMs,
                        ButtonEvent shortEvt,
                        ButtonEvent longEvt);

public:
    ButtonService(const ButtonService&) = delete;
    ButtonService& operator=(const ButtonService&) = delete;

    static ButtonService* getInstance();

    void begin();
    ButtonEvent poll();
};

#endif // BUTTON_SERVICE_H
