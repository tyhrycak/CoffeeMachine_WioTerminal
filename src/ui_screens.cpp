#include "ui.h"

// Font aliases — thin (regular weight) for clean look
#define FSS9   &FreeSans9pt7b
#define FSS12  &FreeSans12pt7b
#define FSS18  &FreeSans18pt7b
#define FSS24  &FreeSans24pt7b

// ============================================================
// SPLASH — Animated ring + phased text reveals
// ============================================================

void UIRenderer::drawSplash() {
    tft.fillScreen(COLOR_BG);
    // Everything driven by updateSplashProgress phases
}

void UIRenderer::updateSplashProgress(uint8_t percent) {
    static float lastRingDeg;
    static uint8_t phase;

    // Reset on new splash cycle
    if (percent <= 1) {
        lastRingDeg = 90.0f;
        phase = 0;
        return;
    }

    // Phase 1 (2-35%): Ring draws itself from top, counter-clockwise
    if (percent >= 2 && percent <= 35) {
        float endDeg = 90.0f + 360.0f * (float)(percent - 2) / 33.0f;
        if (endDeg > 450.0f) endDeg = 450.0f;
        if (endDeg > lastRingDeg) {
            drawArc(SCREEN_W / 2, 78, 28, 2,
                    lastRingDeg, endDeg, COLOR_ACCENT);
            lastRingDeg = endDeg;
        }
    }

    // Phase 2 (38%): Brand name appears
    if (percent >= 38 && !(phase & 1)) {
        tft.setFreeFont(FSS18);
        tft.setTextColor(COLOR_TEXT_PRIMARY, COLOR_BG);
        tft.setTextDatum(MC_DATUM);
        tft.drawString("PURE BREW", SCREEN_W / 2, 138);
        phase |= 1;
    }

    // Phase 3 (42-72%): Line grows from center
    if (percent > 42 && percent <= 72) {
        int16_t halfW = (int32_t)120 * (percent - 42) / 30;
        tft.fillRect(SCREEN_W / 2 - halfW, 164, halfW * 2, 1, COLOR_ACCENT);
    }

    // Phase 4 (78%): Tagline appears
    if (percent >= 78 && !(phase & 2)) {
        tft.setFreeFont(FSS9);
        tft.setTextColor(COLOR_TEXT_SECONDARY, COLOR_BG);
        tft.setTextDatum(MC_DATUM);
        tft.drawString("plastic-free", SCREEN_W / 2, 186);
        phase |= 2;
    }
}

// ============================================================
// HOME — Huge centered number, small labels, dot selector
// ============================================================

static void drawHomeContent(TFT_eSPI& tft, int8_t selected) {
    const char* modeNames[] = {"Single Cup", "Drip", "Pour Over"};

    // Small label — top
    tft.setFreeFont(FSS9);
    tft.setTextColor(COLOR_TEXT_DIM, COLOR_BG);
    tft.setTextDatum(MC_DATUM);
    tft.drawString("mode", SCREEN_W / 2, 25);

    // Hero number — Font 7 (48px 7-segment), white
    char numBuf[4];
    snprintf(numBuf, sizeof(numBuf), "%d", selected + 1);
    tft.setTextColor(COLOR_TEXT_PRIMARY, COLOR_BG);
    tft.setTextDatum(MC_DATUM);
    tft.drawString(numBuf, SCREEN_W / 2, 88, 7);

    // Mode name — small thin, gray
    tft.setFreeFont(FSS9);
    tft.setTextColor(COLOR_TEXT_SECONDARY, COLOR_BG);
    tft.setTextDatum(MC_DATUM);
    tft.drawString(modeNames[selected], SCREEN_W / 2, 145);

    // Hint — barely visible
    tft.setTextColor(COLOR_TEXT_DIM, COLOR_BG);
    tft.drawString("press to select", SCREEN_W / 2, 218);
}

void UIRenderer::drawHome(int8_t selectedCard) {
    tft.fillScreen(COLOR_BG);
    drawHomeContent(tft, selectedCard);
    drawDots(SCREEN_W / 2, 175, NUM_MODES, selectedCard, 20);
}

