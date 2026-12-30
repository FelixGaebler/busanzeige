#include "web.h"
#include <WebServer.h>
#include "ota.h"
#include "provider.h"
#include "store.h"
#include "web_page.h"
#include "wifisetup.h"

static WebServer server(80);
static Settings* live;
static volatile bool* refresh;
static volatile bool* changed;

// Browsers kept the old page after an update and so missed new providers.
static void noStore() { server.sendHeader("Cache-Control", "no-store"); }

static void sendJson(int code, JsonDocument& doc) {
  noStore();
  String out;
  serializeJson(doc, out);
  server.send(code, "application/json", out);
}

static void handleGetSettings() {
  static char buf[SETTINGS_JSON_LEN];
  settingsToJson(*live, buf, sizeof buf);
  noStore();
  server.send(200, "application/json", buf);
}

static void handlePostSettings() {
  // JSON content type forces a CORS preflight, so other websites can't change settings
  if (!server.header("Content-Type").startsWith("application/json")) return server.send(415, "application/json", "{\"ok\":false}");
  static Settings s;  // static: keep off the 8 KB loop stack
  if (!settingsFromJson(server.arg("plain").c_str(), s)) return server.send(400, "application/json", "{\"ok\":false}");
  if (!saveSettings(s)) return server.send(500, "application/json", "{\"ok\":false}");
  *live = s;
  *refresh = true;
  *changed = true;
  server.send(200, "application/json", "{\"ok\":true}");
}

// provider param lets the page search right after switching, before saving
static const Provider& requestProvider() {
  return providerById(server.hasArg("provider") ? server.arg("provider").c_str() : live->provider);
}

static void handleProviders() {
  JsonDocument out;
  JsonArray a = out.to<JsonArray>();
  for (int i = 0; i < providerCount(); i++) {
    JsonObject o = a.add<JsonObject>();
    o["id"] = providerAt(i).id;
    o["name"] = providerAt(i).name;
  }
  sendJson(200, out);
}

static void handleSearch() {
  JsonDocument out;
  String q = server.arg("q");
  if (q.length() < 2) {
    out.to<JsonArray>();
    return sendJson(200, out);
  }
  if (providerSearch(requestProvider(), q.c_str(), out) < 0) return server.send(502, "application/json", "[]");
  sendJson(200, out);
}

static void handleLines() {
  constexpr int MAX = 100;  // Essen Hauptbahnhof has about 50
  static LineInfo lines[MAX];
  String lid = server.arg("lid");
  if (lid.isEmpty()) return server.send(400, "application/json", "[]");
  int n = providerLines(requestProvider(), lid.c_str(), lines, MAX);
  if (n < 0) return server.send(502, "application/json", "[]");
  JsonDocument out;
  JsonArray a = out.to<JsonArray>();
  for (int i = 0; i < n; i++) {
    JsonObject o = a.add<JsonObject>();
    o["name"] = lines[i].name;
    o["H"] = lines[i].to[0];
    o["R"] = lines[i].to[1];
  }
  sendJson(200, out);
}

static void handleUpdateGet() {
  JsonDocument out;
  const OtaStatus& s = otaStatus();
  out["version"] = FW_VERSION;
  out["state"] = otaStateName(s.state);
  out["latest"] = s.latest;
  out["error"] = s.error;
  sendJson(200, out);
}

static void handleWifiForget() {
  // JSON content type forces a CORS preflight, so other websites can't wipe the WLAN
  if (!server.header("Content-Type").startsWith("application/json")) return server.send(415, "application/json", "{\"ok\":false}");
  server.send(200, "application/json", "{\"ok\":true}");
  delay(300);  // let the response go out
  wifiForget();
  ESP.restart();
}

static void handleUpdatePost() {
  otaRequestCheck();
  server.send(202, "application/json", "{\"ok\":true}");
}

void webBegin(Settings& s, volatile bool& refreshNow, volatile bool& settingsChanged) {
  live = &s;
  changed = &settingsChanged;
  refresh = &refreshNow;
  server.on("/", HTTP_GET, [] { noStore(), server.send_P(200, "text/html; charset=utf-8", WEB_PAGE); });
  server.on("/api/settings", HTTP_GET, handleGetSettings);
  server.on("/api/settings", HTTP_POST, handlePostSettings);
  server.on("/api/providers", HTTP_GET, handleProviders);
  server.on("/api/update", HTTP_GET, handleUpdateGet);
  server.on("/api/update", HTTP_POST, handleUpdatePost);
  server.on("/api/search", HTTP_GET, handleSearch);
  server.on("/api/lines", HTTP_GET, handleLines);
  server.on("/dev", HTTP_GET, [] { noStore(), server.send_P(200, "text/html; charset=utf-8", DEV_PAGE); });
  server.on("/api/wifi/forget", HTTP_POST, handleWifiForget);
  server.onNotFound([] { server.send(404, "text/plain", "Nicht gefunden"); });
  static const char* headers[] = {"Content-Type"};
  server.collectHeaders(headers, 1);
  server.begin();
}

void webLoop() { server.handleClient(); }
