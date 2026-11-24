#pragma once
#include <cstddef>

constexpr int MAX_STOPS = 4;
struct Stop {
  char lid[128];
  char name[48];
  char lines[64];  // "81,62" or "" = all
};
struct Settings {
  Stop stops[MAX_STOPS];
  int count;
};

// JSON: {"stops":[{"lid":"...","name":"...","lines":["81","62"]}]}
size_t settingsToJson(const Settings& s, char* buf, size_t len);
bool settingsFromJson(const char* json, Settings& out);  // false on broken JSON; out untouched then
