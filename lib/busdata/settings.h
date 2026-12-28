#pragma once
#include <cstddef>
#include <cstdint>

constexpr int MAX_STOPS = 4, MAX_WALK = 60;
constexpr int SETTINGS_JSON_LEN = 3600;  // 4 full stops; must stay below the 4000 bytes of an NVS string
struct Stop {
  char lid[128];
  char name[48];
  char lines[256];  // "81,SB54>H" (>H / >R = only that direction); "" = no line ticked, stop shows nothing
  uint8_t walk;     // minutes on foot: departures that are out of reach disappear
};
struct Settings {
  char provider[24];  // Provider id; "" until loaded, normalized to a known id on load
  Stop stops[MAX_STOPS];
  int count;
  char hide[64];  // "Bochum,Chemnitz": words removed from destinations on the display
  bool invert;    // some CYD panels show a negative without display inversion
  bool animate = true;  // vehicles take departures away, rows move up; false = everything stands still
  bool night;     // dim to the lowest level between nightFrom and nightTo
  int nightFrom = 22 * 60, nightTo = 6 * 60;  // minutes after midnight; from > to spans midnight
};

bool inNight(int from, int to, int minuteOfDay);  // from == to: never

// JSON: {"provider":"kvg-kiel","stops":[{"lid":"...","name":"...","lines":["81","62"],"walk":5}],"hide":["Kiel"],"invert":false,"animate":true,
//        "night":{"on":true,"from":"22:00","to":"06:00"}}
size_t settingsToJson(const Settings& s, char* buf, size_t len);
bool settingsFromJson(const char* json, Settings& out);  // false on broken JSON; out untouched then
