// Ask the screen's controller for its ID, by hand over the data line, before anything else uses the pins.
// 0x83760F is the kind these projects were made on. A GC9107 should answer 0x009107 and an ST7789 0x858552.
#pragma once
#include <Arduino.h>

namespace screen {
static const uint32_t KNOWN_ID = 0x83760F;                   // plain start-up commands, picture at 2, 1

static uint32_t readId() {
  const uint8_t SCK_ = 40, SDA_ = 38, CS_ = 35, DC_ = 36, RST_ = 34, LIGHT_ = 33;
  for (uint8_t p : { SCK_, SDA_, CS_, DC_, RST_, LIGHT_ }) pinMode(p, OUTPUT);
  digitalWrite(LIGHT_, LOW); digitalWrite(CS_, HIGH);
  digitalWrite(RST_, HIGH); delay(10); digitalWrite(RST_, LOW); delay(20); digitalWrite(RST_, HIGH); delay(120);
  uint32_t id = 0;
  for (uint8_t reg : { 0xDA, 0xDB, 0xDC }) {                 // one byte of the ID each
    pinMode(SDA_, OUTPUT); digitalWrite(CS_, LOW); digitalWrite(DC_, LOW);
    for (int i = 7; i >= 0; i--) { digitalWrite(SCK_, LOW); digitalWrite(SDA_, reg >> i & 1); delayMicroseconds(2); digitalWrite(SCK_, HIGH); delayMicroseconds(2); }
    digitalWrite(DC_, HIGH); pinMode(SDA_, INPUT_PULLUP); digitalWrite(SCK_, LOW); delayMicroseconds(3);
    for (int i = 0; i < 8; i++) { delayMicroseconds(2); id = id << 1 | digitalRead(SDA_); digitalWrite(SCK_, HIGH); delayMicroseconds(2); digitalWrite(SCK_, LOW); }
    digitalWrite(CS_, HIGH);
  }
  pinMode(SDA_, OUTPUT);
  Serial.printf("screen id: %06lX\n", (unsigned long)id);
  return id;
}
}
