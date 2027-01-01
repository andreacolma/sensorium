#define LGFX_USE_V1
#include <LovyanGFX.hpp>
#include "display.h"
#include "board.h"
#include "config.h"
#include "sensors.h"
#include "datalog.h"
#include "netmgr.h"
#include "i18n.h"
#include "version.h"
#include "theme.h"
#include "events.h"

class LGFX : public lgfx::LGFX_Device {
public:
  lgfx::Panel_ILI9341 ili;
  lgfx::Panel_ST7789  st;
  lgfx::Bus_SPI       bus;
  lgfx::Light_PWM     light;
  lgfx::Panel_Device* active = nullptr;

  void setup(const BoardProfile* b, bool useST, bool inv, bool bgr) {
    {
      auto c = bus.config();
      c.spi_host = SPI2_HOST;
      c.spi_mode = 0;
      c.freq_write = 40000000;
      c.freq_read  = 16000000;
      c.spi_3wire  = false;
      c.use_lock   = true;
      c.dma_channel = SPI_DMA_CH_AUTO;
      c.pin_sclk = b->lcd_sclk; c.pin_mosi = b->lcd_mosi; c.pin_miso = b->lcd_miso; c.pin_dc = b->lcd_dc;
      bus.config(c);
    }
    active = useST ? (lgfx::Panel_Device*)&st : (lgfx::Panel_Device*)&ili;
    active->setBus(&bus);
    {
      auto c = active->config();
      c.pin_cs = b->lcd_cs; c.pin_rst = b->lcd_rst; c.pin_busy = -1;
      c.panel_width = b->width; c.panel_height = b->height;
      c.memory_width = b->width; c.memory_height = b->height;
      c.offset_x = 0; c.offset_y = 0; c.offset_rotation = 0;
      c.dummy_read_pixel = 8; c.dummy_read_bits = 1;
      c.readable = true; c.invert = inv; c.rgb_order = bgr; c.dlen_16bit = false; c.bus_shared = false;
      active->config(c);
    }
    {
      auto c = light.config();
      c.pin_bl = b->lcd_bl; c.invert = false; c.freq = 12000; c.pwm_channel = 7;
      light.config(c);
      active->setLight(&light);
    }
    setPanel(active);
  }
};

static LGFX lcd;
static char ctrlName[10] = "none";
static char detectMethod[10] = "";
static uint32_t rawId = 0;
static bool testMode = false;
static bool lcdOk = false;

const char* displayController() { return ctrlName; }
const char* displayDetectMethod() { return detectMethod; }
uint32_t displayRawId() { return rawId; }
int16_t lcdWidth() { return lcdOk ? lcd.width() : 0; }
int16_t lcdHeight() { return lcdOk ? lcd.height() : 0; }
static int curBright = -1;
void displaySetBrightness(uint8_t b) { if (lcdOk) { lcd.setBrightness(b); curBright = b; } }

// cerca un valore a 16 bit nei 32 bit letti, tollerando uno sfasamento di un bit (dummy cycle)
static bool hasId(uint32_t v, uint16_t id) {
  for (int sh = -1; sh <= 8; sh++) {
    uint32_t x = sh < 0 ? (v << 1) : (v >> sh);
    if ((x & 0xFFFF) == id) return true;
  }
  return false;
}

static bool initAs(bool st) {
  lcd.setup(board, st, cfg.disp.inv, cfg.disp.bgr);
  return lcd.init();
}

bool displayBegin() {
  bool useST = false;
  if (!strcmp(cfg.disp.ctrl, "auto")) {
    initAs(false);
    // LovyanGFX compone i byte letti in little-endian: li riportiamo nell'ordine di arrivo
    uint32_t id4 = __builtin_bswap32(lcd.active->readCommand(0xD3, 0, 4));
    uint32_t id1 = __builtin_bswap32(lcd.active->readCommand(0x04, 0, 4));
    rawId = id4;
    if (hasId(id4, 0x9341)) { useST = false; strcpy(detectMethod, "id"); }
    else if (hasId(id1, 0x8552) || hasId(id1, 0x8585)) { useST = true; rawId = id1; strcpy(detectMethod, "id"); }
    else { useST = false; strcpy(detectMethod, "fallback"); rawId = id4; }
  } else {
    useST = !strcmp(cfg.disp.ctrl, "st7789");
    strcpy(detectMethod, "config");
  }
  lcdOk = initAs(useST);
  strcpy(ctrlName, useST ? "ST7789" : "ILI9341");
  displayApply();
  lcd.fillScreen(TFT_BLACK);
  return lcdOk;
}

void displayApply() {
  if (!lcdOk) return;
  lcd.invertDisplay(cfg.disp.inv);
  lcd.setRotation(cfg.disp.rot);
  lcd.setBrightness(cfg.disp.bright);
}

// ---------------------------------------------------------------- test
bool displayInTest() { return testMode; }
void displayEndTest() { testMode = false; uiBegin(); }

static void corner(int x, int y, uint16_t col, const char* n) {
  lcd.fillRect(x, y, 34, 34, col);
  lcd.setTextColor(TFT_BLACK); lcd.setTextDatum(middle_center); lcd.setFont(&fonts::Font4);
  lcd.drawString(n, x + 17, y + 18);
}

void displayShowPattern(TestPattern p, int16_t tx, int16_t ty) {
  if (!lcdOk) return;
  testMode = (p != TP_NONE);
  int w = lcd.width(), h = lcd.height();
  switch (p) {
    case TP_NONE: displayEndTest(); return;
    case TP_WHITE: lcd.fillScreen(TFT_WHITE); return;
    case TP_BLACK: lcd.fillScreen(TFT_BLACK); return;
    case TP_TARGET:
      lcd.fillScreen(TFT_BLACK);
      lcd.drawCircle(tx, ty, 12, TFT_WHITE); lcd.drawCircle(tx, ty, 4, TFT_WHITE);
      lcd.drawFastHLine(tx - 18, ty, 36, TFT_WHITE); lcd.drawFastVLine(tx, ty - 18, 36, TFT_WHITE);
      lcd.setTextDatum(middle_center); lcd.setFont(&fonts::Font2); lcd.setTextColor(TFT_LIGHTGREY);
      lcd.drawString(T("touch_here"), w / 2, h / 2);
      return;
    case TP_BARS:
    case TP_CORNERS: {
      lcd.fillScreen(TFT_BLACK);
      // tre fasce verticali rosso, verde, blu
      int bw = w / 3, top = 40, bh = h - 80;
      lcd.fillRect(0, top, bw, bh, TFT_RED);
      lcd.fillRect(bw, top, bw, bh, TFT_GREEN);
      lcd.fillRect(2 * bw, top, w - 2 * bw, bh, TFT_BLUE);
      // cornice di un pixel esattamente sul bordo
      lcd.drawRect(0, 0, w, h, TFT_WHITE);
      // angoli numerati: 1 rosso alto-sx, 2 verde alto-dx, 3 blu basso-dx, 4 giallo basso-sx
      corner(1, 1, TFT_RED, "1"); corner(w - 35, 1, TFT_GREEN, "2");
      corner(w - 35, h - 35, TFT_BLUE, "3"); corner(1, h - 35, TFT_YELLOW, "4");
      // croce al centro e freccia "su"
      lcd.drawFastHLine(w / 2 - 20, h / 2, 40, TFT_WHITE); lcd.drawFastVLine(w / 2, h / 2 - 20, 40, TFT_WHITE);
      lcd.fillTriangle(w / 2, 6, w / 2 - 12, 26, w / 2 + 12, 26, TFT_WHITE);
      lcd.setTextColor(TFT_WHITE); lcd.setTextDatum(top_center); lcd.setFont(&fonts::Font2);
      lcd.drawString("UP", w / 2, 28);
      return;
    }
  }
}

