// Draws every mood side by side: host/build.sh
#include <cstdio>
#include "../src/face.h"
int main() {
  static uint16_t f[16384]; static unsigned char img[272][408][3] = {};
  const float gaze[] = { 0, 0, .8f, 0, 0, 0 };
  for (int m = 0; m < 6; m++) { yeti::Yeti y; y.setMood((yeti::Mood)m, 99); for (int i = 0; i < 60; i++) { y.nextLook = y.nextBlink = 9; y.tx = gaze[m]; y.turnTo = 0; y.blink = 0; y.update(.03f); } y.draw(f);
    for (int j = 0; j < 16384; j++) { int X = m % 3 * 136 + 4 + j % 128, Y = m / 3 * 136 + 4 + j / 128; img[Y][X][0] = (f[j] >> 11) << 3; img[Y][X][1] = (f[j] >> 5 & 63) << 2; img[Y][X][2] = (f[j] & 31) << 3; } }
  // turning test: nothing may exceed the servo's range or jump
  yeti::Yeti y; float old = 0, mx = 0, jump = 0; for (int i = 0; i < 200000; i++) { if (i % 5000 == 0) y.idle = 0; y.update(.033f); mx = fmaxf(mx, fabsf(y.turn)); jump = fmaxf(jump, fabsf(y.turn - old)); old = y.turn; }
  fprintf(stderr, "largest turn %.1f deg, fastest %.0f deg/s\n", mx, jump / .033f);
  printf("P6 408 272 255\n"); fwrite(img, 1, sizeof img, stdout);
}
