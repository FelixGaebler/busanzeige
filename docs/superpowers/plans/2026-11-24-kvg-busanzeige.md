# KVG-Busanzeige Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** ESP32-CYD-Firmware, die Live-Abfahrten der KVG Kiel mit Verspätungen anzeigt. WLAN wird am Touchscreen eingerichtet, Haltestellen und Linien über eine Weboberfläche.

**Architecture:** Die reine Logik (HAFAS-Antwort parsen, Zeiten und Minuten berechnen, Linien filtern, Einstellungen als JSON, Tastatur-Trefferprüfung) liegt in `lib/busdata/` und wird per PlatformIO `native` am Mac getestet. Alles mit Hardwarebezug (Display, Touch, WLAN, HTTPS, Webserver, Preferences) liegt in `src/` und wird am echten Board geprüft. `main.cpp` ist eine kleine Zustandsmaschine mit den Zuständen `WIFI_SETUP`, `BOARD` und `INFO`.

**Tech Stack:** PlatformIO (Arduino-Framework, `espressif32`), TFT_eSPI, U8g2_for_TFT_eSPI (Schriften mit Umlauten), XPT2046_Touchscreen, ArduinoJson 7, ESP32 `WebServer`, `HTTPClient`, `WiFiClientSecure`, `Preferences`, Unity (native Tests).

**Spec:** [docs/superpowers/specs/2026-11-24-kvg-busanzeige-design.md](../specs/2026-11-24-kvg-busanzeige-design.md)

## Global Constraints

- Display quer, 320×240. Rote Kopfzeile `#A0302C`, Creme-Hintergrund, Zeilen abwechselnd hell/dunkel, Spalten „Linie / Ziel / Min“, **5** Abfahrtszeilen.
- Aktualisierung alle **30 s**, Info-Bildschirm nach dem Tippen **5 s**, WLAN-Verbindungsversuch beim Start **15 s**, höchstens **4** Haltestellen.
- 0 Minuten → „jetzt“. Verspätung ≥ 1 min → klein und rot „+N“ links neben den Minuten. Ohne Echtzeit → Minuten grau. Ausfall → rot „fällt aus“.
- Keine angehakte Linie bei einer Haltestelle = alle Linien.
- Endpunkt `https://nahsh.hafas.cloud/gate`. Kopf: `"client":{"type":"IPH","id":"NAHSH","v":"3000700","name":"NAHSHPROD"},"ver":"1.30","auth":{"type":"AID","aid":"r0Ot9FLFNAFxijLW"},"lang":"de"`. Endpunkt und Schlüssel stehen als Konstanten nur in `src/hafas.cpp`.
- TLS mit `WiFiClientSecure::setInsecure()`.
- Zeitzone `CET-1CEST,M3.5.0,M10.5.0/3`, NTP `pool.ntp.org`.
- WLAN-Abbruch im Betrieb: Busanzeige bleibt, die Kopfzeile zeigt „offline“, das Gerät verbindet sich im Hintergrund neu. Kein Wechsel zur Einrichtung.
- Kein Hotspot, kein WiFiManager, kein OTA, kein Login, kein Dateisystem. Die Webseite liegt als String in der Firmware.
- Alle sichtbaren Texte stehen auf Deutsch. Umlaute müssen korrekt dargestellt werden (z. B. „Reventloubrücke“). Deshalb wird **sämtlicher Text** über U8g2-Fonts mit `_tf`-Endung (Latin-1) gezeichnet, nicht über die eingebauten TFT_eSPI-Fonts.

## Review Focus

