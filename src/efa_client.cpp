#include "efa_client.h"
#include "efa.h"
#include "net.h"

int efaBoard(const char* base, const char* stopId, const char* csv, long off, Departure* out, int max) {
  String url = String(base) +
               "XML_DM_REQUEST?outputFormat=rapidJSON&type_dm=stop&mode=direct&useRealtime=1&limit=100&name_dm=" +
               urlEncode(stopId);
  JsonDocument filter, doc;
  efaDepartureFilter(filter);
  if (!httpJson(url.c_str(), nullptr, filter, doc)) return -1;
  return parseEfaDepartures(doc, csv, off, out, max);
}

int efaSearch(const char* base, const char* query, JsonDocument& result) {
  String url = String(base) + "XML_STOPFINDER_REQUEST?outputFormat=rapidJSON&type_sf=any&anyObjFilter_sf=2&name_sf=" +
               urlEncode(query);
  JsonDocument filter, doc;
  efaStopFilter(filter);
  if (!httpJson(url.c_str(), nullptr, filter, doc)) return -1;
  return parseEfaStops(doc, result.to<JsonArray>(), 10);
}
