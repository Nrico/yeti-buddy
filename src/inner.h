// Pictures from the yeti's inner life: what he thinks of, dreams of and, once in a long while, sees.
// Included by face.h, inside namespace yeti, after the ellipse and line it draws with.
enum Icon { FLAKE, FISH, MOUNTAIN, MOON, HEART, HUH, CUP, KEYS, COOKIE, SUN, NOTE, SHEEP, ICONS };
static const char* const ICON_NAMES[ICONS] = { "snowflake", "fish", "mountain", "moon", "heart", "question", "cup", "keys", "cookie", "sun", "music", "sheep" };
enum Act { NOTHING, SNEEZE, YAWN, WINK, DIZZY, SHIVER, LAUGH, SULK, PENGUIN, SNOW, STAR, LIGHTS, PEEK, ACTS };
static const char* const ACT_NAMES[ACTS] = { "nothing", "sneeze", "yawn", "wink", "dizzy", "shiver", "laugh", "sulk", "penguin", "snow", "star", "lights", "peek" };
static const float ACT_SECS[ACTS] = { 0, 2.8f, 3.2f, 1.1f, 3.5f, 2.6f, 2.6f, 9, 10, 11, 6.5f, 12, 8 };
// Rare sights come by chance, on average once in this many hours awake with somebody around.
static const float RARE_HOURS[ACTS] = { 0, 0, 0, 0, 0, 0, 0, 0, 3, 5, 10, 20, 60 };

