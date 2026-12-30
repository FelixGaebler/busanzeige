#pragma once
#include <ArduinoJson.h>

constexpr int LINE_LEN = 12;  // fits "SEV RB73", "FBU 4550"

struct Departure {
  char line[LINE_LEN];  // "81"
  char dest[40];  // UTF-8
  long planMin;   // minutes since 1970-01-01, local time
  long realMin;   // -1 = no realtime
  bool cancelled;
  char dir;       // 'H' = out, 'R' = back, 0 = unknown
  unsigned char stop;  // index into Settings.stops, set after fetching
};

struct LineInfo {  // a line on offer in the web page
  char name[LINE_LEN];
  char to[2][64];  // destinations out / back, "Neureut / Hochstetten"; "" = none seen
};

long localMinutes(int year, int month, int day, int hour, int minute);
long hafasMinutes(const char* yyyymmdd, const char* hafasTime);  // "HHMMSS" or "DDHHMMSS"
// allowedCsv: "81,SB54>H" = 81 both ways, SB54 only out. "" = all (used for /api/lines; settings treat "" as none).
// Ignores spaces; an unknown direction (0) always passes.
bool lineAllowed(const char* line, char dir, const char* allowedCsv);
void stationBoardFilter(JsonDocument& filter);
int parseStationBoard(JsonDocument& doc, const char* allowedCsv, Departure* out, int max);  // -1 if err != OK
long effectiveMin(const Departure& d);
int delayMin(const Departure& d);
void sortDepartures(Departure* d, int n);
int addLine(LineInfo* out, int n, int max, const char* line, char dir, const char* dest);  // new line or new destination; returns the new count
void sortLines(LineInfo* lines, int n);
int uniqueLines(const Departure* d, int n, LineInfo* out, int max);
// merges per-stop lists (each any order) into out, sorted; returns count (<= max)
int mergeDepartures(const Departure* const* lists, const int* counts, int nLists, Departure* out, int max);
// the next departures from now on (d sorted); lineCap: at most 2 per stop, line and direction; stop >= 0: only that stop
int pickShown(const Departure* d, int n, long now, bool lineCap, int stop, Departure* out, int max);
void copyStr(char* dst, const char* src, size_t size);  // truncating, UTF-8 safe, always terminated
// Removes whole words from csv ("Bochum,Chemnitz", case-insensitive) out of s, e.g. "Chemnitz, Yorckgebiet" -> "Yorckgebiet".
// Leaves s unchanged if nothing would remain.
void hideWords(char* s, const char* csv);
