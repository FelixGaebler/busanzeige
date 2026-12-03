# Mehrere Anbieter und Updates übers Internet – Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Die Busanzeige unterstützt wählbare Verkehrsanbieter (KVG Kiel über HAFAS, CVAG Chemnitz über EFA) und aktualisiert sich selbst über GitHub-Releases.

**Architecture:** Reine Logik (Anbieterliste, EFA-Parser, Versionsvergleich, Manifest) liegt in `lib/busdata/` und wird nativ getestet. `src/provider.cpp` verteilt Abfahrten und Suche je nach Protokoll auf `hafas.cpp` oder `efa.cpp`. `src/ota.cpp` prüft ein Manifest auf GitHub, lädt die Firmware per HTTPS mit CA-Bundle und springt nach wiederholten Abstürzen auf die vorherige Version zurück.

**Tech Stack:** wie bisher (PlatformIO `espressif32@6.10.0`, Arduino-Core 2.0.17), dazu `Update`, `esp_ota_ops`, `WiFiClientSecure::setCACertBundle`, `gh` CLI.

**Spec:** [docs/superpowers/specs/2026-12-03-anbieter-und-updates-design.md](../specs/2026-12-03-anbieter-und-updates-design.md) (baut auf [2026-11-24-kvg-busanzeige-design.md](../specs/2026-11-24-kvg-busanzeige-design.md) auf)

## Global Constraints

- Gebaut wird mit `~/.platformio/penv/bin/pio`. Tests laufen mit `~/.platformio/penv/bin/pio test -e native`.
- Anbieter: `kvg-kiel` „KVG Kiel“ HAFAS NAH.SH; `cvag-chemnitz` „CVAG Chemnitz“ EFA `https://efa.vvo-online.de/VMSSL3/`. Ohne gespeicherten oder bei unbekanntem Anbieter gilt `kvg-kiel`.
- EFA-Zeiten sind UTC und werden in Ortszeit-Minuten umgerechnet, also dieselbe Basis wie `Departure.planMin`.
- Echtzeit mehr als 120 min nach dem Plan → Fahrt verwerfen.
- Update-Manifest: `https://github.com/FelixGaebler/busanzeige/releases/latest/download/manifest.json`, Format `{"version":"X.Y.Z","url":"...","md5":"<32 hex>"}`.
- Update-Check: täglich zwischen 03:00 und 04:00 Ortszeit und auf Knopfdruck. Kein Check in den ersten 5 Minuten nach dem Start.
- Rücksprung nach 3 Starts ohne „gesund“-Markierung. Als gesund gilt: erster erfolgreicher Abruf oder die WLAN-Einrichtung wird angezeigt.
- Partitionen `min_spiffs.csv`, Version per `-DFW_VERSION=\"X.Y.Z\"`, Standardwert `"0.0.0-dev"`.
- Die Weboberfläche bleibt einfach: ein Auswahlfeld für den Anbieter oben, Version und Update ganz unten.

## Review Focus

1. Anbieterwechsel, während Haltestellen des alten Anbieters gespeichert sind: Die Liste wird geleert, und es landen nie Kieler IDs bei EFA. → Test in Task 1 (Settings mit Anbieter), UI-Rückfrage in Task 3.
2. EFA-Ereignis ohne `departureTimeEstimated`, mit leerem `stopEvents` oder fehlender `transportation.number`: kein Absturz, Planzeit grau bzw. 0 Abfahrten. → Test in Task 2.
3. Manifest kaputt, `md5` falsch oder Version gleich bzw. älter: Es wird nichts installiert. → Test in Task 4 (Parser und Vergleich), Hardwareprüfung in Task 5.
4. Stromausfall bzw. Abbruch mitten im Download: Die alte Version startet weiter. → Hardwareprüfung in Task 5 (Kabel während des Downloads ziehen).
5. Neue Firmware stürzt beim Start ab: Nach 3 Starts läuft wieder die alte. → Hardwareprüfung in Task 5 mit einem absichtlich abstürzenden Test-Build.

