#pragma once

#include <Arduino.h>
#include "types.h"
#include "config.h"

class InputHandler {
public:
    void init();
    InputEvent poll();      // Returns next event, or NONE

private:
    static const uint8_t NUM_BUTTONS = 8;

    struct ButtonState {
        uint8_t  pin;
        bool     lastReading;
        bool     pressed;
        uint32_t lastChangeMs;
        uint32_t pressStartMs;
        bool     repeatStarted;
    };

    ButtonState _buttons[NUM_BUTTONS];

    void initButton(uint8_t index, uint8_t pin);
    bool readDebounced(uint8_t index);
};