1. Linie „1“ darf nicht auf „11“ oder „51“ passen. Linien werden als ganze Einträge der Kommaliste verglichen. → Test in Task 1.
2. Abfahrten nach Mitternacht: HAFAS-Zeit mit Tagespräfix (`"01001500"`) muss für den Folgetag gelten und darf nicht −1430 Minuten ergeben. → Test in Task 1.
3. Fehlende Echtzeit (`dTimeR` fehlt) ergibt graue Planminuten und keinen Verspätungsmarker. Ein verfrühter Bus (Echtzeit vor Plan) bekommt keinen „+“-Marker. → Test in Task 1.
4. API-Fehler (`err` ≠ `"OK"`, leere `jnyL`, HTTP ≠ 200, Timeout): Die letzten Daten bleiben mit dem Hinweis „veraltet“ stehen. Gab es noch nie Daten, erscheint „Keine Daten“. Es folgt kein Absturz oder Neustart. → Test (Parser gibt −1 zurück) in Task 1, Hardwareprüfung in Task 5.
5. Eingaben aus der Weboberfläche: mehr als 4 Haltestellen, zu lange Namen, `lid` oder Linienlisten und kaputtes JSON werden gekürzt bzw. abgelehnt, ohne Pufferüberlauf. → Test in Task 2.

---

### Task 1: Projektgerüst und Abfahrtslogik

**Files:**
- Create: `platformio.ini`, `.gitignore`, `lib/busdata/departures.h`, `lib/busdata/departures.cpp`, `test/test_departures/test_main.cpp`
- Fixture (existiert schon): `test/fixtures/stationboard_dreiecksplatz.json` (echte, gekürzte NAH.SH-Antwort vom 24.11.2026, Dreiecksplatz)

**Interfaces:**
- Produces:
  ```cpp
  struct Departure {
    char line[8];      // "81"
    char dest[40];     // "Suchsdorf" (UTF-8)
    long planMin;      // Minuten seit 1970-01-01 in Ortszeit
    long realMin;      // -1 = keine Echtzeit
    bool cancelled;
  };
  long localMinutes(int year, int month, int day, int hour, int minute); // Ortszeit, Kalenderrechnung ohne mktime
  long hafasMinutes(const char* yyyymmdd, const char* hafasTime);        // "HHMMSS" oder "DDHHMMSS"
  bool lineAllowed(const char* line, const char* allowedCsv);            // "" = alle
  void stationBoardFilter(JsonDocument& filter);                          // ArduinoJson-Filter
  int  parseStationBoard(JsonDocument& doc, const char* allowedCsv, Departure* out, int max); // Anzahl, -1 bei err != "OK"
  void sortDepartures(Departure* d, int n);   // nach effektiver Zeit (realMin falls >=0, sonst planMin)
  long effectiveMin(const Departure& d);
  int  delayMin(const Departure& d);          // 0 wenn keine Echtzeit oder früher als geplant
  int  uniqueLines(const Departure* d, int n, char out[][8], int max); // sortiert numerisch, dann alphabetisch
  ```

- [ ] **Step 1: Repo und Gerüst anlegen**
  `git init`. In `.gitignore` steht `.pio/`.
  `platformio.ini` mit zwei Umgebungen:
  - `[env:cyd]`: `platform = espressif32`, `board = esp32dev`, `framework = arduino`, `monitor_speed = 115200`, `board_build.partitions = huge_app.csv`, `lib_deps = bodmer/TFT_eSPI, olikraus/U8g2_for_TFT_eSPI, paulstoffregen/XPT2046_Touchscreen, bblanchon/ArduinoJson@^7`. Als `build_flags` die CYD-Belegung: `-DUSER_SETUP_LOADED -DILI9341_2_DRIVER -DTFT_WIDTH=240 -DTFT_HEIGHT=320 -DTFT_MISO=12 -DTFT_MOSI=13 -DTFT_SCLK=14 -DTFT_CS=15 -DTFT_DC=2 -DTFT_RST=-1 -DTFT_BL=21 -DTFT_BACKLIGHT_ON=HIGH -DUSE_HSPI_PORT -DSPI_FREQUENCY=55000000 -DSPI_READ_FREQUENCY=20000000`. Außerdem `test_ignore = *`.
  - `[env:native]`: `platform = native`, `lib_deps = bblanchon/ArduinoJson@^7`, `build_flags = -std=c++17`.