---

### Task 1: Anbieterliste und Anbieter in den Einstellungen

**Files:**
- Create: `lib/busdata/providers.h`, `lib/busdata/providers.cpp`, `test/test_providers/test_main.cpp`
- Modify: `lib/busdata/settings.h`, `lib/busdata/settings.cpp`, `test/test_settings/test_main.cpp`

**Interfaces:**
- Produces:
  ```cpp
  enum class Protocol { HAFAS, EFA };
  struct Provider { const char* id; const char* name; Protocol protocol; const char* endpoint; };
  int providerCount();
  const Provider& providerAt(int i);
  const Provider& providerById(const char* id);  // unbekannt/leer → providerAt(0) == kvg-kiel
  // Settings: neues Feld char provider[24]; JSON-Feld "provider"
  ```

- [ ] **Step 1: Failing Tests**
  ```cpp
  test_default_is_kvg:   providerById("") .id == "kvg-kiel"; providerById("gibtsnicht").id == "kvg-kiel"
  test_cvag:             providerById("cvag-chemnitz").protocol == Protocol::EFA, endpoint == "https://efa.vvo-online.de/VMSSL3/"
  test_ids_unique:       alle ids paarweise verschieden, providerCount() >= 2
  // settings
  test_provider_roundtrip:  provider "cvag-chemnitz" → toJson → fromJson gleich
  test_provider_missing:    JSON ohne "provider" → provider == "kvg-kiel"
  test_provider_unknown:    "provider":"xyz" → provider == "kvg-kiel"
  ```
- [ ] **Step 2:** Run `pio test -e native` → FAIL (providers.h fehlt)
- [ ] **Step 3:** Implementieren. `settingsFromJson` normalisiert über `providerById(...).id`.
- [ ] **Step 4:** Run `pio test -e native` → alles PASS
- [ ] **Step 5:** Commit `feat: anbieterliste und anbieter in einstellungen`

---

### Task 2: EFA-Parser

**Files:**
- Create: `lib/busdata/efa.h`, `lib/busdata/efa.cpp`, `test/test_efa/test_main.cpp`
- Fixtures (existieren): `test/fixtures/efa_dm_chemnitz_zentralhaltestelle.json`, `test/fixtures/efa_stopfinder_chemnitz.json`

**Interfaces:**
- Consumes: `Departure`, `lineAllowed`, `copyStr`, `localMinutes` (departures.h)
- Produces:
  ```cpp
  long isoUtcMinutes(const char* iso);   // "2026-12-03T14:36:00Z" → Minuten seit Epoch (UTC); -1 bei Formatfehler
  void efaDepartureFilter(JsonDocument& f);
  int  parseEfaDepartures(JsonDocument& doc, const char* allowedCsv, long utcOffsetMin, Departure* out, int max); // -1 wenn kein stopEvents-Array
  void efaStopFilter(JsonDocument& f);
  int  parseEfaStops(JsonDocument& doc, JsonArray out, int max); // [{name, lid}] nur type=="stop"; lid = EFA-id
  ```

- [ ] **Step 1: Failing Tests**
  ```cpp
  test_iso:                isoUtcMinutes("2026-12-03T14:36:00Z") == localMinutes(2026,12,3,14,36); isoUtcMinutes("kaputt") == -1
  test_fixture:            parseEfaDepartures(fixture, "", 60, out, 40) > 0; der Eintrag Linie "31" Ziel "Chemnitz, Yorckgebiet":
                           planMin == localMinutes(2026,12,3,15,36), realMin == localMinutes(2026,12,3,15,47), delayMin == 11
  test_implausible_dropped: keine Linie "5" mit Ziel "Chemnitz, Hutholz" (+358 min) im Ergebnis
  test_filter:             csv "21" → alle out[i].line == "21", n >= 2
  test_no_estimated:       Inline-Event ohne departureTimeEstimated → realMin == -1
  test_cancelled:          Inline mit "isCancelled":true und eines mit "realtimeStatus":["TRIP_CANCELLED"] → beide cancelled
  test_missing_number:     Inline ohne transportation.number → übersprungen, kein Absturz
  test_empty:              {"stopEvents":[]} → 0;  {} → -1
  test_stops:              parseEfaStops(stopfinder-fixture) liefert "Chemnitz, Hauptbahnhof" mit lid "de:14511:30062"
  ```
