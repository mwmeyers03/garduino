#ifndef GARDUINO_WATERING_H
#define GARDUINO_WATERING_H
#include <stdint.h>

namespace garden {
struct Config {
    uint16_t low, dry, wet, high;
    uint32_t sampleMs, pulseMs, soakMs;
    uint8_t maxPulses;

    bool valid() const {
        return low < dry && dry < wet && wet < high && high < 1023 &&
               sampleMs && sampleMs <= 60000 && pulseMs && pulseMs <= 30000 &&
               soakMs >= pulseMs && soakMs <= 86400000UL && maxPulses && maxPulses <= 10;
    }
};

class Controller {
public:
    enum Mode { DISARMED, MONITOR, WATER, SOAK, LOCKED, FAULT };
    explicit Controller(Config config) : cfg(config), state(DISARMED), pulses(0),
        lastSample(0), entered(0), sum(0), count(0), dryRun(0), mean(0) {}

    Mode mode() const { return state; }
    uint8_t used() const { return pulses; }
    uint16_t average() const { return mean; }
    bool pump() const { return state == WATER; }

    // Never renew the pulse budget by sending ARM repeatedly.
    bool arm(uint32_t now) {
        if (state != DISARMED || !cfg.valid()) return false;
        pulses = 0;
        transition(MONITOR, now);
        return true;
    }
    void stop() { transition(DISARMED, 0); }

    void tick(uint32_t now, uint16_t raw) {
        if (state == DISARMED || state == LOCKED || state == FAULT) return;
        // Out-of-range data invalidates an in-progress pulse immediately.
        if (raw < cfg.low || raw > cfg.high) { transition(FAULT, now); return; }
        if (state == WATER) {
            if (raw >= cfg.wet || now - entered >= cfg.pulseMs) transition(SOAK, now);
            return;
        }
        if (state == SOAK) {
            if (now - entered >= cfg.soakMs)
                transition(pulses >= cfg.maxPulses ? LOCKED : MONITOR, now);
            return;
        }
        if (now - lastSample < cfg.sampleMs) return;
        lastSample = now; // Do not synthesize skipped readings after a stall.
        sum += raw;
        if (++count < samples) return;
        mean = static_cast<uint16_t>((sum + samples / 2) / samples);
        sum = 0;
        count = 0;
        if (mean >= cfg.wet) dryRun = 0;
        else if (mean < cfg.dry) ++dryRun;
        // The dead band holds evidence. Two dry windows are needed per dose.
        if (dryRun >= 2) {
            ++pulses;
            transition(WATER, now);
        }
    }

private:
    enum { samples = 16 };
    const Config cfg;
    Mode state;
    uint8_t pulses;
    uint32_t lastSample, entered, sum;
    uint8_t count, dryRun;
    uint16_t mean;
    void transition(Mode next, uint32_t now) {
        state = next;
        entered = lastSample = now;
        count = dryRun = 0;
        sum = 0;
    }
};
}
#endif
