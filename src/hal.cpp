#include "hal.h"
#include <math.h>

// Static members
volatile uint32_t CoffeeHAL::_flowPulseCount = 0;
uint32_t CoffeeHAL::_lastFlowCheckMs = 0;
uint32_t CoffeeHAL::_lastFlowPulseCount = 0;

// ============================================================
// SIMULATED STATE (used when SIMULATE_HARDWARE == 1)
// ============================================================
#if SIMULATE_HARDWARE
static float    _simTempF = 70.0f;      // Starts at room temp
static uint16_t _simWaterMl = 1500;     // Full tank
static uint16_t _simDispensedMl = 0;
#endif

void CoffeeHAL::init() {
    pumpActive = false;
    heaterActive = false;
    valveOpen = false;

#if !SIMULATE_HARDWARE
    // Actuator pins — default OFF (safe state)
    pinMode(PIN_PUMP_RELAY, OUTPUT);
    pinMode(PIN_HEATER_RELAY, OUTPUT);
    pinMode(PIN_VALVE_BREW, OUTPUT);
    digitalWrite(PIN_PUMP_RELAY, LOW);
    digitalWrite(PIN_HEATER_RELAY, LOW);
    digitalWrite(PIN_VALVE_BREW, LOW);

    // Sensor pins
    pinMode(PIN_TEMP_SENSOR, INPUT);
    pinMode(PIN_WATER_LEVEL, INPUT);
    pinMode(PIN_FLOW_SENSOR, INPUT_PULLUP);

    // ADC resolution — SAMD51 supports 12-bit
    analogReadResolution(12);

    // Flow sensor interrupt
    attachInterrupt(
        digitalPinToInterrupt(PIN_FLOW_SENSOR),
        flowPulseISR,
        RISING
    );
#endif

    // Init temp buffer
    _tempIndex = 0;
    for (uint8_t i = 0; i < 4; i++) {
        _tempBuffer[i] = 70.0f;
    }

    _heaterOnMs = 0;
    _pumpOnMs = 0;
    _flowPulseCount = 0;
    _lastFlowCheckMs = millis();
    _lastFlowPulseCount = 0;
}

// ---- Actuator Control ----

void CoffeeHAL::setPump(bool on) {
    if (on && !pumpActive) {
        _pumpOnMs = millis();
    }
    pumpActive = on;
#if !SIMULATE_HARDWARE
    digitalWrite(PIN_PUMP_RELAY, on ? HIGH : LOW);
#endif
}

void CoffeeHAL::setHeater(bool on) {
    if (on && !heaterActive) {
        _heaterOnMs = millis();
    }
    heaterActive = on;
#if !SIMULATE_HARDWARE
    digitalWrite(PIN_HEATER_RELAY, on ? HIGH : LOW);
#endif
}

void CoffeeHAL::setBrewValve(bool on) {
    valveOpen = on;
#if !SIMULATE_HARDWARE
    digitalWrite(PIN_VALVE_BREW, on ? HIGH : LOW);
#endif
}

// ---- Sensor Reading ----

float CoffeeHAL::adcToTempF(uint16_t adcVal) {
    if (adcVal >= 4095) adcVal = 4094;
    if (adcVal == 0) adcVal = 1;

    float resistance = (float)TEMP_SENSOR_R_PULL * (float)adcVal / (4095.0f - (float)adcVal);

    float steinhart = logf(resistance / (float)TEMP_SENSOR_R_NOM);
    steinhart /= (float)TEMP_SENSOR_BETA;
    steinhart += 1.0f / (TEMP_SENSOR_T_NOM + 273.15f);
    float tempC = (1.0f / steinhart) - 273.15f;
    float tempF = tempC * 9.0f / 5.0f + 32.0f;

    return tempF;
}

