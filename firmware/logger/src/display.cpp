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
void displaySetBrightness(uint8_t b) { if (lcdOk) lcd.setBrightness(b); }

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

// ---------------------------------------------------------------- UI
enum PageKind : uint8_t { PG_SETUP, PG_VALUES, PG_CHART, PG_STATUS };
struct Page { PageKind kind; uint8_t arg; };
static Page pages[16];
static uint8_t nPages = 0, curPage = 0;
static uint32_t pageSince = 0, pauseUntil = 0, lastHeader = 0, lastTouch = 0;
static bool dataDirty = false, graphDirty = false;

static void buildPages() {
  nPages = 0;
  if (!cfg.setup_done) pages[nPages++] = { PG_SETUP, 0 };
  int nVis = 0;
  for (int i = 0; i < nChannels; i++) nVis++;
  int vp = (nVis + 5) / 6;
  if (vp == 0) vp = 1;
  for (int i = 0; i < vp && nPages < 10; i++) pages[nPages++] = { PG_VALUES, (uint8_t)i };
  for (int h = 0; h < histChannelCount() && h < 4 && nPages < 15; h++) pages[nPages++] = { PG_CHART, (uint8_t)h };
  pages[nPages++] = { PG_STATUS, 0 };
  if (curPage >= nPages) curPage = 0;
}

static uint16_t stateColor(ChState s) {
  switch (s) { case ST_WARN: return TFT_YELLOW; case ST_ALARM: return TFT_RED; case ST_NA: return TFT_DARKGREY; default: return TFT_WHITE; }
}

static void drawHeader() {
  lcd.fillRect(0, 0, lcd.width(), 22, 0x18E3);
  lcd.setFont(&fonts::Font2); lcd.setTextDatum(middle_left); lcd.setTextColor(TFT_WHITE, 0x18E3);
  lcd.drawString(cfg.name, 4, 11);
  time_t now = time(nullptr);
  char b[16] = "--:--";
  if (now > 1700000000) { struct tm tmv; localtime_r(&now, &tmv); strftime(b, sizeof(b), "%H:%M", &tmv); }
  lcd.setTextDatum(middle_right);
  lcd.drawString(b, lcd.width() - 18, 11);
  uint16_t dot = netConnected() ? TFT_GREEN : (netIsAP() ? TFT_CYAN : TFT_RED);
  lcd.fillCircle(lcd.width() - 8, 11, 4, dot);
  // indicatore pagina
  for (int i = 0; i < nPages; i++) lcd.fillCircle(lcd.width() / 2 - nPages * 4 + i * 8 + 4, 18, 2, i == curPage ? TFT_WHITE : TFT_DARKGREY);
}

static void drawTile(int idx, int x, int y, int w, int h) {
  lcd.fillRect(x + 2, y + 2, w - 4, h - 4, 0x10A2);
  if (idx >= nChannels) return;
  Channel& c = channels[idx];
  lcd.setFont(&fonts::Font2); lcd.setTextDatum(top_left); lcd.setTextColor(TFT_LIGHTGREY, 0x10A2);
  lcd.drawString(c.name, x + 8, y + 6);
  char v[16];
  if (c.valid) snprintf(v, sizeof(v), "%.*f", c.decimals, c.value); else strcpy(v, "--");
  lcd.setFont(&fonts::FreeSansBold18pt7b); lcd.setTextColor(stateColor(c.state), 0x10A2);
  lcd.setTextDatum(bottom_left);
  lcd.drawString(v, x + 8, y + h - 8);
  int vw = lcd.textWidth(v);
  lcd.setFont(&fonts::Font2); lcd.setTextColor(TFT_LIGHTGREY, 0x10A2);
  lcd.drawString(c.unit, x + 12 + vw, y + h - 12);
}