void UIRenderer::updateHomeSelection(int8_t prevCard, int8_t newCard) {
    const char* modeNames[] = {"Single Cup", "Drip", "Pour Over"};

    // Hero number — padding erases old
    char numBuf[4];
    snprintf(numBuf, sizeof(numBuf), "%d", newCard + 1);
    tft.setTextColor(COLOR_TEXT_PRIMARY, COLOR_BG);
    tft.setTextDatum(MC_DATUM);
    tft.setTextPadding(50);
    tft.drawString(numBuf, SCREEN_W / 2, 88, 7);

    // Mode name — small thin
    tft.setFreeFont(FSS9);
    tft.setTextColor(COLOR_TEXT_SECONDARY, COLOR_BG);
    tft.setTextDatum(MC_DATUM);
    tft.setTextPadding(200);
    tft.drawString(modeNames[newCard], SCREEN_W / 2, 145);
    tft.setTextPadding(0);

    // Dots — only repaint changed
    int16_t totalW = (NUM_MODES - 1) * 20;
    int16_t startX = SCREEN_W / 2 - totalW / 2;

    int16_t oldX = startX + prevCard * 20;
    tft.fillCircle(oldX, 175, 5, COLOR_BG);
    tft.drawCircle(oldX, 175, 3, COLOR_DOT_INACTIVE);

    int16_t newX = startX + newCard * 20;
    tft.fillCircle(newX, 175, 5, COLOR_BG);
    tft.fillCircle(newX, 175, 4, COLOR_ACCENT);
}

// ============================================================
// SETTINGS — Clean list, selected row in white
// ============================================================

void UIRenderer::drawSettings(AppState settingsState, const UserPreferences& prefs, int8_t selectedRow) {
    tft.fillScreen(COLOR_BG);

    // Title — thin
    const char* title;
    switch (settingsState) {
        case AppState::SETTINGS_SINGLE_CUP: title = "Single Cup"; break;
        case AppState::SETTINGS_DRIP:       title = "Drip"; break;
        case AppState::SETTINGS_POUR_OVER:  title = "Pour Over"; break;
        default: title = ""; break;
    }

    tft.setFreeFont(FSS12);
    tft.setTextColor(COLOR_TEXT_PRIMARY, COLOR_BG);
    tft.setTextDatum(MC_DATUM);
    tft.drawString(title, SCREEN_W / 2, 22);

    // Thin separator
    tft.drawFastHLine(30, 38, 260, COLOR_LINE);

    // Rows
    int8_t numRows = getSettingsRowCount(settingsState);
    char labelBuf[20];
    char valueBuf[20];

    for (int8_t i = 0; i < numRows; i++) {
        formatSettingLabel(labelBuf, sizeof(labelBuf), settingsState, i);
        formatSettingValue(valueBuf, sizeof(valueBuf), settingsState, prefs, i);
        int16_t y = SETTINGS_ROW_Y0 + i * SETTINGS_ROW_H;
        drawSettingsRowImpl(y, labelBuf, valueBuf, i == selectedRow);
    }

    // Bottom hints
    tft.setFreeFont(FSS9);
    tft.setTextColor(COLOR_TEXT_DIM, COLOR_BG);
    tft.setTextDatum(ML_DATUM);
    tft.drawString("back", 12, 228);
    tft.setTextDatum(MR_DATUM);
    tft.setTextColor(COLOR_ACCENT, COLOR_BG);
    tft.drawString("brew", 308, 228);
}

void UIRenderer::updateSettingsRow(AppState state, const UserPreferences& prefs,
                                    int8_t prevRow, int8_t newRow, int8_t totalRows) {
    char labelBuf[20];
    char valueBuf[20];

    if (prevRow >= 0 && prevRow < totalRows) {
        formatSettingLabel(labelBuf, sizeof(labelBuf), state, prevRow);
        formatSettingValue(valueBuf, sizeof(valueBuf), state, prefs, prevRow);
        drawSettingsRowImpl(SETTINGS_ROW_Y0 + prevRow * SETTINGS_ROW_H, labelBuf, valueBuf, false);
    }
    if (newRow >= 0 && newRow < totalRows) {
        formatSettingLabel(labelBuf, sizeof(labelBuf), state, newRow);
        formatSettingValue(valueBuf, sizeof(valueBuf), state, prefs, newRow);
        drawSettingsRowImpl(SETTINGS_ROW_Y0 + newRow * SETTINGS_ROW_H, labelBuf, valueBuf, true);
    }
}

