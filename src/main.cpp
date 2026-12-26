// Yeti Buddy - LOLIN S3 Mini Pro: his face on the screen, his glowing belly and the servo that turns him.
#include <Arduino.h>
#include <LovyanGFX.hpp>
#include <Preferences.h>
#include "face.h"
#include "bumps.h"
#include "sense.h"
#include "frame_rotation.h"

static const int PIN_BL = 33, PIN_DC = 36, PIN_CS = 35, PIN_RST = 34, PIN_MOSI = 38, PIN_SCLK = 40;
static const int PIN_RGB_PWR = 7, PIN_RGB = 8, PIN_SERVO = 13;
static const int PIN_BTN[3] = { 48, 47, 0 };                 // left to right, now that the board hangs upside down

// Screen kinds, as in Forest Friends: the usual one is recognized by its ID, any other gets test cards on the first start
// (or whenever button 48 is held while plugging in).
// Serial console (115200): panel 1 to 4 | panel choose | center | go | flip | turn -40 to 40 | mood 0 to 5
// | think cup | act penguin (names in src/inner.h) | learn | forget | jumpy 1 to 5 | feel (prints every bump) | hear knock 3, hear cup, hear tap, hear typing, hear odd
#include "screen_id.h"
struct PlainPanel : public lgfx::Panel_ST7789 {              // the ST7789's own voltage and gamma settings leave some of these screens black
  const uint8_t* getInitCommands(uint8_t n) const override {
    static constexpr uint8_t list[] = { 0x11, 0 + CMD_INIT_DELAY, 130, 0x13, 0, 0x29, 0 + CMD_INIT_DELAY, 20, 0xFF, 0xFF };   // wake, normal mode, display on
    return n == 0 ? list : nullptr;
  }
};
class LGFX : public lgfx::LGFX_Device {
  PlainPanel _p89; lgfx::Panel_GC9107 _p9107; lgfx::Bus_SPI _bus; lgfx::Light_PWM _light;
public:
  LGFX(int type, int offy) {
    { auto c = _bus.config(); c.spi_host = SPI2_HOST; c.spi_mode = 0; c.freq_write = 40000000; c.freq_read = 16000000; c.spi_3wire = false; c.use_lock = true;   // 40 MHz: some Mini Pro panels stay black at 80 MHz
      c.dma_channel = SPI_DMA_CH_AUTO; c.pin_sclk = PIN_SCLK; c.pin_mosi = PIN_MOSI; c.pin_miso = -1; c.pin_dc = PIN_DC; _bus.config(c); }
    lgfx::Panel_Device* p = type == 1 ? (lgfx::Panel_Device*)&_p9107 : (lgfx::Panel_Device*)&_p89;
    p->setBus(&_bus);
    { auto c = p->config(); c.pin_cs = PIN_CS; c.pin_rst = PIN_RST; c.pin_busy = -1; c.memory_width = 128; c.memory_height = type == 1 ? 160 : 128; c.panel_width = 128; c.panel_height = 128;
      c.offset_x = type == 1 ? 0 : 2; c.offset_y = type == 1 ? offy : 1; c.offset_rotation = 0; c.dummy_read_pixel = 8; c.dummy_read_bits = 1; c.readable = false; c.invert = true; c.rgb_order = false; c.dlen_16bit = false; c.bus_shared = false; p->config(c); }
    { auto c = _light.config(); c.pin_bl = PIN_BL; c.invert = false; c.freq = 12000; c.pwm_channel = 7; _light.config(c); p->setLight(&_light); }
    setPanel(p);
  }
  void place(int x, int y) { auto c = panel()->config(); c.offset_x = x; c.offset_y = y; ((lgfx::Panel_Device*)panel())->config(c); setRotation(0); }   // where the picture goes in the controller's memory
  void close() { _bus.release(); }
};
static LGFX* tftp = nullptr;
#define tft (*tftp)
static uint16_t fbs[2][128 * 128];         // double buffer: render into one while DMA sends the other
static int cur = 0;

