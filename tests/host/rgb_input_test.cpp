#include <cassert>
#include <cstdint>
#include <cstdio>
#include <limits>

#include "common.h"
#include "rgb_input.h"

TestSerial Serial;
static uint32_t now;
static int pins[64];
static int modes[64];
static RGBInputColor displayed;

uint32_t millis() { return now; }
int digitalRead(uint8_t pin) { return pins[pin]; }
void pinMode(uint8_t pin, uint8_t mode) { modes[pin] = mode; }
void setRGB(uint8_t r, uint8_t g, uint8_t b) { displayed = {r, g, b}; }
void setRGBHex(uint32_t color) {
    setRGB(color >> 16, color >> 8, color);
}
bool inRange(uint16_t value, uint16_t target, uint16_t tolerance) {
    return value >= target - tolerance && value <= target + tolerance;
}

int analogRead(uint8_t) { return 0; }
void randomSeed(unsigned long) {}
long random(long, long) {
    static long next;
    return next++ % 3;
}

static void displayIs(uint8_t r, uint8_t g, uint8_t b) {
    assert(displayed.red == r && displayed.green == g && displayed.blue == b);
}

static bool tick(uint32_t elapsed) {
    now += elapsed;
    return updateRGBInput();
}

static void start() {
    pins[redButton] = pins[greenButton] = pins[blueButton] = HIGH;
    beginRGBInput();
    displayIs(hanPurple_r, hanPurple_g, hanPurple_b);
    assert(!tick(4999));
    displayIs(hanPurple_r, hanPurple_g, hanPurple_b);
    assert(!tick(1));
    displayIs(0, 0, 0);
}

static void finishFlashes() {
    displayIs(255, 255, 255);
    assert(!tick(199));
    displayIs(255, 255, 255);
    assert(!tick(1));
    displayIs(0, 0, 0);
    assert(!tick(200));
    displayIs(255, 255, 255);
    assert(!tick(200));
    displayIs(0, 0, 0);
    assert(!tick(200));
    displayIs(hanPurple_r, hanPurple_g, hanPurple_b);
}

int main() {
    initRGBButtons();
    assert(modes[redButton] == INPUT_PULLUP);
    assert(modes[greenButton] == INPUT_PULLUP);
    assert(modes[blueButton] == INPUT_PULLUP);

    start();
    pins[redButton] = pins[blueButton] = LOW;
    assert(!tick(0));
    displayIs(1, 0, 1);
    assert(!tick(19));
    displayIs(1, 0, 1);
    assert(!tick(1));
    displayIs(2, 0, 2);
    pins[redButton] = pins[blueButton] = HIGH;
    pins[greenButton] = LOW;
    assert(!tick(0));
    displayIs(2, 1, 2);
    pins[greenButton] = HIGH;
    assert(!tick(4999));
    displayIs(2, 1, 2);
    assert(!tick(1));
    pins[greenButton] = LOW;
    finishFlashes();
    assert(!tick(4999));
    displayIs(hanPurple_r, hanPurple_g, hanPurple_b);
    pins[greenButton] = HIGH;
    assert(!tick(1));
    displayIs(2, 1, 2);
    pins[greenButton] = LOW;
    assert(!tick(0));
    displayIs(2, 2, 2);

    start();
    pins[redButton] = LOW;
    for (int i = 0; i < 256; ++i) {
        assert(!tick(i == 0 ? 0 : 20));
    }
    displayIs(0, 0, 0);
    assert(!tick(20));
    displayIs(1, 0, 0);

    now = std::numeric_limits<uint32_t>::max() - 3000;
    start();
    rgbInputColor = {hanPurple_r - 10, hanPurple_g + 10, hanPurple_b - 10};
    assert(!tick(5000));
    finishFlashes();
    assert(!tick(4999));
    assert(tick(1));
    displayIs(0, 0, 0);

    // Pattern puzzle: initRGBButtons chose R, G, B, R, G.
    assert(colorPattern[0] == PatternRed && colorPattern[2] == PatternBlue);
    now = 0;
    beginColorPattern();
    assert(!updateColorPattern());
    displayIs(255, 0, 0);
    now += 400, updateColorPattern();
    displayIs(0, 0, 0);
    now += 200, updateColorPattern();
    displayIs(0, 255, 0);
    now = 3000;
    updateColorPattern();
    displayIs(0, 0, 0);
    now = 4000 + 100;
    updateColorPattern();
    displayIs(255, 0, 0);
    now = 8000;
    updateColorPattern();
    assert(colorPatternScrolling());
    now = 8000 + 7000;
    updateColorPattern();
    assert(!colorPatternScrolling());
    const int order[] = {redButton, greenButton, blueButton, redButton, greenButton};
    const int clicks[] = {0, 600, 1250, 1800, 2400};
    const uint32_t base = now + 500;
    for (int i = 0; i < 5; ++i) {
        now = base + clicks[i];
        pins[order[i]] = LOW;
        bool done = updateColorPattern();
        assert(done == (i == 4));
        pins[order[i]] = HIGH;
        now += 40;
    }

    // A wrong color restarts the pattern display.
    beginColorPattern();
    now += 8000;
    updateColorPattern();
    now += 7000;
    updateColorPattern();
    now += 100;
    pins[greenButton] = LOW;
    assert(!updateColorPattern());
    pins[greenButton] = HIGH;
    now += 1, updateColorPattern();
    displayIs(255, 0, 0);

    std::puts("RGB input tests passed");
}
