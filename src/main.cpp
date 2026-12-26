// Yeti Buddy - LOLIN S3 Mini Pro: his face on the screen, his glowing belly and the servo that turns him.
#include <Arduino.h>
#include <LovyanGFX.hpp>
#include <Preferences.h>
#include "face.h"
#include "frame_rotation.h"

static const int PIN_BL = 33, PIN_DC = 36, PIN_CS = 35, PIN_RST = 34, PIN_MOSI = 38, PIN_SCLK = 40;
static const int PIN_RGB_PWR = 7, PIN_RGB = 8, PIN_SERVO = 13;
static const int PIN_BTN[3] = { 48, 47, 0 };                 // left to right, now that the board hangs upside down

// Screen kinds, as in Forest Friends: the usual one is recognized by its ID, any other gets test cards on the first start
// (or whenever button 48 is held while plugging in).
// Serial console (115200): panel 1 to 4 | panel choose | center | go | flip | turn -40 to 40 | mood 0 to 5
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

struct Btn { bool down = false; uint32_t edge = 0; };
static Btn btns[3];
static yeti::Yeti buddy;
static bool centerOnly = false, flipServo = false;
static float shown = 999; static uint32_t movedMs = 0;

static void servo(float deg) {                                // 0 is straight ahead, + is the viewer's right
  deg = constrain(deg, -45.0f, 45.0f);
  if (fabsf(deg - shown) > .4f) { shown = deg; movedMs = millis(); ledcWrite(0, (uint32_t)((1450 + (flipServo ? -deg : deg) * 10.5f) * 16384 / 20000)); }
  else if (!centerOnly && movedMs && millis() - movedMs > 700) { ledcWrite(0, 0); movedMs = 0; shown = deg; }   // resting: no pulses, no buzz
}
static void command(const char* s) {
  if (!strcmp(s, "panel choose")) restartWith(-1);
  else if (!strncmp(s, "panel ", 6) && s[6] >= '1' && s[6] <= '4' && !s[7]) restartWith(s[6] - '1');
  else if (!strcmp(s, "center")) { centerOnly = true; shown = 999; Serial.println("holding the middle"); }
  else if (!strcmp(s, "go")) centerOnly = false;
  else if (!strcmp(s, "flip")) { flipServo = !flipServo; Preferences p; p.begin("yeti", false); p.putBool("flip", flipServo); p.end(); shown = 999; Serial.printf("servo direction %s\n", flipServo ? "flipped" : "normal"); }
  else if (!strncmp(s, "turn ", 5)) { buddy.look(constrain(atoi(s + 5), -40, 40) / 40.0f, 0); }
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
  buddy.seed = esp_random();
  ledcSetup(0, 50, 14); ledcAttachPin(PIN_SERVO, 0); servo(0);
  tft.startWrite();
}

void loop() {
  static uint32_t last = millis(), next = 0, ledMs = 0; uint32_t now = millis();
  float dt = (now - last) / 1000.0f; last = now;
  for (int i = 0; i < 3; i++) {
    bool on = digitalRead(PIN_BTN[i]) == LOW; Btn& b = btns[i];
    if (on == b.down || now - b.edge < 25) continue;
    b.edge = now; b.down = on; if (!on) continue;
    if (i == 1) { if (centerOnly) centerOnly = false; else buddy.poke(); }
    else { buddy.idle = 0; if (buddy.mood == yeti::SLEEPY) buddy.poke(); buddy.look(i ? 1 : -1, 0); }
  }
  { static char line[40]; static int n = 0;
    while (Serial.available()) { char c = Serial.read(); if (c == '\n' || c == '\r') { line[n] = 0; if (n) command(line); n = 0; } else if (n < 39) line[n++] = c; } }
  if (centerOnly) { buddy.tx = buddy.turnTo = buddy.turn = 0; buddy.nextLook = 5; }
  buddy.update(dt); servo(buddy.turn);
  buddy.draw(fbs[cur]);
  rotateFrame(fbs[cur], 2);                                   // the socket is on top, so the screen hangs upside down
  { uint32_t* p = (uint32_t*)fbs[cur]; for (int i = 0; i < 8192; i++) { uint32_t v = p[i]; p[i] = ((v & 0x00FF00FFu) << 8) | ((v >> 8) & 0x00FF00FFu); } }
  tft.waitDMA(); tft.pushImageDMA(0, 0, 128, 128, (const lgfx::swap565_t*)fbs[cur]); cur ^= 1;
  if (now - ledMs > 40) { ledMs = now; yeti::RGB c = buddy.belly(); neopixelWrite(PIN_RGB, c.r / 3, c.g / 3, c.b / 3); }
  static uint32_t dbg = 0, frames = 0; frames++;
  if (now - dbg > 5000) { Serial.printf("fps=%.1f mood=%d turn=%.0f\n", frames * 1000.0f / (now - dbg), buddy.mood, buddy.turn); dbg = now; frames = 0; }
  next += 33; if ((int32_t)(next - now) < -100) next = now;
  int32_t wait = (int32_t)(next - millis()); if (wait > 0) delay(wait);
}