void displayBacklightTest() {
  if (!lcdOk) return;
  feedLoopWDT();
  for (int b = cfg.disp.bright; b >= 10; b -= 6) { lcd.setBrightness(b); delay(15); }
  for (int b = 10; b <= 255; b += 6) { lcd.setBrightness(b); delay(15); }
  lcd.setBrightness(cfg.disp.bright);
}

// ---------------------------------------------------------------- tema ed emblema
#define C_BG      themeColor565(P_BG)
#define C_SURF    themeColor565(P_SURFACE)
#define C_LINE    themeColor565(P_LINE)
#define C_TEXT    themeColor565(P_TEXT)
#define C_MUTED   themeColor565(P_MUTED)
#define C_ACCENT  themeColor565(P_ACCENT)

static uint16_t mix565(uint32_t a, uint32_t b, float t) {
  uint8_t r = ((a >> 16) & 255) * (1 - t) + ((b >> 16) & 255) * t;
  uint8_t g = ((a >> 8) & 255) * (1 - t) + ((b >> 8) & 255) * t;
  uint8_t bl = (a & 255) * (1 - t) + (b & 255) * t;
  return lcd.color565(r, g, bl);
}

// Emblema del logo disegnato con primitive (scala a piacere, nessuna bitmap):
// cerchio + tre onde sinusoidali sfasate, ritagliate dentro il cerchio, con sfumatura wave1 -> wave2.
static void drawEmblemOn(LovyanGFX& lcd, int cx, int cy, int r) {
  const Palette& p = themePalette();
  uint16_t ring = themeColor565(P_RING);
  int th = r >= 30 ? 2 : 1;
  for (int k = 0; k < th; k++) lcd.drawCircle(cx, cy, r - k, ring);
  float rin = r * 0.94f - th;
  const float off[3] = { -0.343f, 0.0f, 0.343f };
  const float ph[3]  = { 0.0f, 0.75f, 0.25f };            // sfasamenti come nel logo vettoriale
  float A = r * 0.343f, lambda = r * 1.714f;
  for (int w = 0; w < 3; w++) {
    int px = 0, py = 0; bool have = false;
    for (int x = -(int)rin; x <= (int)rin; x++) {
      float y = off[w] * r - A * sinf(2 * PI * (x / lambda + ph[w]));
      int X = cx + x, Y = cy + (int)lroundf(y);
      bool in = (float)x * x + y * y < rin * rin;
      if (in) {
        uint16_t c = mix565(p.c[P_WAVE1], p.c[P_WAVE2], (x + rin) / (2 * rin));
        if (have) { lcd.drawLine(px, py, X, Y, c); if (th > 1) lcd.drawLine(px, py + 1, X, Y + 1, c); }
        else lcd.drawPixel(X, Y, c);
        px = X; py = Y; have = true;
      } else have = false;
    }
  }
}

static void drawEmblem(int cx, int cy, int r) { drawEmblemOn(lcd, cx, cy, r); }

void displaySplash() {
  if (!lcdOk) return;
  int w = lcd.width(), h = lcd.height();
  lcd.fillScreen(C_BG);
  bool land = w > h;
  int r = land ? 46 : 52;
  int cx = land ? w / 2 - 92 : w / 2, cy = land ? h / 2 - 8 : h / 2 - 40;
  drawEmblem(cx, cy, r);
  lcd.setFont(&fonts::FreeSerifBoldItalic18pt7b);
  lcd.setTextColor(C_TEXT, C_BG);
  lcd.setTextDatum(land ? middle_left : top_center);
  lcd.drawString(PRODUCT_NAME, land ? cx + r + 14 : w / 2, land ? cy : cy + r + 18);
  lcd.setFont(&fonts::Font2); lcd.setTextColor(C_MUTED, C_BG); lcd.setTextDatum(bottom_center);
  lcd.drawString("v" FW_VERSION, w / 2, h - 10);
}

// ---------------------------------------------------------------- calibrazione touch sul dispositivo
// un tocco resistivo "rimbalza" al rilascio (sale e scende piu' volte in pochi ms): il tocco vale solo
// dopo 120 ms di rilascio continuo, e prima di aspettarne uno nuovo serve un rilascio stabile
static bool waitTap(TouchRaw& out, uint32_t timeoutMs) {
  uint32_t t0 = millis(), upSince = millis();
  while (millis() - upSince < 200) {                       // rilascio stabile del tocco precedente
    feedLoopWDT();
    if (touchReadRaw().down) upSince = millis();
    if (millis() - t0 > timeoutMs) return false;
    delay(10);
  }
  bool down = false; TouchRaw last = {};
  while (millis() - t0 < timeoutMs) {
    feedLoopWDT();
    TouchRaw t = touchReadRaw();
    if (t.down) { last = t; down = true; upSince = millis(); }
    else if (down && millis() - upSince >= 120) { out = last; return true; }
    delay(15);
  }
  return false;
}

bool touchCalibrateOnDevice() {
  if (!lcdOk) return false;
  int W = lcd.width(), H = lcd.height(), m = 20;
  int tx[4] = { m, W - m, W - m, m }, ty[4] = { m, m, H - m, H - m };
  TouchRaw raw[4];
  for (int i = 0; i < 4; i++) {
    displayShowPattern(TP_TARGET, tx[i], ty[i]);
    if (!waitTap(raw[i], 30000)) { testMode = false; uiBegin(); return false; }
    // un tocco vicino a uno precedente non e' sul bersaglio: si ripete lo stesso punto
    bool near = false;
    for (int k = 0; k < i; k++) if (hypotf((float)raw[i].x - raw[k].x, (float)raw[i].y - raw[k].y) < 400) near = true;
    if (near) i--;
  }
  // stessi controlli e calcoli della pagina dell'installer: i quattro punti devono formare un rettangolo,
  // altrimenti la calibrazione precedente resta com'era
  bool swap = abs((int)raw[1].y - (int)raw[0].y) > abs((int)raw[1].x - (int)raw[0].x);
  auto dx = [&](int a, int b) { return (int)raw[b].x - (int)raw[a].x; };
  auto dy = [&](int a, int b) { return (int)raw[b].y - (int)raw[a].y; };
  auto mainC = [&](int a, int b) { return swap ? dy(a, b) : dx(a, b); };
  auto crossC = [&](int a, int b) { return swap ? dx(a, b) : dy(a, b); };
  bool okRect =
    abs(mainC(0, 1)) > 3 * abs(crossC(0, 1)) && abs(mainC(3, 2)) > 3 * abs(crossC(3, 2)) &&
    abs(crossC(0, 3)) > 3 * abs(mainC(0, 3)) && abs(crossC(1, 2)) > 3 * abs(mainC(1, 2)) &&
    (mainC(0, 1) > 0) == (mainC(3, 2) > 0) && (crossC(0, 3) > 0) == (crossC(1, 2) > 0) &&
    abs(mainC(0, 1)) > 800 && abs(crossC(0, 3)) > 800;
  if (!okRect) { testMode = false; uiBegin(); return false; }
  auto lin = [](float rA, float rB, float sA, float sB, int size, int16_t& o0, int16_t& o1) {
    float b = (rB - rA) / (sB - sA), a = rA - b * sA; o0 = lroundf(a); o1 = lroundf(a + b * (size - 1));
  };
  auto avg = [&](int p, int q, bool x) { return x ? (raw[p].x + raw[q].x) / 2.0f : (raw[p].y + raw[q].y) / 2.0f; };
  if (!swap) {
    lin(avg(0, 3, true), avg(1, 2, true), m, W - m, W, cfg.touch.x0, cfg.touch.x1);
    lin(avg(0, 1, false), avg(3, 2, false), m, H - m, H, cfg.touch.y0, cfg.touch.y1);
  } else {
    lin(avg(0, 3, false), avg(1, 2, false), m, W - m, W, cfg.touch.y0, cfg.touch.y1);
    lin(avg(0, 1, true), avg(3, 2, true), m, H - m, H, cfg.touch.x0, cfg.touch.x1);
  }
  cfg.touch.swap = swap; cfg.touch.ok = true; cfg.touch.rot = cfg.disp.rot;
  configSave();
  testMode = false;
  uiBegin();
  return true;
}

