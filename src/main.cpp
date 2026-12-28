#include <Arduino.h>
#include <Preferences.h>
#include <WiFi.h>
#include <time.h>
#include "display.h"
#include "ota.h"
#include "provider.h"
#include "seasons.h"
#include "stage.h"
#include "store.h"
#include "touch.h"
#include "web.h"
#include "wifisetup.h"

constexpr uint32_t REFRESH_MS = 30000, INFO_MS = 5000, CONNECT_MS = 15000;
constexpr int PER_STOP = 20;

enum class State { WIFI_SETUP, BOARD, INFO };
static State state;
static Settings settings;
volatile bool refreshNow = true;
static volatile bool settingsChanged = false;

static Departure perStop[MAX_STOPS][PER_STOP];  // last good result per stop
static int perStopCount[MAX_STOPS];
static bool perStopOk[MAX_STOPS];
static Departure all[MAX_STOPS * PER_STOP];
static int allCount = 0;
static bool everFetched = false, lastFetchOk = false;
static uint32_t lastFetch = 0, infoStart = 0, offlineSince = 0, lastReconnect = 0;
static long drawnMinute = -1;
static bool ntpStarted = false;
static int brightness = BRIGHT_LEVELS;

static void loadBrightness() {
  Preferences p;
  p.begin("disp", true);
  brightness = constrain(p.getInt("lvl", BRIGHT_LEVELS), 1, BRIGHT_LEVELS);
  p.end();
  setBacklight(brightness);
}

static void saveBrightness() {
  Preferences p;
  p.begin("disp", false);
  p.putInt("lvl", brightness);
  p.end();
}

static bool clockReady() { return time(nullptr) > 1735689600; }  // >= 2025

static long nowMinutes(char* hhmm) {
  time_t t = time(nullptr);
  struct tm tm;
  localtime_r(&t, &tm);
  if (hhmm) snprintf(hhmm, 6, "%02d:%02d", tm.tm_hour, tm.tm_min);
  return localMinutes(tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday, tm.tm_hour, tm.tm_min);
}

static void fetch() {
  static Departure buf[PER_STOP];  // static: keep off the 8 KB loop stack
  bool allOk = true;
  for (int i = 0; i < settings.count; i++) {
    if (!*settings.stops[i].lines) {  // no line ticked = show nothing from this stop (user decision)
      perStopCount[i] = 0;
      perStopOk[i] = true;
      continue;
    }
    uint32_t t = millis();
    int got = providerBoard(providerById(settings.provider), settings.stops[i].lid, settings.stops[i].lines, buf, PER_STOP);
    Serial.printf("stop %d: %d in %u ms\n", i, got, unsigned(millis() - t));
    webLoop();  // keep the web UI responsive between slow requests
    if (got < 0) {
      allOk = false;  // keep that stop's previous departures
      continue;
    }
    for (int k = 0; k < got; k++) {
      hideWords(buf[k].dest, settings.hide);
      buf[k].walk = settings.stops[i].walk;
      buf[k].car = carFor(settings.provider, buf[k].line, buf[k].kind, buf[k].op);
    }
    memcpy(perStop[i], buf, sizeof(Departure) * got);
    perStopCount[i] = got;
    perStopOk[i] = true;
  }
  const Departure* lists[MAX_STOPS];
  int counts[MAX_STOPS];
  bool any = false;
  for (int i = 0; i < settings.count; i++) lists[i] = perStop[i], counts[i] = perStopOk[i] ? perStopCount[i] : 0, any |= perStopOk[i];
  allCount = mergeDepartures(lists, counts, settings.count, all, MAX_STOPS * PER_STOP);
  everFetched = any;
  lastFetchOk = allOk;
  if (any) otaMarkHealthy();
  Serial.printf("fetch ok=%d n=%d heap=%u stack=%u\n", allOk, allCount, ESP.getFreeHeap(),
                unsigned(uxTaskGetStackHighWaterMark(nullptr)));
}

static void resetStopCache() {
  for (int i = 0; i < MAX_STOPS; i++) perStopOk[i] = false, perStopCount[i] = 0;
  everFetched = false;
}

static void showBoard() {
  if (!clockReady()) return stageStop(), drawMessage("Abfahrten", "Uhrzeit wird geladen ...");
  bool anyLines = false;
  for (int i = 0; i < settings.count; i++) anyLines |= *settings.stops[i].lines != 0;
  if (!anyLines) {
    drawnMinute = nowMinutes(nullptr);  // draw once per minute, not every loop (flickers)
    stageStop();
    char url[48];
    snprintf(url, sizeof url, "http://%s/", WiFi.localIP().toString().c_str());
    return drawMessage(settings.count ? "Keine Linie ausgewählt" : "Keine Haltestelle", url);
  }
  Board next;
  next.now = nowMinutes(next.clock);
  for (int i = 0; everFetched && i < allCount && next.n < SHOWN; i++)
    if (leaveMin(all[i]) >= next.now) next.rows[next.n++] = all[i];
  next.status = WiFi.status() != WL_CONNECTED ? BoardStatus::OFFLINE
                : !everFetched                ? BoardStatus::NO_DATA
                : !lastFetchOk                ? BoardStatus::STALE
                                              : BoardStatus::OK;
  time_t t = time(nullptr);
  struct tm tm;
  localtime_r(&t, &tm);
  if (settings.animate && isSnowy(tm)) next.snow = 0;
  stageShow(next, all, allCount, settings.animate);
  drawnMinute = next.now;
}

