# KVG-Busanzeige auf ESP32 „Cheap Yellow Display“ – Design

## Ziel und Warum
Eine Abfahrtsanzeige für den Bus in Kiel (KVG), die zu Hause steht. Sie zeigt live, wann die nächsten Busse an den gewünschten Haltestellen abfahren, damit man nicht aufs Handy schauen muss. Sie ist für den eigenen Gebrauch gedacht.

## Hardware
- ESP32-2432S028R („CYD“, gelbe Platine), 2,8" mit 320×240 Pixeln, ILI9341, resistiver Touch (XPT2046), Stromversorgung über USB.
- Das Display wird quer betrieben (320 breit × 240 hoch).
- Mögliche Abweichung: Manche Versionen haben einen ST7789 statt des ILI9341. Das prüfen wir beim ersten Flashen und stellen dann nur die Treiber-Definition um.

## Ziele
1. **Busanzeige** wie im Referenzbild [referenz-anzeige.png](referenz-anzeige.png). Wo Bild und Text voneinander abweichen, gilt der Text. Linien-Badges werden nicht gebaut, Verspätungen schon (siehe Ziel 2). Aufbau: rote Kopfzeile mit „Abfahrten“ und der aktuellen Uhrzeit (HH:MM), darunter eine Kopfzeile „Linie / Ziel / Min“ und die nächsten **5** Abfahrten mit Liniennummer, Ziel und Minuten bis zur Abfahrt. Die Zeilen sind abwechselnd hell und dunkel hinterlegt.
2. **Minuten** werden aus der Echtzeit berechnet, wenn eine vorhanden ist, sonst aus dem Fahrplan. Bei 0 Minuten steht „jetzt“.
   **Verspätung:** Ist der Bus mindestens 1 Minute später als geplant (Echtzeit minus Plan), steht links neben den Minuten klein und in Rot „+N“. Das Ziel bleibt dabei voll lesbar. Ohne Echtzeit erscheinen die Minuten grau, damit man erkennt, dass es nur Fahrplanzeiten sind. Fällt eine Fahrt aus (laut `hafas-client` ist dann `jny.isCncl` oder `stbStop.dCncl` gesetzt; in den Testdaten kam noch kein Ausfall vor), steht statt der Minuten rot „fällt aus“. Die Daten werden **alle 30 s** neu geladen. Die Minutenanzeige zählt zwischen den Abrufen anhand der Uhr weiter.
3. **Tippen auf den Bildschirm** blendet **5 s** lang die IP-Adresse, die Weboberflächen-URL und den WLAN-Namen ein. Danach kommt automatisch die Busanzeige zurück.
4. **WLAN-Einrichtung am Touchscreen:**
   - Beim ersten Start oder wenn sich das Gerät nicht mit dem gespeicherten WLAN verbinden kann, sucht es nach Netzwerken und zeigt eine Liste mit Name und Signalstärke. Die Liste lässt sich blättern und neu laden.
   - Nach Antippen eines Netzwerks erscheint eine Bildschirmtastatur für das Passwort: QWERTZ, Umschalten zwischen Groß- und Kleinbuchstaben, eine Seite mit Ziffern und Sonderzeichen, Löschen, Abbrechen und OK.
   - Bei Erfolg werden die Zugangsdaten gespeichert und die Busanzeige erscheint. Bei einem Fehler erscheint eine Meldung, danach wieder die Liste.
   - Im Info-Bildschirm aus Ziel 3 kann man über „WLAN ändern“ zur Einrichtung zurückkehren.
   - Beim Start versucht das Gerät 15 s lang, sich mit dem gespeicherten WLAN zu verbinden. Erst wenn das nicht klappt, zeigt es die Liste. Auch dann versucht es im Hintergrund weiter, sich mit dem gespeicherten WLAN zu verbinden. Gelingt das, wechselt es von selbst zur Busanzeige, solange man noch kein Passwort eingibt.
   - Bricht das WLAN im laufenden Betrieb ab, bleibt die Busanzeige stehen. Sie zeigt in der Kopfzeile einen Hinweis „offline“ und verbindet sich still im Hintergrund neu. Es gibt dann keinen Wechsel zur Einrichtung.
   - Offene Netzwerke werden ohne Passwortabfrage verbunden.
5. **Weboberfläche** unter `http://<ip>/`, schlicht und modern, ohne Login, auch auf dem Handy bedienbar:
   - Haltestelle über ein Suchfeld finden. Der ESP32 leitet die Suche an NAH.SH weiter.
   - Für jede Haltestelle die Linien anhaken, die dort angezeigt werden sollen. Die Liste der Linien stammt aus den aktuellen Abfahrten der Haltestelle. „Keine Linie angehakt“ bedeutet: alle Linien anzeigen.
   - Mehrere Haltestellen sind möglich (bis zu 4). Ihre Abfahrten werden zusammengeführt und nach Minuten sortiert.
   - Haltestellen lassen sich entfernen. Über „Speichern“ werden die Einstellungen im Flash abgelegt (`Preferences`) und die Anzeige wird sofort neu geladen.