// ---------------------------------------------------------------- UI
enum PageKind : uint8_t { PG_SETUP, PG_VALUES, PG_CHART, PG_LIVE, PG_STATUS, PG_BIG };
struct Page { PageKind kind; uint8_t arg; };
static Page pages[20];
static uint8_t nPages = 0, curPage = 0;
static uint32_t pageSince = 0, pauseUntil = 0, lastHeader = 0, lastTouch = 0;
static bool dataDirty = false, graphDirty = false;

// --- disegno senza sfarfallio: le parti che cambiano si disegnano in memoria e si copiano in un colpo solo.
// Se la memoria non basta si disegna direttamente sullo schermo (come prima).
static LGFX_Sprite spr(&lcd);
template <typename F> static void buffered(int x, int y, int w, int h, F draw) {
  spr.setColorDepth(16);
  if (spr.createSprite(w, h)) {
    draw((LovyanGFX&)spr, 0, 0);
    spr.pushSprite(x, y);
    spr.deleteSprite();
  } else draw((LovyanGFX&)lcd, x, y);
}

// cosa c'e' gia' sullo schermo: si ridisegna solo cio' che e' cambiato (azzerato a ogni ridisegno completo)
static String shownHeader;
static String shownSlot[8];
static void forgetShown() { shownHeader = ""; for (auto& k : shownSlot) k = ""; }

// --- schermata di accesso (tasto BOOT): QR della rete propria, poi QR della pagina
static bool accessOn = false;
static uint8_t accessPage = 0;
static uint32_t accessSince = 0;

static bool portrait() { return lcd.height() > lcd.width(); }
static int chartsPerPage() { return cfg.disp.layout == 1 ? 2 : cfg.disp.layout == 2 ? 3 : 1; }

// --- luminosita': notte (fascia oraria) e inattivita' (spento o attenuato), risveglio al tocco o in allarme
static uint32_t lastActivity = 0;
static bool idleNow = false;
static bool nightNow() {
  if (!cfg.disp.night_on) return false;
  time_t n = time(nullptr);
  if (n < 1700000000) return false;
  struct tm tmv; localtime_r(&n, &tmv);
  int h = tmv.tm_hour, f = cfg.disp.night_from, t = cfg.disp.night_to;
  return f <= t ? (h >= f && h < t) : (h >= f || h < t);
}
static void applyBright() {
  int b = nightNow() ? cfg.disp.night_bright : cfg.disp.bright;
  if (idleNow) b = cfg.disp.idle_mode ? min(b, (int)cfg.disp.idle_bright) : 0;
  if (b != curBright) { lcd.setBrightness(b); curBright = b; }
}
static void wake() { lastActivity = millis(); if (idleNow) { idleNow = false; applyBright(); } }

static void buildPages() {
  nPages = 0;
  if (!cfg.setup_done) pages[nPages++] = { PG_SETUP, 0 };
  int vp = (nChannels + 5) / 6;
  if (vp == 0) vp = 1;
  int nh = histChannelCount();
  if (cfg.disp.layout == 4 && nChannels > 0) {
    // valore grande: un canale per pagina
    for (int i = 0; i < nChannels && nPages < 18; i++) pages[nPages++] = { PG_BIG, (uint8_t)i };
  } else if (cfg.disp.layout == 0 && nh > 0) {
    // valori in tempo reale + grafico di un canale, una pagina per canale
    for (int h = 0; h < nh && nPages < 18; h++) pages[nPages++] = { PG_LIVE, (uint8_t)h };
  } else {
    for (int i = 0; i < vp && nPages < 10; i++) pages[nPages++] = { PG_VALUES, (uint8_t)i };
    int per = chartsPerPage();
    int maxCh = cfg.disp.layout == 3 ? 4 : nh;
    for (int h = 0; h < nh && h < maxCh && nPages < 18; h += per) pages[nPages++] = { PG_CHART, (uint8_t)h };
  }
  pages[nPages++] = { PG_STATUS, 0 };
  if (curPage >= nPages) curPage = 0;
}

static uint16_t stateColor(ChState s) {
  switch (s) { case ST_WARN: return TFT_YELLOW; case ST_ALARM: return TFT_RED; case ST_NA: return C_MUTED; default: return C_TEXT; }
}

static void drawHeader(bool force = false) {
  int w = lcd.width();
  time_t now = time(nullptr);
  char b[16] = "--:--";
  if (now > 1700000000) { struct tm tmv; localtime_r(&now, &tmv); strftime(b, sizeof(b), "%H:%M", &tmv); }
  uint16_t dot = netConnected() ? TFT_GREEN : (netIsAP() ? TFT_CYAN : TFT_RED);
  char key[80]; snprintf(key, sizeof(key), "%s|%s|%u|%d|%d|%d", cfg.name, b, dot, curPage, nPages, w);
  if (!force && shownHeader == key) return;
  shownHeader = key;
  buffered(0, 0, w, 24, [&](LovyanGFX& g, int ox, int oy) {
    g.fillRect(ox, oy, w, 24, C_SURF);
    drawEmblemOn(g, ox + 12, oy + 12, 9);
    g.setFont(&fonts::Font2); g.setTextDatum(middle_left); g.setTextColor(C_TEXT, C_SURF);
    g.drawString(cfg.name, ox + 26, oy + 12);
    g.setTextDatum(middle_right);
    g.drawString(b, ox + w - 18, oy + 12);
    g.fillCircle(ox + w - 8, oy + 12, 4, dot);
    // indicatore pagina
    int x0 = portrait() ? w / 2 - nPages * 4 : w / 2 + 10 - nPages * 4;
    for (int i = 0; i < nPages; i++) g.fillCircle(ox + x0 + i * 8 + 4, oy + 21, 1, i == curPage ? C_TEXT : C_LINE);
  });
}

