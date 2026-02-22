#pragma once

#include <stdint.h>

// ============================================================
// APPLICATION STATE MACHINE
// ============================================================
enum class AppState : uint8_t {
    SPLASH,
    HOME,
    SETTINGS_SINGLE_CUP,
    SETTINGS_DRIP,
    SETTINGS_POUR_OVER,
    BREWING,
    BREW_COMPLETE,
    ERROR_STATE
};

// ============================================================
// BREW MODES
// ============================================================
enum class BrewMode : uint8_t {
    SINGLE_CUP = 0,
    DRIP       = 1,
    POUR_OVER  = 2
};

// ============================================================
// BREW SUB-STATE MACHINE
// ============================================================
enum class BrewPhase : uint8_t {
    IDLE,
    PRECHECK,       // Check water level, safety
    HEATING,        // Bring water to target temp
    BLOOMING,       // Pour-over: wet grounds, wait
    BREWING,        // Main brew: pump running
    POUR_PAUSE,     // Pour-over: pause between intervals
    DRAINING,       // Final drip-through
    DONE,
    ABORTED,
    ERROR_PHASE
};

// ============================================================
// BREW STRENGTH
// ============================================================
enum class BrewStrength : uint8_t {
    LIGHT  = 0,
    MEDIUM = 1,
    STRONG = 2
};

// ============================================================
// CUP SIZE (fluid ounces)
// ============================================================
enum class CupSize : uint8_t {
    OZ_6  = 6,
    OZ_8  = 8,
    OZ_10 = 10,
    OZ_12 = 12
};

// ============================================================
// SETTINGS STRUCTURES (POD for FlashStorage)
// ============================================================
struct SingleCupSettings {
    CupSize      cupSize;       // 6, 8, 10, 12 oz
    BrewStrength strength;      // light/medium/strong
    uint16_t     tempF;         // 185–205
};

struct DripSettings {
    uint8_t      numCups;       // 1–12
    BrewStrength strength;      // light/medium/strong
    uint16_t     tempF;         // 185–205
};

struct PourOverSettings {
    uint16_t tempF;             // 195–205 fine control
    uint8_t  bloomTimeSec;      // 15–45
    uint8_t  pourIntervals;     // 1–6
    uint16_t totalWaterMl;      // 150–500
    bool     pulsePour;         // true=pulse, false=continuous
};

// ============================================================
// PERSISTED USER PREFERENCES
// ============================================================
struct UserPreferences {
    uint32_t          magic;        // PREFS_MAGIC to detect first boot
    SingleCupSettings singleCup;
    DripSettings      drip;
    PourOverSettings  pourOver;
    BrewMode          lastMode;
};

// ============================================================
// SENSOR READINGS (volatile runtime)
// ============================================================
struct SensorData {
    float    waterTempF;        // Current water temperature
    uint16_t waterLevelMl;      // Current water level
    float    flowRateMlPerSec;  // Current flow rate
    bool     waterLevelOk;      // Above minimum threshold
    bool     overTempFault;     // Safety: over-temperature
};

// ============================================================
// BREW PROGRESS (runtime)
// ============================================================
struct BrewProgress {
    BrewPhase phase;
    uint32_t  phaseStartMs;
    uint32_t  totalBrewMs;      // Total elapsed
    uint16_t  waterDispensedMl;
    uint16_t  waterTargetMl;
    uint8_t   currentPourInterval;
    uint8_t   progressPercent;  // 0–100
};

// ============================================================
// INPUT EVENTS
// ============================================================
enum class InputEvent : uint8_t {
    NONE = 0,
    JOY_UP,
    JOY_DOWN,
    JOY_LEFT,
    JOY_RIGHT,
    JOY_PRESS,      // Center press = select
    BTN_A,           // Rightmost  = Confirm
    BTN_B,           // Center     = Context action
    BTN_C            // Leftmost   = Back
};
