#include "provider.h"
#include "efa_client.h"
#include "hafas.h"

int providerBoard(const Provider& p, const char* lid, const char* csv, Departure* out, int max) {
  switch (p.protocol) {
    case Protocol::HAFAS: return hafasStationBoard(p, lid, csv, out, max);
    case Protocol::EFA: return efaBoard(p.endpoint, lid, csv, out, max);
  }
  return -1;
}

int providerLines(const Provider& p, const char* lid, LineInfo* out, int max) {
  constexpr int AHEAD = 100;  // look far ahead, so rarer lines can be ticked too
  static Departure deps[AHEAD];
  int n = providerBoard(p, lid, "", deps, AHEAD);
  if (n < 0) return -1;
  n = uniqueLines(deps, n, out, max);
  // EFA also knows the stop's complete line list, but that misses some trains: combine both
  return p.protocol == Protocol::EFA ? efaLines(p.endpoint, lid, out, n, max) : n;
}

int providerSearch(const Provider& p, const char* query, JsonDocument& result) {
  switch (p.protocol) {
    case Protocol::HAFAS: return hafasSearch(p, query, result);
    case Protocol::EFA: return efaSearch(p.endpoint, query, result);
  }
  return -1;
}