// tendenza degli ultimi ~15 minuti dallo storico: 1 sale, -1 scende, 0 stabile, 2 non disponibile
static int8_t trendOf(int idx) {
  Channel& c = channels[idx];
  int h = histIndexOf(c.id);
  if (h < 0 || !c.valid) return 2;
  float past = histAt(h, 3);
  if (isnan(past)) past = histAt(h, 2);
  if (isnan(past)) return 2;
  float d = c.value - past, th = 2.0f * powf(10.0f, -(float)c.decimals);
  return d > th ? 1 : d < -th ? -1 : 0;
}
static void drawTrend(LovyanGFX& g, int x, int y, int8_t tr, uint16_t col, int s = 4) {
  if (tr == 1) g.fillTriangle(x, y - s, x - s, y + s - 1, x + s, y + s - 1, col);
  else if (tr == -1) g.fillTriangle(x, y + s, x - s, y - s + 1, x + s, y - s + 1, col);
  else if (tr == 0) { g.fillRect(x - s, y - 1, s + 1, 2, col); g.fillTriangle(x + 1, y - s + 1, x + 1, y + s - 1, x + s + 1, y, col); }
}
// minimo e massimo di oggi (dalla mezzanotte locale), solo per i canali nello storico
static bool todayMinMax(int idx, float& mn, float& mx) {
  int h = histIndexOf(channels[idx].id);
  time_t n = time(nullptr);
  if (h < 0 || n < 1700000000) return false;
  struct tm tmv; localtime_r(&n, &tmv); tmv.tm_hour = 0; tmv.tm_min = 0; tmv.tm_sec = 0;
  return histMinMaxSince(h, (uint32_t)mktime(&tmv), mn, mx);
}

static void tileText(int idx, char* v, size_t n, const char*& sub, uint16_t& subCol) {
  Channel& c = channels[idx];
  if (c.valid) snprintf(v, n, "%.*f", c.decimals, c.value); else strlcpy(v, "--", n);
  SensorState ss = sensors[c.sensor].state;
  if (!c.valid && ss != SS_OK) { sub = T(ss == SS_MISSING ? "sensor_missing" : ss == SS_WAIT ? "sensor_wait" : "sensor_error"); subCol = ss == SS_MISSING ? TFT_RED : TFT_YELLOW; }
  else { sub = c.unit; subCol = C_MUTED; }
}

static void drawTile(int slot, int idx, int x, int y, int w, int h) {
  char v[16]; const char* sub = ""; uint16_t subCol = C_MUTED;
  if (idx < nChannels) tileText(idx, v, sizeof(v), sub, subCol); else v[0] = 0;
  int8_t tr = idx < nChannels ? trendOf(idx) : 2;
  char mm[32] = "";
  float mn, mx;
  if (idx < nChannels && todayMinMax(idx, mn, mx)) snprintf(mm, sizeof(mm), "%.*f / %.*f", channels[idx].decimals, mn, channels[idx].decimals, mx);
  char key[128];
  snprintf(key, sizeof(key), "%d|%s|%s|%s|%u|%u|%d|%s", idx, idx < nChannels ? channels[idx].name : "", v, sub, subCol,
           idx < nChannels ? stateColor(channels[idx].state) : 0, tr, mm);
  if (slot >= 0 && slot < 8 && shownSlot[slot] == key) return;
  if (slot >= 0 && slot < 8) shownSlot[slot] = key;
  buffered(x, y, w, h, [&](LovyanGFX& g, int ox, int oy) {
    g.fillRect(ox, oy, w, h, C_BG);
    g.fillRoundRect(ox + 2, oy + 2, w - 4, h - 4, 6, C_SURF);
    if (idx >= nChannels) return;
    Channel& c = channels[idx];
    g.setFont(&fonts::Font2); g.setTextDatum(top_left); g.setTextColor(C_MUTED, C_SURF);
    g.drawString(c.name, ox + 8, oy + 6);
    g.setFont(w < 140 ? &fonts::FreeSansBold12pt7b : &fonts::FreeSansBold18pt7b);
    g.setTextColor(stateColor(c.state), C_SURF);
    g.setTextDatum(bottom_left);
    g.drawString(v, ox + 8, oy + h - 8);
    int vw = g.textWidth(v);
    g.setFont(&fonts::Font2);
    g.setTextColor(subCol, C_SURF);
    g.drawString(sub, ox + 12 + vw, oy + h - 12);
    if (tr != 2) drawTrend(g, ox + 20 + vw + g.textWidth(sub), oy + h - 19, tr, C_MUTED);
    if (mm[0]) {   // minimo / massimo di oggi, in piccolo in alto a destra
      g.setFont(&fonts::Font0); g.setTextDatum(top_right); g.setTextColor(C_MUTED, C_SURF);
      g.drawString(mm, ox + w - 8, oy + 22);
    }
  });
}

static void drawValues(uint8_t page, bool full) {
  int x0 = 0, y0 = 25, w = lcd.width(), h = lcd.height() - y0;
  if (full) lcd.fillRect(0, y0, w, h, C_BG);
  if (nChannels == 0) {
    lcd.setFont(&fonts::Font4); lcd.setTextDatum(middle_center); lcd.setTextColor(C_TEXT, C_BG);
    lcd.drawString(T("no_sensors"), w / 2, y0 + h / 2 - 14);
    lcd.setFont(&fonts::Font2); lcd.setTextColor(C_MUTED, C_BG);
    lcd.drawString(T("check_cable"), w / 2, y0 + h / 2 + 16);
    return;
  }
  int tw = w / 2, th = h / 3;
  for (int k = 0; k < 6; k++) {
    int idx = page * 6 + k;
    if (idx >= nChannels) { if (full) lcd.fillRect(x0 + (k % 2) * tw, y0 + (k / 2) * th, tw, th, C_BG); continue; }
    drawTile(k, idx, x0 + (k % 2) * tw, y0 + (k / 2) * th, tw, th);
  }
}

static int chanOfHist(int h) {
  for (int i = 0; i < nChannels; i++) if (!strcmp(channels[i].id, histChannelId(h))) return i;
  return -1;
}

// titolo del grafico: nome, valore attuale e unita'. Ridisegnato anche ad ogni campione.
static void drawChartTitle(int h, int x, int y, int w) {
  int ci = chanOfHist(h);
  if (ci < 0) return;
  Channel& c = channels[ci];
  char v[24];
  if (c.valid) snprintf(v, sizeof(v), "%.*f %s", c.decimals, c.value, c.unit); else snprintf(v, sizeof(v), "-- %s", c.unit);
  buffered(x, y, w, 16, [&](LovyanGFX& g, int ox, int oy) {
    g.fillRect(ox, oy, w, 16, C_BG);
    g.setFont(&fonts::Font2); g.setTextDatum(top_left); g.setTextColor(C_TEXT, C_BG);
    g.drawString(c.name, ox + 4, oy);
    g.setTextDatum(top_right); g.setTextColor(stateColor(c.state), C_BG);
    g.drawString(v, ox + w - 4, oy);
  });
}

