#pragma once
#include <cstddef>

constexpr int MAX_STOPS = 4;
constexpr int SETTINGS_JSON_LEN = 3600;  // 4 full stops; must stay below the 4000 bytes of an NVS string
struct Stop {
  char lid[128];
  char name[48];
  char lines[256];  // "81,SB54>H" (>H / >R = only that direction); "" = no line ticked, stop shows nothing
};
struct Settings {
  char provider[24];  // Provider id; "" until loaded, normalized to a known id on load
  Stop stops[MAX_STOPS];
  int count;
  char hide[64];  // "Bochum,Chemnitz": words removed from destinations on the display
  bool invert;    // some CYD panels show a negative without display inversion
  bool night;     // dim to the lowest level between nightFrom and nightTo
  int nightFrom = 22 * 60, nightTo = 6 * 60;  // minutes after midnight; from > to spans midnight
  bool lineCap = true;  // a line shows at most twice per stop and direction
  bool rotate;          // one stop at a time, its name as title, instead of all merged
};

bool inNight(int from, int to, int minuteOfDay);  // from == to: never

// JSON: {"provider":"kvg-kiel","stops":[{"lid":"...","name":"...","lines":["81","62"]}],"hide":["Kiel"],"invert":false,
//        "night":{"on":true,"from":"22:00","to":"06:00"},"lineCap":true,"rotate":false}
size_t settingsToJson(const Settings& s, char* buf, size_t len);
bool settingsFromJson(const char* json, Settings& out);  // false on broken JSON; out untouched then
