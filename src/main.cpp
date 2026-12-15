#include <M5Unified.h>
#include "config.h"

void setup() {
    M5.begin();
    M5.Display.println("KeyReminder v0.1");
    Serial.println("BOOT OK");
    M5.Speaker.begin();
    delay(1000);
}

void loop() {
    M5.update();

    if (M5.BtnA.isPressed()) {
        Serial.println("BTN_A_PRESSED");
    }

    delay(50);
}
