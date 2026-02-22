#pragma once

#include <Arduino.h>

class SoundManager {
public:
    void init();
    void click();           // Subtle navigation tick
    void confirm();         // Selection confirmation
    void back();            // Back/cancel blip
    void brewComplete();    // Ascending three-note chime
    void error();           // Warning beeps
};
