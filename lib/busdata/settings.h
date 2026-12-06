#pragma once
#include <cstddef>

constexpr int MAX_STOPS = 4;
struct Stop {
  char lid[128];
  char name[48];
  char lines[64];  // "81,62"; "" = no line ticked, stop shows nothing
};
struct Settings {
  char provider[24];  // Provider id; "" until loaded, normalized to a known id on load
  Stop stops[MAX_STOPS];
  int count;
  char hide[64];  // "Bochum,Chemnitz": words removed from destinations on the display
  bool invert;    // some CYD panels show a negative without display inversion
};

// JSON: {"provider":"kvg-kiel","stops":[{"lid":"...","name":"...","lines":["81","62"]}],"hide":["Kiel"],"invert":false}
size_t settingsToJson(const Settings& s, char* buf, size_t len);
bool settingsFromJson(const char* json, Settings& out);  // false on broken JSON; out untouched then
