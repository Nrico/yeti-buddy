// The Mini Pro's QMI8658 motion sensor, read about 987 times a second on the second core. Only the accelerometer is used.
#pragma once
#include <Wire.h>
namespace sense {
static uint8_t adr = 0;
static int16_t ring[1024][3]; static volatile uint32_t head = 0; static uint32_t tail = 0;
static bool rd(uint8_t r, uint8_t* b, size_t n) { Wire.beginTransmission(adr); Wire.write(r); if (Wire.endTransmission(false)) return false; if (Wire.requestFrom((int)adr, (int)n) != (int)n) return false; for (size_t i = 0; i < n; i++) b[i] = Wire.read(); return true; }
static bool wr(uint8_t r, uint8_t v) { Wire.beginTransmission(adr); Wire.write(r); Wire.write(v); return Wire.endTransmission() == 0; }
static void setup() { wr(0x02, 0x40); wr(0x08, 0); wr(0x03, 0x03); wr(0x06, 0); wr(0x08, 1); }   // +-2 g, 1000 a second, unfiltered, no gyro
static void task(void*) {
  uint8_t b[6], st; uint32_t good = millis(); int run = 0;
  for (;;) {
    if (rd(0x2E, &st, 1) && (st & 1) && rd(0x35, b, 6)) { int16_t* q = ring[head & 1023]; for (int i = 0; i < 3; i++) q[i] = (int16_t)(b[2 * i] | b[2 * i + 1] << 8); __sync_synchronize(); head = head + 1; good = millis(); if (++run >= 32) { run = 0; vTaskDelay(1); } }
    else if (millis() - good > 50) { vTaskDelay(pdMS_TO_TICKS(200)); setup(); good = millis(); }                                                     // gone quiet: set it up again
    else delayMicroseconds(150);
  }
}
static bool begin() {
  Wire.begin(12, 11, 400000); Wire.setTimeOut(10);
  for (uint8_t a : { 0x6B, 0x6A }) { adr = a; uint8_t id = 0; if (rd(0, &id, 1) && id == 5) break; adr = 0; }
  if (!adr) return false;
  setup(); xTaskCreatePinnedToCore(task, "sense", 4096, nullptr, 1, nullptr, 0); return true;
}
static bool next(float* v) {                                  // in thousandths of g
  uint32_t h = head; __sync_synchronize(); if (tail == h) return false; if (h - tail > 1000) tail = h - 900;
  for (int i = 0; i < 3; i++) v[i] = ring[tail & 1023][i] / 16.384f; tail++; return true;
}
}
