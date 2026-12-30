#ifndef DISPLAY_SERVICE_H
#define DISPLAY_SERVICE_H

#ifdef ARDUINO
#include <TFT_eSPI.h>
#endif

/**
 * @brief Interface utilisateur embarquee sur l'ecran TFT couleur 240x135 du TTGO T-Display.
 * Rendu double-bufferise via TFT_eSprite pour eliminer tout scintillement lors des
 * rafraichissements periodiques, avec barre d'etat reseau/LED permanente.
 */
class DisplayService {
private:
#ifdef ARDUINO
    TFT_eSPI tft_;
    TFT_eSprite canvas_;
    bool spriteReady_;
#endif
    static constexpr int SCREEN_W = 240;
    static constexpr int SCREEN_H = 135;

    DisplayService();

public:
    DisplayService(const DisplayService&) = delete;
    DisplayService& operator=(const DisplayService&) = delete;

    static DisplayService* getInstance();

    void begin();
    void showBootSplash(const char* statusLine);
    void renderPage(int pageIndex, int totalPages);
};

#endif // DISPLAY_SERVICE_H