static void drawValues(uint8_t page, bool full) {
  int x0 = 0, y0 = 24, w = lcd.width(), h = lcd.height() - y0;
  if (full) lcd.fillRect(0, y0, w, h, TFT_BLACK);
  if (nChannels == 0) {
    lcd.setFont(&fonts::Font4); lcd.setTextDatum(middle_center); lcd.setTextColor(TFT_WHITE, TFT_BLACK);
    lcd.drawString(T("no_sensors"), w / 2, y0 + h / 2 - 14);
    lcd.setFont(&fonts::Font2); lcd.setTextColor(TFT_LIGHTGREY, TFT_BLACK);
    lcd.drawString(T("check_cable"), w / 2, y0 + h / 2 + 16);
    return;
  }
  int tw = w / 2, th = h / 3;
  for (int k = 0; k < 6; k++) {
    int idx = page * 6 + k;
    if (idx >= nChannels) { if (full) lcd.fillRect(x0 + (k % 2) * tw, y0 + (k / 2) * th, tw, th, TFT_BLACK); continue; }
    drawTile(idx, x0 + (k % 2) * tw, y0 + (k / 2) * th, tw, th);
  }
}

static void drawChart(uint8_t h) {
  int w = lcd.width(), H = lcd.height();
  lcd.fillRect(0, 24, w, H - 24, TFT_BLACK);
  int ci = -1;
  for (int i = 0; i < nChannels; i++) if (!strcmp(channels[i].id, histChannelId(h))) ci = i;
  if (ci < 0) return;
  Channel& c = channels[ci];
  static float pts[HIST_POINTS];
  uint32_t lastB;
  histGet(h, pts, lastB);
  float mn = 1e9, mx = -1e9;
  for (int i = 0; i < HIST_POINTS; i++) if (!isnan(pts[i])) { mn = min(mn, pts[i]); mx = max(mx, pts[i]); }
  lcd.setFont(&fonts::Font2); lcd.setTextDatum(top_left); lcd.setTextColor(TFT_WHITE, TFT_BLACK);
  char t[64];
  snprintf(t, sizeof(t), "%s [%s] - %s", c.name, c.unit, T("last24h"));
  lcd.drawString(t, 4, 26);
  int gx = 34, gy = 46, gw = w - gx - 4, gh = H - gy - 16;
  lcd.drawRect(gx - 1, gy - 1, gw + 2, gh + 2, TFT_DARKGREY);
  if (mn > mx) {
    lcd.setTextDatum(middle_center); lcd.drawString(T("no_data"), gx + gw / 2, gy + gh / 2);
    return;
  }
  if (mx - mn < 0.5f) { mn -= 0.25f; mx += 0.25f; }
  float pad = (mx - mn) * 0.08f; mn -= pad; mx += pad;
  lcd.setFont(&fonts::Font0); lcd.setTextColor(TFT_LIGHTGREY, TFT_BLACK); lcd.setTextDatum(middle_right);
  for (int k = 0; k <= 4; k++) {
    float v = mx - (mx - mn) * k / 4; int y = gy + gh * k / 4;
    snprintf(t, sizeof(t), "%.*f", (mx - mn) < 10 ? 1 : 0, v);
    lcd.drawString(t, gx - 3, y);
    if (k > 0 && k < 4) for (int x = gx; x < gx + gw; x += 4) lcd.drawPixel(x, y, 0x31A6);
  }
  // tacche delle ore: ogni 6 h
  lcd.setTextDatum(top_center);
  for (int i = 0; i < HIST_POINTS; i++) {
    time_t ts = (time_t)(lastB - (HIST_POINTS - 1 - i)) * HIST_BUCKET;
    if (ts % 21600) continue;
    struct tm tmv; localtime_r(&ts, &tmv);
    int x = gx + i * gw / HIST_POINTS;
    for (int y = gy; y < gy + gh; y += 3) lcd.drawPixel(x, y, 0x31A6);
    snprintf(t, sizeof(t), "%02d", tmv.tm_hour);
    lcd.drawString(t, x, gy + gh + 4);
  }
  int px = -1, py = -1;
  for (int i = 0; i < HIST_POINTS; i++) {
    if (isnan(pts[i])) { px = -1; continue; }
    int x = gx + i * gw / HIST_POINTS;
    int y = gy + gh - 1 - (int)((pts[i] - mn) * (gh - 1) / (mx - mn));
    if (px >= 0) lcd.drawLine(px, py, x, y, TFT_ORANGE); else lcd.drawPixel(x, y, TFT_ORANGE);
    px = x; py = y;
  }
}

static void line(int& y, const char* k, const char* v) {
  lcd.setTextDatum(top_left); lcd.setTextColor(TFT_LIGHTGREY, TFT_BLACK); lcd.drawString(k, 8, y);
  lcd.setTextColor(TFT_WHITE, TFT_BLACK); lcd.drawString(v, 120, y);
  y += 20;
}

