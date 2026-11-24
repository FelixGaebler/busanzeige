#include "hafas.h"
#include <HTTPClient.h>
#include <WiFiClientSecure.h>

// NAH.SH HAFAS mgate (same as hafas-client "nahsh" profile). Unofficial app key: may change.
static const char* ENDPOINT = "https://nahsh.hafas.cloud/gate";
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

// POSTs req, parses the response through filter into doc. false on any transport/parse error.
static bool post(JsonDocument& req, JsonDocument& filter, JsonDocument& doc) {
  WiFiClientSecure tls;
  tls.setInsecure();  // public data; avoids bricking on certificate rotation
  HTTPClient http;
  tls.setHandshakeTimeout(8);  // core default is 120 s: would freeze the display
  http.setConnectTimeout(5000);
  http.setTimeout(8000);
  http.useHTTP10(true);  // no chunked encoding, so we can parse straight from the stream
  if (!http.begin(tls, ENDPOINT)) return false;
  http.addHeader("Content-Type", "application/json");
  String body;
  serializeJson(req, body);
  int code = http.POST(body);
  bool ok = false;
  if (code == 200) {
    DeserializationError e = deserializeJson(doc, http.getStream(), DeserializationOption::Filter(filter));
    ok = !e;
    if (e) Serial.printf("hafas json: %s\n", e.c_str());
  } else {
    Serial.printf("hafas http %d\n", code);
  }
  http.end();
  return ok;
}

int hafasStationBoard(const char* lid, const char* csv, Departure* out, int max) {
  JsonDocument req, filter, doc;
  header(req);
  JsonObject r = req["svcReqL"].add<JsonObject>();
  r["meth"] = "StationBoard";
  r["req"]["type"] = "DEP";
  r["req"]["stbLoc"]["lid"] = lid;
  r["req"]["maxJny"] = 60;  // line filter is applied on-device; 20 covered only ~15 min at busy stops
  r["req"]["dur"] = 90;
  stationBoardFilter(filter);
  if (!post(req, filter, doc)) return -1;
  return parseStationBoard(doc, csv, out, max);
}

int hafasSearch(const char* query, JsonDocument& result) {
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
  if (!post(req, filter, doc)) return -1;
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
