# Solcast 24 h für Tessera · 0.4.0

## Installation und Update

Unter **Plugins → Per Link hinzufügen** das Repository https://github.com/docpayce/tessera-solcast eintragen. Bei einer bestehenden Installation in den Plugins des Displays auf **0.4.0** aktualisieren. Pro Display nur eine Quelle für `solcast_24h` verwenden.

### Neu in 0.4.0

Im Editor zeigen die Stunden- und Tagesdiagramme gekennzeichnete **DEMO**-Daten. Die Solcast-Abfragen auf dem Display bleiben unverändert.

Bei Installation per GitHub-Link muss das Vorschaumodul in Tessera 0.4.132 separat im Cache der Tessera-App hinterlegt werden. Die [Anleitung zur Vorschau](VORSCHAU.md) beschreibt beide Installationswege. [Beispiel im Tessera-Renderer](https://github.com/docpayce/tessera-solcast/releases/download/v0.4.0/Tessera.png)

### Lokale Installation

1. Sichere den bisherigen Ordner außerhalb von /config/tessera-plugins/ und halte die bisherige Firmware für einen Rückweg bereit. Entpacke das [Plugin-Paket mit Vorschaumodul](https://github.com/docpayce/tessera-solcast/releases/download/v0.4.0/tessera-solcast-0.4.0.zip) einschließlich des versteckten Ordners `.preview` und ersetze den bisherigen Ordner solcast_24h vollständig. Die Datei /config/tessera-plugins/solcast_24h/tessera-plugin.yaml muss direkt dort liegen. Im HA-Terminal heißt /config eventuell /homeassistant.
2. Öffne Tessera → Plugins und prüfe, ob „Solcast 24 h“ als lokales Test-Plugin erkannt wird. Prüfe bei Problemen die Meldung unterhalb der Liste. Für die erste Installation das Plugin dem gewünschten Display zuweisen.
3. Bei einem bereits installierten Test-Plugin im Reiter Plugins des Displays erneut bauen („Build again“) und die Firmware aktualisieren. Die Plugin-ID und die Kachel-ID bleiben erhalten. Die Konfiguration von Home Assistant bleibt unberührt.
4. Öffne im Layout die Einstellungen der vorhandenen Kachel oder füge unter Plugins → PV-Prognose eine neue Kachel hinzu. Layout speichern und ans Display senden. Die Einstellungen gelten pro Kachel und benötigen nach dem Update keinen weiteren Firmware-Build.

## Einstellungen seit 0.3.0

- Unter **Starttag → Automatisch umschalten** die **Umschaltzeit** als Stunde und Minute in der Ortszeit des Displays einstellen. Die Voreinstellung für diese Option ist 18:00 Uhr. Bei 18:15 zeigt die Kachel bis 18:14 heute und ab 18:15 morgen. Mitternacht macht das gezeigte Datum zum neuen Heute. Bei 00:00 zeigt die Kachel durchgehend morgen. Auch das erste Datum einer Mehrtagesansicht rückt zur eingestellten Zeit vor.
- Mit **Heute** und **Morgen** bleiben bisherige Kacheln unverändert auf den gewählten relativen Tag eingestellt. Die Umschaltzeit wirkt nur bei automatischem Starttag.
- Unter **Balken und Farben** lassen sich die Farben für nicht markierte Balken (Blau), die Spitze oder den angetippten Balken (Grün) und die halbtransparente Spanne separat wählen. Verfügbar sind Blau, Grün, Gelb, Orange, Rot, Violett und Türkis. Die Farben werden aus der Tessera-Palette abgeleitet. „Wie der jeweilige Balken“ folgt auch beim Antippen der Markierung.
- **Eckenradius** gilt für Balken und Spanne. 0 px ist eckig, 2 px der Standard, 24 px das Maximum. Bei sehr schmalen oder flachen Balken begrenzt die kleinere Kantenlänge den Radius.

## Drei Kacheln zum Ausprobieren

| Diagramm | Starttag | Einstellung |
| --- | --- | --- |
| Stundenleistung | Heute | Auto · Sonnenaufgang bis Sonnenuntergang |
| Stundenleistung | Morgen | Konstant · Startzeit 6, Endzeit 20 |
| Tagesenergie | Heute | Anzahl Tage 7 |

Empfohlen sind 4 × 3 Zellen oder eine eigene Seite. Auf einer kleinen Kachel werden Beschriftungen reduziert. Der Editor zeigt mit dem passenden [Vorschaumodul](VORSCHAU.md) simulierte Diagramme mit der Kennzeichnung DEMO. Ohne Modul erscheint ein Platzhalter. „Demo mit Beispieldaten“ ist zum Testen auf dem Display gedacht. Für echte Daten ausschalten.

## Optionen und Werte

- Starttag gilt für beide Ansichten. Der gewählte Tag zählt als erster Tag. Um Mitternacht rückt die Ansicht mit dem lokalen Kalender weiter.
- Stundenleistung zeigt den Mittelwert zweier Solcast-Halbstunden in kW. Die Stunde 08 umfasst 08:00 bis 09:00 Uhr. Oben steht die Energie des gesamten Kalendertags in kWh, auch bei eingeschränkter Achse. Die markierte Spitze liegt im sichtbaren Bereich. Die Zeitumstellung kann zu 23 oder 25 Stunden führen.
- Auto nutzt die Koordinaten der gewählten HA-Zone (Vorgabe zone.home) und die Zeitzone des Displays. Wähle eine Zone im selben Zeitzonengebiet wie das Display. Die Sonnenzeiten werden nach der NOAA-Näherung für den jeweiligen Tag lokal berechnet und nach außen auf volle Stunden gerundet. Bei Aufgang 08:12 und Untergang 16:20 erscheinen neun Balken von 08 bis einschließlich 16 Uhr. Gemeint ist die astronomische Tageslänge unabhängig von Bewölkung, Horizont und Verschattung. Ohne Standort oder bei Polartag bzw. Polarnacht erscheint der ganze Tag.
- Konstant erlaubt volle Stunden von 0 bis 24. Das Ende ist exklusiv und muss nach dem Start liegen. 0 bis 24 zeigt den ganzen Tag. Start und Ende sind nur in diesem Modus aktiv.
- Tagesenergie zeigt 1 bis 7 Tageswerte in kWh. Die Stundenfilter gelten hier nicht. Oben steht die Summe aller ausgewählten Tage. Solange Tage fehlen, zeigt die Kopfzeile die Anzahl der verfügbaren Tage, beispielsweise 5/7. Fehlende Tage sind mit einem Strich gekennzeichnet und zählen nicht als Nullertrag.
- Die halbtransparente Spanne P10–P90 ist standardmäßig aktiv. Der Vollbalken zeigt die zentrale Prognose. Für die Stundenansicht werden die P10- und P90-Leistungen jeweils gemittelt, für die Tagesansicht über die Zeit integriert. Das sind Näherungen für die Bandbreite und keine neu geschätzten Quantile der Tagesenergie. Bei fehlenden oder widersprüchlichen Grenzen wird die Spanne ausgeblendet. Ausschalten passt die Skalierung an die Hauptprognose an.
- Tippe auf einen Balken für Details. Nach 15 Sekunden oder einem Tipp außerhalb des Diagramms erscheint wieder die Spitze. Bei wenig Platz kann die zweite Zahlenzeile entfallen.

## Daten und Fehlersuche

Die Kachel liest die in Home Assistant vorhandenen Prognosen über solcast_solar.query_forecast_data. Erforderlich sind Zeitstempel und 30-Minuten-Werte (pv_estimate, optional pv_estimate10 und pv_estimate90). Jede Abfrage deckt einen lokalen Kalendertag ab. Sichtbare Kacheln teilen sich die Ergebnisse. Die erste Mehrtagesansicht füllt sich nacheinander. Aktualisierung normalerweise alle 15 Minuten, bei Fehlern erneuter Versuch nach zwei Minuten. Kein eigener API-Schlüssel, kein erzwungener Solcast-Download. Die Zone liefert Koordinaten an das Display. Diese werden nicht an einen externen Dienst gesendet.

„Daten fehlen“ bedeutet, dass ein Tag nicht vollständig geliefert wurde. Prüfe besonders beim letzten Tag den verfügbaren Vorhersagehorizont. „Veraltet“ kennzeichnet einen alten Wert nach einem Abfragefehler. „Zeitbereich prüfen“ weist auf ein leeres Stundenfenster hin. Bei „Solcast nicht erreichbar“ die HA-Aktion und das Tessera-Protokoll kontrollieren.

## Teststand

Die Berechnungen wurden mit acht Kalendertagen aus Home Assistant und synthetischen Testreihen geprüft. Der ESP32-P4-Crosscompiler hat die Komponente mit lokalen Schnittstellendeklarationen für Tessera, ESPHome und LVGL übersetzt. Die Tessera-Plugin-Prüfung und die Tests im Editor-Renderer sind bestanden. Ein vollständiger Firmware-Build und ein Test auf dem Display stehen für diese Version noch aus. Die automatische Umschaltung wurde einschließlich Mitternacht, Jahreswechsel und doppelt vorkommender Stunde geprüft.

Installation https://github.com/MaxGramser/tessera-plugins/blob/main/docs/TESTING.md
Sonnenberechnung https://gml.noaa.gov/grad/solcalc/solareqns.PDF