- [ ] **Step 2: Failing Tests schreiben** in `test/test_departures/test_main.cpp`. Die Fixture wird per `fopen("test/fixtures/stationboard_dreiecksplatz.json")` gelesen.
  ```cpp
  test_localMinutes_epoch:        TEST_ASSERT_EQUAL(0, localMinutes(1970,1,1,0,0));
  test_localMinutes_leap:         TEST_ASSERT_EQUAL(localMinutes(2024,2,28,0,0)+2*1440, localMinutes(2024,3,1,0,0));
  test_hafas_plain:               TEST_ASSERT_EQUAL(localMinutes(2026,11,24,19,56), hafasMinutes("20261124","195600"));
  test_hafas_dayPrefix:           TEST_ASSERT_EQUAL(localMinutes(2026,11,25,0,15), hafasMinutes("20261124","01001500"));
  test_hafas_monthRollover:       TEST_ASSERT_EQUAL(localMinutes(2026,12,1,0,5), hafasMinutes("20261130","01000500"));
  test_lineAllowed_empty:         TEST_ASSERT_TRUE(lineAllowed("81",""));
  test_lineAllowed_exactToken:    TEST_ASSERT_FALSE(lineAllowed("1","11,51")); TEST_ASSERT_TRUE(lineAllowed("51","11,51"));
  test_parse_fixture_all:         n = parseStationBoard(doc,"",out,20); TEST_ASSERT_TRUE(n >= 8);
                                  out[0]: line "81", dest "Suchsdorf", planMin = hafasMinutes("20261124","195600"),
                                  realMin = hafasMinutes("20261124","200200"); delayMin(out[0]) == 6
  test_parse_lineStrip:           keine Linie in out beginnt mit "Bus"
  test_parse_noRealtime:          der Eintrag Linie "51" Richtung "Reventloubrücke" hat realMin == -1, delayMin == 0
  test_parse_filter:              n = parseStationBoard(doc,"12,62",...); alle out[i].line ∈ {"12","62"}, n >= 3
  test_parse_cancelled:           Inline-JSON mit einem Eintrag "stbStop":{"dTimeS":"120000","dCncl":true} → cancelled == true;
                                  ebenso "isCncl":true auf Fahrt-Ebene
  test_parse_error:               Inline-JSON {"svcResL":[{"err":"PARSE"}]} → -1
  test_parse_emptyList:           Inline-JSON mit err "OK" und "jnyL":[] → 0
  test_parse_maxRespected:        parseStationBoard(doc,"",out,3) == 3
  test_delay_early:               Departure mit realMin = planMin-2 → delayMin == 0
  test_sort:                      drei Departures mit (plan 10, real -1), (plan 5, real 12), (plan 8, real 8) → Reihenfolge 8, 10, 12
  test_uniqueLines:               aus der Fixture: keine Duplikate, "11" vor "62", Anzahl ≥ 6
  ```
  Die Tests parsen die Fixture mit `deserializeJson(doc, buf, DeserializationOption::Filter(filter))` und `stationBoardFilter(filter)`, damit der Filter mitgetestet wird.

- [ ] **Step 3: Tests laufen lassen, Fehlschlag sehen**
  Run: `pio test -e native`
  Expected: Kompilierfehler „departures.h not found“.

- [ ] **Step 4: `lib/busdata/departures.{h,cpp}` implementieren**
  - Liniennummer: `prodL[prodX].name` ohne führendes „Bus“ und Leerzeichen. Andere Produkte (z. B. „RE 7“) bleiben unverändert.
  - Ausfall: `jny.isCncl == true` oder `stbStop.dCncl == true`.
  - Der Filter enthält nur `svcResL[0].err` und `svcResL[0].res.common.prodL[].name`, außerdem in `svcResL[0].res.jnyL[]` die Felder `prodX`, `dirTxt`, `date`, `isCncl` sowie `stbStop.dTimeS`, `stbStop.dTimeR` und `stbStop.dCncl`.
  - `localMinutes` nutzt den days-from-civil-Algorithmus (Howard Hinnant).
  - Strings werden mit `strlcpy` bzw. sicherem Kürzen kopiert. Auf `native` gibt es kein `strlcpy`, dort wird ein kleiner `copyStr`-Helfer in `departures.cpp` verwendet.

