#include <Arduino.h>
#include "config.h"
#include "types.h"
#include "hal.h"
#include "input.h"
#include "ui.h"
#include "brew_engine.h"
#include "sound.h"

// ============================================================
// GLOBAL STATE (static allocation — no heap)
// ============================================================
static CoffeeHAL     hal;
static InputHandler   input;
static UIRenderer     ui;
static BrewEngine     brewer;
static SoundManager   sound;

static SensorData     sensors;
static UserPreferences prefs;
static BrewProgress   brewProgress;

static AppState       appState     = AppState::SPLASH;
static uint32_t       stateEnteredMs = 0;

// Home screen state
static int8_t         homeSelectedCard = 0;

// Settings screen state
static int8_t         settingsSelectedRow = 0;

// Brew mode being used
static BrewMode       activeBrewMode = BrewMode::SINGLE_CUP;

// Screen redraw needed flag
static bool           needsFullRedraw = true;

// ============================================================
// PREFERENCES (RAM-only for now; FlashStorage has SAMD51 bugs
// in this framework version — add persistence later)
// ============================================================
static void loadPreferences() {
    prefs.magic = PREFS_MAGIC;
    prefs.lastMode = BrewMode::SINGLE_CUP;

    prefs.singleCup.cupSize  = (CupSize)DEFAULT_CUP_SIZE;
    prefs.singleCup.strength = (BrewStrength)DEFAULT_STRENGTH;
    prefs.singleCup.tempF    = DEFAULT_TEMP_F;

    prefs.drip.numCups  = DEFAULT_DRIP_CUPS;
    prefs.drip.strength = (BrewStrength)DEFAULT_STRENGTH;
    prefs.drip.tempF    = DEFAULT_TEMP_F;

    prefs.pourOver.tempF         = DEFAULT_TEMP_F;
    prefs.pourOver.bloomTimeSec  = DEFAULT_BLOOM_TIME_SEC;
    prefs.pourOver.pourIntervals = DEFAULT_POUR_INTERVALS;
    prefs.pourOver.totalWaterMl  = DEFAULT_WATER_ML;
    prefs.pourOver.pulsePour     = DEFAULT_PULSE_POUR;

    homeSelectedCard = (int8_t)prefs.lastMode;
}

static void savePreferences() {
    // TODO: Add flash persistence when FlashStorage SAMD51 compat is resolved
}

// ============================================================
// STATE TRANSITIONS
// ============================================================
static void changeState(AppState newState) {
    appState = newState;
    stateEnteredMs = millis();
    needsFullRedraw = true;
}

static int8_t getSettingsRowCount() {
    switch (appState) {
        case AppState::SETTINGS_SINGLE_CUP: return 3;
        case AppState::SETTINGS_DRIP:       return 3;
        case AppState::SETTINGS_POUR_OVER:  return 5;
        default: return 0;
    }
}

static BrewMode settingsToBrewMode(AppState state) {
    switch (state) {
        case AppState::SETTINGS_SINGLE_CUP: return BrewMode::SINGLE_CUP;
        case AppState::SETTINGS_DRIP:       return BrewMode::DRIP;
        case AppState::SETTINGS_POUR_OVER:  return BrewMode::POUR_OVER;
        default: return BrewMode::SINGLE_CUP;
    }
}

// ============================================================
// SETTINGS VALUE ADJUSTMENT
// ============================================================
static void adjustSetting(int8_t direction) {
    switch (appState) {
        case AppState::SETTINGS_SINGLE_CUP:
            switch (settingsSelectedRow) {
                case 0: {
                    static const uint8_t sizes[] = {6, 8, 10, 12};
                    int8_t idx = 0;
                    for (int8_t i = 0; i < 4; i++) {
                        if (sizes[i] == (uint8_t)prefs.singleCup.cupSize) { idx = i; break; }
                    }
                    idx = constrain(idx + direction, 0, 3);
                    prefs.singleCup.cupSize = (CupSize)sizes[idx];
                    break;
                }
                case 1: {
                    int8_t s = (int8_t)prefs.singleCup.strength + direction;
                    prefs.singleCup.strength = (BrewStrength)constrain(s, 0, 2);
                    break;
                }
                case 2:
                    prefs.singleCup.tempF = constrain((int16_t)prefs.singleCup.tempF + direction, 185, 205);
                    break;
            }
            break;

        case AppState::SETTINGS_DRIP:
            switch (settingsSelectedRow) {
                case 0:
                    prefs.drip.numCups = constrain((int8_t)prefs.drip.numCups + direction, 1, 12);
                    break;
                case 1: {
                    int8_t s = (int8_t)prefs.drip.strength + direction;
                    prefs.drip.strength = (BrewStrength)constrain(s, 0, 2);
                    break;
                }
                case 2:
                    prefs.drip.tempF = constrain((int16_t)prefs.drip.tempF + direction, 185, 205);
                    break;
            }
            break;

        case AppState::SETTINGS_POUR_OVER:
            switch (settingsSelectedRow) {
                case 0:
                    prefs.pourOver.tempF = constrain((int16_t)prefs.pourOver.tempF + direction, 195, 205);
                    break;
                case 1:
                    prefs.pourOver.bloomTimeSec = constrain((int8_t)prefs.pourOver.bloomTimeSec + direction, 15, 45);
                    break;
                case 2:
                    prefs.pourOver.pourIntervals = constrain((int8_t)prefs.pourOver.pourIntervals + direction, 1, 6);
                    break;
                case 3:
                    prefs.pourOver.totalWaterMl = constrain((int16_t)prefs.pourOver.totalWaterMl + direction * 10, 150, 500);
                    break;
                case 4:
                    prefs.pourOver.pulsePour = !prefs.pourOver.pulsePour;
                    break;
            }
            break;

        default:
            break;
    }
}

