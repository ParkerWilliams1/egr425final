#pragma once
#include <Arduino.h>
#include <Wire.h>
#include "GameDefs.h"

// ─────────────────────────────────────────────────────────────────────────────
// M5Stack Gamepad QT uses the Adafruit seesaw chip.
// Joystick:  analogRead(14) = X axis,  analogRead(15) = Y axis
//            Raw values 0–1023, ~512 = center
// Buttons:   digitalRead on seesaw pins (active LOW)
//            Start=16, Select=0, A=5, B=1, X=6, Y=2
// ─────────────────────────────────────────────────────────────────────────────

#include "Adafruit_seesaw.h"   // add to lib_deps: adafruit/Adafruit seesaw Library

#define SEESAW_ADDR  0x50      // Gamepad QT default I2C address

// Seesaw button pins
#define GP_BTN_X      6
#define GP_BTN_Y      2
#define GP_BTN_A      5
#define GP_BTN_B      1
#define GP_BTN_START  16
#define GP_BTN_SELECT 0

// Bitmask covering all buttons for bulk digital read
#define GP_BUTTON_MASK ( (1UL << GP_BTN_X)    | (1UL << GP_BTN_Y)    | \
                         (1UL << GP_BTN_A)    | (1UL << GP_BTN_B)    | \
                         (1UL << GP_BTN_START)| (1UL << GP_BTN_SELECT) )

// Deadzone (raw units, out of 0–1023)
#define JOY_DEADZONE 50

static Adafruit_seesaw ss;

struct GamepadState {
    float    normX;     // -1.0 .. +1.0  (left = -1, right = +1)
    float    normY;     // -1.0 .. +1.0  (up   = +1, down  = -1, already flipped)
    uint32_t buttons;   // 1-bit per pin = pressed this frame
    uint32_t prevBtns;  // pressed last frame (for edge detection)
};

bool gamepadBegin() {
    if (!ss.begin(SEESAW_ADDR)) return false;
    ss.pinModeBulk(GP_BUTTON_MASK, INPUT_PULLUP);
    return true;
}

void gamepadRead(GamepadState& gp) {
    gp.prevBtns = gp.buttons;

    // ── Joystick ─────────────────────────────────────────────────────────────
    int rawX = ss.analogRead(14);   // 0–1023, ~512 center
    int rawY = ss.analogRead(15);   // 0–1023, ~512 center

    // Deadzone + normalize.  Negate so "push up" yields positive normY.
    gp.normX = (abs(rawX - 512) > JOY_DEADZONE)
                   ? -(rawX - 512.0f) / 511.0f
                   : 0.0f;

    gp.normY = (abs(rawY - 512) > JOY_DEADZONE)
                   ? -(rawY - 512.0f) / 511.0f
                   : 0.0f;

    // ── Buttons ───────────────────────────────────────────────────────────────
    // seesaw digitalReadBulk: HIGH(1) = released, LOW(0) = pressed
    // Invert so a set bit = "pressed"
    uint32_t raw = ss.digitalReadBulk(GP_BUTTON_MASK);
    gp.buttons = (~raw) & GP_BUTTON_MASK;
}

// Rising-edge: true only on the first frame a button goes down
inline bool btnPressed(const GamepadState& gp, uint8_t pin) {
    uint32_t mask = (1UL << pin);
    return (gp.buttons & mask) && !(gp.prevBtns & mask);
}

// Level: true every frame the button is held
inline bool btnHeld(const GamepadState& gp, uint8_t pin) {
    return (gp.buttons & (1UL << pin)) != 0;
}