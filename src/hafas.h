#pragma once
#include <ArduinoJson.h>
#include "departures.h"
#include "providers.h"

int hafasStationBoard(const Provider& p, const char* lid, const char* allowedCsv, Departure* out, int max);  // -1 on error
int hafasSearch(const Provider& p, const char* query, JsonDocument& result);  // fills [{"name","lid"}], max 10; -1 on error