// un grafico delle ultime 24 h dentro il rettangolo indicato
static void drawChartBox(int h, int x, int y, int w, int hh) {
  lcd.fillRect(x, y, w, hh, C_BG);
  int ci = chanOfHist(h);
  if (ci < 0) return;
  drawChartTitle(h, x, y, w);
  static float pts[HIST_POINTS];
  uint32_t lastB;
  histGet(h, pts, lastB);
  float mn = 1e9, mx = -1e9;
  for (int i = 0; i < HIST_POINTS; i++) if (!isnan(pts[i])) { mn = min(mn, pts[i]); mx = max(mx, pts[i]); }
  bool small = hh < 100;
  int gx = x + 30, gy = y + 18, gw = w - 30 - 4, gh = hh - 18 - (small ? 11 : 14);
  lcd.drawRect(gx - 1, gy - 1, gw + 2, gh + 2, C_LINE);
  char t[24];
  if (mn > mx) {
    lcd.setFont(&fonts::Font2); lcd.setTextDatum(middle_center); lcd.setTextColor(C_MUTED, C_BG);
    lcd.drawString(T("no_data"), gx + gw / 2, gy + gh / 2);
    return;
  }
  if (mx - mn < 0.5f) { mn -= 0.25f; mx += 0.25f; }
  float pad = (mx - mn) * 0.08f; mn -= pad; mx += pad;
  lcd.setFont(&fonts::Font0); lcd.setTextColor(C_MUTED, C_BG); lcd.setTextDatum(middle_right);
  int nl = small ? 2 : 4;
  for (int k = 0; k <= nl; k++) {
    float v = mx - (mx - mn) * k / nl; int yy = gy + gh * k / nl;
    snprintf(t, sizeof(t), "%.*f", (mx - mn) < 10 ? 1 : 0, v);
    lcd.drawString(t, gx - 3, constrain(yy, gy + 4, gy + gh - 4));
    if (k > 0 && k < nl) for (int xx = gx; xx < gx + gw; xx += 4) lcd.drawPixel(xx, yy, C_LINE);
  }
  // tacche ogni 6 h
  lcd.setTextDatum(top_center);
  for (int i = 0; i < HIST_POINTS; i++) {
    time_t ts = (time_t)(lastB - (HIST_POINTS - 1 - i)) * HIST_BUCKET;
    if (ts % 21600) continue;
    struct tm tmv; localtime_r(&ts, &tmv);
    if (tmv.tm_hour % 6) continue;
    int xx = gx + i * gw / HIST_POINTS;
    for (int yy = gy; yy < gy + gh; yy += 3) lcd.drawPixel(xx, yy, C_LINE);
    snprintf(t, sizeof(t), "%02d", tmv.tm_hour);
    lcd.drawString(t, xx, gy + gh + 2);
  }
  // eventi segnati: linea verticale tratteggiata
  {
    static EvMark ev[EV_RING];
    uint32_t t0 = (lastB - (HIST_POINTS - 1)) * HIST_BUCKET;
    int ne = eventsRecent(ev, EV_RING, t0);
    for (int k = 0; k < ne; k++) {
      int xx = gx + (int)((int64_t)(ev[k].t - t0) * gw / ((uint32_t)HIST_POINTS * HIST_BUCKET));
      if (xx < gx || xx >= gx + gw) continue;
      for (int yy = gy; yy < gy + gh; yy += 4) lcd.drawFastVLine(xx, yy, 2, TFT_ORANGE);
    }
  }
  int px = -1, py = -1;
  uint16_t acc = C_ACCENT;
  for (int i = 0; i < HIST_POINTS; i++) {
    if (isnan(pts[i])) { px = -1; continue; }
    int xx = gx + i * gw / HIST_POINTS;
    int yy = gy + gh - 1 - (int)((pts[i] - mn) * (gh - 1) / (mx - mn));
    if (px >= 0) { lcd.drawLine(px, py, xx, yy, acc); if (!small) lcd.drawLine(px, py + 1, xx, yy + 1, acc); }
    else lcd.drawPixel(xx, yy, acc);
    px = xx; py = yy;
  }
}

// pagina con N grafici impilati a partire dal canale h0
static void drawCharts(uint8_t h0, bool full) {
  int w = lcd.width(), y0 = 25, H = lcd.height() - y0;
  int per = chartsPerPage(), nh = histChannelCount();
  int bh = H / per;
  if (full) lcd.fillRect(0, y0, w, H, C_BG);
  for (int k = 0; k < per; k++) {
    int h = h0 + k;
    if (h >= nh) break;
    if (full) drawChartBox(h, 0, y0 + k * bh, w, bh - 2);
    else drawChartTitle(h, 0, y0 + k * bh, w);
  }
}

// riquadro compatto per la pagina "valori + grafico"
static void drawMini(int slot, int idx, int x, int y, int w, int h, bool hl) {
  char v[16]; const char* sub = ""; uint16_t subCol = C_MUTED;
  if (idx < nChannels) tileText(idx, v, sizeof(v), sub, subCol); else v[0] = 0;
  if (subCol != C_MUTED) sub = "!";
  int8_t tr = idx < nChannels ? trendOf(idx) : 2;
  char key[112];
  snprintf(key, sizeof(key), "m%d|%d|%s|%s|%s|%u|%u|%d", hl, idx, idx < nChannels ? channels[idx].name : "", v, sub, subCol,
           idx < nChannels ? stateColor(channels[idx].state) : 0, tr);
  if (slot >= 0 && slot < 8 && shownSlot[slot] == key) return;
  if (slot >= 0 && slot < 8) shownSlot[slot] = key;
  buffered(x, y, w, h, [&](LovyanGFX& g, int ox, int oy) {
    g.fillRect(ox, oy, w, h, C_BG);
    g.fillRoundRect(ox + 1, oy + 1, w - 2, h - 2, 5, C_SURF);
    if (hl) g.drawRoundRect(ox + 1, oy + 1, w - 2, h - 2, 5, C_ACCENT);
    if (idx >= nChannels) return;
    Channel& c = channels[idx];
    g.setFont(&fonts::Font0); g.setTextDatum(top_left); g.setTextColor(C_MUTED, C_SURF);
    g.drawString(c.name, ox + 6, oy + 5);
    g.setFont(&fonts::FreeSansBold9pt7b); g.setTextDatum(bottom_left);
    g.setTextColor(stateColor(c.state), C_SURF);
    g.drawString(v, ox + 6, oy + h - 5);
    int vw = g.textWidth(v);
    g.setFont(&fonts::Font0); g.setTextColor(subCol, C_SURF);
    g.drawString(sub, ox + (subCol != C_MUTED ? 10 : 9) + vw, oy + h - 7);
    if (tr != 2) drawTrend(g, ox + w - 9, oy + 9, tr, C_MUTED, 3);
  });
}

static void drawLive(uint8_t h, bool full, bool chart) {
  int w = lcd.width(), y0 = 25;
  bool por = portrait();
  int cols = por ? 2 : 3, rows = por ? 3 : 2, th = por ? 40 : 46;
  int ci = chanOfHist(h);
  int group = ci >= 0 ? ci / 6 : 0;
  int tw = w / cols;
  if (full) lcd.fillRect(0, y0, w, rows * th, C_BG);
  for (int k = 0; k < cols * rows; k++) {
    int idx = group * 6 + k;
    int x = (k % cols) * tw, y = y0 + (k / cols) * th;
    if (idx >= nChannels) { if (full) lcd.fillRect(x, y, tw, th, C_BG); continue; }
    drawMini(k, idx, x, y, tw, th, idx == ci);
  }
  int cy = y0 + rows * th + 2;
  if (full || chart) drawChartBox(h, 0, cy, w, lcd.height() - cy);
}

static int statusRow = 0;
static void line(int& y, const char* k, const char* v, uint16_t col = 0) {
  int cx = portrait() ? 78 : 112, w = lcd.width();
  char key[112]; snprintf(key, sizeof(key), "%s|%s|%u", k, v, col);
  int slot = statusRow++;
  if (slot < 8 && shownSlot[slot] == key) { y += 20; return; }
  if (slot < 8) shownSlot[slot] = key;
  buffered(0, y, w, 20, [&](LovyanGFX& g, int ox, int oy) {
    g.fillRect(ox, oy, w, 20, C_BG);
    g.setFont(&fonts::Font2); g.setTextDatum(top_left);
    g.setTextColor(C_MUTED, C_BG); g.drawString(k, ox + 8, oy);
    g.setTextColor(col ? col : C_TEXT, C_BG); g.drawString(v, ox + cx, oy);
  });
  y += 20;
}