- [ ] **Step 5: Tests grün**
  Run: `pio test -e native` → Expected: alle PASS.

- [ ] **Step 6: Commit** `feat: abfahrtslogik mit hafas-parser und tests`

---

### Task 2: Einstellungen als JSON

**Files:**
- Create: `lib/busdata/settings.h`, `lib/busdata/settings.cpp`, `test/test_settings/test_main.cpp`

**Interfaces:**
- Produces:
  ```cpp
  constexpr int MAX_STOPS = 4;
  struct Stop { char lid[128]; char name[48]; char lines[64]; }; // lines: "81,62" oder ""
  struct Settings { Stop stops[MAX_STOPS]; int count; };
  // JSON-Format (auch für die Web-API): {"stops":[{"lid":"...","name":"...","lines":["81","62"]}]}
  size_t settingsToJson(const Settings& s, char* buf, size_t len);
  bool   settingsFromJson(const char* json, Settings& out); // false bei kaputtem JSON; out bleibt dann unverändert
  ```

- [ ] **Step 1: Failing Tests**
  ```cpp
  test_roundtrip:          2 Stops mit Umlaut-Name "Reventloubrücke" und lines "81,62" → toJson → fromJson → gleiche Felder
  test_emptyLines:         lines "" ↔ "lines":[]
  test_maxStops:           JSON mit 6 Stops → count == 4
  test_truncate:           name mit 200 Zeichen → strlen(name) <= 47, lid mit 300 Zeichen → strlen(lid) <= 127, kein Überlauf
  test_tooManyLines:       30 Linien → lines endet nicht mit Komma, strlen <= 63, enthält nur vollständige Einträge
  test_brokenJson:         settingsFromJson("{oops", s) == false, s.count unverändert
  test_missingLid:         Stop ohne "lid" wird übersprungen
  test_utf8Truncate:       Kürzen schneidet kein Mehrbyte-Zeichen in der Mitte durch (letztes Byte ist kein UTF-8-Lead-Byte ohne Folgebytes)
  ```

- [ ] **Step 2: Run** `pio test -e native -f test_settings` → Expected: FAIL (Header fehlt)

- [ ] **Step 3: `settings.{h,cpp}` implementieren** (ArduinoJson, UTF-8-sicheres Kürzen als Helfer in `settings.cpp`)

- [ ] **Step 4: Run** `pio test -e native` → Expected: alle PASS

- [ ] **Step 5: Commit** `feat: einstellungen als json mit grenzen`

---

### Task 3: Display und Touch – Busanzeige und Info-Bildschirm

**Files:**
- Create: `src/display.h`, `src/display.cpp`, `src/touch.h`, `src/touch.cpp`, `src/main.cpp` (Testaufbau mit festen Beispieldaten)

**Interfaces:**
- Consumes: `Departure`, `effectiveMin`, `delayMin` (Task 1)
- Produces:
  ```cpp
  void displayBegin();                                       // Rotation 1, Backlight an, U8g2 mit tft verbunden
  enum class BoardStatus { OK, OFFLINE, STALE, NO_DATA };
  void drawBoard(const Departure* d, int n, long nowMin, const char* clockHHMM, BoardStatus st);
  void drawInfo(const char* ip, const char* ssid);           // inkl. Button „WLAN ändern“
  bool infoWifiButtonHit(int x, int y);
  void drawMessage(const char* title, const char* text);     // Vollbild-Meldung, z. B. „Verbinde mit WLAN …“
  void touchBegin();
  bool touchGet(int& x, int& y);                              // Bildschirmkoordinaten 0..319 / 0..239, true bei Berührung, entprellt
  ```

- [ ] **Step 1: Touch-Kalibrierung festlegen** in `touch.cpp`: XPT2046 auf eigenem `SPIClass(VSPI)` mit CLK 25, MISO 39, MOSI 32, CS 33, IRQ 36 und `setRotation(1)`. Die Rohwerte werden über `map` umgerechnet: x 200…3700 → 0…319, y 240…3800 → 0…239. Die Werte stehen als `constexpr` am Dateianfang.

