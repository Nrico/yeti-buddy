// Writes 48 frames (4 s) of each mood as one PPM strip per mood: clips <folder>
#include <cstdio>
#include <string>
#include "../src/face.h"
int main(int, char** v) {
  const char* names[] = { "calm", "happy", "curious", "grumpy", "surprised", "sleepy" }; static uint16_t f[16384];
  for (int m = 0; m < 6; m++) { yeti::Yeti y; y.setMood((yeti::Mood)m, 999); y.nextBlink = y.nextLook = 99; for (int i = 0; i < 90; i++) y.update(1 / 30.f);
    FILE* o = fopen((std::string(v[1]) + "/" + names[m] + ".ppm").c_str(), "wb"); fprintf(o, "P6 128 %d 255\n", 128 * 48);
    for (int i = 0; i < 48; i++) { if (i == 6) y.nextBlink = 0; if (m != 5) { y.tx = i < 14 ? 0 : i < 26 ? .8f : i < 38 ? -.8f : 0; } y.turnTo = 0; y.nextLook = 99; if (i != 6) y.nextBlink = 99;
      for (int k = 0; k < 3; k++) { y.update(1 / 36.f); if (y.nextBlink < 50) y.nextBlink = 99; }
      y.draw(f); for (int j = 0; j < 16384; j++) { unsigned char c[3] = { (unsigned char)((f[j] >> 11) * 255 / 31), (unsigned char)((f[j] >> 5 & 63) * 255 / 63), (unsigned char)((f[j] & 31) * 255 / 31) }; fwrite(c, 1, 3, o); } }
    fclose(o); }
}
