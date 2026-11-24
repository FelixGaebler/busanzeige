#pragma once
#include <ArduinoJson.h>

struct Departure {
  char line[8];   // "81"
  char dest[40];  // UTF-8
  long planMin;   // minutes since 1970-01-01, local time
  long realMin;   // -1 = no realtime
  bool cancelled;
};

long localMinutes(int year, int month, int day, int hour, int minute);
long hafasMinutes(const char* yyyymmdd, const char* hafasTime);  // "HHMMSS" or "DDHHMMSS"
bool lineAllowed(const char* line, const char* allowedCsv);        // "" = all
void stationBoardFilter(JsonDocument& filter);
int parseStationBoard(JsonDocument& doc, const char* allowedCsv, Departure* out, int max);  // -1 if err != OK
long effectiveMin(const Departure& d);
int delayMin(const Departure& d);
void sortDepartures(Departure* d, int n);
int uniqueLines(const Departure* d, int n, char out[][8], int max);
void copyStr(char* dst, const char* src, size_t size);  // truncating, UTF-8 safe, always terminated