// ---------------- first start: which screen is it? ----------------
static const struct { int type, x, y; const char* name; } PANELS[] = { { 0, 2, 1, "Standard" }, { 1, 2, 1, "GC9107 A" }, { 1, 0, 0, "GC9107 B" }, { 1, 0, 32, "GC9107 C" } };
static void openPanel(int i, uint16_t around) {               // `around` fills the memory that only another setting would show
  if (tftp) { tftp->close(); delete tftp; }
  tftp = new LGFX(PANELS[i].type, PANELS[i].y);
  tft.init(); tft.setBrightness(0);
  if (i == 2) tft.place(2, 1); else tft.place(0, 0);
  tft.fillScreen(around);
  tft.place(PANELS[i].x, PANELS[i].y);
}
static void savePanel(int i) { Preferences p; p.begin("screen", false); p.putInt("kind", i); p.end(); }
static bool anyButton() { for (int p : PIN_BTN) if (digitalRead(p) == LOW) return true; return false; }
static void drawCard(int i) {
  lgfx::LGFX_Sprite c; c.setColorDepth(16); c.setBuffer(fbs[0], 128, 128, 16);
  c.fillScreen(0xEF7D); c.setTextDatum(lgfx::middle_center); c.setTextColor(0x2145);
  c.setFont(&lgfx::fonts::FreeSansBold9pt7b); c.drawString("No red edge?", 64, 42); c.drawString("Press any", 64, 72); c.drawString("button", 64, 91);
  c.setFont(&lgfx::fonts::Font0); c.drawString(String("Screen ") + (i + 1) + " of 4", 64, 18); c.drawString(PANELS[i].name, 64, 113);
  rotateFrame(fbs[0], 2);                                     // he hangs upside down
  tft.pushImage(0, 0, 128, 128, (const lgfx::swap565_t*)fbs[0]); tft.setBrightness(200);
}
static int choosePanel() {
  Serial.println("display: not chosen yet, showing test cards");
  while (anyButton()) delay(10);
  for (int i = 0, last = 0;; last = i, i = (i + 1) % 4) {
    openPanel(i, 0xF800); drawCard(i); Serial.printf("display card %d: %s\n", i + 1, PANELS[i].name);
    for (uint32_t t0 = millis(); millis() - t0 < 5000; delay(10)) {
      if (!anyButton()) continue;
      int pick = millis() - t0 < 350 ? last : i;              // a press just after the change was meant for the card before
      savePanel(pick); Serial.printf("display saved: %s\n", PANELS[pick].name);
      while (anyButton()) delay(10);
      return pick;
    }
  }
}
static void restartWith(int i) {                              // -1: choose again
  savePanel(i); Serial.println("display setting changed, restarting"); tft.waitDMA(); delay(200); ESP.restart();
}

struct Btn { bool down = false, held = false; uint32_t edge = 0; };
static Btn btns[3];
static yeti::Yeti buddy;
static bool centerOnly = false, flipServo = false;
static float shown = 999; static uint32_t movedMs = 0, restedMs = 0;