- [ ] **Step 2:** Run → FAIL
- [ ] **Step 3:** Implementieren (Filter nur auf die genutzten Felder). Für die Abweichungsgrenze eine benannte Konstante `MAX_PLAUSIBLE_DELAY_MIN = 120` verwenden.
- [ ] **Step 4:** Run `pio test -e native` → PASS
- [ ] **Step 5:** Commit `feat: efa-parser fuer vms/cvag`

---

### Task 3: Anbieter auf dem Gerät und in der Weboberfläche

**Files:**
- Create: `src/efa_client.h`, `src/efa_client.cpp`, `src/provider.h`, `src/provider.cpp`, `src/net.h`, `src/net.cpp`
- Modify: `src/hafas.cpp` (POST-Helfer nach `net.cpp`), `src/main.cpp`, `src/web.cpp`, `src/web_page.h`

**Interfaces:**
- Consumes: Task 1, Task 2, `hafasStationBoard`, `hafasSearch`
- Produces:
  ```cpp
  // net: gemeinsamer HTTPS-Abruf mit Timeouts (Handshake 8 s, Connect 5 s, Lesen 8 s), useHTTP10, setInsecure wie bisher
  bool httpJson(const char* url, const char* postBody /*nullptr = GET*/, JsonDocument& filter, JsonDocument& doc);
  // provider
  int providerBoard(const Provider& p, const char* lid, const char* csv, Departure* out, int max);
  int providerSearch(const Provider& p, const char* query, JsonDocument& result);
  long utcOffsetMinutes();  // aus localtime_r vs gmtime_r für "jetzt"
  ```
  Web-API: `GET /api/providers` → `[{"id","name"}]`. `GET/POST /api/settings` enthält `"provider"`. `/api/search` und `/api/lines` nutzen den Anbieter aus den **gespeicherten** Einstellungen, oder den Query-Parameter `provider`, falls gesetzt (für die Suche direkt nach einem Wechsel, noch vor dem Speichern).

- [ ] **Step 1:** `net.cpp` aus dem bisherigen `post()` herauslösen, `hafas.cpp` darauf umstellen, `efa_client.cpp` mit GET-URLs aus der Spec (Query-Werte URL-kodiert). `provider.cpp` verteilt nach `Protocol`.
- [ ] **Step 2:** `main.cpp` holt die Abfahrten über `providerBoard(providerById(settings.provider), ...)`.
- [ ] **Step 3:** In der Weboberfläche oben `<select>` „Verkehrsanbieter“. Ein Wechsel bei vorhandenen Haltestellen fragt per `confirm("Haltestellen werden entfernt. Anbieter wechseln?")`. Suche und Linien übergeben `provider`.
- [ ] **Step 4:** Run `pio run -e cyd` → SUCCESS. Seite gegen eine lokale Mock-API prüfen (Anbieterwechsel, Rückfrage, Suche).
- [ ] **Step 5:** Am Board (USB, noch alte Partitionen): Anbieter CVAG wählen, „Zentralhaltestelle“ suchen, Linien 21 und 31 anhaken, speichern. Expected: Chemnitzer Abfahrten mit Minuten ±1 zur VMS-Auskunft. Zurück auf KVG: Kieler Abfahrten wie vorher. Serial-Log: Heap stabil.
- [ ] **Step 6:** Commit `feat: anbieter waehlbar, cvag chemnitz ueber efa`

---

### Task 4: Versionsvergleich und Manifest

**Files:**
- Create: `lib/busdata/manifest.h`, `lib/busdata/manifest.cpp`, `test/test_manifest/test_main.cpp`

