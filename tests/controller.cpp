#include "../watering.h"
#include <assert.h>
#include <stdio.h>
using namespace garden;
const Config cfg = {10, 200, 270, 990, 100, 1000, 60000, 3};

static void window(Controller& c, uint32_t& t, uint16_t adc) {
    for (int i=0; i<16; ++i) c.tick(t+=100, adc);
    assert(c.average()==adc);
}

static void exercise(uint32_t t) {
    Controller c(cfg);
    c.tick(t,100); assert(!c.pump());
    assert(c.arm(t));
    for(int n=0;n<500;n++) c.tick(t,100);
    assert(!c.pump() && c.average()==0);
    window(c,t,199); window(c,t,270); window(c,t,199);
    assert(!c.pump()); // Wet clears the first dry vote.
    window(c,t,200); assert(!c.pump());
    window(c,t,120); assert(c.pump());
    c.tick(t+=999,120); assert(c.pump());
    c.tick(++t,120); assert(c.mode()==Controller::SOAK);
    for(int n=0;n<2;n++) {
        c.tick(t+=59999,120); assert(c.mode()==Controller::SOAK);
        c.tick(++t,120); assert(c.mode()==Controller::MONITOR);
        window(c,t,120); assert(!c.pump());
        window(c,t,120); assert(c.pump());
        c.tick(++t,270); assert(!c.pump());
    }
    c.tick(t+=60000,120); assert(c.mode()==Controller::LOCKED);
    assert(c.used()==3 && !c.arm(t));
    c.stop(); assert(c.arm(t));
    window(c,t,150); window(c,t,150);
    c.tick(++t,1023); assert(c.mode()==Controller::FAULT && !c.pump());
    c.tick(++t,150); assert(!c.arm(t));
    c.stop(); assert(c.arm(t));
    c.tick(++t,0); assert(c.mode()==Controller::FAULT);
}

int main() {
    exercise(0);
    exercise(UINT32_MAX-2500);
    exercise(UINT32_MAX-6800);
    exercise(UINT32_MAX-10000);
    Config invalid=cfg;
    invalid.dry=invalid.wet;
    Controller bad(invalid);
    assert(!bad.arm(0));
    uint32_t seed=7283, t=UINT32_MAX-15;
    for(int cycle=0;cycle<200;cycle++){
        Controller c(cfg); assert(c.arm(t));
        uint32_t start=t;
        for(int i=0;i<2000;i++){
            seed=1664525UL*seed+1013904223UL;
            bool before=c.pump();
            t+=seed%1001;
            c.tick(t,(seed>>16)%250+10);
            if(c.pump()&&!before) start=t;
            assert(!c.pump() || t-start<cfg.pulseMs);
            assert(c.used()<=cfg.maxPulses);
        }
        c.stop(); assert(!c.pump());
    }
    puts("Controller boundary and rollover tests plus 400000 randomized ticks passed");
}