// A filled shape with straight sides, corners listed clockwise on the screen.
static void shape(const float (*v)[2], int n, float x, float y, float s, RGB c, float a = 1) {
  float X[8], Y[8], x0 = 999, x1 = -999, y0 = 999, y1 = -999, nx[8], ny[8];
  for (int i = 0; i < n; i++) { X[i] = x + v[i][0] * s + OX; Y[i] = y + v[i][1] * s + OY; x0 = fminf(x0, X[i]); x1 = fmaxf(x1, X[i]); y0 = fminf(y0, Y[i]); y1 = fmaxf(y1, Y[i]); }
  for (int i = 0; i < n; i++) { int j = (i + 1) % n; float dx = X[j] - X[i], dy = Y[j] - Y[i], l = 1 / (sqrtf(dx * dx + dy * dy) + 1e-6f); nx[i] = -dy * l; ny[i] = dx * l; }
  for (int py = fmaxf(0, y0 - 1); py <= fminf(127, y1 + 1); py++) for (int qx = fmaxf(0, x0 - 1); qx <= fminf(127, x1 + 1); qx++) {
    float d = 9; for (int i = 0; i < n && d > -.5f; i++) d = fminf(d, (qx - X[i]) * nx[i] + (py - Y[i]) * ny[i]);
    px(qx, py, c, a * clampf(d + .5f, 0, 1));
  }
}
static void icon(int k, float x, float y, float s, float t, RGB bg) {   // about 30 pixels across at s = 1
  static const RGB ICE{70,150,235}, GOLD{255,190,40}, INK2{22,38,66};
  auto E = [&](float dx, float dy, float rx, float ry, RGB c) { ellipse(x + dx * s, y + dy * s, rx * s, ry * s, c); };
  auto L = [&](float ax, float ay, float bx, float by, float w, RGB c) { line(x + ax * s, y + ay * s, x + bx * s, y + by * s, w * s, w * s, c); };
  if (s < .08f) return;
  switch (k) {
    case FLAKE: for (int i = 0; i < 6; i++) { float a = i * 1.0472f + t * .35f, c = cosf(a), q = sinf(a); L(0, 0, c * 14, q * 14, 1.3f, ICE); for (int j = -1; j <= 1; j += 2) { float b = a + j * .7f; L(c * 8, q * 8, c * 8 + cosf(b) * 5, q * 8 + sinf(b) * 5, 1.1f, ICE); } } break;
    case FISH: { float w = sinf(t * 7) * 2.5f; const float tail[3][2] = { { 6, 0 }, { 15, -7 + w }, { 14, 7 + w } }; shape(tail, 3, x, y, s, { 235, 110, 40 }); E(-2, 0, 12, 7.5f, { 255, 140, 60 }); E(-1, 2.5f, 8, 4, { 255, 190, 120 }); E(-8, -2, 2, 2, INK2); L(-3, -4, -2, 3, .9f, { 235, 110, 40 }); E(-16 - fmodf(t * 2, 3), -7 - fmodf(t * 5, 7), 1.6f, 1.6f, ICE); } break;
    case MOUNTAIN: { const float b[3][2] = { { 6, -7 }, { 17, 12 }, { -4, 12 } }, m[3][2] = { { -4, -14 }, { 11, 12 }, { -17, 12 } }, c[5][2] = { { -4, -14 }, { .6f, -6 }, { -2.5f, -3 }, { -5.5f, -5.5f }, { -8.4f, -6 } }; shape(b, 3, x, y, s, { 130, 155, 200 }); shape(m, 3, x, y, s, { 72, 98, 158 }); shape(c, 5, x, y, s, { 205, 226, 250 }); } break;
    case MOON: E(-1, 0, 12, 12, GOLD); E(5, -3, 10.5f, 10.5f, bg); for (int i = 0; i < 2; i++) { float r = 1.6f + .8f * sinf(t * 4 + i * 2); E(7 + i * 5, -6 + i * 9, r, r, GOLD); } break;
    case HEART: { float b = s * (1 + .1f * fmaxf(0, sinf(t * 6))); RGB c{ 240, 70, 100 }; ellipse(x - 5.6f * b, y - 4 * b, 7 * b, 7 * b, c); ellipse(x + 5.6f * b, y - 4 * b, 7 * b, 7 * b, c); const float v[4][2] = { { 0, -6 }, { 11.4f, .1f }, { 0, 13 }, { -11.4f, .1f } }; shape(v, 4, x, y, b, c); ellipse(x - 7 * b, y - 6 * b, 2.2f * b, 1.6f * b, { 255, 190, 205 }); } break;
    case HUH: { float w = sinf(t * 3) * 1.5f, ox = -6, oy = -7; for (int i = 1; i <= 9; i++) { float a = 3.3f + i * .47f, nx = cosf(a) * 6.5f, ny = -7 + sinf(a) * 6.5f; if (i == 1) { ox = cosf(3.3f) * 6.5f; oy = -7 + sinf(3.3f) * 6.5f; } L(ox + w, oy, nx + w, ny, 2, INK2); ox = nx; oy = ny; } L(ox + w, oy, 0, 5, 2, INK2); E(0, 11.5f, 2.6f, 2.6f, INK2); } break;
    case CUP: { E(9, 4, 6, 5.5f, { 210, 80, 70 }); E(9, 4, 3, 2.7f, bg); const float v[4][2] = { { -11, -4 }, { 9, -4 }, { 7, 13 }, { -9, 13 } }; shape(v, 4, x, y, s, { 210, 80, 70 }); E(-1, -4, 10, 2.6f, { 110, 60, 40 }); for (int i = 0; i < 2; i++) for (int j = 0; j < 4; j++) { auto q = [&](int h) { return -5.f + i * 8 + sinf(h * 1.1f + t * 4 + i) * 1.8f; }; L(q(j), -8 - j * 2.4f, q(j + 1), -10.4f - j * 2.4f, .9f, { 150, 165, 195 }); } } break;
    case KEYS: for (int i = 0; i < 3; i++) { float d = fmodf(t * 3, 3) >= i && fmodf(t * 3, 3) < i + 1 ? 2.5f : 0, X = i == 2 ? 0 : -8.f + i * 16, Y = i == 2 ? 7 : -7; const float b[4][2] = { { -7, -7 }, { 7, -7 }, { 7, 7 }, { -7, 7 } }, u[4][2] = { { -5, -5.5f }, { 5, -5.5f }, { 5, 2.5f }, { -5, 2.5f } }; shape(b, 4, x + X * s, y + Y * s, s, { 60, 78, 120 }); shape(u, 4, x + X * s, y + (Y + d) * s, s, { 190, 205, 235 }); } break;
    case COOKIE: { E(0, 0, 12.5f, 12.5f, { 200, 140, 75 }); E(0, -.6f, 11, 11, { 225, 168, 98 }); const float c[6][2] = { { -5, -5 }, { 1, 1 }, { -6, 4 }, { 2, 8 }, { 3, -8 }, { -1, -3 } }; for (auto& q : c) E(q[0], q[1], 1.9f, 1.7f, { 90, 50, 35 }); E(12, -5, 4.5f, 4.5f, bg); E(11, 1, 3.5f, 3.5f, bg); } break;
    case SUN: for (int i = 0; i < 8; i++) { float a = i * .7854f + t * .5f; L(cosf(a) * 10.5f, sinf(a) * 10.5f, cosf(a) * 14.5f, sinf(a) * 14.5f, 1.5f, { 255, 160, 30 }); } E(0, 0, 8, 8, GOLD); E(-2.6f, -1, 1.1f, 1.4f, INK2); E(2.6f, -1, 1.1f, 1.4f, INK2); L(-2.6f, 2.6f, 0, 3.8f, .8f, INK2); L(0, 3.8f, 2.6f, 2.6f, .8f, INK2); break;
    case NOTE: { float b = sinf(t * 5) * 1.5f; RGB c{ 130, 70, 200 }; E(-7, 9 + b, 4.5f, 3.5f, c); E(7, 6 + b, 4.5f, 3.5f, c); L(-3.6f, 9 + b, -3.6f, -9 + b, 1.1f, c); L(10.4f, 6 + b, 10.4f, -12 + b, 1.1f, c); L(-3.6f, -9 + b, 10.4f, -12 + b, 2.1f, c); } break;
    case SHEEP: { float h = fabsf(sinf(t * 2.6f)) * 6; RGB W{ 255, 255, 255 }, G{ 95, 110, 150 }; auto P = [&](float o, RGB c) { E(-6, -h, 6 + o, 6 + o, c); E(1, -3 - h, 7 + o, 7 + o, c); E(7, 0 - h, 6 + o, 6 + o, c); E(1, 3 - h, 8 + o, 6 + o, c); }; for (int i = 0; i < 4; i++) L(-5 + i * 4, 6 - h, -5 + i * 4 + (h > 1 ? (i < 2 ? -2 : 2) : 0), 13 - h, 1.3f, INK2); P(1.3f, G); P(0, W); E(-11, -2 - h, 4.5f, 5.5f, INK2); E(-12, -3 - h, 1.1f, 1.1f, W); L(-8, -6 - h, -5, -7 - h, 1.5f, INK2); } break;
  }
}
static void bubble(int k, float z, float t, bool dream) {      // z grows from 0 to 1
  if (z <= 0) return; float x = 97, y = 26; RGB bg = dream ? RGB{ 206, 216, 246 } : RGB{ 255, 255, 255 }, rim{ 40, 72, 120 };
  float a = clampf(z * 3, 0, 1), b = clampf(z * 3 - .7f, 0, 1), c = clampf((z - .4f) * 1.8f, 0, 1.15f);
  ellipse(57, 48, 2.8f * a + 1.3f, 2.8f * a + 1.3f, rim, a); ellipse(57, 48, 2.8f * a, 2.8f * a, bg, a); ellipse(65, 41, 4.2f * b + 1.3f, 4.2f * b + 1.3f, rim, b); ellipse(65, 41, 4.2f * b, 4.2f * b, bg, b);
  static const float puff[6][4] = { { -16, 4, 13, 13 }, { -10, -9, 13, 12 }, { 5, -11, 15, 12 }, { 17, -2, 12, 13 }, { 9, 10, 15, 12 }, { -6, 12, 13, 10 } };
  for (int o = 1; o >= 0; o--) { if (dream) for (auto& p : puff) ellipse(x + p[0] * c, y + p[1] * c, p[2] * c + o * 1.6f, p[3] * c + o * 1.6f, o ? rim : bg, c); ellipse(x, y, 28 * c + o * 1.6f, 23 * c + o * 1.6f, o ? rim : bg, c); }
  if (dream) ellipse(x, y, 24 * c, 18 * c, bg); icon(k, x, y, c * 1.12f, t, bg);
}
// ---------------- rare sights ----------------
static void night(float k) { for (int i = 0; i < 16384; i++) { uint16_t p = fb[i]; float g = 1 - k * .82f, h = 1 - k * .62f; fb[i] = (uint16_t)((p >> 11) * g) << 11 | (uint16_t)((p >> 5 & 63) * g) << 5 | (uint16_t)((p & 31) * h); } }
static void stars(float k, float t) { for (int i = 0; i < 26; i++) { float x = i * 53 % 127, y = i * 37 % 71, r = .7f + .5f * sinf(t * 3 + i * 1.7f); ellipse(x, y, r + .4f, r + .4f, { 255, 250, 225 }, k * .9f); } }
static void aurora(float k, float t) {
  for (int x = 0; x < 128; x++) {
    float base = 44 + 11 * sinf(x * .045f + t * .7f) + 6 * sinf(x * .11f - t * 1.1f), ray = .65f + .35f * sinf(x * .33f + t * 1.7f) * sinf(x * .09f - t), hue = .5f + .5f * sinf(x * .03f + t * .5f);
    for (int y = 0; y < (int)base + 6 && y < 128; y++) { float d = base - y, v = d < 0 ? 1 + d / 6 : expf(-d * .042f); float m = clampf(d / 46, 0, 1); px(x, y, { 60 + 150 * m * hue, 240 - 150 * m, 150 + 90 * m }, k * v * ray * .85f); }
  }
}
static void penguin(float x, float y, float t, bool walking, float wave) {
  static const RGB K{ 30, 40, 62 }, W{ 250, 252, 255 }, O{ 255, 150, 40 }; float r = walking ? sinf(t * 9) * 2.2f : 0, h = walking ? fabsf(cosf(t * 9)) * 1.5f : 0;
  ellipse(x - 5, y + 16 - fmaxf(0, r), 4.5f, 2.2f, O); ellipse(x + 5, y + 16 - fmaxf(0, -r), 4.5f, 2.2f, O); y -= h;
  line(x - 9 + r * .3f, y - 2, x - 13, y + 7, 2.6f, 1.6f, K); line(x + 9 + r * .3f, y - 2, x + 13 + wave * 4, y + 7 - wave * 17, 2.6f, 1.6f, K);
  ellipse(x, y + 3, 11, 13, K); ellipse(x + r * .5f, y - 11, 8.5f, 8, K); ellipse(x, y + 5, 7.5f, 9.5f, W); ellipse(x - 3 + r * .5f, y - 10, 3.6f, 4, W); ellipse(x + 3 + r * .5f, y - 10, 3.6f, 4, W);
  ellipse(x - 2.6f + r * .5f, y - 11, 1.3f, 1.6f, K); ellipse(x + 2.6f + r * .5f, y - 11, 1.3f, 1.6f, K); ellipse(x + r * .5f, y - 7, 2.8f, 1.7f, O);
}
static void cousin(float x, float y, float look, float shut) {  // a very small yeti
  static const RGB W{ 244, 248, 252 }, S{ 150, 180, 214 }, B{ 118, 190, 226 }, K{ 22, 38, 66 };
  for (int o = 1; o >= 0; o--) { RGB c = o ? S : W; float g = o * 1.4f; for (int i = -1; i <= 1; i += 2) line(x + i * 10, y - 12, x + i * 14, y - 22, 3.4f + g, .8f + g, o ? S : RGB{ 225, 214, 190 }); for (int i = 0; i < 11; i++) { float a = i * .5712f; ellipse(x + cosf(a) * 13, y + sinf(a) * 13, 5.5f + g, 5.5f + g, c); } ellipse(x, y + 20, 15 + g, 12 + g, c); }
  ellipse(x, y, 12.5f, 11.5f, B); for (int i = -1; i <= 1; i += 2) { if (shut > .5f) line(x + i * 5 - 3, y - 1, x + i * 5 + 3, y - 1, .9f, .9f, K); else { ellipse(x + i * 5, y - 1, 4.2f, 4.6f, { 255, 255, 255 }); ellipse(x + i * 5 + look * 1.6f, y - 1, 2.3f, 2.6f, K); } line(x + i * 2, y - 8, x + i * 8.5f, y - 8.5f, 1.6f, 1.1f, W); }
  ellipse(x, y + 4, 2, 1.5f, { 40, 72, 120 }); line(x - 2.5f, y + 7.5f, x + 2.5f, y + 7.5f, .8f, .8f, K);
}