**Interfaces:**
- Produces:
  ```cpp
  struct Manifest { char version[16]; char url[256]; char md5[33]; };
  bool parseManifest(const char* json, Manifest& out); // false: Felder fehlen, md5 nicht 32 Hex, url nicht https://
  int  compareVersions(const char* a, const char* b);  // <0, 0, >0; "1.10.0" > "1.9.3"; "0.0.0-dev" < "0.0.1"
  ```

- [ ] **Step 1: Failing Tests**
  ```cpp
  test_ok:            gültiges Manifest → true, Felder gleich
  test_bad_md5:       md5 "abc" → false;  md5 mit 32 Zeichen aber "zz…" → false
  test_http_url:      url "http://…" → false
  test_missing:       ohne version → false;  "{kaputt" → false
  test_compare:       compareVersions("1.10.0","1.9.3") > 0; ("1.2.0","1.2.0") == 0; ("0.0.0-dev","0.0.1") < 0; ("2.0","1.9.9") > 0
  ```
- [ ] **Step 2:** Run → FAIL. **Step 3:** Implementieren. **Step 4:** Run → PASS.
- [ ] **Step 5:** Commit `feat: manifest und versionsvergleich`

---

### Task 5: Updates übers Internet

**Files:**
- Create: `src/ota.h`, `src/ota.cpp`, `tools/gen_crt_bundle.py` (kopiert aus dem Arduino-Core-Paket `framework-arduinoespressif32@src-…/tools/`), `data/cert/x509_crt_bundle.bin` (generiert, eingecheckt)
- Modify: `platformio.ini` (`board_build.partitions = min_spiffs.csv`, `board_build.embed_files = data/cert/x509_crt_bundle.bin`, `-DFW_VERSION`), `src/main.cpp`, `src/web.cpp`, `src/web_page.h`, `src/display.cpp` (`drawUpdateProgress(int pct)`)

**Interfaces:**
- Consumes: `parseManifest`, `compareVersions` (Task 4)
- Produces:
  ```cpp
  void otaBootCheck();          // ganz am Anfang von setup(): Boot-Zähler in NVS "ota"/"boots" erhöhen; >= 3 → vorherige Partition booten
  void otaMarkHealthy();        // Zähler auf 0 setzen (einmal pro Start)
  enum class OtaState { IDLE, CHECKING, UP_TO_DATE, AVAILABLE, INSTALLING, FAILED };
  struct OtaStatus { OtaState state; char latest[16]; char error[48]; };
  const OtaStatus& otaStatus();
  void otaRequestCheck(bool installIfNewer); // Merker; die eigentliche Arbeit macht otaLoop()
  void otaLoop();               // nächtlicher Check und angeforderte Checks, blockierend während der Installation
  ```
  Web-API: `GET /api/update` → `{"version":FW_VERSION,"state":"...","latest":"...","error":"..."}`. `POST /api/update` → startet „prüfen und installieren“ und antwortet sofort.

- [ ] **Step 1: CA-Bundle erzeugen.** Die Mozilla-CA-Liste (`https://curl.se/ca/cacert.pem`) mit `python3 tools/gen_crt_bundle.py -i cacert.pem` in `data/cert/x509_crt_bundle.bin` umwandeln. Im Code: `extern const uint8_t x509_crt_bundle_start[] asm("_binary_data_cert_x509_crt_bundle_bin_start");` und `tls.setCACertBundle(x509_crt_bundle_start)`.
- [ ] **Step 2: `ota.cpp`.**
  - Manifest per GET mit `HTTPC_STRICT_FOLLOW_REDIRECTS` laden und `parseManifest` aufrufen.
  - Ist `compareVersions(latest, FW_VERSION) > 0` und eine Installation gewünscht: `Update.begin(contentLength)`, `Update.setMD5(md5)`, den Stream in 1-KB-Blöcken schreiben und dabei den Fortschritt zeichnen. `Update.end(true)` prüft die MD5. Nur bei Erfolg folgt `ESP.restart()`.
  - Bei jedem Fehler: `FAILED` mit kurzem deutschem Text, die Anzeige läuft weiter.
  - Rücksprung: `esp_ota_set_boot_partition(esp_ota_get_next_update_partition(nullptr))`, aber nur wenn diese Partition eine gültige App enthält (`esp_ota_get_partition_description` == ESP_OK). Danach Zähler auf 0 setzen und `ESP.restart()`.
