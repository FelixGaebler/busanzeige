#include "efa.h"
#include <cstring>
#include <initializer_list>

long isoUtcMinutes(const char* s) {
  if (!s || strlen(s) < 16 || s[4] != '-' || s[7] != '-' || s[10] != 'T' || s[13] != ':') return -1;
  for (int i : {0, 1, 2, 3, 5, 6, 8, 9, 11, 12, 14, 15})
    if (s[i] < '0' || s[i] > '9') return -1;
  auto n = [&](int at, int len) {
    int v = 0;
    for (int i = 0; i < len; i++) v = v * 10 + (s[at + i] - '0');
    return v;
  };
  return localMinutes(n(0, 4), n(5, 2), n(8, 2), n(11, 2), n(14, 2));  // localMinutes is tz-free calendar math
}

void efaDepartureFilter(JsonDocument& f) {
  f.clear();
  JsonObject e = f["stopEvents"].add<JsonObject>();
  e["departureTimePlanned"] = true;
  e["departureTimeEstimated"] = true;
  e["isCancelled"] = true;
  e["realtimeStatus"] = true;
  e["transportation"]["number"] = true;
  e["transportation"]["disassembledName"] = true;
  e["transportation"]["id"] = true;
  e["transportation"]["destination"]["name"] = true;
}

// Wuppertal's suspended railway has no "number", only the 60 behind it
static const char* efaNumber(JsonVariant line) {
  const char* number = line["number"] | "";
  return *number ? number : line["disassembledName"] | "";
}

// "vrs:08576: :H:696" -> 'H'
static char efaDir(const char* id) {
  const char* e = strrchr(id, ':');
  if (!e || e - id < 2 || e[-2] != ':') return 0;
  return e[-1] == 'H' || e[-1] == 'R' ? e[-1] : 0;
}

static bool hasStatus(JsonVariant st, const char* want) {
  for (const char* s : st.as<JsonArray>())
    if (s && !strcmp(s, want)) return true;
  return false;
}

int parseEfaDepartures(JsonDocument& doc, const char* csv, long off, Departure* out, int max) {
  JsonVariant events = doc["stopEvents"];
  if (!events.is<JsonArray>()) return -1;
  int n = 0;
  for (JsonObject e : events.as<JsonArray>()) {
    if (n >= max) break;
    const char* number = efaNumber(e["transportation"]);
    long plan = isoUtcMinutes(e["departureTimePlanned"] | "");
    if (!*number || plan < 0) continue;
    long real = isoUtcMinutes(e["departureTimeEstimated"] | "");
    if (real >= 0 && real - plan > MAX_PLAUSIBLE_DELAY_MIN) continue;
    Departure& d = out[n];
    copyStr(d.line, number, sizeof d.line);
    d.dir = efaDir(e["transportation"]["id"] | "");
    if (!lineAllowed(d.line, d.dir, csv)) continue;
    copyStr(d.dest, e["transportation"]["destination"]["name"] | "", sizeof d.dest);
    d.planMin = plan + off;
    d.realMin = real >= 0 ? real + off : -1;
    d.cancelled = (e["isCancelled"] | false) || hasStatus(e["realtimeStatus"], "TRIP_CANCELLED");
    n++;
  }
  return n;
}

void efaLineFilter(JsonDocument& f) {
  f.clear();
  JsonObject l = f["lines"].add<JsonObject>();
  l["number"] = true;
  l["disassembledName"] = true;
  l["id"] = true;
  l["destination"]["name"] = true;
}

int parseEfaLines(JsonDocument& doc, LineInfo* out, int n, int max) {
  for (JsonObject l : doc["lines"].as<JsonArray>()) {
    char line[LINE_LEN];
    copyStr(line, efaNumber(l), sizeof line);  // cut like the departures, so they still match
    n = addLine(out, n, max, line, efaDir(l["id"] | ""), l["destination"]["name"] | "");
  }
  sortLines(out, n);
  return n;
}

void efaStopFilter(JsonDocument& f) {
  f.clear();
  JsonObject l = f["locations"].add<JsonObject>();
  l["id"] = true;
  l["name"] = true;
  l["type"] = true;
}

int parseEfaStops(JsonDocument& doc, JsonArray out, int max) {
  int n = 0;
  for (JsonObject l : doc["locations"].as<JsonArray>()) {
    if (n >= max) break;
    if (strcmp(l["type"] | "", "stop") || !*(l["id"] | "")) continue;
    JsonObject o = out.add<JsonObject>();
    o["name"] = l["name"];
    o["lid"] = l["id"];
    n++;
  }
  return n;
}
