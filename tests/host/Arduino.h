#ifndef TEST_ARDUINO_H
#define TEST_ARDUINO_H

#include <stdint.h>
#include <string>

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
    std::string output;
    void print(const char *text) { output += text; }
    void println(const char *text) { output += text; output += "\r\n"; }
};

extern TestSerial Serial;
uint32_t millis();
int digitalRead(uint8_t pin);
void digitalWrite(uint8_t pin, uint8_t value);
void analogWrite(uint8_t pin, int value);
void delay(unsigned long ms);
void pinMode(uint8_t pin, uint8_t mode);
int analogRead(uint8_t pin);
void randomSeed(unsigned long seed);
long random(long min, long max);

#endif
