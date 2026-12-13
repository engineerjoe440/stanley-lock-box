/*******************************************************************************
 * StanleyLockBox
 * Joe Stanley | Stanley Solutions | 2026
 ******************************************************************************/

#include <Arduino.h>
#include "common.h"
#include "rgb_input.h"

RGBInputColor rgbInputColor = {0, 0, 0};

namespace {
const uint32_t buttonRepeatMs = 20;
const uint32_t inactivityMs = 5000;
const uint32_t flashMs = 200;
const uint32_t targetDisplayMs = 5000;

enum class InputPhase { Target, Editing, FlashOn, FlashOff };

struct ButtonState {
    uint8_t pin;
    bool pressed;
    uint32_t lastIncrement;
};

ButtonState buttons[] = {
    {redButton, false, 0},
    {greenButton, false, 0},
    {blueButton, false, 0}
};
InputPhase phase;
uint32_t phaseStart;
uint32_t lastChange;
uint8_t flashes;
bool matched;

// A grounded button increments immediately, then repeats while held.
// The uint8_t channel wraps from 255 to 0.
bool updateButton(ButtonState &button, uint8_t &value, uint32_t now) {
    if (digitalRead(button.pin) != LOW) {
        button.pressed = false;
        return false;
    }

    if (!button.pressed || now - button.lastIncrement >= buttonRepeatMs) {
        button.pressed = true;
        button.lastIncrement = now;
        ++value;
        return true;
    }
    return false;
}

// Resume adjustment with the saved mix and a fresh inactivity timer.
void startEditing(uint32_t now) {
    for (ButtonState &button : buttons) {
        button.pressed = false;
    }
    lastChange = now;
    phase = InputPhase::Editing;
    setRGB(rgbInputColor.red, rgbInputColor.green, rgbInputColor.blue);
}
}

// The buttons connect their pins to ground when pressed.
void initRGBButtons() {
    pinMode(redButton, INPUT_PULLUP);
    pinMode(greenButton, INPUT_PULLUP);
    pinMode(blueButton, INPUT_PULLUP);
}

// Start a new puzzle with a black mix and display the target first.
void beginRGBInput() {
    rgbInputColor = {0, 0, 0};
    matched = false;
    phase = InputPhase::Target;
    phaseStart = millis();
    setRGBHex(hanPurple);
}

// Advance the non-blocking prompt, editing, and feedback phases.
// Return true only after a matching mix has received its feedback.
bool updateRGBInput() {
    const uint32_t now = millis();

    switch (phase) {
    case InputPhase::Target:
        // After showing the target, either finish or restore the editable mix.
        if (now - phaseStart >= targetDisplayMs) {
            if (matched) {
                Serial.println("RGB Input Passed!");
                setRGB(0, 0, 0);
                return true;
            }
            startEditing(now);
        }
        break;

    case InputPhase::Editing: {
        // Read all three buttons independently and show any updated mix.
        bool changed = updateButton(buttons[0], rgbInputColor.red, now);
        changed |= updateButton(buttons[1], rgbInputColor.green, now);
        changed |= updateButton(buttons[2], rgbInputColor.blue, now);
        if (changed) {
            lastChange = now;
            setRGB(rgbInputColor.red, rgbInputColor.green, rgbInputColor.blue);
        } else if (now - lastChange >= inactivityMs) {
            // Snapshot the match before starting the two-flash reminder.
            matched = inRange(rgbInputColor.red, hanPurple_r, 10) &&
                inRange(rgbInputColor.green, hanPurple_g, 10) &&
                inRange(rgbInputColor.blue, hanPurple_b, 10);
            flashes = 0;
            phase = InputPhase::FlashOn;
            phaseStart = now;
            setRGB(255, 255, 255);
        }
        break;
    }

    case InputPhase::FlashOn:
        // Alternate white and off without blocking the main loop.
        if (now - phaseStart >= flashMs) {
            phase = InputPhase::FlashOff;
            phaseStart = now;
            setRGB(0, 0, 0);
        }
        break;

    case InputPhase::FlashOff:
        if (now - phaseStart >= flashMs) {
            phaseStart = now;
            // After the second flash, show the target before continuing.
            if (++flashes == 2) {
                phase = InputPhase::Target;
                setRGBHex(hanPurple);
            } else {
                phase = InputPhase::FlashOn;
                setRGB(255, 255, 255);
            }
        }
        break;
    }
    return false;
}
