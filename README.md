# KVG-Busanzeige (ESP32 „Cheap Yellow Display“)

Live-Abfahrten der KVG Kiel auf dem ESP32-2432S028R (2,8", ILI9341, Touch), mit Verspätungen.

## Flashen

```bash
~/.platformio/penv/bin/pio run -e cyd -t upload
~/.platformio/penv/bin/pio device monitor
```

(Die Homebrew-`pio` läuft mit Python 3.15. Die ESP32-Plattform braucht ≤ 3.14, deshalb die `pio` aus `~/.platformio/penv`.)

Tests am Mac: `~/.platformio/penv/bin/pio test -e native`

## Erste Einrichtung

1. Einschalten. Es erscheint die WLAN-Liste. Netzwerk antippen, Passwort eintippen, OK.
2. Einmal auf den Bildschirm tippen: Die IP-Adresse wird 5 s lang angezeigt.
3. `http://<ip>/` im Browser öffnen, Haltestelle suchen, Linien anhaken (keine angehakt = alle Linien), Speichern.

Über die Info-Ansicht (antippen) → „WLAN ändern“ kommt man zurück zur WLAN-Einrichtung.

## Anzeige

- Große Zahl: Minuten bis zur Abfahrt, inklusive Verspätung.
- Rotes „+N“: Der Bus fährt N Minuten später als geplant.
- Graue Minuten: Für diese Fahrt gibt es keine Echtzeitdaten, angezeigt wird die Fahrplanzeit.
- „fällt aus“: Die Fahrt fällt aus.
- „offline“ / „veraltet“ in der Kopfzeile: Das WLAN ist weg bzw. der letzte Abruf ist fehlgeschlagen.

## Datenquelle

NAH.SH HAFAS (`https://nahsh.hafas.cloud/gate`), wie bei [hafas-client](https://github.com/public-transport/hafas-client) (Profil `nahsh`). Der Zugangsschlüssel ist **inoffiziell** und aus der App ausgelesen. Wenn plötzlich nur noch „Keine Daten“ erscheint, die Konstanten `ENDPOINT` und `AID` in [src/hafas.cpp](src/hafas.cpp) mit dem aktuellen `hafas-client`-Profil (`p/nahsh/base.js`) vergleichen.

## Hardware-Anpassungen

- Bild gespiegelt oder falsche Farben: In `platformio.ini` `-DILI9341_2_DRIVER` durch `-DST7789_DRIVER` ersetzen bzw. `-DTFT_INVERSION_ON` ergänzen.
- Touch versetzt: `RAW_*`-Werte in [src/touch.cpp](src/touch.cpp) anpassen. Der Serial-Monitor zeigt bei jedem Tippen die Rohwerte.