static void resetSettingsToDefaults() {
    switch (appState) {
        case AppState::SETTINGS_SINGLE_CUP:
            prefs.singleCup.cupSize  = (CupSize)DEFAULT_CUP_SIZE;
            prefs.singleCup.strength = (BrewStrength)DEFAULT_STRENGTH;
            prefs.singleCup.tempF    = DEFAULT_TEMP_F;
            break;
        case AppState::SETTINGS_DRIP:
            prefs.drip.numCups  = DEFAULT_DRIP_CUPS;
            prefs.drip.strength = (BrewStrength)DEFAULT_STRENGTH;
            prefs.drip.tempF    = DEFAULT_TEMP_F;
            break;
        case AppState::SETTINGS_POUR_OVER:
            prefs.pourOver.tempF         = DEFAULT_TEMP_F;
            prefs.pourOver.bloomTimeSec  = DEFAULT_BLOOM_TIME_SEC;
            prefs.pourOver.pourIntervals = DEFAULT_POUR_INTERVALS;
            prefs.pourOver.totalWaterMl  = DEFAULT_WATER_ML;
            prefs.pourOver.pulsePour     = DEFAULT_PULSE_POUR;
            break;
        default: break;
    }
}

// ============================================================
// STATE HANDLERS
// ============================================================

static void handleSplash(uint32_t now, InputEvent evt) {
    uint32_t elapsed = now - stateEnteredMs;
    uint8_t progress = min((uint32_t)100, elapsed * 100 / SPLASH_DURATION_MS);
    ui.updateSplashProgress(progress);

    if (elapsed >= SPLASH_DURATION_MS || evt == InputEvent::BTN_A || evt == InputEvent::JOY_PRESS) {
        changeState(AppState::HOME);
    }
}

static void handleHome(uint32_t now, InputEvent evt) {
    int8_t prevCard = homeSelectedCard;

    switch (evt) {
        case InputEvent::JOY_RIGHT:
            if (homeSelectedCard < NUM_MODES - 1) {
                homeSelectedCard++;
                ui.updateHomeSelection(prevCard, homeSelectedCard);
                sound.click();
            }
            break;
        case InputEvent::JOY_LEFT:
            if (homeSelectedCard > 0) {
                homeSelectedCard--;
                ui.updateHomeSelection(prevCard, homeSelectedCard);
                sound.click();
            }
            break;
        case InputEvent::BTN_A:
        case InputEvent::JOY_PRESS:
            sound.confirm();
            settingsSelectedRow = 0;
            prefs.lastMode = (BrewMode)homeSelectedCard;
            switch (homeSelectedCard) {
                case 0: changeState(AppState::SETTINGS_SINGLE_CUP); break;
                case 1: changeState(AppState::SETTINGS_DRIP); break;
                case 2: changeState(AppState::SETTINGS_POUR_OVER); break;
            }
            break;
        default:
            break;
    }
}