static void enterBoard() {
  state = State::BOARD;
  if (!ntpStarted) {
    configTzTime("CET-1CEST,M3.5.0,M10.5.0/3", "pool.ntp.org");
    ntpStarted = true;
  }
  static bool webStarted = false;
  if (!webStarted) webBegin(settings, refreshNow, settingsChanged), webStarted = true;
  refreshNow = true;
  showBoard();
}

void setup() {
  Serial.begin(115200);
  otaBootCheck();
#ifdef CRASH_TEST
  abort();  // release test: proves the rollback
#endif
  Serial.printf("busanzeige %s\n", FW_VERSION);
  displayBegin();
  loadBrightness();
  touchBegin();
  if (!loadSettings(settings)) {
    // never configured: fresh USB flash -> our current boards need inverted colors; after an OTA keep the old default
    settings.invert = !otaAfterUpdate();
    saveSettings(settings);
  }
  setInverted(settings.invert);

  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  bool ok = false;
  if (wifiHasSaved()) {
    drawMessage("Verbinde mit WLAN", wifiSavedSsid());
    wifiConnectSaved();
    for (uint32_t t = millis(); millis() - t < CONNECT_MS && !ok; delay(100)) ok = WiFi.status() == WL_CONNECTED;
  }
  if (ok) enterBoard();
  else state = State::WIFI_SETUP, wifiSetupStart(false);
}

// Somebody taps the clock four times: that is no accident.
static bool secretSign(int x, int y) {
  static uint32_t last = 0;
  static int taps = 0;
  if (x < 240 || y >= 35) return taps = 0, false;
  taps = millis() - last < 1500 ? taps + 1 : 1;
  last = millis();
  return taps == 4 && !(taps = 0);
}

void loop() {
  int x, y;
  // a web request takes up to a quarter of a second, and a moving vehicle would stand still for that long
  static uint32_t served = 0;
  if (!stageBusy() || millis() - served > 4000) webLoop(), served = millis();
  if (state == State::WIFI_SETUP) {
    otaMarkHealthy();  // the setup screen works, so this version is usable
    int r = wifiSetupLoop();
    if (r == SETUP_CONNECTED) enterBoard();
    if (r == SETUP_BACK) state = State::BOARD, showBoard();
    return;
  }

  bool online = WiFi.status() == WL_CONNECTED;
  if (online) {
    offlineSince = 0;
  } else {
    if (!offlineSince) offlineSince = millis();
    // autoReconnect gives up after some disconnect reasons (e.g. router still booting)
    if (millis() - offlineSince > REFRESH_MS && millis() - lastReconnect > REFRESH_MS) {
      lastReconnect = millis();
      Serial.println("offline: reconnect");
      wifiConnectSaved();
    }
  }
  static bool inverted = settings.invert;
  if (settings.invert != inverted) setInverted(inverted = settings.invert);  // applies right after saving
  if (settingsChanged) stageStop();
  if (online && clockReady() && !stageBusy() && (refreshNow || millis() - lastFetch > REFRESH_MS)) {
    if (refreshNow && settingsChanged) resetStopCache(), settingsChanged = false;
    refreshNow = false;
    lastFetch = millis();
    fetch();
    if (state == State::BOARD) showBoard();
  }

  // a version that runs 90 s without crashing is usable, even if the provider is down
  if (millis() > 90000) otaMarkHealthy();
  if (otaLoop(clockReady()) && state == State::BOARD) stageStop(), showBoard();  // repaint over a failed update screen
  const bool tapped = touchGet(x, y);
  if (tapped && secretSign(x, y)) {
    state = State::BOARD;
    showBoard();
    stageSurprise();
  } else if (state == State::BOARD) {
    if (stageLoop() || (clockReady() && nowMinutes(nullptr) != drawnMinute)) showBoard();
    if (tapped) {
      stageStop();
      drawInfo(WiFi.localIP().toString().c_str(), WiFi.SSID().c_str(), brightness);
      infoStart = millis();
      state = State::INFO;
    }
  } else if (state == State::INFO) {
    InfoHit hit = tapped ? infoHit(x, y) : InfoHit::NONE;
    if (hit == InfoHit::WIFI) {
      state = State::WIFI_SETUP;
      wifiSetupStart(true);
    } else if (hit == InfoHit::DIMMER || hit == InfoHit::BRIGHTER) {
      brightness = constrain(brightness + (hit == InfoHit::BRIGHTER ? 1 : -1), 1, BRIGHT_LEVELS);
      drawBrightness(brightness);
      saveBrightness();
      infoStart = millis();  // keep the info screen open while adjusting
    } else if (millis() - infoStart > INFO_MS) {
      state = State::BOARD;
      showBoard();
    }
  }
  // night mode: lowest level on the board; the info view keeps the chosen level so it can be read
  int level = brightness;
  if (state == State::BOARD && settings.night && clockReady()) {
    time_t t = time(nullptr);
    struct tm tm;
    localtime_r(&t, &tm);
    if (inNight(settings.nightFrom, settings.nightTo, tm.tm_hour * 60 + tm.tm_min)) level = 1;
  }
  static int shownLevel = 0;
  if (level != shownLevel) setBacklight(shownLevel = level);
}
