// What the yeti feels through the desk: finds bumps in the motion sensor's readings, tells them apart and learns new ones.
// No Arduino code, so host/replay.cpp can run a recording through exactly this file.
#pragma once
#include <stdint.h>
#include <math.h>
#include <string.h>
namespace bumps {
enum Kind { KNOCK, CUP, TAP, TYPE, KINDS, ODD = KINDS, NONE };
static const char* const NAMES[] = { "knock", "cup", "tap", "typing", "odd", "none" };
static const float RATE = 987;                                // readings a second, measured
static const int F = 10;                                      // numbers that describe one bump
// strength, fading after 20-50 and 80-150 ms, five pitch bands (15-45-90-180-330-494 Hz), width, rise. Natural logs.
static const float SPREAD[F] = { .35f, .30f, .40f, .40f, .50f, .40f, .50f, .60f, .45f, .35f };
struct Model { float mean[KINDS][F]; bool taught; };
// Before his first lesson he uses these, from a bare board on one wooden desk.
static const Model FIRST = { {
#include "bumps_first.inc"
}, false };
struct Bump { uint32_t at; float f[F]; float mg() const { return expf(f[0]); } };

static inline float distance(const float* a, const float* b) { float s = 0; for (int i = 0; i < F; i++) { float d = (a[i] - b[i]) / SPREAD[i]; s += d * d; } return sqrtf(s / F); }
static Kind classify(const Model& m, const Bump& b, float* far = nullptr) {
  int best = 0; float d = 1e9f; for (int k = 0; k < KINDS; k++) { float q = distance(b.f, m.mean[k]); if (q < d) { d = q; best = k; } }
  if (far) *far = d;
  return d > (m.taught ? best == TYPE ? 3.2f : 2.6f : 4.f) ? ODD : (Kind)best;
}

// Readings go in one at a time, finished bumps come out about a fifth of a second after they happen.
class Finder {
  static const int N = 1024, HALF = 20, BEFORE = 8, AFTER = 190;
  float raw[N][3], hp[N][3], mag[N]; double sum[3] = { 0, 0, 0 };
  uint32_t n = 0, last = 0, wait[8]; int waiting = 0;
  float at(uint32_t i) const { return mag[i & (N - 1)]; }
  float top(uint32_t a, uint32_t b) const { float t = 0; for (uint32_t i = a; i < b; i++) t = fmaxf(t, at(i)); return t; }
  float rms(uint32_t a, uint32_t b) const { float t = 0; for (uint32_t i = a; i < b; i++) t += at(i) * at(i); return sqrtf(t / (b - a)); }
  void describe(uint32_t i, Bump& o) const {
    static float cs[256]; static bool made = false; if (!made) { for (int k = 0; k < 256; k++) cs[k] = cosf(k * 6.2831853f / 256); made = true; }
    uint32_t s = i - BEFORE, pk = s; for (uint32_t k = s; k < s + 60; k++) if (at(k) > at(pk)) pk = k;
    float peak = at(pk); int wide = 0; for (uint32_t k = s; k < i + AFTER; k++) wide += at(k) > peak / 2;
    float band[5] = { 0, 0, 0, 0, 0 }, all = 1e-9f; static const float edge[6] = { 15, 45, 90, 180, 330, 494 };
    for (int b = 4; b < 128; b++) {                           // a plain Fourier sum over 128 readings, padded to 256
      float hz = b * RATE / 256, p = 0;
      for (int a = 0; a < 3; a++) { float re = 0, im = 0; for (int k = 0; k < 128; k++) { float w = hp[(s + k) & (N - 1)][a] * (k < 100 ? 1 : 1 - (k - 100) / 27.f); re += w * cs[(b * k) & 255]; im += w * cs[(b * k + 64) & 255]; } p += re * re + im * im; }
      all += p; for (int q = 0; q < 5; q++) if (hz >= edge[q] && hz < edge[q + 1]) band[q] += p;
    }
    o.at = i; o.f[0] = logf(peak); o.f[1] = logf(rms(pk + 20, pk + 50) / peak + 1e-4f); o.f[2] = logf(rms(pk + 80, pk + 130) / peak + 1e-4f);
    for (int q = 0; q < 5; q++) o.f[3 + q] = logf(band[q] / all + 1e-3f);
    o.f[8] = logf((float)wide); o.f[9] = logf(1.f + (pk - s));
  }
public:
  float noise = 4.5f, scale = 1; bool deaf = false; uint32_t ignored = 0;   // usual background in mg | sensitivity | his own servo is shaking him, so nothing counts | how often it would have
  float threshold() const { return fminf(200, fmaxf(20, noise * 7)) * scale; }
  uint32_t count() const { return n; }
  bool push(float x, float y, float z, Bump& out) {           // readings in thousandths of g
    const float v[3] = { x, y, z }; uint32_t w = n & (N - 1);
    for (int a = 0; a < 3; a++) { if (n > 2 * HALF) sum[a] -= raw[(n - 2 * HALF - 1) & (N - 1)][a]; raw[w][a] = v[a]; sum[a] += v[a]; }
    n++; if (n < 2 * HALF + 1) return false;
    uint32_t c = n - 1 - HALF; float q = 0;                   // the reading HALF steps back, less the average around it: gravity drops out
    for (int a = 0; a < 3; a++) { float h = raw[c & (N - 1)][a] - (float)(sum[a] / (2 * HALF + 1)); hp[c & (N - 1)][a] = h; q += h * h; }
    q = sqrtf(q); mag[c & (N - 1)] = q;
    if (!deaf) noise += (fminf(q, noise * 3) - noise) * (n < RATE * 4 ? .001f : .00005f); noise = fminf(40, fmaxf(1, noise));
    if (n < 700) return false;
    uint32_t i = c - 10;                                      // ten later readings are known, enough to see it jump
    if (at(i) > threshold() && i - last > (uint32_t)(.15f * RATE) && top(i, i + 10) > 2.5f * top(i - 60, i - 6) && waiting < 8) { last = i; if (deaf) ignored++; else wait[waiting++] = i; }
    if (waiting && c >= wait[0] + AFTER) { describe(wait[0], out); for (int k = 1; k < waiting; k++) wait[k - 1] = wait[k]; waiting--; return true; }
    return false;
  }
};

// Turns single bumps into things worth reacting to: "three knocks", "someone is typing".
struct Heard { Kind kind; int count; };
class Listener {
  uint32_t quietUntil = 0, knockAt = 0, typed[6] = { 0 }, lastType = 0, cupAt = 0; bool cup = false; int knocks = 0, light = 0, ti = 0; float knockMg = 0;
  static uint32_t ms(uint32_t readings) { return (uint32_t)(readings * (1000 / RATE)); }
public:
  bool typing = false;
  Heard hear(const Model& m, const Bump& b) {
    uint32_t t = ms(b.at); Kind k = classify(m, b);
    if (knocks && t - knockAt < 1000) {                       // inside a pattern any solid hit counts, but light quick ones mean it was typing
      if (k == KNOCK || (k != TYPE && b.mg() > knockMg * .5f)) { knocks++; knockAt = t; return { NONE, 0 }; }
      if (k == TYPE && ++light > 1) knocks = 0;
    }
    if ((int32_t)(quietUntil - t) > 0) return { NONE, 0 };
    if (k == TYPE) { cup = false; typed[ti] = t; ti = (ti + 1) % 6; lastType = t; if (typed[ti] && t - typed[ti] < 5000 && !typing) { typing = true; knocks = 0; return { TYPE, 1 }; } return { NONE, 0 }; }
    if (k == KNOCK) { if (!knocks && b.mg() > .4f * expf(m.mean[KNOCK][0])) { knocks = 1; light = 0; knockAt = t; knockMg = b.mg(); } return { NONE, 0 }; }
    if (k == TAP) { quietUntil = t + 600; return { TAP, 1 }; }
    if (typing || t - lastType < 1200 || (k == ODD && b.mg() < 60) || (k == CUP && b.mg() < .3f * expf(m.mean[CUP][0]))) return { NONE, 0 };
    quietUntil = t + 200; if (k == CUP) { cup = true; cupAt = t; return { NONE, 0 }; }
    return { k, 1 };
  }
  bool counting() const { return knocks > 0; }
  Heard tick(uint32_t readings) {                             // call often: a pattern ends after a second without a knock
    uint32_t t = ms(readings);
    if (typing && t - lastType > 8000) typing = false;
    if (cup && t - cupAt > 900) { cup = false; return { CUP, 1 }; }   // a hard first keystroke can pass for a cup, so wait to see if typing follows
    if (knocks && t - knockAt > 1250) { int c = knocks; knocks = 0; if (c < 10 && (!typing || c > 1)) return { KNOCK, c }; }
    return { NONE, 0 };
  }
};

// Lessons: five of each, and a little typing. The middle value of each number is kept, so one bad example does no harm.
class Teacher {
  static const int MAX = 16; Bump got[KINDS][MAX]; uint32_t last = 0;
public:
  int step = -1, have = 0; static int need(int k) { return k == TYPE ? 12 : 5; }
  bool on() const { return step >= 0; }
  void start() { step = 0; have = 0; last = 0; }
  void stop() { step = -1; }
  bool add(const Bump& b) {                                   // true when that was the last one of its kind
    if (step < 0 || b.at - last < .25f * RATE) return false;
    last = b.at; got[step][have++] = b; if (have < need(step)) return false;
    step++; have = 0; return true;
  }
  bool finished() const { return step == KINDS; }
  int learn(Model& m, int& total, int& a, int& b) {           // returns how many examples the new model gets right; a and b: the pair it mixes up most
    for (int k = 0; k < KINDS; k++) for (int f = 0; f < F; f++) { float v[MAX]; int n = need(k); for (int i = 0; i < n; i++) { float x = got[k][i].f[f]; int j = i; while (j && v[j - 1] > x) { v[j] = v[j - 1]; j--; } v[j] = x; } m.mean[k][f] = n & 1 ? v[n / 2] : (v[n / 2 - 1] + v[n / 2]) / 2; }
    m.taught = true; int right = 0, mix[KINDS][KINDS] = {}, worst = 0; total = 0; a = b = -1;
    for (int k = 0; k < KINDS; k++) for (int i = 0; i < need(k); i++) { Kind c = classify(m, got[k][i]); total++; if (c == k) right++; else if (c < KINDS && ++mix[k][c] > worst) { worst = mix[k][c]; a = k; b = c; } }
    step = -1; return right;
  }
};
}
