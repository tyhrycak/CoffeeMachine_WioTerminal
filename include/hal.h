#pragma once

#include <Arduino.h>
#include "types.h"
#include "config.h"

class CoffeeHAL {
public:
    void init();

    // Actuator control
    void setPump(bool on);
    void setHeater(bool on);
    void setBrewValve(bool on);

    // Sensor reading
    float    readWaterTempF();
    uint16_t readWaterLevelMl();
    float    readFlowRateMlPerSec();
    void     updateSensors(SensorData& data);

    // Safety
    bool isSafeToOperate();
    void emergencyShutdown();
    void runSafetyChecks(SensorData& data);

    // Flow sensor ISR
    static void flowPulseISR();

    // State
    bool pumpActive;
    bool heaterActive;
    bool valveOpen;

private:
    uint32_t _heaterOnMs;
    uint32_t _pumpOnMs;
    float    _tempBuffer[4];     // Ring buffer for averaging
    uint8_t  _tempIndex;

    static volatile uint32_t _flowPulseCount;
    static uint32_t          _lastFlowCheckMs;
    static uint32_t          _lastFlowPulseCount;

    float adcToTempF(uint16_t adcVal);
};
