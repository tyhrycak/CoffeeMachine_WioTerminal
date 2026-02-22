#include "brew_engine.h"

// Oz to mL conversion
static const float OZ_TO_ML = 29.5735f;

// Brew time factor per strength (multiplier for base brew time)
static const float STRENGTH_FACTOR[] = { 0.8f, 1.0f, 1.25f };

// Drip coffee: ~150mL per cup
static const uint16_t ML_PER_DRIP_CUP = 150;

// Bloom pour: small initial amount (mL)
static const uint16_t BLOOM_WATER_ML = 30;

// Pause between pour-over intervals (ms)
static const uint32_t POUR_PAUSE_MS = 10000;

// Drain time after brewing completes (ms)
static const uint32_t DRAIN_TIME_MS = 15000;

// Bloom initial pour time (ms) — quick pulse to wet grounds
static const uint32_t BLOOM_POUR_MS = 2000;

void BrewEngine::init(CoffeeHAL* hal) {
    _hal = hal;
    _phase = BrewPhase::IDLE;
    _waterDispensed = 0;
    _currentInterval = 0;
}

bool BrewEngine::isActive() const {
    return _phase != BrewPhase::IDLE &&
           _phase != BrewPhase::DONE &&
           _phase != BrewPhase::ABORTED &&
           _phase != BrewPhase::ERROR_PHASE;
}

uint16_t BrewEngine::calculateWaterMl(BrewMode mode, const UserPreferences& prefs) {
    switch (mode) {
        case BrewMode::SINGLE_CUP:
            return (uint16_t)((float)(uint8_t)prefs.singleCup.cupSize * OZ_TO_ML);
        case BrewMode::DRIP:
            return prefs.drip.numCups * ML_PER_DRIP_CUP;
        case BrewMode::POUR_OVER:
            return prefs.pourOver.totalWaterMl;
        default:
            return 0;
    }
}

void BrewEngine::startBrew(BrewMode mode, const UserPreferences& prefs) {
    _mode = mode;
    _waterDispensed = 0;
    _currentInterval = 0;
    _brewStartMs = millis();

    _targetWaterMl = calculateWaterMl(mode, prefs);

    switch (mode) {
        case BrewMode::SINGLE_CUP:
            _targetTempF = prefs.singleCup.tempF;
            _strength = prefs.singleCup.strength;
            _bloomTimeSec = 0;
            _pourIntervals = 1;
            _pulsePour = false;
            break;
        case BrewMode::DRIP:
            _targetTempF = prefs.drip.tempF;
            _strength = prefs.drip.strength;
            _bloomTimeSec = 0;
            _pourIntervals = 1;
            _pulsePour = false;
            break;
        case BrewMode::POUR_OVER:
            _targetTempF = prefs.pourOver.tempF;
            _strength = BrewStrength::MEDIUM;  // Pour-over strength is via grind, not time
            _bloomTimeSec = prefs.pourOver.bloomTimeSec;
            _pourIntervals = prefs.pourOver.pourIntervals;
            _pulsePour = prefs.pourOver.pulsePour;
            break;
    }

    enterPhase(BrewPhase::PRECHECK);
}

void BrewEngine::abortBrew() {
    _hal->setPump(false);
    _hal->setHeater(false);
    _hal->setBrewValve(false);
    enterPhase(BrewPhase::ABORTED);
}

void BrewEngine::enterPhase(BrewPhase newPhase) {
    _phase = newPhase;
    _phaseStartMs = millis();
}

uint8_t BrewEngine::calculateProgress() {
    if (_targetWaterMl == 0) return 0;

    switch (_phase) {
        case BrewPhase::PRECHECK:
            return 0;
        case BrewPhase::HEATING:
            return 5;  // Small slice for heating
        case BrewPhase::BLOOMING:
            return 10;
        case BrewPhase::BREWING:
        case BrewPhase::POUR_PAUSE: {
            // 10–90% range based on water dispensed
            uint8_t waterPct = (uint16_t)((uint32_t)_waterDispensed * 80 / _targetWaterMl);
            return 10 + min(waterPct, (uint8_t)80);
        }
        case BrewPhase::DRAINING: {
            uint32_t elapsed = millis() - _phaseStartMs;
            uint8_t drainPct = min((uint32_t)10, elapsed * 10 / DRAIN_TIME_MS);
            return 90 + drainPct;
        }
        case BrewPhase::DONE:
            return 100;
        default:
            return 0;
    }
}

