#ifndef TEST_ARDUINO_H
#define TEST_ARDUINO_H

#include <stdint.h>

#define LOW 0
#define HIGH 1
#define INPUT_PULLUP 2
#define A0 54
#define A3 57
#define A5 59

class String {
public:
    String(const char *) {}
};

struct TestSerial {
    void println(const char *) {}
};

extern TestSerial Serial;
uint32_t millis();
int digitalRead(uint8_t pin);
void pinMode(uint8_t pin, uint8_t mode);

#endif