static void servo(float deg) {                                // 0 is straight ahead, + is the viewer's right
  deg = constrain(deg, -45.0f, 45.0f);
  if (fabsf(deg - shown) > .4f) { shown = deg; movedMs = millis(); ledcWrite(0, (uint32_t)((1450 + (flipServo ? -deg : deg) * 10.5f) * 16384 / 20000)); }
  else if (!centerOnly && movedMs && millis() - movedMs > 450) { ledcWrite(0, 0); movedMs = 0; restedMs = millis(); shown = deg; }   // resting: no pulses, no buzz
}
// ---------------- what he feels through the desk ----------------
static bumps::Finder finder; static bumps::Listener listener; static bumps::Teacher teacher; static bumps::Model model = bumps::FIRST;
static bool canFeel = false, tellAll = false; static int jumpy = 3; static uint32_t pressedAt = 0, stepAt = 0, saidUntil = 0, seen = 0; static char said[2][20] = { "", "" };
static const float JUMPY[5] = { 2.4f, 1.6f, 1, .75f, .55f };  // calm to jumpy: how the threshold is scaled
static void say(const char* a, const char* b, uint32_t ms) { strlcpy(said[0], a, 20); strlcpy(said[1], b, 20); saidUntil = millis() + ms; }
static void loadSenses() {
  Preferences p; p.begin("yeti", false); jumpy = constrain(p.getInt("jumpy", 3), 1, 5);
  bumps::Model m; if (p.getBytesLength("bumps1") == sizeof m && p.getBytes("bumps1", &m, sizeof m) == sizeof m) { bool ok = m.taught; for (auto& k : m.mean) for (float f : k) ok &= isfinite(f); if (ok) model = m; }
  p.end(); finder.scale = JUMPY[jumpy - 1]; canFeel = sense::begin();
  Serial.printf("motion sensor %s, lessons %s, jumpiness %d of 5\n", canFeel ? "ready" : "not found", model.taught ? "remembered" : "not given yet", jumpy);
}
static void setJumpy(int j) { jumpy = constrain(j, 1, 5); finder.scale = JUMPY[jumpy - 1]; Preferences p; p.begin("yeti", false); p.putInt("jumpy", jumpy); p.end(); char t[20]; snprintf(t, 20, "%d of 5", jumpy); say(jumpy > 3 ? "Jumpy" : jumpy < 3 ? "Steady" : "Just right", t, 2000); Serial.printf("jumpiness %d of 5, bumps count from %.0f mg\n", jumpy, finder.threshold()); }
static void startLesson() { if (!canFeel) { say("No motion", "sensor", 2500); return; } teacher.start(); listener = bumps::Listener(); buddy.company = buddy.listening = false; buddy.hush(); stepAt = millis(); buddy.setMood(yeti::HAPPY, 2); Serial.println("lesson: knock"); }
static void stopLesson(const char* why) { teacher.stop(); say("Lesson over", why, 2500); Serial.printf("lesson over: %s\n", why); }
static void react(bumps::Heard h) {
  using namespace bumps; if (h.kind == NONE) return;
  if (h.kind == KNOCK) { Serial.printf("heard: %d knock%s\n", h.count, h.count > 1 ? "s" : ""); buddy.answer(h.count); return; }
  Serial.printf("heard: %s\n", NAMES[h.kind]);
  if (h.kind == TAP) buddy.feelTap(); else if (h.kind == CUP) buddy.hearCup(); else if (h.kind == ODD) buddy.wonder(); else buddy.keepCompany(true);
}
static bool pausing(uint32_t now) { return teacher.have == 0 && now - stepAt < 2000; }   // between subjects, so a sixth knock is not taken for a cup
static void feel(uint32_t now) {
  static bumps::Bump held; static bool holding = false; static uint32_t heldAt = 0;
  // His own servo shakes him, so nothing he feels counts while it runs, nor for a moment after it lets go.
  finder.deaf = !centerOnly && (movedMs != 0 || now - restedMs < 200); float v[3]; bumps::Bump b;
  // A bump waits a moment before it counts, because pressing a button shakes him before the button itself is noticed.
  auto settle = [&]() { holding = false; if (heldAt - pressedAt < 900 || pressedAt - heldAt < 900) return;
    if (teacher.on()) { if (pausing(now)) return; int k = teacher.step, n = teacher.have; bool next = teacher.add(held); if (next || teacher.have != n) { stepAt = now; buddy.blink = 1; Serial.printf("lesson: %s %d\n", bumps::NAMES[k], next ? bumps::Teacher::need(k) : teacher.have); }
      if (teacher.finished()) { int total, a, bb, right = teacher.learn(model, total, a, bb); char t[20]; Serial.printf("lesson learned: %d of %d right\n", right, total);
        Preferences p; p.begin("yeti", false); p.putBytes("bumps1", &model, sizeof model); p.end();
        if (right * 10 >= total * 8) { snprintf(t, 20, "%d of %d right", right, total); say("Got it!", t, 4000); buddy.setMood(yeti::HAPPY, 5); }
        else { snprintf(t, 20, "%s/%s", a < 0 ? "a few" : bumps::NAMES[a], bb < 0 ? "odd" : bumps::NAMES[bb]); say("Mixed up:", t, 6000); buddy.setMood(yeti::CURIOUS, 5); } }
      return; }
    float far; bumps::Kind k = bumps::classify(model, held, &far); if (tellAll) Serial.printf("bump %.0f mg: %s (%.1f)\n", held.mg(), bumps::NAMES[k], far);
    react(listener.hear(model, held)); if (listener.counting() && !buddy.listening) buddy.hearKnock(); };
  while (sense::next(v)) { seen++; if (finder.push(v[0], v[1], v[2], b)) { if (holding) settle(); held = b; holding = true; heldAt = now; } }
  if (holding && now - heldAt > 60) settle();
  if (teacher.on()) { if (now - stepAt > 45000) stopLesson("nothing learned"); return; }
  bumps::Heard h = listener.tick(finder.count()); if (h.kind != bumps::NONE) react(h); else if (!listener.counting() && buddy.listening) { buddy.listening = false; }
  if (buddy.company && !listener.typing) buddy.keepCompany(false);
}
static void caption(uint16_t* fb, uint32_t now) {             // words over his face, only during a lesson or for a moment after a button
  static const char* ask[] = { "Knock", "Set cup down", "Tap me", "Type" }; bool lesson = teacher.on() && teacher.step < 4; if (!lesson && (int32_t)(saidUntil - now) <= 0) return;
  lgfx::LGFX_Sprite c; c.setColorDepth(16); c.setBuffer(fb, 128, 128, 16); c.setTextDatum(lgfx::middle_center); c.setTextColor(0xFFFF);
  c.fillRect(0, 0, 128, 25, 0x18E5); c.fillRect(0, 106, 128, 22, 0x18E5);
  bool rest = lesson && pausing(now); const char* a = rest ? teacher.step ? "Good!" : "Teach me" : lesson ? ask[teacher.step] : said[0]; c.setFont(&lgfx::fonts::FreeSansBold9pt7b); if (c.textWidth(a) > 124) c.setFont(&lgfx::fonts::Font2); c.drawString(a, 64, 12);
  if (!lesson) { c.setFont(&lgfx::fonts::Font2); c.drawString(said[1], 64, 117); return; }
  if (rest) { c.setFont(&lgfx::fonts::Font2); c.drawString("wait for it...", 64, 117); return; }
  int n = bumps::Teacher::need(teacher.step), gap = n > 5 ? 10 : 20; for (int i = 0; i < n; i++) { int x = 64 + (int)((i - (n - 1) / 2.f) * gap); if (i < teacher.have) c.fillCircle(x, 117, n > 5 ? 4 : 6, 0x07E9); else c.drawCircle(x, 117, n > 5 ? 3 : 6, 0xFFFF); }
}
static void unswap(uint16_t* fb) { uint32_t* p = (uint32_t*)fb; for (int i = 0; i < 8192; i++) { uint32_t v = p[i]; p[i] = ((v & 0x00FF00FFu) << 8) | ((v >> 8) & 0x00FF00FFu); } }
static void command(const char* s) {
  if (!strcmp(s, "panel choose")) restartWith(-1);
  else if (!strncmp(s, "panel ", 6) && s[6] >= '1' && s[6] <= '4' && !s[7]) restartWith(s[6] - '1');
  else if (!strcmp(s, "center")) { centerOnly = true; shown = 999; Serial.println("holding the middle"); }
  else if (!strcmp(s, "go")) centerOnly = false;
  else if (!strcmp(s, "flip")) { flipServo = !flipServo; Preferences p; p.begin("yeti", false); p.putBool("flip", flipServo); p.end(); shown = 999; Serial.printf("servo direction %s\n", flipServo ? "flipped" : "normal"); }
  else if (!strncmp(s, "turn ", 5)) { buddy.look(constrain(atoi(s + 5), -40, 40) / 40.0f, 0); }
  else if (!strcmp(s, "learn")) startLesson();
  else if (!strcmp(s, "forget")) { model = bumps::FIRST; Preferences p; p.begin("yeti", false); p.remove("bumps1"); p.end(); Serial.println("lessons forgotten"); }
  else if (!strcmp(s, "feel")) { tellAll = !tellAll; Serial.printf("bumps count from %.0f mg, background %.1f mg, %u ignored while turning\n", finder.threshold(), finder.noise, (unsigned)finder.ignored); }
  else if (!strncmp(s, "jumpy ", 6)) setJumpy(atoi(s + 6));
  else if (!strncmp(s, "hear knock", 10)) react({ bumps::KNOCK, constrain(atoi(s + 10), 1, 9) });
  else if (!strcmp(s, "hear cup")) react({ bumps::CUP, 1 });
  else if (!strcmp(s, "hear tap")) react({ bumps::TAP, 1 });
  else if (!strcmp(s, "hear typing")) react({ bumps::TYPE, 1 });
  else if (!strcmp(s, "hear odd")) react({ bumps::ODD, 1 });
  else if (!strncmp(s, "think ", 6)) { for (int i = 0; i < yeti::ICONS; i++) if (!strcmp(s + 6, yeti::ICON_NAMES[i])) buddy.think(i); }
  else if (!strncmp(s, "act ", 4)) { for (int i = 1; i < yeti::ACTS; i++) if (!strcmp(s + 4, yeti::ACT_NAMES[i])) buddy.perform(i); }
  else if (!strncmp(s, "mood ", 5)) { int m = atoi(s + 5); if (m >= 0 && m < yeti::MOODS) buddy.setMood((yeti::Mood)m, 8); }
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_RGB_PWR, OUTPUT); digitalWrite(PIN_RGB_PWR, HIGH);
  for (int p : PIN_BTN) pinMode(p, INPUT_PULLUP);
  delay(20); centerOnly = digitalRead(PIN_BTN[1]) == LOW;     // middle button held while plugging in: stay centered to fit the horn
  while (digitalRead(PIN_BTN[1]) == LOW) delay(10);
  { Preferences p; p.begin("screen", false); int kind = p.getInt("kind", -1); p.end();
    if (digitalRead(PIN_BTN[0]) == LOW) kind = -1;            // button 48 held while plugging in: choose the screen again
    else if (screen::readId() == screen::KNOWN_ID) kind = 0;
    if (kind < 0 || kind > 3) kind = choosePanel();
    openPanel(kind, 0); tft.fillScreen(0); tft.setBrightness(180);
    Serial.printf("display: %s\n", PANELS[kind].name); }
  { Preferences p; p.begin("yeti", false); flipServo = p.getBool("flip", false); p.end(); }
  loadSenses();
  buddy.seed = esp_random();
  ledcSetup(0, 50, 14); ledcAttachPin(PIN_SERVO, 0); servo(0);
  tft.startWrite();
}

