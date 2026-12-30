# Neuigkeiten

Was sich an der Software der Busanzeige geändert hat. Die Anzeige holt sich jede neue Version nachts von selbst.
Format: `## X.Y (TT.MM.JJJJ)` und darunter Stichpunkte, verständlich für Käuferinnen und Käufer. Ohne Datum gilt ein Eintrag als unveröffentlicht und erscheint nicht auf busanzeige.gaebler.dev. `tools/release.sh` verlangt den Eintrag mit Datum; die Release-Notizen und die Mail an die Abonnenten entstehen daraus.

## 1.21 (30.12.2026)

- Neu: Haltestellen abwechselnd zeigen. Jede Haltestelle erscheint 10 Sekunden lang für sich, mit ihrem Namen oben. Einschalten auf der Einrichtungsseite unter „Anzeige“.
- Neu: Fährt eine Linie sehr oft, erscheint sie höchstens zweimal je Richtung. So bleibt Platz für die anderen Linien und Haltestellen. Lässt sich abschalten.
- Nach einem Update lädt sich die Einrichtungsseite von selbst neu, damit du gleich alle neuen Einstellungen siehst.

## 1.20 (28.12.2026)

- Neu: Hamburg mit dem HVV, mit Echtzeit.
- Neu: Nachtmodus. In einem Zeitraum deiner Wahl leuchtet die Anzeige ganz gedimmt.
- Wörter in Klammern ausblenden entfernt jetzt die ganze Klammer, aus „Schenefeld (b Hamburg)“ wird „Schenefeld“.

## 1.19 (17.12.2026)

- Updates setzen nach einem WLAN-Aussetzer fort, statt neu anzufangen, und nennen bei einem Fehler den Grund.

## 1.18 (17.12.2026)

- Neu: Für jede Linie lässt sich die Richtung wählen, zum Beispiel nur stadteinwärts.
- Lange Liniennamen wie „SB54“ werden nicht mehr abgeschnitten.

## 1.17 (17.12.2026)

- Auf der Einrichtungsseite erscheinen jetzt alle Linien einer Haltestelle, auch die seltenen.

## 1.16 (11.12.2026)

- Neu: Jena (JNV).

## 1.15 (11.12.2026)

- Neu: Dresden (DVB), der ganze VVO Oberelbe und Rhein-Sieg (RSVG).

## 1.14 (10.12.2026)

- Neu: Berlin (BVG), Karlsruhe (KVV), Essen (Ruhrbahn), Erfurt (EVAG) und Sylt (SVG).

## 1.13 (06.12.2026)

- Kleine Einrichtungsseite für den Versand, mit Farben umkehren und WLAN vergessen.

## 1.12 (06.12.2026)

- Farben lassen sich für eine Display-Variante umkehren. Ohne Haltestelle flackert die Anzeige nicht mehr.

## 1.11 (04.12.2026)

- Neu: Ziele kürzen. Wörter wie „Bochum“ verschwinden aus den Zielen, damit mehr vom Rest zu lesen ist.