static void drawStatus(bool full) {
  int w = lcd.width();
  if (full) lcd.fillRect(0, 25, w, lcd.height() - 25, C_BG);
  statusRow = 0;
  lcd.setFont(&fonts::Font2);
  int y = 32;
  char b[64];
  if (netConnected()) snprintf(b, sizeof(b), "%s  %s", netSsid(), netIp().c_str());
  else if (netIsAP()) snprintf(b, sizeof(b), "%s %s", T("ap_mode"), netIp().c_str());
  else strcpy(b, T("offline"));
  line(y, T("wifi"), b);
  snprintf(b, sizeof(b), "http://%s.local", netHostname()); line(y, "", b);
  int bad = 0; for (int i = 0; i < nSensorsRt; i++) if (!sensors[i].ok) bad++;
  snprintf(b, sizeof(b), "%d (%d %s)", nSensorsRt, bad, T("errors")); line(y, T("sensors"), b);
  snprintf(b, sizeof(b), "%u KB", (unsigned)(logSize() / 1024)); line(y, T("log"), b);
  uint32_t up = millis() / 1000;
  snprintf(b, sizeof(b), "%lud %02lu:%02lu", (unsigned long)(up / 86400), (unsigned long)(up / 3600 % 24), (unsigned long)(up / 60 % 60)); line(y, T("uptime"), b);
  snprintf(b, sizeof(b), "%s %s", PRODUCT_NAME, FW_VERSION); line(y, "FW", b);
  line(y, time(nullptr) < 1700000000 ? T("waiting_time") : "", "", TFT_YELLOW);
}

// pagina "valore grande": un canale a tutto schermo, leggibile da lontano
static void drawBig(int idx, bool full) {
  int w = lcd.width(), y0 = 25, H = lcd.height() - y0;
  if (idx >= nChannels) return;
  if (full) lcd.fillRect(0, y0, w, H, C_BG);
  char v[16]; const char* sub = ""; uint16_t subCol = C_MUTED;
  tileText(idx, v, sizeof(v), sub, subCol);
  int8_t tr = trendOf(idx);
  char mm[40] = ""; float mn, mx;
  if (todayMinMax(idx, mn, mx)) snprintf(mm, sizeof(mm), "min %.*f   max %.*f", channels[idx].decimals, mn, channels[idx].decimals, mx);
  char key[128]; snprintf(key, sizeof(key), "B%d|%s|%s|%u|%d|%s|%u", idx, v, sub, subCol, tr, mm, stateColor(channels[idx].state));
  if (shownSlot[0] == key) return;
  shownSlot[0] = key;
  // il valore si disegna in memoria in una fascia centrale (meno RAM dell'intera pagina)
  Channel& c = channels[idx];
  if (full) {
    lcd.setTextDatum(top_center); lcd.setFont(&fonts::Font4); lcd.setTextColor(C_MUTED, C_BG);
    lcd.drawString(c.name, w / 2, y0 + 8);
  }
  int bandY = y0 + 36, bandH = H - 36 - 22;
  buffered(0, bandY, w, bandH, [&](LovyanGFX& g, int ox, int oy) {
    g.fillRect(ox, oy, w, bandH, C_BG);
    g.setFont(&fonts::FreeSansBold24pt7b); g.setTextSize(2); g.setTextDatum(middle_center);
    g.setTextColor(stateColor(c.state), C_BG);
    int cy = oy + bandH / 2 - 14;
    g.drawString(v, ox + w / 2, cy);
    int vw = g.textWidth(v);
    g.setTextSize(1);
    g.setFont(&fonts::Font4); g.setTextColor(subCol, C_BG); g.setTextDatum(top_center);
    g.drawString(sub, ox + w / 2, cy + 40);
    if (tr != 2) drawTrend(g, ox + min(w - 14, w / 2 + vw / 2 + 16), cy, tr, C_MUTED, 9);
  });
  lcd.fillRect(0, lcd.height() - 22, w, 22, C_BG);
  if (mm[0]) { lcd.setFont(&fonts::Font2); lcd.setTextColor(C_MUTED, C_BG); lcd.setTextDatum(bottom_center); lcd.drawString(mm, w / 2, lcd.height() - 4); }
}

// --- eventi: area di tocco, elenco da scegliere, conferma con "annulla"
#define EV_AREA 40
static bool evMenuOn = false;
static bool evMenuArmed = false;              // l'elenco accetta tocchi solo dopo che il dito e' stato sollevato
static uint32_t evMenuSince = 0;
static char toastText[40] = "";
static bool toastUndo = false;
static uint32_t toastUntil = 0;
static bool evAreaOn() {
  return cfg.ev.area && eventsDefined() > 0 && cfg.setup_done && nPages && pages[curPage].kind != PG_SETUP;
}
static bool inEvArea(int x, int y) { return evAreaOn() && x >= lcd.width() - EV_AREA && y >= lcd.height() - EV_AREA; }
static void drawEvIcon() {
  if (!evAreaOn() || toastUntil) return;
  int cx = lcd.width() - 20, cy = lcd.height() - 20;
  lcd.fillCircle(cx, cy, 15, C_SURF);
  lcd.drawCircle(cx, cy, 15, TFT_ORANGE); lcd.drawCircle(cx, cy, 14, TFT_ORANGE);
  lcd.fillRoundRect(cx - 2, cy - 9, 4, 11, 1, TFT_ORANGE);
  lcd.fillCircle(cx, cy + 6, 2, TFT_ORANGE);
}
static void drawToast() {
  if (!toastUntil) return;
  int w = lcd.width(), h = lcd.height(), y = h - 28;
  lcd.fillRect(0, y, w, 28, TFT_ORANGE);
  lcd.setFont(&fonts::Font2); lcd.setTextColor(TFT_BLACK, TFT_ORANGE);
  lcd.setTextDatum(middle_left); lcd.drawString(toastText, 8, y + 14);
  if (toastUndo) { lcd.setTextDatum(middle_right); lcd.drawString(T("ev_undo"), w - 8, y + 14); }
}
static void drawOverlays() { drawEvIcon(); drawToast(); }
static int evMenuRows() { return eventsDefined() + 1; }     // + "annulla"
static void evMenuGeom(int& top, int& rh) { top = 24; rh = min(48, (int)((lcd.height() - top - 4) / evMenuRows())); }
static void drawEvMenu() {
  int w = lcd.width(), top, rh;
  evMenuGeom(top, rh);
  lcd.fillScreen(C_BG);
  lcd.setFont(&fonts::Font2); lcd.setTextDatum(top_center); lcd.setTextColor(C_ACCENT, C_BG);
  lcd.drawString(T("ev_title"), w / 2, 4);
  int n = evMenuRows();
  for (int r = 0; r < n; r++) {
    int y = top + r * rh;
    bool cancel = r == n - 1;
    uint16_t bg = cancel ? C_SURF : C_LINE;
    lcd.fillRoundRect(8, y + 2, w - 16, rh - 4, 6, bg);
    lcd.setFont(&fonts::Font4); lcd.setTextDatum(middle_center); lcd.setTextColor(cancel ? C_MUTED : C_TEXT, bg);
    lcd.drawString(cancel ? T("cancel") : cfg.ev.names[eventsNth(r)], w / 2, y + rh / 2);
  }
}
// scelta nell'elenco. L'angolo del "!" resta zona morta (li' c'era il dito della pressione lunga) e un tocco
// fuori dai pulsanti non fa nulla: l'elenco si chiude solo con "Annulla", con una scelta o dopo 15 s
static void evMenuTap(int x, int y) {
  if (x >= lcd.width() - EV_AREA && y >= lcd.height() - EV_AREA) return;
  int top, rh; evMenuGeom(top, rh);
  int n = evMenuRows();
  if (y < top || y >= top + n * rh) return;
  int r = (y - top) / rh;
  evMenuOn = false;
  uiBegin();
  if (r < n - 1) eventsMark(eventsNth(r), true);
}
static void openEvMenu() {
  if (eventsDefined() == 1) { eventsMark(eventsNth(0), true); return; }   // un solo evento: segnato subito
  evMenuOn = true; evMenuArmed = false; evMenuSince = millis();
  drawEvMenu();
}
void uiEventMarked(const char* name, bool undoable) {
  if (!lcdOk) return;
  snprintf(toastText, sizeof(toastText), "%s: %s", T("ev_marked"), name);
  toastUndo = undoable;
  toastUntil = millis() + (undoable ? 10000 : 3000);
  wake();
  if (!evMenuOn && !accessOn && !testMode) drawToast();
}