static void handleSettings(uint32_t now, InputEvent evt) {
    int8_t numRows = getSettingsRowCount();
    int8_t prevRow = settingsSelectedRow;

    switch (evt) {
        case InputEvent::JOY_DOWN:
            if (settingsSelectedRow < numRows - 1) {
                settingsSelectedRow++;
                ui.updateSettingsRow(appState, prefs, prevRow, settingsSelectedRow, numRows);
                sound.click();
            }
            break;
        case InputEvent::JOY_UP:
            if (settingsSelectedRow > 0) {
                settingsSelectedRow--;
                ui.updateSettingsRow(appState, prefs, prevRow, settingsSelectedRow, numRows);
                sound.click();
            }
            break;
        case InputEvent::JOY_LEFT:
            adjustSetting(-1);
            ui.updateSettingsValue(appState, prefs, settingsSelectedRow);
            sound.click();
            break;
        case InputEvent::JOY_RIGHT:
            adjustSetting(1);
            ui.updateSettingsValue(appState, prefs, settingsSelectedRow);
            sound.click();
            break;
        case InputEvent::BTN_C:
            sound.back();
            changeState(AppState::HOME);
            break;
        case InputEvent::BTN_B:
            resetSettingsToDefaults();
            sound.click();
            needsFullRedraw = true;
            break;
        case InputEvent::BTN_A:
        case InputEvent::JOY_PRESS:
            sound.confirm();
            activeBrewMode = settingsToBrewMode(appState);
            savePreferences();
            brewer.startBrew(activeBrewMode, prefs);
            changeState(AppState::BREWING);
            break;
        default:
            break;
    }
}

static void handleBrewing(uint32_t now, InputEvent evt) {
    // Update brew engine
    brewer.update(sensors, brewProgress);

    // Update UI periodically (~100ms)
    static uint32_t lastUIUpdate = 0;
    if (now - lastUIUpdate >= 100) {
        ui.updateBrewProgress(activeBrewMode, brewProgress, sensors);
        lastUIUpdate = now;
    }

    // Check for completion
    if (brewProgress.phase == BrewPhase::DONE) {
        sound.brewComplete();
        changeState(AppState::BREW_COMPLETE);
        return;
    }

    // Check for error
    if (brewProgress.phase == BrewPhase::ERROR_PHASE) {
        changeState(AppState::ERROR_STATE);
        return;
    }

    // Abort
    if (evt == InputEvent::BTN_C) {
        sound.back();
        brewer.abortBrew();
        changeState(AppState::HOME);
    }
}

static void handleComplete(uint32_t now, InputEvent evt) {
    if (now - stateEnteredMs >= COMPLETE_TIMEOUT_MS) {
        changeState(AppState::HOME);
        return;
    }
    if (evt == InputEvent::BTN_A || evt == InputEvent::JOY_PRESS) {
        sound.confirm();
        changeState(AppState::HOME);
    }
}

static void handleError(uint32_t now, InputEvent evt) {
    if (evt == InputEvent::BTN_A || evt == InputEvent::JOY_PRESS) {
        sound.confirm();
        sensors.overTempFault = false;  // Clear fault
        changeState(AppState::HOME);
    }
}

// ============================================================
// SETUP & LOOP
// ============================================================

void setup() {
    Serial.begin(115200);

    hal.init();
    input.init();
    sound.init();
    ui.init();
    brewer.init(&hal);
    loadPreferences();

    appState = AppState::SPLASH;
    stateEnteredMs = millis();
    needsFullRedraw = true;

    memset(&sensors, 0, sizeof(sensors));
    sensors.waterTempF = 70.0f;
    sensors.waterLevelOk = true;
    memset(&brewProgress, 0, sizeof(brewProgress));
}

void loop() {
    uint32_t now = millis();
    InputEvent evt = input.poll();

    // Always run safety checks
    hal.updateSensors(sensors);
    hal.runSafetyChecks(sensors);

    // Safety fault → error state
    if (sensors.overTempFault && appState != AppState::ERROR_STATE) {
        changeState(AppState::ERROR_STATE);
    }

    // Full screen redraw on state change
    if (needsFullRedraw) {
        needsFullRedraw = false;
        switch (appState) {
            case AppState::SPLASH:
                ui.drawSplash();
                break;
            case AppState::HOME:
                ui.drawHome(homeSelectedCard);
                break;
            case AppState::SETTINGS_SINGLE_CUP:
            case AppState::SETTINGS_DRIP:
            case AppState::SETTINGS_POUR_OVER:
                ui.drawSettings(appState, prefs, settingsSelectedRow);
                break;
            case AppState::BREWING:
                ui.drawBrewing(activeBrewMode, brewProgress, sensors);
                break;
            case AppState::BREW_COMPLETE:
                ui.drawComplete(activeBrewMode, brewProgress);
                break;
            case AppState::ERROR_STATE:
                ui.drawError("Safety fault detected");
                break;
        }
    }

    // State-specific logic
    switch (appState) {
        case AppState::SPLASH:       handleSplash(now, evt);    break;
        case AppState::HOME:         handleHome(now, evt);      break;
        case AppState::SETTINGS_SINGLE_CUP:
        case AppState::SETTINGS_DRIP:
        case AppState::SETTINGS_POUR_OVER:
                                     handleSettings(now, evt);  break;
        case AppState::BREWING:      handleBrewing(now, evt);   break;
        case AppState::BREW_COMPLETE:handleComplete(now, evt);   break;
        case AppState::ERROR_STATE:  handleError(now, evt);      break;
    }
}