## Nicht-Ziele
- Kein Hotspot oder Captive Portal, kein WiFiManager.
- Keine Fahrplanauskunft, keine Störungsmeldungen, keine Bahn-Fernzüge mit eigener Darstellung.
- Keine Updates über WLAN (OTA), kein Login, kein HTTPS für die Weboberfläche.
- Kein eigener Server oder Proxy.

## Anti-Ziele
- Die Anzeige darf nie dauerhaft hängen bleiben. Bei Netzwerk- oder API-Fehlern bleiben die letzten Daten mit einem Hinweis stehen, oder es erscheint „Keine Daten“, und der nächste Versuch kommt nach 30 s.
- Keine falschen Minuten: Die Uhrzeit kommt per NTP mit der Zeitzone Europe/Berlin inklusive Sommerzeit.

## Datenquelle (geprüft am 24.11.2026)
NAH.SH HAFAS mgate, die gleichen Daten wie bei `public-transport/nahsh-hafas` und `hafas-client` (Profil `nahsh`).
- `POST https://nahsh.hafas.cloud/gate` mit `Content-Type: application/json`. Die alte Adresse `nah.sh.hafas.de/bin/mgate.exe` leitet per 307 dorthin weiter.
- Gemeinsame Felder: `"client":{"type":"IPH","id":"NAHSH","v":"3000700","name":"NAHSHPROD"}, "ver":"1.30", "auth":{"type":"AID","aid":"r0Ot9FLFNAFxijLW"}, "lang":"de"`
- **Haltestellensuche:** `{"meth":"LocMatch","req":{"input":{"field":"S","loc":{"type":"S","name":"<text>"},"maxLoc":10}}}` → `svcResL[0].res.match.locL[]` mit den Feldern `name`, `lid`, `extId`.
- **Abfahrten:** `{"meth":"StationBoard","req":{"type":"DEP","stbLoc":{"lid":"<lid>"},"maxJny":20,"dur":60}}` → `res.jnyL[]` mit `prodX` (Index in `res.common.prodL[]`, darin `name`, z. B. „Bus 81“), `dirTxt` (Ziel), `date` (YYYYMMDD) sowie `stbStop.dTimeS` (Plan) und `stbStop.dTimeR` (Echtzeit, falls vorhanden). Zeiten haben das Format HHMMSS, ein Präfix wie „01“ bedeutet „+1 Tag“.
- Eine Antwort mit 8 Abfahrten ist etwa 33 KB groß. Sie wird deshalb mit einem `ArduinoJson`-Filter gelesen, sodass nur die benötigten Felder im Speicher landen.
- Für die Liniennummer wird „Bus “ vom Produktnamen abgeschnitten.
- **Risiko:** Der Schlüssel ist inoffiziell und aus der App ausgelesen. Er kann sich ändern. Endpunkt und Schlüssel stehen deshalb als Konstanten an einer Stelle im Code.
- TLS: `WiFiClientSecure` mit `setInsecure()`. Das ist bewusst gewählt: Die Daten sind öffentlich, und ein Zertifikatsablauf würde das Gerät sonst lahmlegen.

## Ansätze
1. **Arduino-C++ mit PlatformIO**, `TFT_eSPI` + `XPT2046_Touchscreen` + `ArduinoJson`. **Gewählt:** volle Kontrolle über das Display und die Tastatur, kein Server nötig, Standardweg für dieses Board.
2. ESPHome: würde zu Home Assistant passen, ist aber umständlich bei großen POST-Antworten mit JSON, bei der Haltestellensuche, bei der eigenen Weboberfläche und bei der Bildschirmtastatur.
3. MicroPython: knapp beim Speicher für 33 KB JSON und mit schwächeren Display-Bibliotheken.

## Entscheidungen des Nutzers
- Datenquelle: NAH.SH HAFAS (siehe oben).
- Plattform: Ansatz 1.
- WLAN-Einrichtung über den Touchscreen statt über einen Hotspot.

## Meine Entscheidungen (korrigierbar)
- 5 Abfahrtszeilen, Aktualisierung alle 30 s, bis zu 4 Haltestellen.
- ~~Keine angehakte Linie bedeutet „alle Linien“.~~ Geändert am 03.12.2026 auf Wunsch des Nutzers: Keine angehakte Linie bedeutet „nichts von dieser Haltestelle anzeigen“.
- Die Weboberfläche ist eine einzelne HTML-Seite, die als String in der Firmware liegt. Es gibt kein Dateisystem.
- Touch-Kalibrierung mit festen Werten für das CYD, die bei Bedarf einmalig angepasst werden.

## Dem Builder überlassen
Codeaufteilung, Schriftarten, die genaue Tastenanordnung, Farben im Detail (orientiert am Referenzbild: Rot `#A0302C`, Creme-Hintergrund), die Form der JSON-Endpunkte der Weboberfläche und die Struktur, in der die Einstellungen gespeichert werden.
