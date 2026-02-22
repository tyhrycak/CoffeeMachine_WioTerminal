#include "ui.h"
#include <math.h>

// Font aliases — thin (regular weight)
#define FSS9   &FreeSans9pt7b
#define FSS12  &FreeSans12pt7b

#ifndef DEG_TO_RAD
#define DEG_TO_RAD 0.017453292f
#endif

// ============================================================
// INIT
// ============================================================

void UIRenderer::init() {
    tft.init();
    tft.setRotation(3);
    tft.fillScreen(COLOR_BG);
    tft.setTextDatum(TL_DATUM);

    pinMode(LCD_BACKLIGHT, OUTPUT);
    digitalWrite(LCD_BACKLIGHT, HIGH);

    _spr.setColorDepth(16);
}

void UIRenderer::setBacklight(uint8_t brightness) {
    analogWrite(LCD_BACKLIGHT, brightness);
}

// ============================================================
// ARC DRAWING — smooth circular gauge
// ============================================================

void UIRenderer::drawArc(int16_t cx, int16_t cy, int16_t radius, int16_t thickness,
                          float startDeg, float endDeg, uint16_t color) {
    float startRad = startDeg * DEG_TO_RAD;
    float endRad = endDeg * DEG_TO_RAD;
    float step = 0.8f / (float)radius;  // ~1.5px per step for smoothness

    for (float a = startRad; a <= endRad; a += step) {
        float c = cosf(a);
        float s = sinf(a);
        for (int16_t t = 0; t < thickness; t++) {
            int16_t r = radius - t;
            int16_t px = cx + (int16_t)(r * c);
            int16_t py = cy - (int16_t)(r * s);
            if (px >= 0 && px < SCREEN_W && py >= 0 && py < SCREEN_H) {
                tft.drawPixel(px, py, color);
            }
        }
    }
}

// ============================================================
// DOT INDICATORS  ● ○ ○
// ============================================================

void UIRenderer::drawDots(int16_t cx, int16_t cy, int8_t count, int8_t active, int16_t spacing) {
    int16_t totalW = (count - 1) * spacing;
    int16_t startX = cx - totalW / 2;

    for (int8_t i = 0; i < count; i++) {
        int16_t x = startX + i * spacing;
        if (i == active) {
            tft.fillCircle(x, cy, 4, COLOR_ACCENT);
        } else {
            tft.drawCircle(x, cy, 3, COLOR_DOT_INACTIVE);
        }
    }
}

// ============================================================
// CHECKMARK
// ============================================================

void UIRenderer::drawCheckmark(int16_t cx, int16_t cy) {
    // Thin ring
    for (int16_t r = 24; r <= 26; r++) {
        tft.drawCircle(cx, cy, r, COLOR_SUCCESS);
    }
    // Check strokes
    for (int8_t t = -1; t <= 1; t++) {
        tft.drawLine(cx - 10, cy + t, cx - 3, cy + 7 + t, COLOR_SUCCESS);
        tft.drawLine(cx - 3, cy + 7 + t, cx + 10, cy - 8 + t, COLOR_SUCCESS);
    }
}

// ============================================================
// SETTINGS ROW (minimal)
// ============================================================

void UIRenderer::drawSettingsRowImpl(int16_t y, const char* label, const char* value, bool selected) {
    int16_t rowH = SETTINGS_ROW_H;
    tft.fillRect(0, y, SCREEN_W, rowH, COLOR_BG);

    // Label — left aligned
    tft.setFreeFont(FSS9);
    tft.setTextColor(COLOR_TEXT_SECONDARY, COLOR_BG);
    tft.setTextDatum(ML_DATUM);
    tft.drawString(label, 30, y + rowH / 2);

    // Value — right aligned, inset to leave room for ">" arrow
    if (selected) {
        tft.setFreeFont(FSS12);
        tft.setTextColor(COLOR_TEXT_PRIMARY, COLOR_BG);
    } else {
        tft.setFreeFont(FSS9);
        tft.setTextColor(COLOR_TEXT_SECONDARY, COLOR_BG);
    }
    tft.setTextDatum(MR_DATUM);
    tft.drawString(value, 280, y + rowH / 2);

    // Arrows — positioned using actual font width
    if (selected) {
        int16_t valW = tft.textWidth(value);  // still FSS12 from above
        tft.setFreeFont(FSS9);
        tft.setTextColor(COLOR_ACCENT, COLOR_BG);
        tft.setTextDatum(MR_DATUM);
        tft.drawString("<", 280 - valW - 6, y + rowH / 2);
        tft.setTextDatum(ML_DATUM);
        tft.drawString(">", 286, y + rowH / 2);
    }

    // Thin separator line
    tft.drawFastHLine(30, y + rowH - 1, 260, COLOR_LINE);
}

