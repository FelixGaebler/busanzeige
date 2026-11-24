#include <Arduino.h>
#include <WiFi.h>
#include "display.h"
#include "touch.h"
#include "wifisetup.h"

// Task 4 harness: wifi state machine + fixed sample board (live data comes in task 5)
enum class State { WIFI_SETUP, BOARD, INFO };
static State state;
static Departure sample[5];
static uint32_t infoUntil = 0;

static void add(int i, const char* line, const char* dest, long plan, long real, bool cncl) {
  copyStr(sample[i].line, line, 8);
  copyStr(sample[i].dest, dest, 40);
  sample[i].planMin = plan;
  sample[i].realMin = real;
  sample[i].cancelled = cncl;
}

static void showBoard() {
  drawBoard(sample, 5, 1000, "12:11", WiFi.status() == WL_CONNECTED ? BoardStatus::OK : BoardStatus::OFFLINE);
}

void setup() {
  Serial.begin(115200);
  displayBegin();
  touchBegin();
  add(0, "34", "Bahnhof", 1000, 1000, false);
  add(1, "81", "Suchsdorf", 1004, 1010, false);
  add(2, "51", "Reventloubrücke", 1009, -1, false);
  add(3, "62", "Russee", 1012, -1, true);
  add(4, "11", "Dietrichsdorf über Mönkeberg", 1015, 1015, false);

  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  bool ok = false;
  if (wifiHasSaved()) {
    drawMessage("Verbinde mit WLAN", wifiSavedSsid());
    wifiConnectSaved();
    for (uint32_t t = millis(); millis() - t < 15000 && !ok; delay(100)) ok = WiFi.status() == WL_CONNECTED;
  }
  if (ok) state = State::BOARD, showBoard();
  else state = State::WIFI_SETUP, wifiSetupStart();
}

void loop() {
  int x, y;
  switch (state) {
    case State::WIFI_SETUP:
      if (wifiSetupLoop()) state = State::BOARD, showBoard();
      break;
    case State::BOARD:
      if (touchGet(x, y)) {
        drawInfo(WiFi.localIP().toString().c_str(), WiFi.SSID().c_str());
        infoUntil = millis() + 5000;
        state = State::INFO;
      }
      break;
    case State::INFO:
      if (touchGet(x, y) && infoWifiButtonHit(x, y)) {
        state = State::WIFI_SETUP;
        wifiSetupStart();
      } else if (millis() > infoUntil) {
        state = State::BOARD;
        showBoard();
      }
      break;
  }
}
