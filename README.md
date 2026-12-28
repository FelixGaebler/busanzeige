<div align="center">

# 🚏 Busanzeige

**Die Mini-Bushaltestelle für den Schreibtisch.**<br>
Live-Abfahrten deiner Haltestelle, mit Verspätungen und Ausfällen.

[![Auf Etsy ansehen](https://img.shields.io/badge/Auf%20Etsy%20ansehen-F1641E?style=for-the-badge&logo=etsy&logoColor=white)](https://www.etsy.com/de/listing/4626160226/mini-bushaltestelle-digitale-opnv) [![Neueste Version](https://img.shields.io/github/v/release/FelixGaebler/busanzeige?style=for-the-badge&label=Firmware&color=a0302c)](https://github.com/FelixGaebler/busanzeige/releases/latest) [![Lizenz GPLv3](https://img.shields.io/github/license/FelixGaebler/busanzeige?style=for-the-badge&label=Lizenz&color=1d1e20)](LICENSE)

<img src="docs/img/simulator.png" alt="Links die Mini-Haltestelle mit Abfahrten von Hamburg Altona, rechts die Einstellungen im Handy-Browser" width="900">

<sub>Aufnahme aus dem Simulator: echte Abfahrten, echte Firmware</sub>

</div>

<br>

<table>
<tr>
<td width="33%" valign="top">

### ⏱️ Live statt Fahrplan
Minuten bis zur Abfahrt, Verspätung in Rot, Ausfälle direkt sichtbar.

</td>
<td width="33%" valign="top">

### 📱 Einrichtung im Browser
Haltestelle suchen, Linien antippen, fertig. Ohne App, ohne Konto.

</td>
<td width="33%" valign="top">

### 🔄 Immer aktuell
Neue Funktionen und Verkehrsverbünde kommen automatisch über das Internet.

</td>
</tr>
<tr>
<td valign="top">

### 🚌 Deine Linien
Mehrere Haltestellen, frei wählbare Linien, je Linie auch nur eine Richtung. Lange Ortsnamen lassen sich kürzen: aus „Hamburg Airport“ wird „Airport“.

</td>
<td valign="top">

### 🌙 Nachtmodus
Im eingestellten Zeitraum, z. B. 22 bis 6 Uhr, leuchtet die Anzeige nur ganz schwach.

</td>
<td valign="top">

### 🔧 Offen
Die komplette Firmware liegt hier. Sie läuft auf dem ESP32-2432S028R mit 2,8"-Touch-Bildschirm.

</td>
</tr>
<tr>
<td valign="top" colspan="3">

### 🚋 Mit Fahrzeugen
Ist eine Abfahrt vorbei, fährt das passende Fahrzeug durchs Bild und nimmt sie mit, die anderen rücken nach. 56 Bahnen, Busse und Fähren in den Farben der echten. Abschaltbar.

</td>
</tr>
</table>

## 🗺️ Unterstützte Verkehrsverbünde

| Region | Anbieter in der Einrichtung |
|---|---|
| Berlin und Brandenburg | BVG Berlin (Daten vom VBB) |
| Hamburg | HVV Hamburg |
| Schleswig-Holstein | KVG Kiel, SVG Sylt (Daten von NAH.SH, gilt landesweit) |
| Rhein-Ruhr | VRR, Ruhrbahn Essen, RSVG Rhein-Sieg |
| Sachsen | DVB Dresden, VVO Oberelbe, CVAG Chemnitz |
| Thüringen | EVAG Erfurt, JNV Jena |
| Baden-Württemberg | KVV Karlsruhe |

> [!TIP]
> Deine Region fehlt? Schreib uns über [Etsy](https://www.etsy.com/de/listing/4626160226/mini-bushaltestelle-digitale-opnv). Viele Verbünde lassen sich mit einer Zeile ergänzen.

## 🛠️ Einrichtung in vier Schritten

1. **WLAN wählen:** Einschalten, Netzwerk antippen, Passwort eintippen, OK.
2. **Adresse ablesen:** Einmal auf den Bildschirm tippen. Die IP-Adresse wird 5 Sekunden lang angezeigt.
3. **Seite öffnen:** `http://<ip>/` im Browser aufrufen, am Handy oder PC im selben WLAN.
4. **Haltestelle einstellen:** Verkehrsanbieter wählen, Haltestelle suchen, Linien antippen, speichern.

Über die Info-Ansicht (Bildschirm antippen) geht es zurück zur WLAN-Einrichtung. Dort lässt sich auch die Helligkeit einstellen.

**Fußweg:** Je Haltestelle lässt sich eintragen, wie viele Minuten es zu Fuß dorthin sind. Abfahrten, die nicht mehr zu schaffen sind, verschwinden dann von selbst.

## 👀 Was die Anzeige bedeutet

| Anzeige | Bedeutung |
|---|---|
| **Große Zahl** | Minuten bis zur Abfahrt, Verspätung schon eingerechnet |
| Rotes **+N** | Die Fahrt ist N Minuten später als geplant |
| Graue Minuten | Keine Echtzeit für diese Fahrt, angezeigt wird die Fahrplanzeit |
| „fällt aus“ | Die Fahrt fällt aus |
| „offline“ / „veraltet“ oben | Das WLAN ist weg oder der letzte Abruf ist fehlgeschlagen |

---

## 💻 Für Entwickler

Gebaut mit [PlatformIO](https://platformio.org/) (Arduino-Framework). Bibliotheken: TFT_eSPI, U8g2_for_TFT_eSPI, XPT2046_Touchscreen, ArduinoJson.

### Flashen und testen

```bash
~/.platformio/penv/bin/pio run -e cyd -t upload    # auf die Platine
~/.platformio/penv/bin/pio device monitor          # serielle Ausgabe
~/.platformio/penv/bin/pio test -e native          # Tests am Rechner
```

Die erste Installation läuft per USB, danach kommen Updates übers Internet.

Hinweis für macOS: Die Homebrew-`pio` läuft mit Python 3.15, die ESP32-Plattform braucht höchstens 3.14. Deshalb die `pio` aus `~/.platformio/penv` nehmen.

### Simulator (ohne Platine)

```bash
~/.platformio/penv/bin/pio run -e sim -t exec
```

Dann <http://localhost:8032/sim> öffnen. Das Foto oben stammt daraus. Links ist die Haltestelle: Ein Klick auf den Bildschirm zählt als Touch, ein Klick auf das schwarze Gehäuse nicht. Rechts ist die Weboberfläche in einem iPhone mit benutzbarer Adressleiste. Es läuft der echte Code aus `src/` mit echten Abfahrten. Beim ersten Start ein WLAN antippen, jedes Passwort passt.

- Einstellungen liegen in `.pio/sim-nvs.json`. Datei löschen = frisch geflashtes Gerät.
- Der simulierte Bildschirm verhält sich wie die aktuellen Platinen: Ohne „Farben umkehren“ erscheint ein Negativ.
- Nicht simuliert: Updates (melden immer „aktuell“), Touch-Kalibrierung, echtes WLAN, Speicherverbrauch und Geschwindigkeit des ESP32. Vor einem Release also kurz auf einer Platine prüfen.

<details>
<summary><b>Neuen Anbieter hinzufügen</b></summary>

Eine Zeile in [lib/busdata/providers.cpp](lib/busdata/providers.cpp), dann ein Release veröffentlichen. Die Geräte holen es sich selbst.

- **EFA** (z. B. VRR, VVO, KVV): nur die Adresse des EFA-Servers.
- **HAFAS** (z. B. NAH.SH, VBB): zusätzlich die Zugangsdaten (ver, client, aid). Die Werte stehen z. B. in den Profilen von [hafas-client](https://github.com/public-transport/hafas-client). Einige davon sind inoffizielle App-Schlüssel. Funktioniert ein Anbieter nicht mehr, die Werte mit dem aktuellen Profil vergleichen.

</details>

<details>
<summary><b>Updates</b></summary>

- Das Gerät prüft täglich zwischen 3 und 4 Uhr `releases/latest/download/manifest.json` dieses Repos, außerdem auf Knopfdruck („Nach Updates suchen“ unten in der Weboberfläche).
- Die Firmware wird per HTTPS mit Zertifikatsprüfung geladen (Mozilla-Root-Zertifikate in [data/cert/](data/cert/)) und per MD5 geprüft. Bricht die Verbindung ab, setzt das Gerät den Download fort. Ein fehlgeschlagener Download ändert nichts.
- Startet eine neue Version dreimal neu, bevor sie Abfahrten geladen, die WLAN-Einrichtung gezeigt oder 90 Sekunden durchgehalten hat, bootet das Gerät die vorherige Version. Diese Versionsnummer installiert es danach nie wieder, also für jede Korrektur eine neue Nummer vergeben.

**Release veröffentlichen:** auf `main`, alles gepusht, dann `tools/release.sh 1.20`. Versionsnummern haben zwei Stellen (X.Y), die zweite Zahl zählt einfach hoch. Das Skript prüft das und pusht nur den Tag. GitHub ([.github/workflows/release.yml](.github/workflows/release.yml)) führt die Tests aus, baut die Firmware aus genau diesem Tag, erzeugt `manifest.json` und erstellt das Release. Tags, die nicht auf `main` liegen, werden abgelehnt.

**Vor dem Versand:** unter `http://<ip>/dev` „WLAN löschen“. Das entfernt die eigenen WLAN-Zugangsdaten vom Gerät. Anbieter, Haltestellen und Farbeinstellung bleiben, der Empfänger wählt beim ersten Start nur sein WLAN.

**Zertifikate erneuern** (alle paar Jahre): `https://curl.se/ca/cacert.pem` laden, `~/.platformio/penv/bin/python tools/gen_crt_bundle.py -i cacert.pem` ausführen und die erzeugte `x509_crt_bundle` als `data/cert/x509_crt_bundle.bin` einchecken.

</details>

<details>
<summary><b>Hardware-Varianten</b></summary>

- **Anzeige wie ein Negativ** (CYD-Variante mit zwei USB-Buchsen): unter `http://<ip>/dev` „Farben umkehren“ einschalten. Das wird pro Gerät gespeichert und korrigiert auch die blassen Farben dieser Variante. Beim Flashen per USB ist es bereits eingeschaltet.
- **Bild gespiegelt:** in `platformio.ini` `-DILI9341_2_DRIVER` durch `-DST7789_DRIVER` ersetzen.
- **Touch versetzt:** `RAW_*`-Werte in [src/touch.cpp](src/touch.cpp) anpassen. Der Serial-Monitor zeigt bei jedem Tippen die Rohwerte.

</details>

## 📄 Lizenz

[GNU General Public License v3](LICENSE). Du darfst die Firmware nutzen, verändern und weitergeben. Wer sie weitergibt oder Geräte damit verkauft, muss den vollständigen Quellcode unter derselben Lizenz mitliefern.
