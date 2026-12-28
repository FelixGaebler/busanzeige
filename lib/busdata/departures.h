#pragma once
#include <ArduinoJson.h>
#include "vehicles.h"

constexpr int LINE_LEN = 12;  // fits "SEV RB73", "FBU 4550"

struct Departure {
  char line[LINE_LEN];  // "81"
  char dest[40];  // UTF-8
  long planMin;   // minutes since 1970-01-01, local time
  long realMin;   // -1 = no realtime
  bool cancelled;
  char dir;       // 'H' = out, 'R' = back, 0 = unknown
  uint8_t walk;   // minutes on foot to its stop
  Kind kind;      // bus, tram ...
  uint8_t op;     // see operatorOf()
  uint8_t car;    // see carAt()
};

struct LineInfo {  // a line on offer in the web page
  char name[LINE_LEN];
  char to[2][64];  // destinations out / back, "Neureut / Hochstetten"; "" = none seen
};

long localMinutes(int year, int month, int day, int hour, int minute);
long hafasMinutes(const char* yyyymmdd, const char* hafasTime);  // "HHMMSS" or "DDHHMMSS"
// allowedCsv: "81,SB54>H" = 81 both ways, SB54 only out. "" = all (used for /api/lines; settings treat "" as none).
// Ignores spaces; an unknown direction (0) always passes.
bool sameLine(const char* a, const char* b);  // "S 1" is "S1"
bool lineAllowed(const char* line, char dir, const char* allowedCsv);
void stationBoardFilter(JsonDocument& filter);
int parseStationBoard(JsonDocument& doc, const char* allowedCsv, Departure* out, int max);  // -1 if err != OK
long effectiveMin(const Departure& d);
long leaveMin(const Departure& d);  // when to leave home at the latest; after that it is off the board
int delayMin(const Departure& d);
void sortDepartures(Departure* d, int n);
bool sameTrip(const Departure& a, const Departure& b);
// The first of the shown departures whose time is over (or that is out of reach on foot now): its vehicle comes. -1 = none.
// Not the ones that were cancelled, renamed or only pushed off the board.
int leavingRow(const Departure* shown, int n, const Departure* all, int allCount, long nowMin);
int addLine(LineInfo* out, int n, int max, const char* line, char dir, const char* dest);  // new line or new destination; returns the new count
void sortLines(LineInfo* lines, int n);
int uniqueLines(const Departure* d, int n, LineInfo* out, int max);
// merges per-stop lists (each any order) into out, sorted; returns count (<= max)
int mergeDepartures(const Departure* const* lists, const int* counts, int nLists, Departure* out, int max);
void copyStr(char* dst, const char* src, size_t size);  // truncating, UTF-8 safe, always terminated
// Removes whole words from csv ("Bochum,Chemnitz", case-insensitive) out of s, e.g. "Chemnitz, Yorckgebiet" -> "Yorckgebiet".
// Leaves s unchanged if nothing would remain.
void hideWords(char* s, const char* csv);