// --- avanzamento dell'aggiornamento via web
void displayOtaProgress(int pct) {
  if (!lcdOk) return;
  static int last = -2;
  int w = lcd.width(), h = lcd.height();
  if (pct < 0) { last = -2; uiBegin(); return; }
  if (last < 0) {
    wake();
    lcd.fillScreen(C_BG);
    lcd.setFont(&fonts::Font4); lcd.setTextDatum(middle_center); lcd.setTextColor(C_ACCENT, C_BG);
    lcd.drawString(T("ota_running"), w / 2, h / 2 - 30);
    lcd.drawRect(20, h / 2, w - 40, 18, C_LINE);
  }
  if (pct == last) return;
  last = pct;
  lcd.fillRect(22, h / 2 + 2, (w - 44) * constrain(pct, 0, 100) / 100, 14, C_ACCENT);
  char b[8]; snprintf(b, sizeof(b), "%d%%", pct);
  lcd.setFont(&fonts::Font2); lcd.setTextDatum(top_center); lcd.setTextColor(C_TEXT, C_BG);
  lcd.fillRect(w / 2 - 30, h / 2 + 24, 60, 16, C_BG);
  lcd.drawString(b, w / 2, h / 2 + 24);
}

static void drawSetup() {
  int w = lcd.width();
  lcd.fillRect(0, 25, w, lcd.height() - 25, C_BG);
  lcd.setTextDatum(top_center);
  lcd.setFont(&fonts::Font4); lcd.setTextColor(C_ACCENT, C_BG);
  lcd.drawString(T("setup"), w / 2, 32);
  lcd.setFont(&fonts::Font2); lcd.setTextColor(C_MUTED, C_BG);
  lcd.drawString(T("setup_hint"), w / 2, 64);
  int y = 84;
  lcd.setTextDatum(top_left);
  auto row = [&](const char* k, const char* v, uint16_t c) {
    lcd.setFont(&fonts::Font2); lcd.setTextColor(C_MUTED, C_BG); lcd.drawString(k, 16, y);
    lcd.setFont(&fonts::Font4); lcd.setTextColor(c, C_BG); lcd.drawString(v, 16, y + 15);
    y += 40;
  };
  row(T("network"), netApName(), C_TEXT);
  row(T("password"), apPass, TFT_YELLOW);
  row(T("admin_pass"), adminPass, TFT_YELLOW);
  lcd.setFont(&fonts::Font2); lcd.setTextColor(C_MUTED, C_BG);
  char b[48]; snprintf(b, sizeof(b), "%s http://%s", T("open"), netIsAP() ? "192.168.4.1" : netIp().c_str());
  lcd.drawString(b, 16, y);
}

static void drawPage(bool full) {
  if (!lcdOk || testMode || accessOn || evMenuOn) return;
  if (full) forgetShown();
  drawHeader(full);
  Page& p = pages[curPage];
  switch (p.kind) {
    case PG_SETUP:  if (full) drawSetup(); break;
    case PG_VALUES: drawValues(p.arg, full); break;
    case PG_CHART:  drawCharts(p.arg, full || graphDirty); break;
    case PG_LIVE:   drawLive(p.arg, full, graphDirty); break;
    case PG_STATUS: drawStatus(full); break;
    case PG_BIG:    drawBig(p.arg, full); break;
  }
  drawOverlays();
}

void uiBegin() {
  if (!lcdOk) return;
  buildPages();
  lcd.fillScreen(C_BG);
  pageSince = millis();
  drawPage(true);
}

// --- schermata di accesso dal tasto BOOT
static void wifiEsc(String& o, const char* t) { for (; *t; t++) { if (strchr("\\;,:\"", *t)) o += '\\'; o += *t; } }

static void drawAccess() {
  int w = lcd.width(), h = lcd.height();
  bool land = w > h;
  lcd.fillScreen(C_BG);
  lcd.setFont(&fonts::Font2); lcd.setTextDatum(top_center); lcd.setTextColor(C_ACCENT, C_BG);
  lcd.drawString(T(accessPage == 0 ? "acc_wifi" : "acc_page"), w / 2, 4);
  String q;
  if (accessPage == 0) { q = "WIFI:T:WPA;S:"; wifiEsc(q, netApName()); q += ";P:"; wifiEsc(q, apPass); q += ";;"; }
  else q = "http://192.168.4.1/";
  int qs = land ? 160 : 180;
  int qx = land ? 12 : (w - qs) / 2, qy = 30;
  lcd.fillRect(qx - 6, qy - 6, qs + 12, qs + 12, TFT_WHITE);       // margine chiaro: i telefoni lo richiedono
  lcd.qrcode(q.c_str(), qx, qy, qs, 2);
  int tx = land ? qx + qs + 14 : 12, ty = land ? 34 : qy + qs + 14;
  auto kv = [&](const char* k, const char* v, uint16_t c) {
    lcd.setTextDatum(top_left);
    lcd.setFont(&fonts::Font0); lcd.setTextColor(C_MUTED, C_BG); lcd.drawString(k, tx, ty); ty += 10;
    lcd.setFont(&fonts::Font2); lcd.setTextColor(c, C_BG); lcd.drawString(v, tx, ty); ty += 20;
  };
  if (accessPage == 0) {
    kv(T("network"), netApName(), C_TEXT);
    kv(T("password"), apPass, TFT_YELLOW);
  } else {
    kv(T("acc_url"), "http://192.168.4.1", C_TEXT);
    if (netConnected()) { kv(T("wifi"), netIp().c_str(), C_TEXT); }
    if (cfg.qr_open) { kv(T("acc_admin"), "admin", C_TEXT); kv(T("password"), adminPass, TFT_YELLOW); }
    else {
      // a capo sulle parole: a destra del QR lo spazio e' stretto
      lcd.setFont(&fonts::Font0); lcd.setTextColor(C_MUTED, C_BG); lcd.setTextDatum(top_left);
      int maxW = w - tx - 6;
      String txt = T("acc_closed"), ln;
      int i = 0;
      while (i <= (int)txt.length()) {
        int sp = txt.indexOf(' ', i); if (sp < 0) sp = txt.length();
        String word = txt.substring(i, sp);
        String cand = ln.length() ? ln + " " + word : word;
        if (ln.length() && lcd.textWidth(cand) > maxW) { lcd.drawString(ln, tx, ty); ty += 10; ln = word; }
        else ln = cand;
        i = sp + 1;
      }
      if (ln.length()) { lcd.drawString(ln, tx, ty); ty += 10; }
    }
  }
  lcd.setFont(&fonts::Font0); lcd.setTextDatum(bottom_center); lcd.setTextColor(C_MUTED, C_BG);
  lcd.drawString(T("acc_hint"), w / 2, h - 3);
}

