#include "haptic.h"

#if defined(BOARD_JC3636K518)
#include "../boards/board_config.h"
#include <Arduino.h>
#include <Wire.h>

namespace {
bool ready;

bool writeReg(uint8_t reg, uint8_t value) {
    Wire.beginTransmission(BOARD_HAPTIC_ADDR);
    Wire.write(reg);
    Wire.write(value);
    return Wire.endTransmission() == 0;
}

void play(uint8_t effect) {
    if (!ready) return;
    // One ROM effect, then a terminator. GO restarts the effect if one is already playing.
    // Never write MODE 0x80: on this board that reset moves the chip off address 0x5A.
    writeReg(0x04, effect);
    writeReg(0x05, 0);
    writeReg(0x0C, 1);
}
}

namespace Haptic {
void init() {
    pinMode(BOARD_PIN_HAPTIC_EN, OUTPUT);
    digitalWrite(BOARD_PIN_HAPTIC_EN, HIGH);
    delay(2);
    // Internal trigger, out of standby. Library 6 is the LRA library. Bit 7 of
    // feedback selects the LRA; this motor resonates near 161 Hz.
    const bool mode = writeReg(0x01, 0x00);
    const bool library = writeReg(0x03, 6);
    Wire.beginTransmission(BOARD_HAPTIC_ADDR);
    Wire.write(0x1A);
    const bool feedbackRead = Wire.endTransmission(false) == 0 && Wire.requestFrom(BOARD_HAPTIC_ADDR, 1) == 1;
    const uint8_t feedback = feedbackRead ? Wire.read() : 0;
    const bool feedbackWrite = feedbackRead && writeReg(0x1A, feedback | 0x80);
    ready = mode && library && feedbackWrite;
    Serial.println(ready ? "[Haptic] DRV2605L ready" : "[Haptic] DRV2605L not answering");
}

void detent() { play(4); }  // sharp click, short enough for a fast turn
void touch() { play(1); }   // strong click
}
#else
namespace Haptic {
void init() {}
void detent() {}
void touch() {}
}
#endif
