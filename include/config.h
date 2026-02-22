#pragma once

#include <stdint.h>

// ============================================================
// HARDWARE SIMULATION — set to 1 to mock sensors for UI testing
// Set to 0 when real hardware is connected
// ============================================================
#define SIMULATE_HARDWARE   1

// ============================================================
// COLOR PALETTE — Pure Black Minimal (RGB565)
// color565(R,G,B) = (R/8)<<11 | (G/4)<<5 | (B/8)
// ============================================================

// Background
#define COLOR_BG            0x0000  // #000000 — pure black

// Accent — monochrome, white/gray only
#define COLOR_ACCENT        0xFFFF  // #FFFFFF — white for progress, selections
#define COLOR_ACCENT_DIM    0x7BEF  // #7B7B7B — 50% gray
#define COLOR_ACCENT_MUTED  0x18E3  // #1B1B1B — dim arc track

// Text — white/gray hierarchy
#define COLOR_TEXT_PRIMARY   0xFFFF  // #FFFFFF — hero numbers
#define COLOR_TEXT_SECONDARY 0x7BEF  // #7B7B7B — labels
#define COLOR_TEXT_DIM       0x39E7  // #3A3A3A — hints

// Status
#define COLOR_SUCCESS       0xFFFF  // white — monochrome checkmark
#define COLOR_ERROR         0xF800  // #FF0000 — red (safety)

// Lines
#define COLOR_LINE          0x18E3  // #1B1B1B — subtle separator
#define COLOR_DOT_INACTIVE  0x39E7  // #3A3A3A — inactive dot

// ============================================================
// HARDWARE PIN ASSIGNMENTS (Wio Terminal RPI GPIO header)
// ============================================================

// Actuators (active HIGH via relay/MOSFET/SSR)
#define PIN_PUMP_RELAY      BCM17   // Main water pump
#define PIN_HEATER_RELAY    BCM27   // Heating element (SSR)
#define PIN_VALVE_BREW      BCM22   // Brew valve solenoid

// Sensors
#define PIN_TEMP_SENSOR     A0      // NTC thermistor (analog)
#define PIN_WATER_LEVEL     A1      // Water level sensor (analog)
#define PIN_FLOW_SENSOR     BCM4    // Flow sensor (pulse/interrupt)

// ============================================================
// SAFETY THRESHOLDS
// ============================================================
#define TEMP_MAX_F          212     // Absolute max (boiling)
#define TEMP_SAFETY_F       210     // Safety cutoff
#define WATER_MIN_ML        50      // Minimum water for operation
#define HEATER_TIMEOUT_MS   180000  // 3 min max heating
#define PUMP_MAX_RUN_MS     300000  // 5 min max pump

// ============================================================
// INPUT TUNING
// ============================================================
#define DEBOUNCE_MS         50
#define REPEAT_DELAY_MS     400     // Initial hold delay
#define REPEAT_RATE_MS      100     // Repeat interval for joystick

// ============================================================
// UI CONSTANTS
// ============================================================
#define SCREEN_W            320
#define SCREEN_H            240
#define SPLASH_DURATION_MS  3000
#define COMPLETE_TIMEOUT_MS 30000

// Number of brew modes
#define NUM_MODES           3

// Brewing arc gauge
#define ARC_CX              160     // Center X
#define ARC_CY              115     // Center Y
#define ARC_RADIUS          80      // Outer radius
#define ARC_THICKNESS       3       // Line thickness (thinner)
#define ARC_START_DEG       135     // Start angle (bottom-left)
#define ARC_END_DEG         405     // End angle (bottom-right, 270 degrees)

// Settings layout
#define SETTINGS_ROW_H      34
#define SETTINGS_ROW_Y0     44

// ============================================================
// BREW DEFAULTS
// ============================================================
#define DEFAULT_TEMP_F          200
#define DEFAULT_STRENGTH        1       // Medium
#define DEFAULT_CUP_SIZE        8       // 8 oz
#define DEFAULT_DRIP_CUPS       4
#define DEFAULT_BLOOM_TIME_SEC  30
#define DEFAULT_POUR_INTERVALS  3
#define DEFAULT_WATER_ML        300
#define DEFAULT_PULSE_POUR      true

// ============================================================
// SENSOR CALIBRATION
// ============================================================
#define TEMP_SENSOR_BETA    3950    // NTC beta coefficient
#define TEMP_SENSOR_R_NOM   10000   // NTC nominal resistance at 25C
#define TEMP_SENSOR_R_PULL  10000   // Pull-up resistor value
#define TEMP_SENSOR_T_NOM   25.0f   // Nominal temperature (Celsius)

#define FLOW_PULSES_PER_ML  5.5f    // Calibrate to your flow sensor

// Preferences magic number
#define PREFS_MAGIC         0xC0FFEE01
