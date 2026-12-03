# Mehrere Verkehrsanbieter und Updates übers Internet – Design

Baut auf [2026-11-24-kvg-busanzeige-design.md](2026-11-24-kvg-busanzeige-design.md) auf. Alles dort gilt weiter, soweit hier nichts anderes steht.

## Ziel und Warum
Die Busanzeige soll nicht mehr nur für die KVG Kiel funktionieren. Der Nutzer wählt in der Weboberfläche einen Verkehrsanbieter. Neue Anbieter und Fehlerbehebungen kommen über Updates aus dem Internet aufs Gerät, ohne USB-Kabel. Der erste zusätzliche Anbieter ist die **CVAG Chemnitz** und dient als Test für das Konzept.

## Ziele
1. **Anbieterliste in der Firmware.** Jeder Anbieter ist ein Tabelleneintrag mit `id`, Anzeigename, Protokoll (`HAFAS` oder `EFA`) und Endpunkt-Daten. Ein neuer Anbieter mit einem bekannten Protokoll ist ein neuer Tabelleneintrag, der per Update aufs Gerät kommt.
   - `kvg-kiel`: „KVG Kiel“, HAFAS, NAH.SH (Werte wie bisher).
   - `cvag-chemnitz`: „CVAG Chemnitz“, EFA, `https://efa.vvo-online.de/VMSSL3/`.
2. **EFA-Unterstützung** (rapidJSON), geprüft am 03.12.2026:
   - Haltestellensuche: `GET XML_STOPFINDER_REQUEST?outputFormat=rapidJSON&type_sf=any&name_sf=<text>&anyObjFilter_sf=2` → `locations[]` mit `id` (z. B. `de:14511:30131`), `name` und `type` (`stop`).
   - Abfahrten: `GET XML_DM_REQUEST?outputFormat=rapidJSON&type_dm=stop&name_dm=<id>&mode=direct&useRealtime=1&limit=40` → `stopEvents[]` mit `transportation.number` (Linie), `transportation.destination.name` (Ziel), `departureTimePlanned` und `departureTimeEstimated` (ISO-8601 **UTC**, z. B. `2026-12-03T14:36:00Z`).
   - Ausfall: `isCancelled == true` oder `realtimeStatus` enthält `TRIP_CANCELLED`.
   - **Unplausible Echtzeit:** Ist die Echtzeit mehr als 120 min später als der Plan, wird die Fahrt verworfen. Im Test kamen Straßenbahnen mit +6 h vor, deren Planzeit längst vorbei war.
   - Kein Schlüssel nötig, 12 Abfahrten entsprechen etwa 18 KB. Gelesen wird mit `ArduinoJson`-Filter direkt aus dem Stream.
   - Namen wie „Chemnitz, Zentralhaltestelle“ werden unverändert angezeigt.
3. **Weboberfläche bleibt einfach.** Oben ein Auswahlfeld „Verkehrsanbieter“. Ein Anbieterwechsel leert die Haltestellenliste, nach einer Rückfrage im Browser. Ganz unten stehen die installierte Version, der Update-Status und ein Button „Nach Updates suchen“.
4. **Updates übers Internet:**
   - Quelle: öffentliches GitHub-Repo `FelixGaebler/busanzeige`. Jede Version ist ein Release mit `firmware.bin` und `manifest.json` (`{"version":"1.1.0","url":"<asset-URL firmware.bin>","md5":"<hex>"}`).
   - Das Gerät liest `https://github.com/FelixGaebler/busanzeige/releases/latest/download/manifest.json` (Weiterleitungen folgen) einmal täglich und auf Knopfdruck in der Weboberfläche.
   - Ist `version` neuer als die eigene (Vergleich nach SemVer), lädt das Gerät die Firmware per HTTPS **mit Zertifikatsprüfung** (Mozilla-Root-CA-Bundle in der Firmware). Die MD5-Prüfsumme wird über `Update.setMD5` geprüft. Danach startet das Gerät neu. Während des Updates zeigt das Display „Update wird installiert …“ mit Fortschritt.
   - Ein abgebrochener oder fehlerhafter Download ändert nichts, weil die alte Version aktiv bleibt.
   - **Rücksprung:** Startet die neue Version dreimal hintereinander neu, ohne einmal erfolgreich Abfahrten geladen oder die WLAN-Einrichtung angezeigt zu haben, bootet das Gerät die vorherige Version. Der Zähler liegt in NVS.
   - Version per Build-Flag `FW_VERSION`, gesetzt aus dem Git-Tag beim Release.
5. **Release-Ablauf für den Entwickler:** Ein Skript `tools/release.sh <version>` baut die Firmware, erzeugt `manifest.json` mit MD5, erstellt den Git-Tag `v<version>` und das GitHub-Release mit beiden Dateien.
6. **Einmalige Umstellung per USB:** Die Partitionstabelle wechselt von `huge_app.csv` (keine OTA-Partition) auf `min_spiffs.csv` (2 × 1,9 MB App). Die Firmware ist zurzeit 1,05 MB groß. NVS bleibt an derselben Adresse, WLAN und Einstellungen sollen erhalten bleiben. Das wird beim Flashen geprüft.

## Nicht-Ziele
- Kein Download der Anbieterliste ohne Firmware-Update.
- Keine Signatur der Firmware. Die Echtheit kommt aus HTTPS mit Zertifikatsprüfung gegenüber GitHub.
- Keine Betaversionen oder Update-Kanäle, kein Zurückrollen per Knopf.
- Keine Anbieter mit anderen Protokollen (TRIAS, GTFS-RT …) in diesem Schritt.
- Nur ein Anbieter pro Gerät.

## Anti-Ziele
- Ein Update darf das Gerät nie unbrauchbar machen, auch nicht bei Stromausfall mitten im Update.
- Der automatische Update-Check darf die Anzeige nicht spürbar blockieren. Er läuft höchstens einmal täglich, nachts zwischen 3 und 4 Uhr, oder per Knopf.

## Ansätze
1. **Anbieterliste in der Firmware, Updates über GitHub-Releases.** Gewählt: wenige bewegliche Teile, kostenlos, mit echter TLS-Prüfung.
2. Anbieterliste als JSON aus dem Internet: Neue Verbünde ohne Firmware-Update, dafür mehr Fehlerquellen. Der Nutzer wollte ausdrücklich Updates.
3. Eigener Update-Server: muss betrieben und abgesichert werden.

## Entscheidungen des Nutzers
- Neue Anbieter sollen über Updates kommen können.
- Die Weboberfläche soll einfach bleiben.
- Das Repo darf öffentlich sein (Code und der NAH.SH-Schlüssel werden sichtbar, der Schlüssel ist ohnehin öffentlich in `hafas-client`).
- Chemnitz/CVAG als Testanbieter.

## Meine Entscheidungen (korrigierbar)
- Datenquelle für Chemnitz: VVO-EFA (`VMSSL3`).
- Grenze für unplausible Echtzeit: 120 min.
- MD5 statt SHA-256 (Integrität). Die Echtheit sichert TLS.
- Repo-Name `busanzeige`, Update-Check täglich zwischen 3 und 4 Uhr.
- Eigener Rücksprung-Mechanismus über einen Boot-Zähler, weil der vorgebaute Arduino-Core 2.x keinen App-Rollback aktiviert hat.
- Bestehende Geräte ohne gespeicherten Anbieter gelten als `kvg-kiel`.

## Dem Builder überlassen
Codeaufteilung der Provider-Schnittstelle, wie das CA-Bundle erzeugt und eingebettet wird, die Fortschrittsanzeige im Detail, das Format der Web-API-Erweiterungen.
