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
const uint32_t colorPrintIntervalMs = 250;
const size_t colorLineLength = sizeof("Red: 000  |  Green: 000  |  Blue: 000") - 1;

enum class InputPhase { Target, Editing, FlashOn, FlashOff };
enum class PatternPhase { Show, Listen };

// Each step is lit for patternOnMs of its patternStepMs; the pattern is shown
// twice with a pause between repeats.
const uint32_t patternStepMs = 600;
const uint32_t patternOnMs = 400;
const uint32_t patternGapMs = 1000;
const uint32_t patternRoundMs = patternLength * patternStepMs + patternGapMs;
const uint32_t patternShowMs = 2 * patternRoundMs;
const uint32_t patternTimingToleranceMs = 500;
const uint32_t debounceMs = 30;
const size_t patternLineLength = 4 * patternLength + 1;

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
uint32_t lastColorPrint;
uint8_t flashes;
bool colorPrintPending;

PatternPhase patternPhase;
uint32_t patternPhaseStart;
uint32_t patternFirstPress;
uint8_t patternPresses;
bool patternFailed;
char patternResults[patternLength];
ButtonState patternButtons[] = {
    {redButton, false, 0},
    {greenButton, false, 0},
    {blueButton, false, 0}
};

void showPatternColor(PatternColor color) {
    setRGB(color == PatternRed ? 255 : 0, color == PatternGreen ? 255 : 0,
        color == PatternBlue ? 255 : 0);
}

void printPatternResults() {
    Serial.print("[ ");
    for (uint8_t i = 0; i < patternLength; ++i) {
        char result[] = {patternResults[i], '\0'};
        Serial.print(result);
        Serial.print(i + 1 == patternLength ? " ]" : " - ");
    }
}

void updatePatternResult(char result) {
    patternResults[patternPresses++] = result;
    patternFailed |= result == 'x';
    for (size_t i = 0; i < patternLineLength; ++i) {
        Serial.print("\b");
    }
    printPatternResults();
}

void restartPattern(uint32_t now) {
    patternPhase = PatternPhase::Show;
    patternPhaseStart = now;
    patternPresses = 0;
    setRGB(0, 0, 0);
}

bool finishPattern(uint32_t now) {
    Serial.println("");
    if (patternFailed) {
        Serial.println("RGB Pattern Failed");
        restartPattern(now);
        return false;
    }
    Serial.println("RGB Pattern Passed!");
    return true;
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

void printUserColor() {
    char line[colorLineLength + 1];
    snprintf(line, sizeof(line), "Red: %03u  |  Green: %03u  |  Blue: %03u",
        static_cast<unsigned int>(rgbInputColor.red),
        static_cast<unsigned int>(rgbInputColor.green),
        static_cast<unsigned int>(rgbInputColor.blue));
    Serial.print(line);
}

// Resume adjustment with the saved mix and a fresh inactivity timer.
void startEditing(uint32_t now) {
    for (ButtonState &button : buttons) {
        button.pressed = false;
    }
    lastChange = now;
    phase = InputPhase::Editing;
    setRGB(rgbInputColor.red, rgbInputColor.green, rgbInputColor.blue);
    redrawRGBInputSerial();
}
}

// Restore the editable readout after another serial message.
void redrawRGBInputSerial() {
    if (phase == InputPhase::Editing) {
        Serial.println("User Color:");
        printUserColor();
        colorPrintPending = false;
        lastColorPrint = millis();
    }
}

void redrawColorPatternSerial() {
    if (patternPhase == PatternPhase::Listen) {
        printPatternResults();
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
    phase = InputPhase::Target;
    phaseStart = millis();
    setRGBHex(desiredMatchColor);
}

// Advance the non-blocking prompt, editing, and feedback phases.
// Return true as soon as an adjusted mix matches the target.
bool updateRGBInput() {
    const uint32_t now = millis();

    switch (phase) {
    case InputPhase::Target:
        // After showing the target, restore the editable mix.
        if (now - phaseStart >= targetDisplayMs) {
            startEditing(now);
        }
        break;

    case InputPhase::Editing: {
        // Read all three buttons independently and show any updated mix.
        bool changed = updateButton(buttons[0], rgbInputColor.red, now);
        changed |= updateButton(buttons[1], rgbInputColor.green, now);
        changed |= updateButton(buttons[2], rgbInputColor.blue, now);
        const bool matched = changed &&
            inRange(rgbInputColor.red, desiredMatchColor_r, colorThreshold) &&
            inRange(rgbInputColor.green, desiredMatchColor_g, colorThreshold) &&
            inRange(rgbInputColor.blue, desiredMatchColor_b, colorThreshold);
        if (changed) {
            lastChange = now;
            colorPrintPending = true;
            setRGB(rgbInputColor.red, rgbInputColor.green, rgbInputColor.blue);
        } else if (now - lastChange >= inactivityMs) {
            flashes = 0;
            phase = InputPhase::FlashOn;
            phaseStart = now;
            setRGB(255, 255, 255);
        }
        if (colorPrintPending && (now - lastColorPrint >= colorPrintIntervalMs ||
                phase != InputPhase::Editing || matched)) {
            for (size_t i = 0; i < colorLineLength; ++i) {
                Serial.print("\b");
            }
            printUserColor();
            colorPrintPending = false;
            lastColorPrint = now;
        }
        if (phase != InputPhase::Editing || matched) {
            Serial.println("");
        }
        if (matched) {
            Serial.println("RGB Input Passed!");
            setRGB(0, 0, 0);
            return true;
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
                setRGBHex(desiredMatchColor);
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

// Advance the non-blocking show and listen phases.
// Return true once the user has pressed the pattern in time.
bool updateColorPattern() {
    const uint32_t now = millis();
    const uint32_t elapsed = now - patternPhaseStart;

    switch (patternPhase) {
    case PatternPhase::Show: {
        if (elapsed >= patternShowMs) {
            setRGB(0, 0, 0);
            patternPhase = PatternPhase::Listen;
            patternPresses = 0;
            patternFailed = false;
            for (char &result : patternResults) {
                result = '_';
            }
            for (ButtonState &button : patternButtons) {
                button.pressed = digitalRead(button.pin) == LOW;
            }
            printPatternResults();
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

    case PatternPhase::Listen:
        if (patternPresses > 0) {
            while (patternPresses < patternLength &&
                    now - patternFirstPress >
                        patternPresses * patternStepMs + patternTimingToleranceMs) {
                updatePatternResult('x');
            }
            if (patternPresses == patternLength) {
                return finishPattern(now);
            }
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
            const bool correct = static_cast<uint8_t>(colorPattern[patternPresses]) == i;
            updatePatternResult(correct && onTime ? "RGB"[i] : 'x');
            if (patternPresses == patternLength) {
                return finishPattern(now);
            }
        }
        break;
    }
    return false;
}