// ============================================================
// FORMATTING UTILITIES
// ============================================================

void UIRenderer::formatTime(char* buf, size_t len, uint32_t ms) {
    uint32_t totalSec = ms / 1000;
    uint8_t min = totalSec / 60;
    uint8_t sec = totalSec % 60;
    snprintf(buf, len, "%d:%02d", min, sec);
}

const char* UIRenderer::brewPhaseLabel(BrewPhase phase) {
    switch (phase) {
        case BrewPhase::PRECHECK:   return "CHECKING";
        case BrewPhase::HEATING:    return "HEATING";
        case BrewPhase::BLOOMING:   return "BLOOM";
        case BrewPhase::BREWING:    return "BREWING";
        case BrewPhase::POUR_PAUSE: return "PAUSE";
        case BrewPhase::DRAINING:   return "DRAINING";
        case BrewPhase::DONE:       return "DONE";
        case BrewPhase::ABORTED:    return "ABORTED";
        case BrewPhase::ERROR_PHASE:return "ERROR";
        default:                    return "";
    }
}

const char* UIRenderer::brewModeLabel(BrewMode mode) {
    switch (mode) {
        case BrewMode::SINGLE_CUP: return "Single Cup";
        case BrewMode::DRIP:       return "Drip";
        case BrewMode::POUR_OVER:  return "Pour Over";
        default:                   return "";
    }
}

const char* UIRenderer::strengthLabel(BrewStrength s) {
    switch (s) {
        case BrewStrength::LIGHT:  return "Light";
        case BrewStrength::MEDIUM: return "Medium";
        case BrewStrength::STRONG: return "Strong";
        default:                   return "?";
    }
}

int8_t UIRenderer::getSettingsRowCount(AppState state) {
    switch (state) {
        case AppState::SETTINGS_SINGLE_CUP: return 3;
        case AppState::SETTINGS_DRIP:       return 3;
        case AppState::SETTINGS_POUR_OVER:  return 5;
        default: return 0;
    }
}

void UIRenderer::formatSettingLabel(char* buf, size_t len, AppState state, int8_t row) {
    switch (state) {
        case AppState::SETTINGS_SINGLE_CUP:
            switch (row) {
                case 0: snprintf(buf, len, "SIZE"); break;
                case 1: snprintf(buf, len, "STRENGTH"); break;
                case 2: snprintf(buf, len, "TEMP"); break;
            }
            break;
        case AppState::SETTINGS_DRIP:
            switch (row) {
                case 0: snprintf(buf, len, "CUPS"); break;
                case 1: snprintf(buf, len, "STRENGTH"); break;
                case 2: snprintf(buf, len, "TEMP"); break;
            }
            break;
        case AppState::SETTINGS_POUR_OVER:
            switch (row) {
                case 0: snprintf(buf, len, "TEMP"); break;
                case 1: snprintf(buf, len, "BLOOM"); break;
                case 2: snprintf(buf, len, "INTERVALS"); break;
                case 3: snprintf(buf, len, "WATER"); break;
                case 4: snprintf(buf, len, "POUR STYLE"); break;
            }
            break;
        default: buf[0] = '\0'; break;
    }
}

void UIRenderer::formatSettingValue(char* buf, size_t len, AppState state,
                                     const UserPreferences& prefs, int8_t row) {
    switch (state) {
        case AppState::SETTINGS_SINGLE_CUP:
            switch (row) {
                case 0: snprintf(buf, len, "%d oz", (int)prefs.singleCup.cupSize); break;
                case 1: snprintf(buf, len, "%s", strengthLabel(prefs.singleCup.strength)); break;
                case 2: snprintf(buf, len, "%d°F", prefs.singleCup.tempF); break;
            }
            break;
        case AppState::SETTINGS_DRIP:
            switch (row) {
                case 0: snprintf(buf, len, "%d", prefs.drip.numCups); break;
                case 1: snprintf(buf, len, "%s", strengthLabel(prefs.drip.strength)); break;
                case 2: snprintf(buf, len, "%d°F", prefs.drip.tempF); break;
            }
            break;
        case AppState::SETTINGS_POUR_OVER:
            switch (row) {
                case 0: snprintf(buf, len, "%d°F", prefs.pourOver.tempF); break;
                case 1: snprintf(buf, len, "%ds", prefs.pourOver.bloomTimeSec); break;
                case 2: snprintf(buf, len, "%d", prefs.pourOver.pourIntervals); break;
                case 3: snprintf(buf, len, "%dmL", prefs.pourOver.totalWaterMl); break;
                case 4: snprintf(buf, len, "%s", prefs.pourOver.pulsePour ? "Pulse" : "Cont."); break;
            }
            break;
        default: buf[0] = '\0'; break;
    }
}