static void drawStatus() {
  int w = lcd.width();
  lcd.fillRect(0, 24, w, lcd.height() - 24, TFT_BLACK);
  lcd.setFont(&fonts::Font2);
  int y = 30;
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
  if (time(nullptr) < 1700000000) { lcd.setTextColor(TFT_YELLOW, TFT_BLACK); lcd.drawString(T("waiting_time"), 8, y); }
}

static void drawSetup() {
  int w = lcd.width();
  lcd.fillRect(0, 24, w, lcd.height() - 24, TFT_BLACK);
  lcd.setTextDatum(top_center);
  lcd.setFont(&fonts::Font4); lcd.setTextColor(TFT_CYAN, TFT_BLACK);
  lcd.drawString(T("setup"), w / 2, 30);
  lcd.setFont(&fonts::Font2); lcd.setTextColor(TFT_LIGHTGREY, TFT_BLACK);
  lcd.drawString(T("setup_hint"), w / 2, 62);
  int y = 88;
  lcd.setTextDatum(top_left);
  lcd.setTextColor(TFT_LIGHTGREY, TFT_BLACK); lcd.drawString(T("network"), 16, y);
  lcd.setFont(&fonts::Font4); lcd.setTextColor(TFT_WHITE, TFT_BLACK); lcd.drawString(netApName(), 16, y + 16);
  y += 50;
  lcd.setFont(&fonts::Font2); lcd.setTextColor(TFT_LIGHTGREY, TFT_BLACK); lcd.drawString(T("password"), 16, y);
  lcd.setFont(&fonts::Font4); lcd.setTextColor(TFT_YELLOW, TFT_BLACK); lcd.drawString(adminPass, 16, y + 16);
  y += 50;
  lcd.setFont(&fonts::Font2); lcd.setTextColor(TFT_LIGHTGREY, TFT_BLACK);
  char b[48]; snprintf(b, sizeof(b), "%s http://%s", T("open"), netIsAP() ? "192.168.4.1" : netIp().c_str());
  lcd.drawString(b, 16, y);
}

static void drawPage(bool full) {
  if (!lcdOk || testMode) return;
  drawHeader();
  Page& p = pages[curPage];
  switch (p.kind) {
    case PG_SETUP:  if (full) drawSetup(); break;
    case PG_VALUES: drawValues(p.arg, full); break;
    case PG_CHART:  if (full || graphDirty) drawChart(p.arg); break;
    case PG_STATUS: drawStatus(); break;
  }
}

void uiBegin() {
  if (!lcdOk) return;
  buildPages();
  lcd.fillScreen(TFT_BLACK);
  pageSince = millis();
  drawPage(true);
}

void uiNotifyData() { dataDirty = true; }
void uiNotifyGraph() { graphDirty = true; }

void uiLoop() {
  if (!lcdOk || testMode) return;
  uint32_t ms = millis();
  // touch: un tocco = pagina successiva, e pausa dello scorrimento automatico per 60 s
  int16_t tx, ty;
  static uint32_t lastPoll = 0;
  bool poll = ms - lastPoll > 50;
  if (poll) lastPoll = ms;
  if (poll && ms - lastTouch > 400 && touchRead(tx, ty)) {
    lastTouch = ms;
    curPage = (curPage + 1) % nPages; pageSince = ms; pauseUntil = ms + 60000;
    drawPage(true);
    return;
  }
  if (cfg.disp.page_s && ms > pauseUntil && ms - pageSince > cfg.disp.page_s * 1000UL && nPages > 1) {
    // la pagina di setup resta finche' il setup non e' fatto, ma lascia scorrere le altre
    curPage = (curPage + 1) % nPages; pageSince = ms;
    drawPage(true);
    return;
  }
  if (dataDirty) {
    dataDirty = false;
    if (pages[curPage].kind == PG_VALUES || pages[curPage].kind == PG_STATUS) drawPage(false);
  }
  if (graphDirty && pages[curPage].kind == PG_CHART) { drawPage(false); graphDirty = false; }
  if (ms - lastHeader > 1000) { lastHeader = ms; drawHeader(); }
}
