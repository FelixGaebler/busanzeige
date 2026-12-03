#include "hafas.h"
#include "net.h"

// NAH.SH HAFAS mgate (same as hafas-client "nahsh" profile). Unofficial app key: may change.
// shortcut: client/aid are NAH.SH-specific; another HAFAS provider needs them in the Provider table.
static const char* AID = "r0Ot9FLFNAFxijLW";

static void header(JsonDocument& req) {
  req["lang"] = "de";
  req["ver"] = "1.30";
  JsonObject c = req["client"].to<JsonObject>();
  c["type"] = "IPH";
  c["id"] = "NAHSH";
  c["v"] = "3000700";
  c["name"] = "NAHSHPROD";
  req["auth"]["type"] = "AID";
  req["auth"]["aid"] = AID;
}

static bool post(const char* endpoint, JsonDocument& req, JsonDocument& filter, JsonDocument& doc) {
  String body;
  serializeJson(req, body);
  return httpJson(endpoint, body.c_str(), filter, doc);
}

int hafasStationBoard(const char* endpoint, const char* lid, const char* csv, Departure* out, int max) {
  JsonDocument req, filter, doc;
  header(req);
  JsonObject r = req["svcReqL"].add<JsonObject>();
  r["meth"] = "StationBoard";
  r["req"]["type"] = "DEP";
  r["req"]["stbLoc"]["lid"] = lid;
  r["req"]["maxJny"] = 60;  // line filter is applied on-device; 20 covered only ~15 min at busy stops
  r["req"]["dur"] = 90;
  stationBoardFilter(filter);
  if (!post(endpoint, req, filter, doc)) return -1;
  return parseStationBoard(doc, csv, out, max);
}

int hafasSearch(const char* endpoint, const char* query, JsonDocument& result) {
  JsonDocument req, filter, doc;
  header(req);
  JsonObject r = req["svcReqL"].add<JsonObject>();
  r["meth"] = "LocMatch";
  JsonObject in = r["req"]["input"].to<JsonObject>();
  in["field"] = "S";
  in["loc"]["type"] = "S";
  in["loc"]["name"] = query;
  in["maxLoc"] = 10;
  JsonObject f = filter["svcResL"].add<JsonObject>();
  f["err"] = true;
  JsonObject loc = f["res"]["match"]["locL"].add<JsonObject>();
  loc["name"] = true;
  loc["lid"] = true;
  if (!post(endpoint, req, filter, doc)) return -1;
  JsonObject s = doc["svcResL"][0];
  if (strcmp(s["err"] | "", "OK")) return -1;
  JsonArray outArr = result.to<JsonArray>();
  for (JsonObject l : s["res"]["match"]["locL"].as<JsonArray>()) {
    JsonObject o = outArr.add<JsonObject>();
    o["name"] = l["name"];
    o["lid"] = l["lid"];
  }
  return outArr.size();
}
