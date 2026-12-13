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
void digitalWrite(uint8_t, uint8_t) {}
void delay(unsigned long) {}
void analogWrite(uint8_t pin, int value) {
    if (pin == rgbLEDPinR) displayed.red = value;
    if (pin == rgbLEDPinG) displayed.green = value;
    if (pin == rgbLEDPinB) displayed.blue = value;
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
    displayIs(desiredMatchColor_r, desiredMatchColor_g, desiredMatchColor_b);
    assert(!tick(4999));
    displayIs(desiredMatchColor_r, desiredMatchColor_g, desiredMatchColor_b);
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
    displayIs(desiredMatchColor_r, desiredMatchColor_g, desiredMatchColor_b);
}

int main() {
    initRGBButtons();
    assert(modes[redButton] == INPUT_PULLUP);
    assert(modes[greenButton] == INPUT_PULLUP);
    assert(modes[blueButton] == INPUT_PULLUP);

    Serial.output.clear();
    start();
    assert(Serial.output == "User Color:\r\nRed: 000  |  Green: 000  |  Blue: 000");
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
    const std::string backspaces(37, '\b');
    assert(Serial.output == "User Color:\r\nRed: 000  |  Green: 000  |  Blue: 000" +
        backspaces + "Red: 002  |  Green: 001  |  Blue: 002");
    assert(!tick(1));
    assert(Serial.output.back() == '\n');
    pins[greenButton] = LOW;
    finishFlashes();
    assert(!tick(4999));
    displayIs(desiredMatchColor_r, desiredMatchColor_g, desiredMatchColor_b);
    pins[greenButton] = HIGH;
    assert(!tick(1));
    displayIs(2, 1, 2);
    assert(Serial.output.find("User Color:\r\nRed: 002  |  Green: 001  |  Blue: 002") !=
        std::string::npos);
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

    // Refreshes are rate-limited, including when a channel wraps.
    Serial.output.clear();
    start();
    rgbInputColor = {254, 99, 9};
    pins[redButton] = pins[greenButton] = pins[blueButton] = LOW;
    assert(!tick(250));
    assert(Serial.output == "User Color:\r\nRed: 000  |  Green: 000  |  Blue: 000" +
        backspaces + "Red: 255  |  Green: 100  |  Blue: 010");
    assert(!tick(20));
    assert(Serial.output == "User Color:\r\nRed: 000  |  Green: 000  |  Blue: 000" +
        backspaces + "Red: 255  |  Green: 100  |  Blue: 010");
    pins[redButton] = pins[greenButton] = pins[blueButton] = HIGH;
    assert(!tick(230));
    assert(Serial.output == "User Color:\r\nRed: 000  |  Green: 000  |  Blue: 000" +
        backspaces + "Red: 255  |  Green: 100  |  Blue: 010" +
        backspaces + "Red: 000  |  Green: 101  |  Blue: 011");
    Serial.print("\r\nBinary Value: 1\r\n");
    redrawRGBInputSerial();
    assert(Serial.output.find("Binary Value: 1\r\nUser Color:\r\n"
        "Red: 000  |  Green: 101  |  Blue: 011") != std::string::npos);
    pins[blueButton] = LOW;
    assert(!tick(250));
    assert(Serial.output.substr(Serial.output.size() - backspaces.size() - 37) ==
        backspaces + "Red: 000  |  Green: 101  |  Blue: 012");

    assert(inRange(0, 0, colorThreshold));
    assert(inRange(colorThreshold, 0, colorThreshold));
    assert(!inRange(colorThreshold + 1, 0, colorThreshold));
    assert(inRange(desiredMatchColor_r - colorThreshold, desiredMatchColor_r, colorThreshold));
    assert(!inRange(desiredMatchColor_r - colorThreshold - 1, desiredMatchColor_r, colorThreshold));
    assert(inRange(desiredMatchColor_b + colorThreshold, desiredMatchColor_b, colorThreshold));
    assert(!inRange(desiredMatchColor_b + colorThreshold + 1, desiredMatchColor_b, colorThreshold));
    assert(inRange(UINT16_MAX, UINT16_MAX, colorThreshold));

    start();
    rgbInputColor = {desiredMatchColor_r, desiredMatchColor_g + colorThreshold + 1, desiredMatchColor_b};
    pins[redButton] = LOW;
    assert(!tick(0));
    pins[redButton] = HIGH;
    assert(!tick(5000));
    finishFlashes();
    assert(!tick(5000));
    displayIs(desiredMatchColor_r + 1, desiredMatchColor_g + colorThreshold + 1, desiredMatchColor_b);

    now = std::numeric_limits<uint32_t>::max() - 3000;
    Serial.output.clear();
    start();
    rgbInputColor = {desiredMatchColor_r - colorThreshold - 2, desiredMatchColor_g + colorThreshold,
        desiredMatchColor_b - colorThreshold - 2};
    pins[redButton] = pins[blueButton] = LOW;
    assert(!tick(0));
    displayIs(desiredMatchColor_r - colorThreshold - 1, desiredMatchColor_g + colorThreshold,
        desiredMatchColor_b - colorThreshold - 1);
    assert(tick(20));
    displayIs(0, 0, 0);
    char matchedLine[64];
    std::snprintf(matchedLine, sizeof(matchedLine),
        "Red: %03u  |  Green: %03u  |  Blue: %03u",
        static_cast<unsigned int>(desiredMatchColor_r - colorThreshold),
        static_cast<unsigned int>(desiredMatchColor_g + colorThreshold),
        static_cast<unsigned int>(desiredMatchColor_b - colorThreshold));
    assert(Serial.output == "User Color:\r\nRed: 000  |  Green: 000  |  Blue: 000" +
        backspaces + matchedLine + "\r\nRGB Input Passed!\r\n");
    pins[redButton] = pins[blueButton] = HIGH;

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
    Serial.output.clear();
    updateColorPattern();
    assert(Serial.output == "[ _ - _ - _ - _ - _ ]");
    const int order[] = {redButton, greenButton, blueButton, redButton, greenButton};
    const int clicks[] = {0, 600, 1250, 1800, 2400};
    const char *readouts[] = {
        "[ R - _ - _ - _ - _ ]",
        "[ R - G - _ - _ - _ ]",
        "[ R - G - B - _ - _ ]",
        "[ R - G - B - R - _ ]",
        "[ R - G - B - R - G ]"
    };
    std::string expectedOutput = Serial.output;
    const uint32_t base = now + 1;
    for (int i = 0; i < 5; ++i) {
        now = base + clicks[i];
        pins[order[i]] = LOW;
        bool done = updateColorPattern();
        assert(done == (i == 4));
        expectedOutput += std::string(21, '\b') + readouts[i];
        if (done) {
            expectedOutput += "\r\nRGB Pattern Passed!\r\n";
        }
        assert(Serial.output == expectedOutput);
        pins[order[i]] = HIGH;
        now += 40;
    }

    // Wrong and missed positions are marked before the full attempt retries.
    pins[redButton] = pins[greenButton] = pins[blueButton] = HIGH;
    beginColorPattern();
    now += 8000;
    updateColorPattern();
    const uint32_t failedBase = now + 100;
    now = failedBase;
    pins[redButton] = LOW;
    assert(!updateColorPattern());
    pins[redButton] = HIGH;
    now = failedBase + 600;
    pins[blueButton] = LOW;
    assert(!updateColorPattern());
    pins[blueButton] = HIGH;
    now = failedBase + 1500;
    assert(!updateColorPattern());
    assert(Serial.output.substr(Serial.output.size() - 21) == "[ R - x - _ - _ - _ ]");
    now++;
    assert(!updateColorPattern());
    assert(Serial.output.substr(Serial.output.size() - 21) == "[ R - x - x - _ - _ ]");
    Serial.print("\r\nBinary Value: 1\r\n");
    redrawColorPatternSerial();
    assert(Serial.output.substr(Serial.output.size() - 21) == "[ R - x - x - _ - _ ]");
    now = failedBase + 1800;
    pins[redButton] = LOW;
    assert(!updateColorPattern());
    pins[redButton] = HIGH;
    now = failedBase + 2400;
    pins[greenButton] = LOW;
    assert(!updateColorPattern());
    pins[greenButton] = HIGH;
    assert(Serial.output.find("[ R - x - x - R - G ]\r\nRGB Pattern Failed\r\n") !=
        std::string::npos);
    now += 1;
    updateColorPattern();
    displayIs(255, 0, 0);

    // Inactivity fills every expired slot, even across millis() rollover.
    pins[redButton] = pins[greenButton] = pins[blueButton] = HIGH;
    now = std::numeric_limits<uint32_t>::max() - 8500;
    beginColorPattern();
    now += 8000;
    updateColorPattern();
    now += 100;
    pins[redButton] = LOW;
    assert(!updateColorPattern());
    pins[redButton] = HIGH;
    now += 2700;
    assert(!updateColorPattern());
    assert(Serial.output.substr(Serial.output.size() - 21) == "[ R - x - x - x - _ ]");
    now++;
    assert(!updateColorPattern());
    assert(Serial.output.find("[ R - x - x - x - x ]\r\nRGB Pattern Failed\r\n") !=
        std::string::npos);

    // The first press has no timeout; a press before the next window is missed.
    pins[redButton] = pins[greenButton] = pins[blueButton] = HIGH;
    beginColorPattern();
    now += 8000;
    assert(!updateColorPattern());
    now += 10000;
    assert(!updateColorPattern());
    assert(Serial.output.substr(Serial.output.size() - 21) == "[ _ - _ - _ - _ - _ ]");
    pins[redButton] = LOW;
    assert(!updateColorPattern());
    pins[redButton] = HIGH;
    now += 299;
    pins[greenButton] = LOW;
    assert(!updateColorPattern());
    assert(Serial.output.substr(Serial.output.size() - 21) == "[ R - x - _ - _ - _ ]");
    pins[greenButton] = HIGH;

    // A button held when the sequence ends must be released before it counts.
    pins[redButton] = LOW;
    beginColorPattern();
    now += 8000;
    assert(!updateColorPattern());
    now += 100;
    assert(!updateColorPattern());
    pins[redButton] = HIGH;
    assert(!updateColorPattern());
    pins[redButton] = LOW;
    assert(!updateColorPattern());
    pins[redButton] = HIGH;
    now += 600;
    pins[greenButton] = LOW;
    assert(!updateColorPattern());
    pins[greenButton] = HIGH;
    now += 600;
    pins[blueButton] = LOW;
    assert(!updateColorPattern());
    pins[blueButton] = HIGH;
    now += 600;
    pins[redButton] = LOW;
    assert(!updateColorPattern());
    pins[redButton] = HIGH;
    now += 600;
    pins[greenButton] = LOW;
    assert(updateColorPattern());

    std::puts("RGB input tests passed");
}
