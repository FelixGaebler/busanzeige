#include "ota.h"
#include <HTTPClient.h>
#include <Preferences.h>
#include <Update.h>
#include <WiFiClientSecure.h>
#include <esp_ota_ops.h>
#include <time.h>
#include "display.h"
#include "manifest.h"

static const char* MANIFEST_URL = "https://github.com/FelixGaebler/busanzeige/releases/latest/download/manifest.json";
constexpr int MAX_UNHEALTHY_BOOTS = 3;
constexpr uint32_t BOOT_GRACE_MS = 5 * 60 * 1000;  // no automatic check right after boot

extern const uint8_t x509_crt_bundle_start[] asm("_binary_data_cert_x509_crt_bundle_bin_start");

static OtaStatus status = {OtaState::IDLE, "", ""};
static bool requested = false, healthyMarked = false;
static int lastCheckYday = -1;

const OtaStatus& otaStatus() { return status; }
static unsigned long lastRequest = 0;
void otaRequestCheck() {
  // any page in the LAN can POST here; don't let it keep the display busy
  if (lastRequest && millis() - lastRequest < 60000) return;
  lastRequest = millis();
  requested = true;
}

const char* otaStateName(OtaState s) {
  switch (s) {
    case OtaState::IDLE: return "idle";
    case OtaState::CHECKING: return "checking";
    case OtaState::UP_TO_DATE: return "up_to_date";
    case OtaState::AVAILABLE: return "available";
    case OtaState::INSTALLING: return "installing";
    case OtaState::FAILED: return "failed";
  }
  return "idle";
}

static bool afterUpdate = false;
bool otaAfterUpdate() { return afterUpdate; }

void otaBootCheck() {
  Preferences p;
  p.begin("ota", false);
  afterUpdate = p.getBool("pending", false);
  if (!afterUpdate) {  // only count boots right after an OTA install
    p.end();
    return;
  }
  int boots = p.getInt("boots", 0) + 1;
  p.putInt("boots", boots);
  if (boots < MAX_UNHEALTHY_BOOTS) {
    p.end();
    return;
  }
  p.putBool("pending", false);
  p.putInt("boots", 0);
  p.putString("bad", p.getString("tried", ""));  // never auto-install this version again
  p.end();
  const esp_partition_t* prev = esp_ota_get_next_update_partition(nullptr);
  esp_app_desc_t desc;
  if (prev && esp_ota_get_partition_description(prev, &desc) == ESP_OK) {
    Serial.printf("ota: %d unhealthy boots, back to previous app (%s)\n", boots, desc.project_name);
    esp_ota_set_boot_partition(prev);
    ESP.restart();
  }
}

void otaMarkHealthy() {
  if (healthyMarked) return;
  healthyMarked = true;
  Preferences p;
  p.begin("ota", false);
  if (p.getBool("pending", false)) p.putBool("pending", false), p.putInt("boots", 0);
  p.end();
}

static void fail(const char* msg) {
  status.state = OtaState::FAILED;
  snprintf(status.error, sizeof status.error, "%s", msg);
  Serial.printf("ota: %s\n", msg);
}

static void checkAndInstall() {
  status.state = OtaState::CHECKING;
  status.error[0] = 0;
  WiFiClientSecure tls;
  tls.setCACertBundle(x509_crt_bundle_start);  // real certificate check: this code runs what it downloads
  tls.setHandshakeTimeout(10);
  HTTPClient http;
  http.setConnectTimeout(8000);
  http.setTimeout(15000);
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);  // GitHub redirects to its asset CDN

  if (!http.begin(tls, MANIFEST_URL)) return fail("Verbindung fehlgeschlagen");
  int code = http.GET();
  if (code != 200) {
    http.end();
    return fail(code == 404 ? "Noch kein Update veröffentlicht" : "Update-Server nicht erreichbar");
  }
  String body = http.getString();
  http.end();
  Manifest m;
  if (!parseManifest(body.c_str(), m)) return fail("Update-Datei ungültig");
  snprintf(status.latest, sizeof status.latest, "%s", m.version);
  if (compareVersions(m.version, FW_VERSION) <= 0) {
    status.state = OtaState::UP_TO_DATE;
    return;
  }
  Preferences prefs;
  prefs.begin("ota", true);
  String bad = prefs.getString("bad", "");
  prefs.end();
  if (bad == m.version) return fail("Neue Version startet nicht, übersprungen");

  status.state = OtaState::INSTALLING;
  drawUpdateProgress(0, m.version);
  if (!http.begin(tls, m.url)) return fail("Download fehlgeschlagen");
  code = http.GET();
  int len = http.getSize();
  if (code != 200 || len <= 0) {
    http.end();
    return fail("Download fehlgeschlagen");
  }
  if (!Update.begin(len)) {
    http.end();
    return fail("Zu wenig Speicher für Update");
  }
  Update.setMD5(m.md5);
  WiFiClient* s = http.getStreamPtr();
  static uint8_t buf[1024];
  int done = 0, lastPct = -1;
  uint32_t lastData = millis();
  while (done < len && millis() - lastData < 15000) {
    int avail = s->available();
    if (avail <= 0) {
      if (!http.connected()) break;
      delay(5);
      continue;
    }
    int n = s->readBytes(buf, min(avail, int(sizeof buf)));
    if (Update.write(buf, n) != size_t(n)) break;
    done += n;
    lastData = millis();
    int pct = int(int64_t(done) * 100 / len);
    if (pct != lastPct) drawUpdateProgress(pct, m.version), lastPct = pct;
  }
  http.end();
  if (done != len || !Update.end(true)) {  // end() verifies the MD5; on failure the old version stays active
    Update.abort();
    return fail(done != len ? "Download abgebrochen" : "Prüfsumme falsch");
  }
  Preferences p;
  p.begin("ota", false);
  p.putBool("pending", true);
  p.putInt("boots", 0);
  p.putString("tried", m.version);
  p.end();
  drawMessage("Update installiert", "Neustart ...");
  delay(1000);
  ESP.restart();
}

bool otaLoop(bool clockReady) {
  bool nightly = false;
  if (clockReady && millis() > BOOT_GRACE_MS) {
    time_t t = time(nullptr);
    struct tm tm;
    localtime_r(&t, &tm);
    nightly = tm.tm_hour == 3 && tm.tm_yday != lastCheckYday;
    if (nightly) lastCheckYday = tm.tm_yday;
  }
  if (!requested && !nightly) return false;
  requested = false;
  checkAndInstall();
  return true;
}
