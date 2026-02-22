#pragma once

#include <TFT_eSPI.h>
#include "types.h"
#include "config.h"

class UIRenderer {
public:
    UIRenderer() : tft(), _spr(&tft) {}

    void init();

    // Full screen draws (on state transitions)
    void drawSplash();
    void drawHome(int8_t selectedCard);
    void drawSettings(AppState settingsState, const UserPreferences& prefs, int8_t selectedRow);
    void drawBrewing(BrewMode mode, const BrewProgress& progress, const SensorData& sensors);
    void drawComplete(BrewMode mode, const BrewProgress& progress);
    void drawError(const char* message);

    // Partial updates (within a state)
    void updateSplashProgress(uint8_t percent);
    void updateHomeSelection(int8_t prevCard, int8_t newCard);
    void updateSettingsRow(AppState state, const UserPreferences& prefs,
                           int8_t prevRow, int8_t newRow, int8_t totalRows);
    void updateSettingsValue(AppState state, const UserPreferences& prefs, int8_t row);
    void updateBrewProgress(BrewMode mode, const BrewProgress& progress, const SensorData& sensors);

    void setBacklight(uint8_t brightness);

    TFT_eSPI tft;

private:
    TFT_eSprite _spr;

    // Minimal draw primitives
    void drawArc(int16_t cx, int16_t cy, int16_t radius, int16_t thickness,
                 float startDeg, float endDeg, uint16_t color);
    void drawDots(int16_t cx, int16_t cy, int8_t count, int8_t active, int16_t spacing);
    void drawSettingsRowImpl(int16_t y, const char* label, const char* value, bool selected);
    void drawCheckmark(int16_t cx, int16_t cy);

    // Formatting
    static void formatSettingValue(char* buf, size_t len, AppState state,
                                   const UserPreferences& prefs, int8_t row);
    static void formatSettingLabel(char* buf, size_t len, AppState state, int8_t row);
    static int8_t getSettingsRowCount(AppState state);
    static void formatTime(char* buf, size_t len, uint32_t ms);
    static const char* brewPhaseLabel(BrewPhase phase);
    static const char* brewModeLabel(BrewMode mode);
    static const char* strengthLabel(BrewStrength s);
};