- [ ] **Step 2: `drawBoard` umsetzen.** Layout (Pixel):
  - Kopfzeile 0–34: Rot `#A0302C`, links „Abfahrten“ fett, rechts die Uhrzeit. Bei `OFFLINE` steht „offline“, bei `STALE` „veraltet“ klein links neben der Uhrzeit.
  - Spaltenkopf 35–56: Creme dunkel, „Linie“ bei x=8, „Ziel“ bei x=56, „Min“ rechtsbündig bei x=312, kleine graue Schrift.
  - 5 Zeilen à 36 px ab y=57, abwechselnd `#F3EEE3` / `#E6DFD0`. Die Linie steht fett. Das Ziel wird gekürzt, sodass es nicht in die Minuten-Spalte ragt (ab x=250 ist Schluss). Die Minuten stehen fett und rechtsbündig, Varianten wie in den Global Constraints.
  - `NO_DATA` mit n == 0: zentriert „Keine Daten“.
  - Es wird nur neu gezeichnet, was sich geändert hat, oder über ein Sprite, damit es nicht flackert (Entscheidung des Builders).

- [ ] **Step 3: Testaufbau in `main.cpp`**: Es werden feste Beispieldaten gezeichnet, darunter eine Verspätung, eine Fahrt ohne Echtzeit, ein Ausfall, „jetzt“ und „Reventloubrücke“. Ein Tippen zeigt `drawInfo("192.168.0.42","TestWLAN")` für 5 s, danach kommt wieder die Busanzeige.

- [ ] **Step 4: Bauen** — Run: `pio run -e cyd` → Expected: `SUCCESS`

- [ ] **Step 5: Am Board prüfen** (Board per USB anschließen) — Run: `pio run -e cyd -t upload && pio device monitor`
  Expected: Die Anzeige entspricht dem Referenzbild, Umlaute sind korrekt, „+6“ ist rot und die graue Zeile ist grau. Ein Tippen zeigt die Info, die nach 5 s verschwindet.
  Falls das Bild gespiegelt ist oder falsche Farben hat: auf `ST7789_DRIVER` bzw. `TFT_INVERSION_ON` umstellen. Falls Touch-Punkte versetzt sind: die Kalibrierwerte aus Step 1 anpassen und die gemessenen Werte im Kommentar festhalten.

- [ ] **Step 6: Commit** `feat: busanzeige und info-bildschirm am display`

---

### Task 4: WLAN-Einrichtung am Touchscreen

**Files:**
- Create: `lib/busdata/keyboard_layout.h`, `lib/busdata/keyboard_layout.cpp`, `test/test_keyboard/test_main.cpp`, `src/wifisetup.h`, `src/wifisetup.cpp`
- Modify: `src/main.cpp` (Zustand `WIFI_SETUP`, Startablauf)

**Interfaces:**
- Produces:
  ```cpp
  // keyboard_layout: reine Logik, Tastatur im unteren Bereich y 80..239, 4 Reihen à 40 px
  enum class KbPage { LOWER, UPPER, SYMBOLS };
  enum : int { KEY_NONE = 0, KEY_SHIFT = -1, KEY_PAGE = -2, KEY_BACKSPACE = -3, KEY_CANCEL = -4, KEY_OK = -5, KEY_SPACE = ' ' };
  int  keyAt(KbPage page, int x, int y);              // Zeichen (ASCII) oder KEY_*
  const char* keyLabel(KbPage page, int row, int col); // für das Zeichnen
  int  keyCount(KbPage page, int row);
  // wifisetup
  void wifiSetupStart();                 // scannt und zeigt die Liste
  bool wifiSetupLoop();                  // true, sobald verbunden und Daten gespeichert
  void wifiConnectSaved();               // WiFi.begin mit gespeicherten Daten (Preferences, Namespace "wifi", Keys "ssid"/"pass")
  bool wifiHasSaved();
  ```