void BrewEngine::update(const SensorData& sensors, BrewProgress& progress) {
    switch (_phase) {
        case BrewPhase::PRECHECK:  updatePrecheck(sensors);  break;
        case BrewPhase::HEATING:   updateHeating(sensors);   break;
        case BrewPhase::BLOOMING:  updateBlooming(sensors);  break;
        case BrewPhase::BREWING:   updateBrewing(sensors);   break;
        case BrewPhase::POUR_PAUSE:updatePourPause(sensors); break;
        case BrewPhase::DRAINING:  updateDraining(sensors);  break;
        case BrewPhase::DONE:
        case BrewPhase::ABORTED:
        case BrewPhase::ERROR_PHASE:
        case BrewPhase::IDLE:
            _hal->setPump(false);
            _hal->setHeater(false);
            break;
    }

    // Update progress struct for UI
    progress.phase = _phase;
    progress.phaseStartMs = _phaseStartMs;
    progress.totalBrewMs = millis() - _brewStartMs;
    progress.waterDispensedMl = _waterDispensed;
    progress.waterTargetMl = _targetWaterMl;
    progress.currentPourInterval = _currentInterval;
    progress.progressPercent = calculateProgress();
}

// ============================================================
// PHASE HANDLERS
// ============================================================

void BrewEngine::updatePrecheck(const SensorData& s) {
    if (!s.waterLevelOk) {
        enterPhase(BrewPhase::ERROR_PHASE);
        return;
    }
    // Open brew valve, begin heating
    _hal->setBrewValve(true);
    enterPhase(BrewPhase::HEATING);
}

void BrewEngine::updateHeating(const SensorData& s) {
    _hal->setHeater(true);

    // Reached target temperature (with 1F tolerance)
    if (s.waterTempF >= (float)_targetTempF - 1.0f) {
        _hal->setHeater(false);

        if (_mode == BrewMode::POUR_OVER && _bloomTimeSec > 0) {
            enterPhase(BrewPhase::BLOOMING);
        } else {
            enterPhase(BrewPhase::BREWING);
        }
    }
}

void BrewEngine::updateBlooming(const SensorData& s) {
    uint32_t elapsed = millis() - _phaseStartMs;

    // Brief initial pour to wet the grounds
    if (elapsed < BLOOM_POUR_MS) {
        _hal->setPump(true);
    } else {
        _hal->setPump(false);
    }

    // Maintain temperature during bloom
    _hal->setHeater(s.waterTempF < (float)_targetTempF - 2.0f);

    // Bloom time complete
    if (elapsed >= (uint32_t)_bloomTimeSec * 1000) {
        _currentInterval = 0;
        enterPhase(BrewPhase::BREWING);
    }
}

void BrewEngine::updateBrewing(const SensorData& s) {
    _hal->setPump(true);

    // Maintain temperature
    _hal->setHeater(s.waterTempF < (float)_targetTempF - 2.0f);

    // Track water dispensed via flow rate integration
    // (In real hardware, this comes from the flow sensor pulse count)
    // For now, estimate based on a nominal flow rate of ~8 mL/sec
    uint32_t elapsed = millis() - _phaseStartMs;
    float nominalFlowRate = 8.0f;  // mL/sec — tune to your pump
    uint16_t estimatedMl = (uint16_t)(nominalFlowRate * (float)elapsed / 1000.0f);

    // Use actual flow sensor if available, otherwise use estimate
    if (s.flowRateMlPerSec > 0.5f) {
        // Real flow data available — integrate properly
        // This is simplified; real implementation would accumulate per-tick
        _waterDispensed = estimatedMl;  // Placeholder for flow accumulation
    } else {
        _waterDispensed = estimatedMl;
    }

    // Check if target volume reached
    if (_waterDispensed >= _targetWaterMl) {
        _hal->setPump(false);
        enterPhase(BrewPhase::DRAINING);
        return;
    }

    // Pour-over: check if current interval quota reached
    if (_mode == BrewMode::POUR_OVER && _pourIntervals > 1 &&
        _currentInterval < _pourIntervals - 1) {
        uint16_t intervalQuota = _targetWaterMl / _pourIntervals;
        if (_waterDispensed >= intervalQuota * (_currentInterval + 1)) {
            _hal->setPump(false);
            _currentInterval++;
            enterPhase(BrewPhase::POUR_PAUSE);
        }
    }
}

void BrewEngine::updatePourPause(const SensorData& s) {
    _hal->setPump(false);

    // Maintain temperature during pause
    _hal->setHeater(s.waterTempF < (float)_targetTempF - 2.0f);

    uint32_t elapsed = millis() - _phaseStartMs;
    if (elapsed >= POUR_PAUSE_MS) {
        enterPhase(BrewPhase::BREWING);
    }
}

void BrewEngine::updateDraining(const SensorData& s) {
    _hal->setPump(false);
    _hal->setHeater(false);

    uint32_t elapsed = millis() - _phaseStartMs;
    if (elapsed >= DRAIN_TIME_MS) {
        _hal->setBrewValve(false);
        enterPhase(BrewPhase::DONE);
    }
}