void UIRenderer::updateSettingsValue(AppState state, const UserPreferences& prefs, int8_t row) {
    char labelBuf[20];
    char valueBuf[20];
    formatSettingLabel(labelBuf, sizeof(labelBuf), state, row);
    formatSettingValue(valueBuf, sizeof(valueBuf), state, prefs, row);
    drawSettingsRowImpl(SETTINGS_ROW_Y0 + row * SETTINGS_ROW_H, labelBuf, valueBuf, true);
}

// ============================================================
// BREWING — Arc gauge, large temp, small labels
// ============================================================

void UIRenderer::drawBrewing(BrewMode mode, const BrewProgress& progress, const SensorData& sensors) {
    tft.fillScreen(COLOR_BG);

    // Phase label — small, top
    tft.setFreeFont(FSS9);
    tft.setTextColor(COLOR_TEXT_DIM, COLOR_BG);
    tft.setTextDatum(MC_DATUM);
    tft.drawString(brewPhaseLabel(progress.phase), SCREEN_W / 2, 16);

    // Arc track (full, dim)
    drawArc(ARC_CX, ARC_CY, ARC_RADIUS, ARC_THICKNESS,
            ARC_START_DEG, ARC_END_DEG, COLOR_ACCENT_MUTED);

    // Arc fill
    if (progress.progressPercent > 0) {
        float fillEnd = ARC_START_DEG + (float)(ARC_END_DEG - ARC_START_DEG) * progress.progressPercent / 100.0f;
        drawArc(ARC_CX, ARC_CY, ARC_RADIUS, ARC_THICKNESS,
                ARC_START_DEG, fillEnd, COLOR_ACCENT);
    }

    // Temperature — huge, centered in arc
    char tempBuf[8];
    snprintf(tempBuf, sizeof(tempBuf), "%.0f", sensors.waterTempF);
    tft.setTextColor(COLOR_TEXT_PRIMARY, COLOR_BG);
    tft.setTextDatum(MC_DATUM);
    tft.drawString(tempBuf, ARC_CX, ARC_CY - 8, 7);

    // Unit label — tiny
    tft.setFreeFont(FSS9);
    tft.setTextColor(COLOR_TEXT_DIM, COLOR_BG);
    tft.drawString("F", ARC_CX, ARC_CY + 28);

    // Elapsed time — small
    char timeBuf[10];
    formatTime(timeBuf, sizeof(timeBuf), progress.totalBrewMs);
    tft.setFreeFont(FSS9);
    tft.setTextColor(COLOR_TEXT_SECONDARY, COLOR_BG);
    tft.setTextDatum(MC_DATUM);
    tft.drawString(timeBuf, SCREEN_W / 2, SCREEN_H - 28);

    // Percentage
    char pctBuf[8];
    snprintf(pctBuf, sizeof(pctBuf), "%d%%", progress.progressPercent);
    tft.setTextColor(COLOR_TEXT_DIM, COLOR_BG);
    tft.drawString(pctBuf, SCREEN_W / 2, SCREEN_H - 10);
}

