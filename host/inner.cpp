// Pictures of the yeti's thoughts, acts and dreams, and a test of how often they happen: host/inner.sh <folder>
#include <cstdio>
#include <string>
#include "../src/face.h"
using namespace yeti; static uint16_t f[16384];
static void put(FILE* o) { for (int j = 0; j < 16384; j++) { unsigned char c[3] = { (unsigned char)((f[j] >> 11) * 255 / 31), (unsigned char)((f[j] >> 5 & 63) * 255 / 63), (unsigned char)((f[j] & 31) * 255 / 31) }; fwrite(c, 1, 3, o); } }
static void film(const std::string& p, Yeti& y, float secs) { int n = secs * 15; FILE* o = fopen(p.c_str(), "wb"); fprintf(o, "P6 128 %d 255\n", 128 * n); for (int i = 0; i < n; i++) { y.update(1 / 30.f); y.update(1 / 30.f); y.draw(f); put(o); } fclose(o); }
int main(int, char** v) {
  std::string d = v[1]; d += "/";
  for (int k = 0; k < ICONS; k++) { Yeti y; for (int i = 0; i < 30; i++) y.update(.03f); y.think(k); film(d + "think-" + ICON_NAMES[k] + ".ppm", y, 6); }
  { Yeti y; y.setMood(SLEEPY, 0); for (int i = 0; i < 60; i++) y.update(.03f); y.think(SHEEP); film(d + "dream-sheep.ppm", y, 6); y.think(FISH); film(d + "dream-fish.ppm", y, 6); }
  for (int a = 1; a < ACTS; a++) { Yeti y; for (int i = 0; i < 30; i++) y.update(.03f); y.perform(a); film(d + "act-" + ACT_NAMES[a] + ".ppm", y, ACT_SECS[a] + .8f); }
  // A thousand hours with somebody about (a bump every minute or so), then a hundred nights alone.
  Yeti y; y.seed = 12345; int acts[ACTS] = {}, thoughts = 0, was = 0; bool had = false; float turned = 0; double hrs = 0;
  for (long i = 0; i < 3600L * 1000 * 15; i++) { if (i % 1200 == 0) y.idle = 0; float before = y.turn; y.update(1 / 15.f); hrs += 1 / 15. / 3600; if (y.act && y.act != was) acts[y.act]++; if (y.act && y.actT > .2f) turned = fmaxf(turned, fabsf(y.turn - before)); was = y.act; bool h = y.thought >= 0; if (h && !had) thoughts++; had = h; }
  printf("%.0f hours awake: %.1f thoughts an hour", hrs, thoughts / hrs); for (int a = 1; a < ACTS; a++) printf(", %s %.2f", ACT_NAMES[a], acts[a] / hrs); printf(" an hour\nturning during an act: %.3f deg\n", turned);
  int slept = 0, yawns = 0, dreams = 0; for (int n = 0; n < 100; n++) { Yeti z; z.seed = n + 7; bool yn = false; int prev = -1; for (int i = 0; i < 15 * 600; i++) { z.update(1 / 15.f); if (z.act == YAWN) yn = true; if (z.mood == SLEEPY && z.thought >= 0 && prev < 0) dreams++; prev = z.thought; } slept += z.mood == SLEEPY; yawns += yn; }
  printf("100 quiet stretches of 10 minutes: asleep at the end %d, yawned first %d, dreams each %.1f\n", slept, yawns, dreams / 100.);
  { Yeti z; z.setMood(CALM, 0); std::string s; for (int i = 0; i < 6; i++) { z.feelTap(); for (int j = 0; j < 30; j++) z.update(1 / 30.f); s += std::string(ACT_NAMES[z.act]) + " "; } printf("six taps, one a second: %s\n", s.c_str()); }
  { Yeti z; z.perform(SNOW); z.update(.03f); z.hearKnock(); printf("a knock during the snow leaves act %d, thought %d\n", z.act, z.thought); z.answer(7); int seen = 0; for (int i = 0; i < 400; i++) { z.update(1 / 30.f); seen |= z.act == PENGUIN; } printf("seven knocks bring the penguin: %s\n", seen ? "yes" : "no"); }
}
