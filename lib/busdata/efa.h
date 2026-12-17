#pragma once
#include <ArduinoJson.h>
#include "departures.h"

constexpr int MAX_PLAUSIBLE_DELAY_MIN = 120;  // VMS feed has stale trips with +6 h estimates

long isoUtcMinutes(const char* iso);  // "2026-12-03T14:36:00Z" -> minutes since epoch (UTC); -1 on bad format
void efaDepartureFilter(JsonDocument& f);
int parseEfaDepartures(JsonDocument& doc, const char* allowedCsv, long utcOffsetMin, Departure* out, int max);  // -1 if no stopEvents
void efaLineFilter(JsonDocument& f);
int parseEfaLines(JsonDocument& doc, char out[][LINE_LEN], int n, int max);  // adds to the n lines already in out
void efaStopFilter(JsonDocument& f);
int parseEfaStops(JsonDocument& doc, JsonArray out, int max);  // appends {name, lid} for type=="stop"
