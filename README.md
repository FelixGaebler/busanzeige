# Busanzeige (ESP32 „Cheap Yellow Display“)

Live-Abfahrten des Nahverkehrs auf dem ESP32-2432S028R (2,8", ILI9341, Touch), mit Verspätungen. Unterstützte Anbieter: **KVG Kiel**, **CVAG Chemnitz**, **DVB Dresden**, **VVO Oberelbe**, **VRR** (Rhein-Ruhr, z. B. Bochum), **SVG Sylt**, **HVV** (Hamburg, über NAH.SH), **Ruhrbahn** (Essen, Mülheim), **RSVG** (Rhein-Sieg), **KVV** (Karlsruhe), **EVAG** (Erfurt), **JNV** (Jena) und **BVG** (Berlin, über VBB). Updates kommen automatisch über GitHub-Releases.

## Flashen

```bash
~/.platformio/penv/bin/pio run -e cyd -t upload
~/.platformio/penv/bin/pio device monitor
```

(Die Homebrew-`pio` läuft mit Python 3.15. Die ESP32-Plattform braucht ≤ 3.14, deshalb die `pio` aus `~/.platformio/penv`.)

Tests am Mac: `~/.platformio/penv/bin/pio test -e native`

## Simulator (ohne Platine)

```bash
~/.platformio/penv/bin/pio run -e sim -t exec
```

Dann <http://localhost:8032/sim> öffnen: links die Haltestelle (Klick auf den Bildschirm = Touch, Klick auf das schwarze Gehäuse nicht), rechts die Weboberfläche im iPhone mit benutzbarer Adressleiste. Es läuft der echte Code aus `src/` mit echten Abfahrten. Beim ersten Start ein WLAN antippen, jedes Passwort passt.

- Einstellungen liegen in `.pio/sim-nvs.json`. Datei löschen = frisch geflashtes Gerät.
- Der simulierte Bildschirm verhält sich wie die aktuellen Platinen: Ohne „Farben umkehren“ erscheint ein Negativ.
- Nicht simuliert: Updates (melden immer „aktuell“), Touch-Kalibrierung, echtes WLAN, Speicherverbrauch und Geschwindigkeit des ESP32. Vor einem Release also weiterhin kurz auf einer Platine prüfen.

## Erste Einrichtung

1. Einschalten. Es erscheint die WLAN-Liste. Netzwerk antippen, Passwort eintippen, OK.
2. Einmal auf den Bildschirm tippen: Die IP-Adresse wird 5 s lang angezeigt.
3. `http://<ip>/` im Browser öffnen, Haltestelle suchen, Linien anhaken (nur angehakte Linien werden angezeigt), Speichern.

Über die Info-Ansicht (antippen) → „WLAN ändern“ kommt man zurück zur WLAN-Einrichtung. Dort lässt sich auch die Helligkeit einstellen.

Die erste Installation läuft per USB (`pio run -e cyd -t upload`), danach kommen Updates übers Internet.

## Anzeige

- Große Zahl: Minuten bis zur Abfahrt, inklusive Verspätung.
- Rotes „+N“: Der Bus fährt N Minuten später als geplant.
- Graue Minuten: Für diese Fahrt gibt es keine Echtzeitdaten, angezeigt wird die Fahrplanzeit.
- „fällt aus“: Die Fahrt fällt aus.
- „offline“ / „veraltet“ in der Kopfzeile: Das WLAN ist weg bzw. der letzte Abruf ist fehlgeschlagen.

## Anbieter

| Anbieter | Protokoll | Quelle |
|---|---|---|
| KVG Kiel | HAFAS | NAH.SH (`https://nahsh.hafas.cloud/gate`), **inoffizieller** App-Schlüssel wie in [hafas-client](https://github.com/public-transport/hafas-client) (`p/nahsh`). Funktioniert nichts mehr, `AID` in [src/hafas.cpp](src/hafas.cpp) mit dem aktuellen Profil vergleichen. |
| CVAG Chemnitz | EFA | VVO-EFA für den VMS (`https://efa.vvo-online.de/VMSSL3/`), ohne Schlüssel. Echtzeit mehr als 120 min nach Plan wird als Datenfehler verworfen. |

**Neuen Anbieter hinzufügen** (HAFAS oder EFA): eine Zeile in [lib/busdata/providers.cpp](lib/busdata/providers.cpp), dann ein Release veröffentlichen. Die Geräte holen es sich selbst. Ein HAFAS-Anbieter braucht zusätzlich `hafasAuth` (ver, client, aid), die Werte stehen z. B. in den Profilen von `hafas-client`.

## Updates

- Das Gerät prüft täglich zwischen 3 und 4 Uhr `releases/latest/download/manifest.json` dieses Repos, außerdem über den Button „Nach Updates suchen“ unten in der Weboberfläche.
- Die Firmware wird per HTTPS mit Zertifikatsprüfung geladen (Mozilla-Root-Zertifikate in [data/cert/](data/cert/)) und per MD5 geprüft. Ein abgebrochener Download ändert nichts.
- Startet eine neue Version dreimal neu, bevor sie Abfahrten geladen, die WLAN-Einrichtung gezeigt oder 90 s durchgehalten hat, bootet das Gerät die vorherige Version. Diese Versionsnummer installiert es danach nie wieder, also für jede Korrektur eine neue Nummer vergeben.

**Release veröffentlichen:** auf `main`, alles gepusht, dann `tools/release.sh 1.12`. Versionsnummern sind zweistellig (X.Y), die zweite Zahl zählt einfach hoch. Das Skript prüft das und pusht nur den Tag `v1.12`. GitHub ([.github/workflows/release.yml](.github/workflows/release.yml)) führt die Tests aus, baut die Firmware aus genau diesem Tag, erzeugt `manifest.json` und erstellt das Release. Tags, die nicht auf `main` liegen, werden abgelehnt.

**Vor dem Versand:** unter `http://<ip>/dev` „WLAN löschen“. Das entfernt die eigenen WLAN-Zugangsdaten vom Gerät. Anbieter, Haltestellen und Farbeinstellung bleiben, der Empfänger wählt beim ersten Start nur sein WLAN.

**Zertifikate erneuern** (alle paar Jahre): `https://curl.se/ca/cacert.pem` laden, `~/.platformio/penv/bin/python tools/gen_crt_bundle.py -i cacert.pem` ausführen und die erzeugte `x509_crt_bundle` als `data/cert/x509_crt_bundle.bin` einchecken.

## Hardware-Anpassungen

- Anzeige wie ein Negativ (CYD-Variante mit zwei USB-Buchsen): unter `http://<ip>/dev` „Farben umkehren“ einschalten. Das wird pro Gerät gespeichert und korrigiert auch die blassen Farben dieser Variante.
- Bild gespiegelt: In `platformio.ini` `-DILI9341_2_DRIVER` durch `-DST7789_DRIVER` ersetzen.
- Touch versetzt: `RAW_*`-Werte in [src/touch.cpp](src/touch.cpp) anpassen. Der Serial-Monitor zeigt bei jedem Tippen die Rohwerte.
