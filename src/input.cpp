#include "input.h"

// Button index mapping
// 0-4: Joystick (up, down, left, right, press)
// 5-7: Top buttons (A=confirm, B=context, C=back)
static const InputEvent EVENT_MAP[] = {
    InputEvent::JOY_UP,
    InputEvent::JOY_DOWN,
    InputEvent::JOY_LEFT,
    InputEvent::JOY_RIGHT,
    InputEvent::JOY_PRESS,
    InputEvent::BTN_A,
    InputEvent::BTN_B,
    InputEvent::BTN_C
};

// Joystick directions (indices 0-3) support repeat; others don't
static const bool SUPPORTS_REPEAT[] = {
    true, true, true, true,   // joystick directions
    false,                     // joystick press
    false, false, false        // buttons A, B, C
};

void InputHandler::init() {
    initButton(0, WIO_5S_UP);
    initButton(1, WIO_5S_DOWN);
    initButton(2, WIO_5S_LEFT);
    initButton(3, WIO_5S_RIGHT);
    initButton(4, WIO_5S_PRESS);
    initButton(5, WIO_KEY_A);
    initButton(6, WIO_KEY_B);
    initButton(7, WIO_KEY_C);
}

void InputHandler::initButton(uint8_t index, uint8_t pin) {
    pinMode(pin, INPUT_PULLUP);
    _buttons[index].pin = pin;
    _buttons[index].lastReading = HIGH;
    _buttons[index].pressed = false;
    _buttons[index].lastChangeMs = 0;
    _buttons[index].pressStartMs = 0;
    _buttons[index].repeatStarted = false;
}

bool InputHandler::readDebounced(uint8_t index) {
    ButtonState& btn = _buttons[index];
    bool reading = digitalRead(btn.pin);  // Active LOW
    uint32_t now = millis();

    if (reading != btn.lastReading) {
        btn.lastChangeMs = now;
    }
    btn.lastReading = reading;

    if ((now - btn.lastChangeMs) >= DEBOUNCE_MS) {
        bool isPressed = (reading == LOW);  // Active LOW buttons

        if (isPressed && !btn.pressed) {
            // Fresh press
            btn.pressed = true;
            btn.pressStartMs = now;
            btn.repeatStarted = false;
            return true;
        }

        if (isPressed && btn.pressed && SUPPORTS_REPEAT[index]) {
            // Held down — check for repeat
            uint32_t holdTime = now - btn.pressStartMs;
            if (!btn.repeatStarted && holdTime >= REPEAT_DELAY_MS) {
                btn.repeatStarted = true;
                btn.pressStartMs = now;  // Reset for repeat timing
                return true;
            }
            if (btn.repeatStarted && holdTime >= REPEAT_RATE_MS) {
                btn.pressStartMs = now;  // Reset for next repeat
                return true;
            }
        }

        if (!isPressed) {
            btn.pressed = false;
            btn.repeatStarted = false;
        }
    }

    return false;
}

InputEvent InputHandler::poll() {
    for (uint8_t i = 0; i < NUM_BUTTONS; i++) {
        if (readDebounced(i)) {
            return EVENT_MAP[i];
        }
    }
    return InputEvent::NONE;
}
