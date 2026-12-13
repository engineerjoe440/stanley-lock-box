/*******************************************************************************
 * StanleyLockBox
 * Joe Stanley | Stanley Solutions | 2026
 ******************************************************************************/

#include <Arduino.h>
#include "common.h"
#include "rgb_input.h"

void initRGBButtons() {
    pinMode(redButton, INPUT_PULLUP);
    pinMode(greenButton, INPUT_PULLUP);
    pinMode(blueButton, INPUT_PULLUP);
}

