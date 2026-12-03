#pragma once
#include <ArduinoJson.h>
#include "departures.h"

int hafasStationBoard(const char* endpoint, const char* lid, const char* allowedCsv, Departure* out, int max);  // -1 on error
int hafasSearch(const char* endpoint, const char* query, JsonDocument& result);  // fills [{"name","lid"}], max 10; -1 on error
