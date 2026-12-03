#include "manifest.h"
#include <ArduinoJson.h>
#include <cctype>
#include <cstdlib>
#include <cstring>
#include "departures.h"

bool parseManifest(const char* json, Manifest& out) {
  if (!json) return false;
  JsonDocument doc;
  if (deserializeJson(doc, json)) return false;
  const char* v = doc["version"] | "";
  const char* u = doc["url"] | "";
  const char* m = doc["md5"] | "";
  if (!*v || strlen(v) >= sizeof out.version) return false;
  if (strncmp(u, "https://", 8) || strlen(u) >= sizeof out.url) return false;
  if (strlen(m) != 32) return false;
  for (const char* c = m; *c; c++)
    if (!isxdigit(static_cast<unsigned char>(*c))) return false;
  copyStr(out.version, v, sizeof out.version);
  copyStr(out.url, u, sizeof out.url);
  copyStr(out.md5, m, sizeof out.md5);
  return true;
}

int compareVersions(const char* a, const char* b) {
  for (int i = 0; i < 3; i++) {
    char *ea, *eb;
    long x = strtol(a, &ea, 10), y = strtol(b, &eb, 10);
    if (x != y) return x < y ? -1 : 1;
    a = *ea == '.' ? ea + 1 : ea;  // missing parts count as 0, "-dev" suffix stops parsing
    b = *eb == '.' ? eb + 1 : eb;
  }
  return 0;
}
