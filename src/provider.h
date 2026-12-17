#pragma once
#include <ArduinoJson.h>
#include "departures.h"
#include "providers.h"
int providerBoard(const Provider& p, const char* lid, const char* csv, Departure* out, int max);  // -1 on error
int providerLines(const Provider& p, const char* lid, char out[][LINE_LEN], int max);              // -1 on error
int providerSearch(const Provider& p, const char* query, JsonDocument& result);                  // [{name,lid}]
long utcOffsetMinutes();  // local - UTC right now (60 or 120 in Germany)
