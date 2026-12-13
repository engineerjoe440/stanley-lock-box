/*******************************************************************************
 * StanleyLockBox
 * Joe Stanley | Stanley Solutions | 2025
 ******************************************************************************/

#include <Arduino.h>
#include <stdio.h>
#include "common.h"
#include "wireColors.h"

const char* wireColorNames[] = {
    "NONE",
    "GREEN",
    "RED",
    "BLACK"
};

bool greenAvailable = false;
bool redAvailable = false;
bool blackAvailable = false;

void initWirePins() {
  // Initialize Pins and Determine Which Wires are Available
  pinMode(greenWirePin, INPUT_PULLUP);
  if (digitalRead(greenWirePin) == LOW) {
    Serial.println("Green wire is connected.");
    greenAvailable = true;
  } else {
    Serial.println("Green wire is NOT connected.");
  }
  pinMode(redWirePin, INPUT_PULLUP);
  if (digitalRead(redWirePin) == LOW) {
    Serial.println("Red wire is connected.");
    redAvailable = true;
  } else {
    Serial.println("Red wire is NOT connected.");
  }
  pinMode(blackWirePin, INPUT_PULLUP);
  if (digitalRead(blackWirePin) == LOW) {
    Serial.println("Black wire is connected.");
    blackAvailable = true;
  } else {
    Serial.println("Black wire is NOT connected.");
  }
}

bool isWireCut(wireColor_t desiredCut) {
  // Check if the Desired Wire has been Cut
  bool result = false;
  switch (desiredCut) {
    case GREEN:
      result = digitalRead(greenWirePin) == HIGH;
      break;
    case RED:
      result = digitalRead(redWirePin) == HIGH;
      break;
    case BLACK:
      result = digitalRead(blackWirePin) == HIGH;
      break;
    default:
      result = false;
      break;
  }
  return result;
}

wireColor_t selectCutWire() {
  wireColor_t result;
  // Randomly Select a Wire Color to Cut
  randomSeed(analogRead(randomSeedPin) + millis()); // Seed Random Number Generator
  uint8_t selection = random(0, 3); // 0 to 2
  switch (selection) {
    case 0:
      result = GREEN;
      if (greenAvailable) {
        break;
      }
    case 1:
      result = RED;
      if (redAvailable) {
        break;
      }
    case 2:
      result = BLACK;
      if (blackAvailable) {
        break;
      }
  }
  Serial.print("Selected Wire to Cut: ");
  Serial.println(wireColorNames[result]);
  return result;
}