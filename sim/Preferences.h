#pragma once
#include <Arduino.h>

// NVS replacement, stored in .pio/sim-nvs.json. Delete that file to simulate a freshly flashed board.
class Preferences {
  std::string ns;

 public:
  void begin(const char* name, bool) { ns = name; }
  void end() {}
  void clear();
  bool isKey(const char* key);
  String getString(const char* key, const char* def);
  size_t getString(const char* key, char* buf, size_t len);
  size_t putString(const char* key, const char* v);
  int getInt(const char* key, int def);
  void putInt(const char* key, int v);
};