void UIRenderer::updateBrewProgress(BrewMode mode, const BrewProgress& progress, const SensorData& sensors) {
    static uint8_t lastArcPercent = 0;
    if (progress.progressPercent == 0) lastArcPercent = 0;

    // Phase label
    tft.setFreeFont(FSS9);
    tft.setTextColor(COLOR_TEXT_DIM, COLOR_BG);
    tft.setTextDatum(MC_DATUM);
    tft.setTextPadding(160);
    tft.drawString(brewPhaseLabel(progress.phase), SCREEN_W / 2, 16);
    tft.setTextPadding(0);

    // Arc — incremental fill only
    if (progress.progressPercent > lastArcPercent) {
        float oldEnd = ARC_START_DEG + (float)(ARC_END_DEG - ARC_START_DEG) * lastArcPercent / 100.0f;
        float newEnd = ARC_START_DEG + (float)(ARC_END_DEG - ARC_START_DEG) * progress.progressPercent / 100.0f;
        drawArc(ARC_CX, ARC_CY, ARC_RADIUS, ARC_THICKNESS,
                oldEnd, newEnd, COLOR_ACCENT);
        lastArcPercent = progress.progressPercent;
    }

    // Temperature
    char tempBuf[8];
    snprintf(tempBuf, sizeof(tempBuf), "%.0f", sensors.waterTempF);
    tft.setTextColor(COLOR_TEXT_PRIMARY, COLOR_BG);
    tft.setTextDatum(MC_DATUM);
    tft.setTextPadding(100);
    tft.drawString(tempBuf, ARC_CX, ARC_CY - 8, 7);
    tft.setTextPadding(0);

    tft.setFreeFont(FSS9);
    tft.setTextColor(COLOR_TEXT_DIM, COLOR_BG);
    tft.setTextDatum(MC_DATUM);
    tft.drawString("F", ARC_CX, ARC_CY + 28);

    // Time
    char timeBuf[10];
    formatTime(timeBuf, sizeof(timeBuf), progress.totalBrewMs);
    tft.setFreeFont(FSS9);
    tft.setTextColor(COLOR_TEXT_SECONDARY, COLOR_BG);
    tft.setTextDatum(MC_DATUM);
    tft.setTextPadding(100);
    tft.drawString(timeBuf, SCREEN_W / 2, SCREEN_H - 28);
    tft.setTextPadding(0);

    // Percentage
    char pctBuf[8];
    snprintf(pctBuf, sizeof(pctBuf), "%d%%", progress.progressPercent);
    tft.setFreeFont(FSS9);
    tft.setTextColor(COLOR_TEXT_DIM, COLOR_BG);
    tft.setTextDatum(MC_DATUM);
    tft.setTextPadding(80);
    tft.drawString(pctBuf, SCREEN_W / 2, SCREEN_H - 10);
    tft.setTextPadding(0);
}

// ============================================================
// BREW COMPLETE — Clean checkmark + stats
// ============================================================

void UIRenderer::drawComplete(BrewMode mode, const BrewProgress& progress) {
    tft.fillScreen(COLOR_BG);

    // Checkmark ring
    drawCheckmark(SCREEN_W / 2, 60);

    // "done" — thin
    tft.setFreeFont(FSS18);
    tft.setTextColor(COLOR_TEXT_PRIMARY, COLOR_BG);
    tft.setTextDatum(MC_DATUM);
    tft.drawString("done", SCREEN_W / 2, 110);

    // Stats — small, minimal
    char timeBuf[10];
    formatTime(timeBuf, sizeof(timeBuf), progress.totalBrewMs);

    char statLine[40];
    snprintf(statLine, sizeof(statLine), "%s  %s  %dmL",
             brewModeLabel(mode), timeBuf, progress.waterDispensedMl);

    tft.setFreeFont(FSS9);
    tft.setTextColor(COLOR_TEXT_SECONDARY, COLOR_BG);
    tft.setTextDatum(MC_DATUM);
    tft.drawString(statLine, SCREEN_W / 2, 150);

    tft.drawFastHLine(80, 170, 160, COLOR_LINE);

    tft.setTextColor(COLOR_TEXT_DIM, COLOR_BG);
    tft.drawString("press to continue", SCREEN_W / 2, 200);
}

// ============================================================
// ERROR — Red accent, minimal
// ============================================================

void UIRenderer::drawError(const char* message) {
    tft.fillScreen(COLOR_BG);

    // Red ring
    for (int16_t r = 24; r <= 26; r++) {
        tft.drawCircle(SCREEN_W / 2, 60, r, COLOR_ERROR);
    }

    // Exclamation
    tft.setFreeFont(FSS18);
    tft.setTextColor(COLOR_ERROR, COLOR_BG);
    tft.setTextDatum(MC_DATUM);
    tft.drawString("!", SCREEN_W / 2, 64);

    // Message
    tft.setFreeFont(FSS12);
    tft.setTextColor(COLOR_TEXT_PRIMARY, COLOR_BG);
    tft.drawString("error", SCREEN_W / 2, 110);

    tft.setFreeFont(FSS9);
    tft.setTextColor(COLOR_TEXT_SECONDARY, COLOR_BG);
    tft.drawString(message, SCREEN_W / 2, 145);
    tft.drawString("all systems stopped", SCREEN_W / 2, 170);

    tft.setTextColor(COLOR_TEXT_DIM, COLOR_BG);
    tft.drawString("press to dismiss", SCREEN_W / 2, 215);
}
