/*******************************************************************************
 * StanleyLockBox
 * Joe Stanley | Stanley Solutions | 2026
 ******************************************************************************/

#include <Arduino.h>
#include "common.h"
#include "rgb_input.h"

RGBInputColor rgbInputColor = {0, 0, 0};
PatternColor colorPattern[patternLength];

namespace {
const uint32_t buttonRepeatMs = 20;
const uint32_t inactivityMs = 5000;
const uint32_t flashMs = 200;
const uint32_t targetDisplayMs = 5000;

enum class InputPhase { Target, Editing, FlashOn, FlashOff };
enum class PatternPhase { Show, Scroll, Listen };

// Each step is lit for patternOnMs of its patternStepMs; the pattern is shown
// twice with a pause between repeats.
const uint32_t patternStepMs = 600;
const uint32_t patternOnMs = 400;
const uint32_t patternGapMs = 1000;
const uint32_t patternRoundMs = patternLength * patternStepMs + patternGapMs;
const uint32_t patternShowMs = 2 * patternRoundMs;
const uint32_t patternScrollMs = 7000;
const uint32_t patternTimingToleranceMs = 300;
const uint32_t patternIdleMs = 3000;
const uint32_t debounceMs = 30;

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

PatternPhase patternPhase;
uint32_t patternPhaseStart;
uint32_t patternFirstPress;
uint32_t patternLastPress;
uint8_t patternPresses;
ButtonState patternButtons[] = {
    {redButton, false, 0},
    {greenButton, false, 0},
    {blueButton, false, 0}
};

void showPatternColor(PatternColor color) {
    setRGB(color == PatternRed ? 255 : 0, color == PatternGreen ? 255 : 0,
        color == PatternBlue ? 255 : 0);
}

void restartPattern(uint32_t now) {
    patternPhase = PatternPhase::Show;
    patternPhaseStart = now;
    patternPresses = 0;
    setRGB(0, 0, 0);
}

// Return true once for each new, debounced press of a button.
bool patternPressed(ButtonState &button, uint32_t now) {
    if (digitalRead(button.pin) != LOW) {
        button.pressed = false;
        return false;
    }
    if (button.pressed || now - button.lastIncrement < debounceMs) {
        return false;
    }
    button.pressed = true;
    button.lastIncrement = now;
    return true;
}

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

// The buttons connect their pins to ground when pressed. Also choose the
// random color pattern used by the pattern-matching puzzle.
void initRGBButtons() {
    pinMode(redButton, INPUT_PULLUP);
    pinMode(greenButton, INPUT_PULLUP);
    pinMode(blueButton, INPUT_PULLUP);

    randomSeed(analogRead(randomSeedPin) + millis());
    char line[patternLength + 1];
    for (uint8_t i = 0; i < patternLength; ++i) {
        colorPattern[i] = static_cast<PatternColor>(random(0, 3));
        line[i] = "RGB"[colorPattern[i]];
    }
    line[patternLength] = '\0';
    Serial.print("RGB Pattern: ");
    Serial.println(line);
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

// Start the pattern puzzle by flashing the pattern on the RGB LED.
void beginColorPattern() {
    for (ButtonState &button : patternButtons) {
        button.pressed = false;
        button.lastIncrement = millis() - debounceMs;
    }
    restartPattern(millis());
}

// True while the 7-segment display should scroll the instruction message.
bool colorPatternScrolling() {
    return patternPhase == PatternPhase::Scroll;
}

// Advance the non-blocking show, scroll, and listen phases.
// Return true once the user has pressed the pattern in time.
bool updateColorPattern() {
    const uint32_t now = millis();
    const uint32_t elapsed = now - patternPhaseStart;

    switch (patternPhase) {
    case PatternPhase::Show: {
        if (elapsed >= patternShowMs) {
            setRGB(0, 0, 0);
            patternPhase = PatternPhase::Scroll;
            patternPhaseStart = now;
            break;
        }
        const uint32_t inRound = elapsed % patternRoundMs;
        if (inRound < patternLength * patternStepMs &&
                inRound % patternStepMs < patternOnMs) {
            showPatternColor(colorPattern[inRound / patternStepMs]);
        } else {
            setRGB(0, 0, 0);
        }
        break;
    }

    case PatternPhase::Scroll:
        if (elapsed >= patternScrollMs) {
            patternPhase = PatternPhase::Listen;
            patternPresses = 0;
            for (ButtonState &button : patternButtons) {
                button.pressed = digitalRead(button.pin) == LOW;
            }
        }
        break;

    case PatternPhase::Listen:
        if (patternPresses > 0 && now - patternLastPress >= patternIdleMs) {
            Serial.println("RGB Pattern Timed Out");
            restartPattern(now);
            break;
        }
        for (uint8_t i = 0; i < 3; ++i) {
            if (!patternPressed(patternButtons[i], now)) {
                continue;
            }
            if (patternPresses == 0) {
                patternFirstPress = now;
            }
            const int32_t expected = patternPresses * patternStepMs;
            const int32_t error = static_cast<int32_t>(now - patternFirstPress) - expected;
            const bool onTime = error >= -static_cast<int32_t>(patternTimingToleranceMs) &&
                error <= static_cast<int32_t>(patternTimingToleranceMs);
            if (static_cast<uint8_t>(colorPattern[patternPresses]) != i || !onTime) {
                Serial.println("RGB Pattern Failed");
                restartPattern(now);
                break;
            }
            patternLastPress = now;
            if (++patternPresses == patternLength) {
                Serial.println("RGB Pattern Passed!");
                return true;
            }
        }
        break;
    }
    return false;
}