- [ ] **Step 3: Einbinden.**
  - `main.cpp`: `otaBootCheck()` als erste Zeile in `setup()`. `otaMarkHealthy()` nach dem ersten erfolgreichen `fetch()` oder beim Anzeigen der WLAN-Einrichtung. `otaLoop()` im `loop()`.
  - Weboberfläche unten: „Version X · Aktuell / Neue Version Y verfügbar / Fehler: …“ und der Button „Nach Updates suchen“, der den Status alle 2 s abfragt.
- [ ] **Step 4:** Run `pio run -e cyd` → SUCCESS, Größe < 1,9 MB. Run `pio test -e native` → PASS.
- [ ] **Step 5: Einmalig per USB flashen.** Mit neuer Partitionstabelle und `FW_VERSION=1.0.0`. Expected: Nach dem Start sind WLAN, Anbieter, Haltestellen und Helligkeit noch da (NVS an `0x9000` unverändert).
- [ ] **Step 6: Am Board prüfen** (zusammen mit Task 6, das Release `1.0.1` braucht das Repo):
  1. Button → „Neue Version 1.0.1 verfügbar“ → Installation mit Fortschritt → Neustart → Weboberfläche zeigt 1.0.1.
  2. Erneut → „Aktuell“.
  3. Während eines Downloads das USB-Kabel ziehen → nach dem Einstecken läuft die alte Version.
  4. Test-Release `1.0.2-crash` (Build mit `-DCRASH_TEST`, Absturz in `setup()` nach `otaBootCheck`) installieren → nach 3 Neustarts läuft wieder 1.0.1. Danach das Release löschen und `1.0.3` als normales Release veröffentlichen.
- [ ] **Step 7:** Commit `feat: updates ueber github-releases mit ruecksprung`

---

### Task 6: Öffentliches Repo und Release-Skript

**Files:**
- Create: `tools/release.sh`
- Modify: `README.md` (Anbieter, Updates, Release-Ablauf, Liste „Anbieter hinzufügen“)

**Interfaces:**
- Consumes: `FW_VERSION`-Flag, Manifest-Format (Task 4/5)

- [ ] **Step 1: `tools/release.sh <X.Y.Z>`.**
  - Abbrechen, wenn das Arbeitsverzeichnis nicht sauber ist oder der Tag schon existiert.
  - `PLATFORMIO_BUILD_FLAGS='-DFW_VERSION=\"X.Y.Z\"' ~/.platformio/penv/bin/pio run -e cyd`
  - `md5` von `.pio/build/cyd/firmware.bin` berechnen, `manifest.json` mit `url=https://github.com/FelixGaebler/busanzeige/releases/download/vX.Y.Z/firmware.bin` schreiben.
  - `git tag vX.Y.Z && git push origin vX.Y.Z && gh release create vX.Y.Z firmware.bin manifest.json --title X.Y.Z --notes ...`
- [ ] **Step 2: Repo anlegen.** `gh repo create FelixGaebler/busanzeige --public --source . --push`. Vorher `git log` auf Geheimnisse prüfen: nur der bekannte NAH.SH-Schlüssel ist enthalten, keine WLAN-Daten.
- [ ] **Step 3:** `tools/release.sh 1.0.1`. Expected: Das Release enthält beide Dateien, und `curl -sL https://github.com/FelixGaebler/busanzeige/releases/latest/download/manifest.json` liefert die Version 1.0.1.
- [ ] **Step 4:** Commit `docs: release-ablauf und anbieter` (vor dem Release, damit der Baum sauber ist).
