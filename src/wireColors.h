/*******************************************************************************
 * StanleyLockBox
 * Joe Stanley | Stanley Solutions | 2025
 ******************************************************************************/
#ifndef WIRE_COLORS_H
#define WIRE_COLORS_H

enum wireColor_t {
    NONE,
    GREEN,
    RED,
    BLACK
};

extern const char* wireColorNames[];

void initWirePins();
bool isWireCut(wireColor_t desiredCut);
wireColor_t selectCutWire();

#endif // WIRE_COLORS_H