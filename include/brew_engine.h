#pragma once

#include "types.h"
#include "hal.h"

class BrewEngine {
public:
    void init(CoffeeHAL* hal);
    void startBrew(BrewMode mode, const UserPreferences& prefs);
    void abortBrew();
    void update(const SensorData& sensors, BrewProgress& progress);
    BrewPhase currentPhase() const { return _phase; }
    bool isActive() const;

private:
    CoffeeHAL* _hal;
    BrewMode   _mode;
    BrewPhase  _phase;

    // Brew parameters (copied from prefs at start)
    uint16_t _targetTempF;
    uint16_t _targetWaterMl;
    uint8_t  _bloomTimeSec;
    uint8_t  _pourIntervals;
    bool     _pulsePour;
    BrewStrength _strength;

    // Timing
    uint32_t _brewStartMs;
    uint32_t _phaseStartMs;
    uint16_t _waterDispensed;
    uint8_t  _currentInterval;

    // Phase transitions
    void enterPhase(BrewPhase newPhase);

    // Phase update handlers
    void updatePrecheck(const SensorData& s);
    void updateHeating(const SensorData& s);
    void updateBlooming(const SensorData& s);
    void updateBrewing(const SensorData& s);
    void updatePourPause(const SensorData& s);
    void updateDraining(const SensorData& s);

    // Helpers
    uint16_t calculateWaterMl(BrewMode mode, const UserPreferences& prefs);
    uint8_t  calculateProgress();
};
