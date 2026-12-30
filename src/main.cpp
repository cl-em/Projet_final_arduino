#ifdef ARDUINO

#include <Arduino.h>
#include "core/Application.h"

static Application* gApp = nullptr;

void setup() {
    gApp = new Application();
    gApp->initialize();
}

void loop() {
    if (gApp) {
        gApp->update();
    }
}

#endif // ARDUINO
