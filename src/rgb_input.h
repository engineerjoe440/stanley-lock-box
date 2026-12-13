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

void initRGBButtons();
void beginRGBInput();
bool updateRGBInput();

#endif // RGB_INPUT_H