- [ ] **Step 1: Failing Tests** für `keyAt`
  ```cpp
  test_lower_q:        keyAt(LOWER, 16, 100) == 'q'
  test_upper_Q:        keyAt(UPPER, 16, 100) == 'Q'
  test_qwertz_z:       In der obersten Buchstabenreihe ist die 6. Taste 'z' (QWERTZ)
  test_symbols_digit:  keyAt(SYMBOLS, 16, 100) == '1'
  test_special:        Shift-, Löschen-, OK- und Abbrechen-Tasten liefern die KEY_*-Werte an ihren Positionen
  test_outside:        keyAt(LOWER, 5, 20) == KEY_NONE (Bereich des Eingabefelds)
  test_allPrintable:   Jede Taste auf jeder Seite liefert entweder ein druckbares ASCII-Zeichen oder einen KEY_*-Wert
  ```
  Die Symbol-Seite deckt die Ziffern 0–9 und die üblichen Passwortzeichen ab: `!@#$%&*-_+=?.,:;/()'"<>[]{}~^|\` sowie das Leerzeichen.

- [ ] **Step 2: Run** `pio test -e native -f test_keyboard` → FAIL

- [ ] **Step 3: `keyboard_layout.cpp` implementieren** → Run `pio test -e native` → PASS

- [ ] **Step 4: `wifisetup.cpp` umsetzen.** Bildschirme:
  - **Liste:** Titel „WLAN wählen“, Buttons „Neu suchen“ und Pfeile hoch/runter, 5 Einträge pro Seite mit SSID und Signal in Balken. Doppelte SSIDs werden zusammengefasst, Netze ohne SSID ausgelassen.
  - **Passwort:** Oben die SSID und das Eingabefeld (Klartext, bis 63 Zeichen), darunter die Tastatur. „Abbrechen“ führt zurück zur Liste.
  - **Offene Netze** (`WIFI_AUTH_OPEN`) werden direkt ohne Passwortabfrage verbunden.
  - **Verbinden:** `drawMessage("Verbinde …", ssid)`, bis zu 15 s warten. Bei Erfolg werden die Daten in `Preferences` gespeichert. Bei einem Fehler erscheint 2 s lang „Verbindung fehlgeschlagen“, danach wieder die Liste.

- [ ] **Step 5: Startablauf in `main.cpp`**
  - Sind gespeicherte Daten vorhanden, wird `drawMessage("Verbinde mit WLAN", ssid)` angezeigt und bis zu 15 s gewartet. Klappt die Verbindung, geht es weiter zu `BOARD`, sonst zu `WIFI_SETUP`.
  - In `WIFI_SETUP` mit gespeicherten Daten wird alle 30 s `wifiConnectSaved()` versucht, aber nur solange der Passwort-Bildschirm nicht offen ist. Bei Erfolg geht es zu `BOARD`.
  - `WiFi.setAutoReconnect(true)` ist gesetzt. In `BOARD` führt `WiFi.status() != WL_CONNECTED` nur zu `BoardStatus::OFFLINE`, nie zu `WIFI_SETUP`.
  - Der Button „WLAN ändern“ im Info-Bildschirm führt zu `wifiSetupStart()`.

- [ ] **Step 6: Am Board prüfen.** `pio run -e cyd -t upload`. Zuerst die gespeicherten Daten löschen (einmalig `Preferences.clear()` per Build-Flag `-DWIPE_WIFI` oder per Serial-Befehl, Wahl des Builders). Dann prüfen:
  1. Die Liste erscheint mit den eigenen Netzen.
  2. Ein falsches Passwort führt zur Fehlermeldung und zurück zur Liste.
  3. Mit dem richtigen Passwort ist das Gerät verbunden. Nach einem Neustart verbindet es sich ohne Eingabe.
  4. Router bzw. Hotspot aus: Die Busanzeige zeigt „offline“. Wieder an: Nach spätestens 30 s ist „offline“ verschwunden.

- [ ] **Step 7: Commit** `feat: wlan-einrichtung per touch mit bildschirmtastatur`

---

### Task 5: Live-Daten von NAH.SH und Uhrzeit

**Files:**
- Create: `src/hafas.h`, `src/hafas.cpp`, `src/store.h`, `src/store.cpp`
- Modify: `src/main.cpp` (Beispieldaten durch Live-Abruf ersetzen)

**Interfaces:**
- Consumes: `parseStationBoard`, `stationBoardFilter`, `sortDepartures` (Task 1), `Settings`, `settingsFromJson`, `settingsToJson` (Task 2), `drawBoard` (Task 3)
- Produces:
  ```cpp
  // hafas
  int  hafasStationBoard(const char* lid, const char* allowedCsv, Departure* out, int max); // -1 bei Fehler
  int  hafasSearch(const char* query, JsonDocument& result); // füllt [{"name":..,"lid":..}], max 10; -1 bei Fehler
  // store (Preferences, Namespace "bus", Key "cfg" als JSON-String)
  void loadSettings(Settings& s);
  bool saveSettings(const Settings& s);
  ```

- [ ] **Step 1: `hafas.cpp` umsetzen.**
  - `HTTPClient` mit `WiFiClientSecure` (`setInsecure()`), Timeout 8 s.
  - **`http.useHTTP10(true)`**, damit keine Chunked-Antwort kommt. Nur dann kann `deserializeJson(doc, http.getStream(), DeserializationOption::Filter(...))` direkt aus dem Stream lesen.
  - StationBoard mit `maxJny: 20`, `dur: 90`. LocMatch mit `"input":{"field":"S","loc":{"type":"S","name":q},"maxLoc":10}`.
  - Den Request-Body mit ArduinoJson bauen, damit Sonderzeichen in der Suche korrekt escaped werden.

- [ ] **Step 2: Hauptschleife in `main.cpp`**
  - Nach der WLAN-Verbindung: `configTzTime("CET-1CEST,M3.5.0,M10.5.0/3","pool.ntp.org")`. Bis die Uhr gestellt ist (Jahr ≥ 2025), zeigt das Gerät „Uhrzeit wird geladen …“.
  - Alle 30 s und sofort nach dem Speichern über die Weboberfläche wird für jede Haltestelle `hafasStationBoard` aufgerufen. Die Ergebnisse werden in einem Array (Größe 4×20) gesammelt, dann `sortDepartures` und zuletzt die ersten 5 mit `effectiveMin >= nowMin` oder `cancelled` angezeigt.
  - Liefern alle Haltestellen −1, bleiben die alten Daten mit `STALE` stehen bzw. `NO_DATA`, wenn es noch keine gab. Gibt es keine Haltestelle, erscheint `drawMessage("Keine Haltestelle", "Einrichten unter http://<ip>/")`.
  - Jede Minute wird ohne Netzabruf neu gezeichnet (die Uhr und die Minuten zählen weiter).
  - Der HTTP-Abruf blockiert bis zu 8 s × Haltestellen. Das ist akzeptiert, ein Tippen wird dann eben erst danach angenommen.

- [ ] **Step 3: Bauen** — Run: `pio run -e cyd` → `SUCCESS`, RAM- und Flash-Nutzung im Log notieren.

- [ ] **Step 4: Am Board prüfen.** Zum Test wird vorübergehend `Dreiecksplatz` (lid aus der Spec-Prüfung, `A=1@O=Kiel Dreiecksplatz@X=10131760@Y=54330030@U=100@L=9049014@p=1795480193@`) über das Build-Flag `-DTEST_STOP` als Default gesetzt.
  Expected: Echte Abfahrten erscheinen. Die Minuten stimmen mit der NAH.SH-App bzw. kvg-kiel.de überein (±1). Im Serial-Log steht pro Abruf der freie Heap, der über 10 Abrufe stabil bleibt. Danach `TEST_STOP` entfernen.

- [ ] **Step 5: Commit** `feat: live-abfahrten von nah.sh und ntp-uhr`

---

### Task 6: Weboberfläche

**Files:**
- Create: `src/web.h`, `src/web.cpp`, `src/web_page.h` (HTML/CSS/JS als `R"rawliteral(...)rawliteral"`)
- Modify: `src/main.cpp` (`webBegin()` nach der WLAN-Verbindung, `webLoop()` in `loop()`)

**Interfaces:**
- Consumes: `hafasSearch`, `hafasStationBoard`, `uniqueLines`, `loadSettings`, `saveSettings`, `settingsToJson`, `settingsFromJson`
- Produces:
  ```cpp
  void webBegin(Settings& live, volatile bool& refreshNow); // setzt refreshNow=true nach dem Speichern
  void webLoop();
  ```
  HTTP-API:
  - `GET /` → Seite
  - `GET /api/settings` → Settings-JSON (Format aus Task 2)
  - `POST /api/settings` (Body = Settings-JSON) → 200 `{"ok":true}` bzw. 400 bei kaputtem JSON
  - `GET /api/search?q=<text>` → `[{"name":"Kiel Dreiecksplatz","lid":"A=1@..."}]`, 502 bei HAFAS-Fehler; `q` < 2 Zeichen → `[]`
  - `GET /api/lines?lid=<lid>` → `["11","12","62",...]` (`uniqueLines` über `hafasStationBoard(lid,"",...,20)`), 502 bei Fehler

- [ ] **Step 1: `web_page.h` schreiben.** Eine Seite ohne externe Ressourcen (das Gerät soll auch ohne CDN laufen), System-Schriften, Akzentfarbe `#A0302C`, max. 480 px breit, mobilfreundlich. Aufbau:
  - Suchfeld, das nach 300 ms Pause sucht, und eine Trefferliste. Ein Klick fügt die Haltestelle hinzu. Bei 4 Haltestellen ist das Hinzufügen deaktiviert.
  - Pro Haltestelle eine Karte mit Name, „Entfernen“ und den Linien als Chips zum An- und Abhaken. Darunter steht „Keine ausgewählt = alle Linien“.
  - „Speichern“-Button mit Rückmeldung „Gespeichert ✓“ bzw. einer Fehlermeldung.
  - Alle Texte werden per `textContent` eingesetzt, nie per `innerHTML` (die Haltestellennamen kommen von außen).

