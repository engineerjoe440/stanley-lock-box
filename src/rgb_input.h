/*******************************************************************************
 * StanleyLockBox
 * Joe Stanley | Stanley Solutions | 2025
 ******************************************************************************/
#ifndef RGB_INPUT_H
#define RGB_INPUT_H

#include <Arduino.h>

struct RGBInputColor {
    uint8_t red;
    uint8_t green;
    uint8_t blue;
};

extern RGBInputColor rgbInputColor;

const uint8_t patternLength = 5;
enum PatternColor : uint8_t { PatternRed, PatternGreen, PatternBlue };

extern PatternColor colorPattern[patternLength];

void initRGBButtons();
void beginRGBInput();
bool updateRGBInput();
void redrawRGBInputSerial();
void beginColorPattern();
bool updateColorPattern();
void redrawColorPatternSerial();

#endif // RGB_INPUT_H