static void accessClose() { accessOn = false; uiBegin(); }

// pressione del tasto BOOT (dal ciclo principale): lunga = apre la schermata di accesso,
// qualsiasi pressione con la schermata aperta = pagina successiva
void uiBootPress(bool longPress) {
  if (!lcdOk || testMode) return;
  if (idleNow && !longPress) { wake(); return; }            // display spento: la pressione lo riaccende soltanto
  wake();
  if (accessOn) { accessPage = (accessPage + 1) % 2; accessSince = millis(); drawAccess(); return; }
  if (!longPress) return;
  netStartApTemp(15UL * 60 * 1000);
  accessOn = true; accessPage = 0; accessSince = millis();
  drawAccess();
}

// pagina che mostra il canale ci (per il risveglio in allarme)
static int pageOfChannel(int ci) {
  for (int k = 0; k < nPages; k++) {
    Page& p = pages[k];
    if (p.kind == PG_BIG && p.arg == ci) return k;
    if (p.kind == PG_VALUES && p.arg == ci / 6) return k;
    if (p.kind == PG_LIVE && chanOfHist(p.arg) == ci) return k;
  }
  for (int k = 0; k < nPages; k++) if (pages[k].kind == PG_LIVE && chanOfHist(pages[k].arg) / 6 == ci / 6) return k;
  return -1;
}

void uiNotifyData() {
  dataDirty = true;
  // ingresso in attenzione/allarme: bip (solo allarme) e risveglio sulla pagina del canale
  static ChState prev[MAX_CHANNELS];
  static bool init = false;
  int wakeCh = -1; bool beep = false;
  for (int i = 0; i < nChannels; i++) {
    ChState st = channels[i].state;
    if (init && (st == ST_WARN || st == ST_ALARM) && (prev[i] == ST_OK || (prev[i] == ST_WARN && st == ST_ALARM))) {
      if (wakeCh < 0 || st == ST_ALARM) wakeCh = i;
      if (st == ST_ALARM) beep = true;
    }
    prev[i] = st;
  }
  init = true;
  if (beep && cfg.beep.on) boardBeep(3);
  if (wakeCh >= 0 && cfg.disp.wake_alarm && lcdOk && !testMode && !accessOn && !evMenuOn) {
    wake();
    int pg = pageOfChannel(wakeCh);
    if (pg >= 0 && pg != curPage) { curPage = pg; pageSince = millis(); pauseUntil = millis() + 60000; drawPage(true); }
  }
}

void uiNotifyGraph() { graphDirty = true; }

void uiLoop() {
  if (!lcdOk || testMode) return;
  uint32_t ms = millis();
  if (accessOn) {
    // si chiude con un tocco o da sola dopo 60 s
    int16_t ax, ay;
    static uint32_t lastPollA = 0;
    if (ms - lastPollA > 50) { lastPollA = ms; if (ms - accessSince > 800 && touchRead(ax, ay)) { lastTouch = ms; accessClose(); return; } }
    if (ms - accessSince > 60000) accessClose();
    return;
  }
  // touch: pressione e rilascio (con antirimbalzo del rilascio). Un tocco = pagina successiva e pausa
  // dello scorrimento per 60 s; con il display spento o attenuato il primo tocco lo riaccende soltanto;
  // tenuto ~1 s sull'area degli eventi apre l'elenco; un tocco sulla barra di conferma annulla l'evento.
  static bool tDown = false, tLong = false, tSwallow = false, tArmed = false;
  static uint32_t tDownAt = 0, tUpAt = 0, lastPoll = 0;
  static int16_t tX = 0, tY = 0;
  if (ms - lastPoll > 25) {
    lastPoll = ms;
    int16_t x, y;
    bool d = touchRead(x, y);
    if (d) {
      tUpAt = 0;
      if (!tDown) {
        tDown = true; tDownAt = ms; tX = x; tY = y; tLong = false; tSwallow = false; tArmed = evMenuArmed;
        if (idleNow) { wake(); tSwallow = true; }
        lastActivity = ms;
      }
      if (!tSwallow && !tLong && !evMenuOn && inEvArea(tX, tY) && ms - tDownAt >= 900) { tLong = true; openEvMenu(); }
    } else if (evMenuOn && !evMenuArmed && !tDown && tUpAt && ms - tUpAt >= 500) {
      evMenuArmed = true;                      // dito sollevato da 500 ms: ora l'elenco accetta la scelta
    } else if (tDown) {
      if (!tUpAt) tUpAt = ms;
      if (ms - tUpAt >= 80) {
        tDown = false;
        if (!tSwallow && !tLong && ms - lastTouch > 150) {
          lastTouch = ms;
          // la pressione lunga che ha aperto l'elenco (o un suo rimbalzo) finirebbe su "Annulla", in basso
          if (evMenuOn) { if (tArmed) evMenuTap(tX, tY); return; }
          if (toastUntil && toastUndo && tY >= lcd.height() - 28) {
            eventsUndo(); toastUntil = 0; drawPage(true); return;
          }
          curPage = (curPage + 1) % nPages; pageSince = ms; pauseUntil = ms + 60000;
          drawPage(true);
          return;
        }
      }
    }
  }
  // millis() e non "ms": evMenuSince puo' essere stato preso in questo stesso giro, dopo "ms" (e "ms - evMenuSince"
  // diventava un numero enorme, chiudendo l'elenco appena aperto)
  if (evMenuOn) { if ((int32_t)(millis() - evMenuSince) > 15000) { evMenuOn = false; uiBegin(); } return; }
  if (toastUntil && (int32_t)(ms - toastUntil) > 0) { toastUntil = 0; drawPage(true); }
  // inattivita' e notte, controllate una volta al secondo
  static uint32_t lastBr = 0;
  if (ms - lastBr > 1000) {
    lastBr = ms;
    if (!lastActivity) lastActivity = ms;
    idleNow = cfg.disp.idle_min && (int32_t)(ms - lastActivity) > (int32_t)(cfg.disp.idle_min * 60000UL);
    applyBright();
  }
  // scorrimento automatico (la pagina di stato si puo' escludere)
  if (cfg.disp.page_s && ms > pauseUntil && ms - pageSince > cfg.disp.page_s * 1000UL && nPages > 1) {
    uint8_t nx = curPage;
    for (int k = 0; k < nPages; k++) {
      nx = (nx + 1) % nPages;
      if (pages[nx].kind != PG_STATUS || cfg.disp.status_rot) break;
    }
    curPage = nx; pageSince = ms;
    drawPage(true);
    return;
  }
  if (graphDirty) {
    PageKind k = pages[curPage].kind;
    if (k == PG_CHART || k == PG_LIVE) drawPage(false);
    graphDirty = false; dataDirty = false;
  }
  if (dataDirty) {
    dataDirty = false;
    drawPage(false);
  }
  if (ms - lastHeader > 1000) { lastHeader = ms; drawHeader(); }
}