- [ ] **Step 2: `web.cpp` mit ESP32-`WebServer` umsetzen.**
  - Der POST-Body steht in `server.arg("plain")` und wird über `settingsFromJson` geprüft und begrenzt. Gespeichert wird nur bei `true`.
  - Die `lid` wird ausschließlich als JSON-Wert an HAFAS weitergereicht.

- [ ] **Step 3: Bauen** — `pio run -e cyd` → `SUCCESS`

- [ ] **Step 4: Am Board prüfen.**
  ```bash
  curl "http://<ip>/api/search?q=Dreiecksplatz"     # → Liste mit "Kiel Dreiecksplatz"
  curl "http://<ip>/api/lines?lid=<lid daraus>"      # → ["11","12",...]
  curl -X POST "http://<ip>/api/settings" -d '{oops' # → 400
  ```
  Im Browser am Handy: Zwei Haltestellen hinzufügen, an einer nur Linie 81 anhaken und speichern. Die Anzeige aktualisiert sich innerhalb weniger Sekunden und zeigt nur noch 81 von der einen sowie alles von der anderen Haltestelle. Nach einem Neustart sind die Einstellungen noch da.

- [ ] **Step 5: Commit** `feat: weboberflaeche fuer haltestellen und linien`

---

### Task 7: Abschluss

**Files:**
- Create: `README.md` (kurz: Board, Flashen mit `pio run -e cyd -t upload`, erste Einrichtung, Hinweis auf den inoffiziellen NAH.SH-Schlüssel und wo man ihn ändert, Kalibrierwerte)

- [ ] **Step 1: Alle Tests** — `pio test -e native` → alle PASS; `pio run -e cyd` → SUCCESS
- [ ] **Step 2: Dauertest am Board** — 1 h laufen lassen. Expected: Kein Neustart (Serial-Log ohne `rst:`), der freie Heap bleibt stabil, nach dem Ab- und Anschalten des Routers kommt die Anzeige von selbst zurück.
- [ ] **Step 3: Commit** `docs: readme`