void loop() {
  static uint32_t last = millis(), next = 0, ledMs = 0; uint32_t now = millis();
  float dt = (now - last) / 1000.0f; last = now;
  for (int i = 0; i < 3; i++) {
    bool on = digitalRead(PIN_BTN[i]) == LOW; Btn& b = btns[i]; if (on || b.down) pressedAt = now;
    if (b.down && on && !b.held && now - b.edge > (i == 1 ? 1500 : 900)) {   // held: a lesson, or calmer and jumpier
      b.held = true; if (i != 1) setJumpy(jumpy + (i ? 1 : -1)); else if (!teacher.on() && !centerOnly) startLesson();
    }
    if (on == b.down || now - b.edge < 25) continue;
    b.edge = now; b.down = on; if (on) { b.held = false; continue; }
    if (b.held) continue;                                     // short presses act when let go
    if (i == 1) { if (teacher.on()) stopLesson("stopped"); else if (centerOnly) centerOnly = false; else buddy.poke(); }
    else if (!teacher.on()) { buddy.hush(); buddy.idle = 0; if (buddy.mood == yeti::SLEEPY) buddy.poke(); buddy.look(i ? 1 : -1, 0); }
  }
  { static char line[40]; static int n = 0;
    while (Serial.available()) { char c = Serial.read(); if (c == '\n' || c == '\r') { line[n] = 0; if (n) command(line); n = 0; } else if (n < 39) line[n++] = c; } }
  if (canFeel) feel(now);
  if (teacher.on()) { buddy.idle = 0; buddy.hush(); buddy.turnTo = buddy.turn; buddy.tx = 0; buddy.ty = 0; buddy.nextLook = 2; }   // he holds still and pays attention
  if (centerOnly) { buddy.tx = buddy.turnTo = buddy.turn = 0; buddy.nextLook = 5; }
  buddy.update(dt); servo(buddy.turn);
  buddy.draw(fbs[cur]);
  { bool lesson = teacher.on() || (int32_t)(saidUntil - now) > 0; if (lesson) { unswap(fbs[cur]); caption(fbs[cur], now); unswap(fbs[cur]); } }   // the text library keeps its colors the other way round
  rotateFrame(fbs[cur], 2);                                   // the socket is on top, so the screen hangs upside down
  unswap(fbs[cur]);
  tft.waitDMA(); tft.pushImageDMA(0, 0, 128, 128, (const lgfx::swap565_t*)fbs[cur]); cur ^= 1;
  if (now - ledMs > 40) { ledMs = now; yeti::RGB c = buddy.belly(); neopixelWrite(PIN_RGB, c.r / 3, c.g / 3, c.b / 3); }
  static uint32_t dbg = 0, frames = 0; frames++;
  if (now - dbg > 5000) { Serial.printf("fps=%.1f mood=%d turn=%.0f readings=%.0f\n", frames * 1000.0f / (now - dbg), buddy.mood, buddy.turn, seen * 1000.0f / (now - dbg)); seen = 0; dbg = now; frames = 0; }
  next += 33; if ((int32_t)(next - now) < -100) next = now;
  int32_t wait = (int32_t)(next - millis()); if (wait > 0) delay(wait);
}