float CoffeeHAL::readWaterTempF() {
#if SIMULATE_HARDWARE
    // Simulate: heater raises temp ~2F/sec, cools ~0.1F/sec when off
    if (heaterActive) {
        _simTempF += 0.4f;  // ~2F/sec at 5 reads/sec
        if (_simTempF > 205.0f) _simTempF = 205.0f;
    } else if (_simTempF > 70.0f) {
        _simTempF -= 0.02f;  // Slow cool
    }
    return _simTempF;
#else
    uint16_t adcVal = analogRead(PIN_TEMP_SENSOR);
    float tempF = adcToTempF(adcVal);

    _tempBuffer[_tempIndex] = tempF;
    _tempIndex = (_tempIndex + 1) & 0x03;

    float sum = 0;
    for (uint8_t i = 0; i < 4; i++) {
        sum += _tempBuffer[i];
    }
    return sum / 4.0f;
#endif
}

uint16_t CoffeeHAL::readWaterLevelMl() {
#if SIMULATE_HARDWARE
    return _simWaterMl;
#else
    uint16_t adcVal = analogRead(PIN_WATER_LEVEL);
    return (uint16_t)((uint32_t)adcVal * 2000 / 4095);
#endif
}

float CoffeeHAL::readFlowRateMlPerSec() {
#if SIMULATE_HARDWARE
    return pumpActive ? 8.0f : 0.0f;
#else
    uint32_t now = millis();
    uint32_t elapsed = now - _lastFlowCheckMs;
    if (elapsed < 100) return 0;

    noInterrupts();
    uint32_t pulses = _flowPulseCount;
    interrupts();

    uint32_t pulseDelta = pulses - _lastFlowPulseCount;
    _lastFlowPulseCount = pulses;
    _lastFlowCheckMs = now;

    float mlDelta = (float)pulseDelta / FLOW_PULSES_PER_ML;
    return mlDelta / ((float)elapsed / 1000.0f);
#endif
}

void CoffeeHAL::updateSensors(SensorData& data) {
    data.waterTempF = readWaterTempF();
    data.waterLevelMl = readWaterLevelMl();
    data.flowRateMlPerSec = readFlowRateMlPerSec();
    data.waterLevelOk = (data.waterLevelMl >= WATER_MIN_ML);

#if SIMULATE_HARDWARE
    // Simulate water consumption when pump is active
    if (pumpActive) {
        if (_simWaterMl > 8) _simWaterMl -= 1;  // ~8 mL/sec at loop rate
    }
#endif
}

// ---- Safety ----

bool CoffeeHAL::isSafeToOperate() {
    uint16_t waterLevel = readWaterLevelMl();
    float temp = readWaterTempF();
    return (waterLevel >= WATER_MIN_ML) && (temp < TEMP_SAFETY_F);
}

void CoffeeHAL::emergencyShutdown() {
#if !SIMULATE_HARDWARE
    digitalWrite(PIN_PUMP_RELAY, LOW);
    digitalWrite(PIN_HEATER_RELAY, LOW);
    digitalWrite(PIN_VALVE_BREW, LOW);
#endif
    pumpActive = false;
    heaterActive = false;
    valveOpen = false;
}

void CoffeeHAL::runSafetyChecks(SensorData& data) {
#if SIMULATE_HARDWARE
    // No safety faults in simulation mode
    return;
#else
    uint32_t now = millis();

    if (data.waterTempF >= TEMP_SAFETY_F) {
        data.overTempFault = true;
        emergencyShutdown();
        return;
    }

    if (heaterActive && (now - _heaterOnMs > HEATER_TIMEOUT_MS)) {
        emergencyShutdown();
        return;
    }

    if (pumpActive && (now - _pumpOnMs > PUMP_MAX_RUN_MS)) {
        emergencyShutdown();
        return;
    }

    if (pumpActive && !data.waterLevelOk) {
        setPump(false);
    }
#endif
}

// ---- ISR ----

void CoffeeHAL::flowPulseISR() {
    _flowPulseCount++;
}
