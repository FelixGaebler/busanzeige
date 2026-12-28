#include "settings.h"
#include <ArduinoJson.h>
#include <cstdio>
#include <cstring>
#include "departures.h"
#include "providers.h"

static int parseHhmm(const char* t, int fallback) {  // "6:30" or "06:30"
  int h, m;
  char end;
  if (sscanf(t, "%d:%d%c", &h, &m, &end) != 2 || h < 0 || h > 23 || m < 0 || m > 59) return fallback;
  return h * 60 + m;
}

bool inNight(int from, int to, int m) {
  return from < to ? m >= from && m < to : from > to && (m >= from || m < to);
}

size_t settingsToJson(const Settings& s, char* buf, size_t len) {
  JsonDocument doc;
  doc["provider"] = providerById(s.provider).id;
  JsonArray stops = doc["stops"].to<JsonArray>();
  for (int i = 0; i < s.count && i < MAX_STOPS; i++) {
    JsonObject o = stops.add<JsonObject>();
    o["lid"] = s.stops[i].lid;
    o["name"] = s.stops[i].name;
    JsonArray lines = o["lines"].to<JsonArray>();
    char tmp[sizeof s.stops[i].lines];
    copyStr(tmp, s.stops[i].lines, sizeof tmp);
    for (char* t = strtok(tmp, ","); t; t = strtok(nullptr, ",")) lines.add(t);
    o["walk"] = s.stops[i].walk;
  }
  JsonArray hide = doc["hide"].to<JsonArray>();
  char tmp[64];
  copyStr(tmp, s.hide, sizeof tmp);
  for (char* t = strtok(tmp, ","); t; t = strtok(nullptr, ",")) hide.add(t);
  doc["invert"] = s.invert;
  doc["animate"] = s.animate;
  JsonObject n = doc["night"].to<JsonObject>();
  n["on"] = s.night;
  char t[6];
  snprintf(t, sizeof t, "%02d:%02d", s.nightFrom / 60, s.nightFrom % 60), n["from"] = t;
  snprintf(t, sizeof t, "%02d:%02d", s.nightTo / 60, s.nightTo % 60), n["to"] = t;
  return serializeJson(doc, buf, len);
}

bool settingsFromJson(const char* json, Settings& out) {
  JsonDocument doc;
  if (deserializeJson(doc, json)) return false;
  Settings s{};
  copyStr(s.provider, providerById(doc["provider"] | "").id, sizeof s.provider);
  for (JsonObject o : doc["stops"].as<JsonArray>()) {
    if (s.count >= MAX_STOPS) break;
    const char* lid = o["lid"] | "";
    if (!*lid) continue;
    Stop& st = s.stops[s.count++];
    copyStr(st.lid, lid, sizeof st.lid);
    copyStr(st.name, o["name"] | "", sizeof st.name);
    const int walk = o["walk"] | 0;
    st.walk = walk < 0 ? 0 : walk > MAX_WALK ? MAX_WALK : walk;
    size_t used = 0;
    for (const char* l : o["lines"].as<JsonArray>()) {
      if (!l || !*l || strchr(l, ',') || strlen(l) >= size_t(LINE_LEN) + 2) continue;  // could never match a line
      size_t need = strlen(l) + (used ? 1 : 0);
      if (used + need >= sizeof st.lines) break;  // keep only whole entries
      if (used) st.lines[used++] = ',';
      strcpy(st.lines + used, l);
      used += strlen(l);
    }
  }
  size_t used = 0;
  for (const char* w : doc["hide"].as<JsonArray>()) {
    if (!w || !*w || strchr(w, ',')) continue;
    size_t need = strlen(w) + (used ? 1 : 0);
    if (used + need >= sizeof s.hide) break;  // keep only whole words
    if (used) s.hide[used++] = ',';
    strcpy(s.hide + used, w);
    used += strlen(w);
  }
  s.invert = doc["invert"] | false;
  s.animate = doc["animate"] | true;
  s.night = doc["night"]["on"] | false;
  s.nightFrom = parseHhmm(doc["night"]["from"] | "", 22 * 60);
  s.nightTo = parseHhmm(doc["night"]["to"] | "", 6 * 60);
  out = s;
  return true;
}
