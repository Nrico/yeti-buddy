// The yeti's face and behaviour. No Arduino code, so the Mac preview (host/preview.cpp) draws exactly the same pictures.
#pragma once
#include <stdint.h>
#include <math.h>
#include <string.h>
namespace yeti {
enum Mood { CALM, HAPPY, CURIOUS, GRUMPY, SURPRISED, SLEEPY, MOODS };
struct RGB { float r, g, b; };
// Everything the drawing needs. Poses blend by easing each number toward its target.
struct Pose { float open, browY, browTilt, browSkew, pupil, smile, mouthOpen, cheek; RGB belly; };
static const Pose POSES[MOODS] = {
  // open browY tilt  skew pupil smile mouth cheek  belly colour
  { 1.00f,  0,  0.05f, 0, 1.00f,  .45f, 0,   .35f, { 40,130,255} },
  {  .82f, -5, -0.12f, 0, 1.10f, 1.00f, .55f, 1.0f, {255,120, 40} },
  { 1.08f, -3, -0.05f, 5, 1.10f,  .20f, .12f, .4f, { 30,220,170} },
  {  .62f,  6,  0.42f, 0,  .85f, -.70f, 0,   .15f, {255, 30, 20} },
  { 1.25f,-10, -0.20f, 0,  .70f, 0,     .80f, .4f, {190, 70,255} },
  {  .06f,  3, -0.16f, 0, 1.00f,  .25f, .10f, .5f, { 20, 40,140} },
};
static uint16_t* fb; static float OX = 0, OY = 0;              // where to draw | how far everything is moved: his face makes room for a thought
static inline float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
static void px(int x, int y, RGB c, float a) {
  if (a <= 0 || x < 0 || y < 0 || x > 127 || y > 127) return; if (a > 1) a = 1;
  uint16_t& p = fb[y * 128 + x];
  if (a > .995f) { p = ((int)c.r >> 3) << 11 | ((int)c.g >> 2) << 5 | (int)c.b >> 3; return; }
  float r = (p >> 11) * 8.226f, g = (p >> 5 & 63) * 4.048f, b = (p & 31) * 8.226f;
  int R = r + (c.r - r) * a + .5f, G = g + (c.g - g) * a + .5f, B = b + (c.b - b) * a + .5f;
  p = (R >> 3) << 11 | (G >> 2) << 5 | B >> 3;
}
// `top`..`bot` limit an ellipse, which is how the eyelids close over the eye.
// Square roots are only taken in the thin soft edge: the board has to draw this 30 times a second.
static void ellipse(float cx, float cy, float rx, float ry, RGB c, float a = 1, float top = -99, float bot = 999) {
  if (rx < .3f || ry < .3f || a <= 0) return; cx += OX; cy += OY; top += OY; bot += OY;
  float ix = 1 / rx, iy = 1 / ry, e = 1.2f * fmaxf(ix, iy), in = e < 1 ? (1 - e) * (1 - e) : 0, out = (1 + e) * (1 + e);
  int y0 = fmaxf(0, floorf(fmaxf(cy - ry - 1, top - 1))), y1 = fminf(127, fminf(cy + ry + 1, bot + 1)), x0 = fmaxf(0, floorf(cx - rx - 1)), x1 = fminf(127, cx + rx + 1);
  for (int y = y0; y <= y1; y++) {
    float dy = (y - cy) * iy, lid = a * clampf(y - top + .5f, 0, 1) * clampf(bot - y + .5f, 0, 1);
    if (lid <= 0) continue;
    for (int x = x0; x <= x1; x++) {
      float dx = (x - cx) * ix, q = dx * dx + dy * dy;
      if (q >= out) continue;
      if (q <= in) { px(x, y, c, lid); continue; }
      float k = sqrtf(q), gx = dx * ix, gy = dy * iy; px(x, y, c, lid * clampf(.5f - (k - 1) * k / (sqrtf(gx * gx + gy * gy) + 1e-6f), 0, 1));
    }
  }
}
static void line(float x0, float y0, float x1, float y1, float w0, float w1, RGB c, float a = 1) {
  if (a <= 0) return; x0 += OX; x1 += OX; y0 += OY; y1 += OY;
  float m = fmaxf(w0, w1) + 1, vx = x1 - x0, vy = y1 - y0, iL = 1 / (vx * vx + vy * vy + 1e-6f), dw = w1 - w0;
  int ya = fmaxf(0, floorf(fminf(y0, y1) - m)), yb = fminf(127, fmaxf(y0, y1) + m), xa = fmaxf(0, floorf(fminf(x0, x1) - m)), xb = fminf(127, fmaxf(x0, x1) + m);
  for (int y = ya; y <= yb; y++) for (int x = xa; x <= xb; x++) {
    float t = clampf(((x - x0) * vx + (y - y0) * vy) * iL, 0, 1), ex = x - x0 - t * vx, ey = y - y0 - t * vy, w = w0 + dw * t, q = ex * ex + ey * ey;
    if (q >= (w + .5f) * (w + .5f)) continue;
    if (w > .5f && q <= (w - .5f) * (w - .5f)) { px(x, y, c, a); continue; }
    px(x, y, c, a * clampf(w - sqrtf(q) + .5f, 0, 1));
  }
}
static const RGB SKIN{118,190,226}, SKIN2{92,164,208}, FUR{244,248,252}, FURSH{196,216,232}, INK{22,38,66}, WHITE{255,255,255}, NOSE{40,72,120}, BLUSH{246,150,170};
#include "inner.h"
struct Yeti {
  Pose p = POSES[CALM]; Mood mood = CALM;
  float t = 0, gx = 0, gy = 0, tx = 0, ty = 0;      // where the eyes look, -1..1 (x: viewer's right)
  float turn = 0, turnTo = 0;                       // body turn in degrees, + is the viewer's right
  float blink = 0, nextBlink = 2, nextLook = 3, moodLeft = 0, idle = 0;
  Mood after = CALM; float afterFor = 0;            // the mood that follows this one
  bool company = false, listening = false;          // someone is typing beside him | he is counting knocks
  int answers = 0; float answerT = 0;               // blinks still to give back
  int thought = -1; float thoughtT = 0, nextThought = 12, nextWhim = 50, lean = 0;   // the picture in his head | when the next one or a small whim is due | how far he leans aside for it
  bool seven = false; int act = NOTHING; float actT = 0, bother = 0;    // what he is in the middle of | how much he has been poked at lately
  float cups = 0, keys = 0, love = 0; bool yawned = false;   // what is still on his mind, fading over about ten minutes
  uint32_t seed = 1;
  float rnd(float a, float b) { seed = seed * 1664525u + 1013904223u; return a + (b - a) * ((seed >> 8) / 16777216.f); }
  void setMood(Mood m, float secs, Mood then = CALM, float thenSecs = 0) { mood = m; moodLeft = secs; after = then; afterFor = thenSecs; }
  void look(float x, float y) { tx = x; ty = y; turnTo = clampf(x, -1, 1) * 40; nextLook = rnd(4, 8); }
  // Thoughts and acts never turn his body, so he can feel a knock at any time, and a knock ends them.
  void hush() { act = NOTHING; thought = -1; }
  void stay(float secs) { turnTo = turn; nextLook = fmaxf(nextLook, secs); }
  void think(int k, float after = 0) { thought = k; thoughtT = -after; if (mood != SLEEPY) stay(after + THOUGHT + .5f); nextThought = after + rnd(30, 80); }
  void perform(int a) { hush(); act = a; actT = 0; if (mood == SLEEPY) mood = CALM; moodLeft = 0; mood = CALM; after = CALM; afterFor = 0; stay(ACT_SECS[a] + .5f); }
  static constexpr float THOUGHT = 5.5f;
  float bubbleSize() const { if (thought < 0 || thoughtT <= 0) return 0; float g = clampf(thoughtT / .45f, 0, 1), o = clampf((THOUGHT - thoughtT) / .25f, 0, 1); return g * (1 + .35f * (1 - g) * g * 2) * o; }
  int muse() {                                      // what comes to mind: mostly anything, but more often what has been going on
    float w[ICONS] = { 1, 1, .7f, .4f, .4f + 3 * love, .5f, .3f + 5 * cups, .1f + 4 * keys, 1, .7f, .8f, 0 }, all = 0; if (idle > 90) { w[MOUNTAIN] += 2; w[MOON] += 2; }
    if (mood == SLEEPY) { w[SHEEP] = 3; w[HUH] = w[KEYS] = 0; w[SUN] = 1; } for (float q : w) all += q;
    float r = rnd(0, all); for (int i = 0; i < ICONS; i++) if ((r -= w[i]) < 0) return i; return FLAKE;
  }
  void live(float dt) {                             // his own ideas, only when nothing else is going on
    float fade = expf(-dt / 600); cups *= fade; keys *= fade; love *= fade; bother = fmaxf(0, bother - dt / 12);
    if (thought >= 0 && (thoughtT += dt) > THOUGHT) thought = -1;
    if (act && (actT += dt) > ACT_SECS[act]) { bool star = act == STAR; act = NOTHING; if (star) setMood(HAPPY, 4); }
    if (idle < 170) yawned = false;
    if (mood == CALM && !act && idle > 176 && !yawned && !company) { yawned = true; perform(YAWN); return; }
    if (act || thought >= 0 || listening || answers || (mood != CALM && mood != SLEEPY)) return;
    if ((nextThought -= dt) <= 0) { think(muse()); if (mood == SLEEPY) nextThought = rnd(30, 90); else if (company) nextThought = rnd(90, 200); return; }
    if (mood == SLEEPY || company || idle > 170) return;
    if ((nextWhim -= dt) <= 0) { nextWhim = rnd(70, 200); float r = rnd(0, 1); perform(r < .4f ? WINK : r < .62f ? SNEEZE : r < .82f ? SHIVER : LAUGH); return; }
    if (idle < 120) for (int a = PENGUIN; a < ACTS; a++) if (rnd(0, 1) < dt / (RARE_HOURS[a] * 3600)) { perform(a); return; }
  }
  void poke() { hush(); idle = 0; if (mood == SLEEPY) { setMood(SURPRISED, 2); return; } static const Mood next[] = { HAPPY, CURIOUS, SURPRISED, GRUMPY }; static int n = 0; setMood(next[n++ & 3], 6); }
  // What he does about a bump on the desk. `turnTo = turn` stops his body, so his own servo doesn't drown out the next one.
  void hearKnock() { hush(); idle = 0; listening = true; setMood(CURIOUS, 3); tx = 0; ty = -.8f; turnTo = turn; nextLook = 3; }
  void answer(int n) { hush(); idle = 0; love = fminf(1, love + .4f); if (n == 7) nextWhim = 99; seven = n == 7; listening = false; answers = n > 9 ? 9 : n; answerT = -.35f; setMood(HAPPY, 2 + answers * .5f); ty = 0; turnTo = turn; nextLook = 3 + answers * .5f; }
  void feelTap() { idle = 0; bother += 1; love = fminf(1, love + .1f);
    if (act == SULK) { actT = fminf(actT, 2); return; }        // don't push it
    if (bother > 4.2f) { bother = 0; perform(SULK); return; } if (bother > 2.4f) { perform(DIZZY); return; }
    hush(); setMood(SURPRISED, 1.1f, HAPPY, 4); tx = 0; ty = 0; turnTo = turn; nextLook = 4; }
  void hearCup() { hush(); cups = 1; bool woken = mood == SLEEPY; idle = 0; static float side = 1; side = -side; setMood(woken ? SURPRISED : CURIOUS, 2.5f); look(side * .7f, .5f); nextLook = 2.5f; if (rnd(0, 1) < .6f) think(CUP, 2.7f); }
  void wonder() { hush(); idle = 0; setMood(mood == SLEEPY ? SURPRISED : CURIOUS, 2.5f); tx = 0; ty = -.3f; turnTo = turn; nextLook = 2.5f; if (rnd(0, 1) < .5f) think(HUH, .5f); }
  void keepCompany(bool on) { if (on) keys = 1; if (on && !company && mood != SLEEPY) { hush(); setMood(HAPPY, 2); look(0, .4f); think(KEYS, 2.5f); } company = on; }
  bool flash() const { return answers && answerT > 0 && answerT < .2f; }
  void update(float dt) {
    if (dt > .1f) dt = .1f; t += dt; idle += dt;
    if (moodLeft > 0 && (moodLeft -= dt) <= 0) { moodLeft = afterFor; mood = after; after = CALM; afterFor = 0; }
    if (seven && !answers && !listening) { seven = false; perform(PENGUIN); }   // seven knocks: he knows somebody
    live(dt);
    if (answers) { float was = answerT; answerT += dt; if (was <= 0 && answerT > 0) { blink = 1; nextBlink = 3; } if (answerT > .5f) { answerT = -.0001f; answers--; } }
    if (company && mood == CALM) idle = fminf(idle, 60);           // no dozing off while someone is at work
    if (mood == CALM && idle > 180 && !act) setMood(SLEEPY, 0);          // nods off after three quiet minutes
    if (mood == SLEEPY) { tx = 0; ty = .3f; turnTo = 0; }
    else if ((nextLook -= dt) <= 0) {
      float r = rnd(0, 1);
      if (company) { look(rnd(-.35f, .35f), rnd(.1f, .5f)); turnTo = 0; nextLook = rnd(5, 9); }   // settled in: only his eyes wander
      else if (r < .35f) look(0, 0); else look(rnd(-1, 1), rnd(-.5f, .5f));
      if (r > .8f && mood == CALM) setMood(r > .9f ? HAPPY : CURIOUS, 4);
    }
    // The eyes jump first, then the body follows, and the eyes come back to the middle as it catches up.
    float want = clampf(tx - turn / 40 * .75f, -1, 1), up = ty, k = 1 - expf(-dt * 12); bool pondering = thought >= 0 && thoughtT > 0;
    if (act) aim(want, up); else if (pondering && mood != SLEEPY) { want = thoughtT < 4.6f ? .75f : 0; up = thoughtT < 4.6f ? -.9f : 0; }
    gx += (want - gx) * k; gy += (up - gy) * k; lean += ((pondering ? 1 : 0) - lean) * (1 - expf(-dt * 9));
    float lead = fabsf(turnTo - turn), step = clampf(lead * 3, 4, 55) * dt;
    turn = lead <= step ? turnTo : turn + (turnTo > turn ? step : -step);
    if ((nextBlink -= dt) <= 0) { blink = 1; nextBlink = rnd(2, 5.5f); }
    blink = fmaxf(0, blink - dt * 5.5f);
    Pose q = POSES[mood]; if (act) strike(q); float e = 1 - expf(-dt * 7); float *a = &p.open; const float* b = &q.open;
    for (unsigned i = 0; i < sizeof(Pose) / sizeof(float); i++) a[i] += (b[i] - a[i]) * e;
  }
  static RGB mixed(RGB a, RGB b, float k) { return { a.r + (b.r - a.r) * k, a.g + (b.g - a.g) * k, a.b + (b.b - a.b) * k }; }
  float show(float in = 1, float out = 1) const { return clampf(fminf(actT / in, (ACT_SECS[act] - actT) / out), 0, 1); }   // fades a sight in and out
  float walk() const { return actT < 3.5f ? -20 + actT * 24 : actT < 6.2f ? 64 : 64 + (actT - 6.2f) * 24; }                  // where the penguin is
  float meteor() const { return clampf((actT - 2.2f) / 1.1f, 0, 1); }
  void aim(float& x, float& y) const {              // where his eyes go during an act
    switch (act) { case PENGUIN: x = clampf((walk() - 64) / 50, -1, 1); y = .9f; break; case SNOW: x = sinf(actT * .9f) * .6f; y = actT < 7 ? -.8f : .7f; break; case LIGHTS: x = sinf(actT * .6f) * .8f; y = -.9f; break;
      case STAR: x = actT < 2.2f ? .3f : .9f - meteor() * 1.8f; y = -.9f + meteor() * .3f; break; case PEEK: x = actT < 1.8f ? 0 : actT < 5.6f ? .95f : 0; y = actT < 1.8f ? 0 : .5f; break;
      case SULK: x = -.95f; y = .35f; break; case YAWN: x = 0; y = -.2f; break; default: x = 0; y = 0; }
  }
  void strike(Pose& q) const {                      // his face during an act
    switch (act) {
      case SNEEZE: if (actT < 1.1f) { q = POSES[SURPRISED]; q.open = .75f - actT * .45f; q.mouthOpen = .3f + actT * .5f; q.browY = -9; q.belly = POSES[CALM].belly; } else if (actT < 1.5f) { q.mouthOpen = 1.1f; q.browY = 5; q.browTilt = .3f; q.smile = 0; } else { q.browTilt = -.2f; q.smile = .3f; q.cheek = 1; } break;
      case YAWN: { float m = sinf(clampf(actT / 2.6f, 0, 1) * 3.14f); q.mouthOpen = 1.7f * m; q.open = 1 - .92f * clampf(actT, 0, 1); q.browY = -7 * m; q.browTilt = -.14f; q.smile = .1f; q.belly = mixed(POSES[CALM].belly, POSES[SLEEPY].belly, clampf(actT / 3, 0, 1)); } break;
      case WINK: q.smile = 1; q.cheek = 1; q.browTilt = -.1f; break;
      case DIZZY: q.open = 1.1f; q.browTilt = -.2f; q.browY = -4; q.smile = 0; q.belly = { 200, 200, 40 }; break;
      case SHIVER: q.open = .8f; q.browTilt = -.24f; q.browY = -2; q.smile = 0; q.belly = { 150, 210, 255 }; break;
      case LAUGH: q = POSES[HAPPY]; q.mouthOpen = 1; q.browY = -7; break;
      case SULK: q = POSES[GRUMPY]; q.open = .5f; q.smile = -.9f; q.cheek = .9f; q.belly = { 90, 20, 40 }; break;
      case PENGUIN: q = POSES[actT < 1.2f ? CURIOUS : HAPPY]; q.mouthOpen *= .6f; break;
      case SNOW: q = POSES[actT < 1.5f ? SURPRISED : HAPPY]; q.belly = { 190, 225, 255 }; break;
      case STAR: q = POSES[actT < 2.1f ? CALM : SURPRISED]; q.belly = actT < 2.2f ? RGB{ 15, 25, 90 } : RGB{ 255, 220, 130 }; break;
      case LIGHTS: q = POSES[HAPPY]; q.open = 1.12f; q.pupil = 1.2f; q.mouthOpen = 0; q.belly = mixed({ 20, 255, 120 }, { 170, 60, 255 }, .5f + .5f * sinf(actT * 1.4f)); break;
      case PEEK: q = POSES[actT < 1.8f ? CALM : actT < 3 ? CURIOUS : actT < 5.6f ? HAPPY : CURIOUS]; break;
    }
  }
  RGB belly() const { if (act == SNEEZE && actT > 1.1f && actT < 1.3f) return { 255, 255, 255 }; if (answers) { return flash() ? RGB{ 255, 170, 90 } : RGB{ 0, 0, 0 }; } float s = mood == SLEEPY ? .35f + .25f * sinf(t * 1.3f) : .75f + .25f * sinf(t * 2.2f); return { p.belly.r * s, p.belly.g * s, p.belly.b * s }; }
  void sights() const {                             // whatever passes in front of his face
    OX = OY = 0;
    if (act == SNEEZE && actT > 1.1f && actT < 2) { float q = (actT - 1.1f) / .9f; for (int i = 0; i < 14; i++) { float a = .3f + i * .195f, d = 14 + q * (45 + i * 13 % 23); float r = 3.4f * (1 - q * .6f); ellipse(64 + cosf(a) * d, 90 + sinf(a) * d * .8f, r + 1, r + 1, FURSH, 1 - q); ellipse(64 + cosf(a) * d, 90 + sinf(a) * d * .8f, r, r, WHITE, 1 - q); } }
    if (act == STAR) { float m = meteor(); if (m > 0 && m < 1) { float x = 136 - m * 185, y = 5 + m * 34; line(x + 46, y - 9, x, y, .3f, 3, { 255, 226, 150 }, .85f); line(x + 20, y - 4, x, y, .3f, 2, { 255, 255, 255 }); ellipse(x, y, 4, 4, { 255, 255, 255 }); } }
    if (act == PENGUIN) { bool stop = actT > 3.5f && actT < 6.2f; penguin(walk(), 109, actT, !stop, stop && actT > 4 && actT < 5.8f ? .6f + .4f * sinf(actT * 14) : 0); }
    if (act == PEEK) { float u = clampf((actT - 1) / .8f, 0, 1) * (1 - clampf((actT - 6) / .25f, 0, 1)); if (u > 0) cousin(106, 142 - 42 * u, actT < 3 ? 0 : -1, actT > 4 && actT < 4.2f ? 1 : 0); }
    if (act == SNOW) { float k = show(1.5f, 1.2f); for (int i = 0; i < 44; i++) { float v = 26 + i * 17 % 31, r = 1.3f + i * 7 % 5 * .45f, y = fmodf(i * 57.97f + actT * v, 140) - 6, x = fmodf(i * 92.7f + actT * 9 + sinf(actT * 2 + i) * 5 + 150, 150) - 10; if (i > k * 44) break; ellipse(x, y, r + .9f, r + .9f, { 90, 150, 205 }, .75f); ellipse(x, y, r, r, WHITE); }
      float h = clampf(actT / 8, 0, 1) * clampf((ACT_SECS[SNOW] - actT) / 1.2f, 0, 1) * 15; if (h > .5f) for (int i = 0; i < 7; i++) { float x = i * 21.3f, r = 13 + i * 5 % 4; ellipse(x, 135 - h, r + 1.2f, r * .8f + 1.2f, FURSH); } if (h > .5f) for (int i = 0; i < 7; i++) { float x = i * 21.3f, r = 13 + i * 5 % 4; ellipse(x, 135 - h, r, r * .8f, WHITE); } }
  }
  void draw(uint16_t* out) {
    fb = out; float breathe = sinf(t * 1.6f) * 1.2f;
    static uint16_t back[16384]; static bool ready = false;       // fur and skin never change, so they are drawn once and copied
    if (ready) memcpy(fb, back, sizeof back); else {
    for (int i = 0; i < 16384; i++) fb[i] = (uint16_t)(244 >> 3) << 11 | (248 >> 2) << 5 | 252 >> 3;   // white, so the screen's edge joins the printed fur
    ellipse(64, 66, 66, 65, SKIN2); ellipse(64, 65, 62, 60, SKIN);
    for (int pass = 0; pass < 2; pass++) for (int i = 0; i < 22; i++) {   // soft locks around the edge, each with a pale blue shadow
      float a = i * 6.2832f / 22 + .14f, len = 15 + (i * 7 % 5) * 1.5f, ox = 64 + cosf(a) * 73, oy = 66 + sinf(a) * 72;
      float bend = 5 * (cosf(a) > 0 ? 1 : -1) * (.3f + fabsf(cosf(a)));
      float mx = ox - cosf(a) * len * .6f, my = oy - sinf(a) * len * .6f + 2, ex = ox - cosf(a) * len - bend * .3f, ey = oy - sinf(a) * len + 6;
      float g = pass ? 0 : 1.6f; RGB c = pass ? FUR : FURSH;
      line(ox, oy, mx, my + g, 11 + g, 6 + g, c); line(mx, my + g, ex, ey + g, 6 + g, 1.2f + g * .5f, c);
    }
    memcpy(back, fb, sizeof back); ready = true; }
    if (act == LIGHTS || act == STAR) { float k = show(); night(k); if (act == LIGHTS) aurora(k, actT); stars(k * (act == LIGHTS ? .5f : 1), actT);
 }
    OX = -8 * lean; OY = 11 * lean; bool wobbly = act == SHIVER || act == DIZZY;
    if (act == SHIVER) OX += sinf(actT * 58) * 1.6f; if (act == DIZZY) { OX += sinf(actT * 4) * 3; OY += cosf(actT * 4) * 1.5f; } if (act == LAUGH) OY -= fabsf(sinf(actT * 10)) * 3.5f; if (act == SNEEZE && actT < 1.6f) OY += actT < 1.1f ? -3 * actT : 7 * (1.6f - actT) * 2;
    int eyes = act == LAUGH ? 2 : act == SNEEZE && actT > 1.05f && actT < 1.6f ? 1 : act == DIZZY ? 3 : 0;
    float shut = blink > 0 ? 1 - fabsf(blink * 2 - 1) : 0, open0 = p.open * (1 - shut);
    ellipse(27 + 7 * lean, 88, 9, 6, BLUSH, p.cheek * .6f); ellipse(101, 88, 9, 6, BLUSH, p.cheek * .6f);
    for (int s = -1; s <= 1; s += 2) {
      float cx = 64 + s * 22 + gx * 3, cy = 62 + gy * 2 + breathe * .4f, R = 15 * fmaxf(1, p.open), open = act == WINK && s > 0 && actT > .15f && actT < .85f ? 0 : open0;
      if (eyes == 1) { line(cx + s * 9, cy - 7, cx - s * 7, cy + 1, 2, 2, INK); line(cx - s * 7, cy + 1, cx + s * 9, cy + 8, 2, 2, INK); }          // squeezed shut
      else if (eyes == 2) for (int i = -5; i < 5; i++) line(cx + i * 2.3f, cy - 4 + i * i * .3f, cx + (i + 1) * 2.3f, cy - 4 + (i + 1) * (i + 1) * .3f, 2, 2, INK);   // laughing
      else if (eyes == 3) { ellipse(cx, cy, R + 1.5f, R * 1.08f + 1.5f, INK, .85f); ellipse(cx, cy, R, R * 1.08f, WHITE); float ax = cx, ay = cy; for (int i = 1; i < 26; i++) { float a = i * .55f - actT * 7 * s, q = i * .5f, bx = cx + cosf(a) * q, by = cy + sinf(a) * q; line(ax, ay, bx, by, 1.2f, 1.2f, INK); ax = bx; ay = by; } }
      else if (open < .16f) {                                          // closed: one soft curved lash line
        for (int i = -5; i < 5; i++) line(cx + i * 2.4f, cy + 5 - i * i * .16f, cx + (i + 1) * 2.4f, cy + 5 - (i + 1) * (i + 1) * .16f, 1.7f, 1.7f, INK);
      } else {
        float top = cy - R * 1.08f * fminf(1, open), bot = cy + R * 1.08f * fminf(1, open * 1.25f);
        ellipse(cx, cy, R + 1.5f, R * 1.08f + 1.5f, INK, .85f, top - 1.5f, bot + 1.5f);
        ellipse(cx, cy, R, R * 1.08f, WHITE, 1, top, bot);
        float ix = cx + gx * 6.5f, iy = cy + gy * 5, r = 9 * p.pupil;
        ellipse(ix, iy, r, r, INK, 1, top, bot); ellipse(ix, iy + r * .25f, r * .62f, r * .55f, { 48, 96, 168 }, .8f, top, bot);
        ellipse(ix - r * .35f, iy - r * .4f, r * .32f, r * .32f, WHITE, 1, top, bot); ellipse(ix + r * .35f, iy + r * .35f, r * .15f, r * .15f, WHITE, .8f, top, bot);
      }
      float by = 40 + p.browY + breathe * .5f + gy * 2 - (s > 0 ? p.browSkew : 0) + shut * 1.5f, dy = p.browTilt * 13;   // furry brows
      float x0 = cx - s * 13, y0 = by + dy, x1 = cx + s * 14, y1 = by - dy + 2;
      line(x0, y0 + 1.5f, x1, y1 + 1.5f, 5.8f, 3.8f, NOSE, .45f); line(x0, y0, x1, y1, 5, 3, FUR);
      for (int i = 0; i < 6; i++) { float f = i / 5.f, hx = x0 + (x1 - x0) * f, hy = y0 + (y1 - y0) * f; line(hx, hy, hx + s * 4, hy - 4.5f + f * 1.5f, 2.4f, .8f, FUR); }
    }
    float nx = 64 + gx * 5, ny = 80 + gy * 3 + breathe * .5f;
    ellipse(nx, ny + 1.5f, 9.5f, 6.5f, SKIN2); ellipse(nx, ny, 8.5f, 5.8f, NOSE); ellipse(nx - 2.5f, ny - 2, 2.8f, 1.5f, WHITE, .7f);
    float mx = 64 + gx * 3.5f, my = 96 + breathe * .5f, w = 13 - fminf(1, p.mouthOpen) * 3 + fmaxf(0, p.mouthOpen - 1) * 6; my += fmaxf(0, p.mouthOpen - 1) * 7;
    RGB lips = act == STAR || act == LIGHTS ? mixed(INK, { 170, 205, 245 }, show()) : INK;
    if (p.mouthOpen > .08f) { if (act == STAR) ellipse(mx, my + 2, w * .75f + 1.3f, p.mouthOpen * 10 + 1.3f, lips); ellipse(mx, my + 2, w * .75f, p.mouthOpen * 10, INK); ellipse(mx, my + 3 + p.mouthOpen * 5, w * .45f, p.mouthOpen * 4, BLUSH); }
    if (wobbly) for (int i = -6; i < 6; i++) line(mx + i * 2, my + (i & 1 ? 2 : -2), mx + (i + 1) * 2, my + (i & 1 ? -2 : 2), 1.3f, 1.3f, INK);
    else if (p.mouthOpen < .5f || p.smile > .6f) for (int i = -6; i < 6; i++) { float a = i / 6.f, b = (i + 1) / 6.f, d = p.smile * 5; line(mx + a * w, my + d * (.5f - a * a), mx + b * w, my + d * (.5f - b * b), 1.5f, 1.5f, lips); }
    sights(); OX = OY = 0; bubble(thought, bubbleSize(), t, mood == SLEEPY);
    if (mood == SLEEPY && thought < 0) for (int i = 0; i < 2; i++) { float f = fmodf(t * .35f + i * .5f, 1), s = 3 + f * 3, x = 92 + f * 12, y = 40 - f * 22, a = sinf(f * 3.14f); line(x - s, y - s, x + s, y - s, 1, 1, INK, a); line(x + s, y - s, x - s, y + s, 1, 1, INK, a); line(x - s, y + s, x + s, y + s, 1, 1, INK, a); }
  }
};
}
