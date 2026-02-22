#include "sound.h"

void SoundManager::init() {
    pinMode(WIO_BUZZER, OUTPUT);
}

void SoundManager::click() {
    tone(WIO_BUZZER, 4000, 5);    // 4kHz, 5ms — subtle tick
}

void SoundManager::confirm() {
    tone(WIO_BUZZER, 2000, 30);   // 2kHz, 30ms — confirmation
}

void SoundManager::back() {
    tone(WIO_BUZZER, 3000, 8);    // 3kHz, 8ms — quick blip
}

void SoundManager::brewComplete() {
    // Ascending three-note chime (C5 → E5 → G5)
    tone(WIO_BUZZER, 1047, 150);
    delay(160);
    tone(WIO_BUZZER, 1319, 150);
    delay(160);
    tone(WIO_BUZZER, 1568, 300);
}

void SoundManager::error() {
    for (int i = 0; i < 3; i++) {
        tone(WIO_BUZZER, 400, 200);
        delay(250);
    }
}
