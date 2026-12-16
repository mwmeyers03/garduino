// Adapted from anndgao/garduino (CC0). See README for calibration and testing.
#include "watering.h"

const uint8_t sensorPin = A0; // ADC input only
const uint8_t pumpPin = A1;   // active-high logic input on an external driver
const garden::Config settings = {10, 200, 270, 990, 100, 1000, 60000UL, 3};
garden::Controller control(settings);
uint32_t lastReport = 0;

void setup() {
    digitalWrite(pumpPin, LOW);
    pinMode(pumpPin, OUTPUT);
    pinMode(sensorPin, INPUT);
    Serial.begin(9600);
    Serial.println(F("Disarmed. A arms. X stops and resets."));
    Serial.println(F("ms,adc,last_mean,mode,pulses,command"));
}

void loop() {
    const uint32_t now = millis();
    if (Serial.available() > 0) {
        const int cmd = Serial.read();
        if (cmd == 'X') control.stop();
        else if (cmd == 'A') control.arm(now);
    }
    const uint16_t raw = analogRead(sensorPin);
    control.tick(now, raw);
    digitalWrite(pumpPin, control.pump() ? HIGH : LOW);
    if (now - lastReport >= 1000) {
        lastReport = now;
        Serial.print(now); Serial.print(',');
        Serial.print(raw); Serial.print(',');
        Serial.print(control.average()); Serial.print(',');
        Serial.print(static_cast<int>(control.mode())); Serial.print(',');
        Serial.print(control.used()); Serial.print(',');
        Serial.println(control.pump() ? 1 : 0);
    }
}
