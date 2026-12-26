# Solcast im Tessera-Editor anzeigen

Das Vorschaumodul passt zu **Solcast 0.4.0** und wurde mit **Tessera Screen Manager 0.4.132** getestet. Die Kennung der Renderer-Schnittstelle (ABI) lautet `4488737092ecd333`. Bei einer anderen ABI muss das Modul neu gebaut werden.

[Beispiel mit drei Diagrammen](https://github.com/docpayce/tessera-solcast/releases/download/v0.4.0/Tessera.png) · [Release v0.4.0](https://github.com/docpayce/tessera-solcast/releases/tag/v0.4.0)

Im Editor erscheinen Stunden- und Tagesdiagramme mit der Kennzeichnung **DEMO**. Farben, Zeitfenster und Anzahl der Tage lassen sich an der Kachel einstellen. Die Werte sind simuliert, weil Tessera die Solcast-Abfrage im Editor sperrt. Für echte Prognosen am Display bleibt „Demo mit Beispieldaten“ ausgeschaltet.

## Installation über GitHub

Tessera 0.4.132 übernimmt bei der Installation per GitHub-Link das Plugin, lädt aber keine Vorschaumodule aus den Release-Anhängen. Wer bereits Zugriff auf das interne Datenverzeichnis der Tessera-App hat, kann das Modul testweise im Cache ablegen. Ein Update kann diesen Cache ändern.

1. In Tessera unter **Plugins** das Update für Solcast auf **0.4.0** installieren. Bei der Ersteinrichtung den Link `https://github.com/docpayce/tessera-solcast` verwenden. Das Plugin-Update kann einen Firmware-Build auslösen.
2. Die [WASM-Datei](https://github.com/docpayce/tessera-solcast/releases/download/v0.4.0/solcast_24h-0.4.0-4488737092ecd333.wasm) herunterladen. Den Dateinamen beibehalten. Das Modul für 0.3.0 lässt sich durch Umbenennen nicht aktualisieren.
3. Die Datei im internen Datenverzeichnis der **Tessera-App** ablegen. Eine bereits vorhandene gleichnamige Datei vorher sichern.

   `/data/plugins/modules/solcast_24h-0.4.0-4488737092ecd333.wasm`

   Dieser Pfad gilt innerhalb der Tessera-App. Andere Home-Assistant-Apps haben ein eigenes `/data`. Bei Zugriff ausschließlich auf den Home-Assistant-Konfigurationsordner eignet sich die lokale Installation weiter unten.
4. Den Browser-Tab mit Tessera vollständig neu laden und das Layout des Displays mit Solcast 0.4.0 öffnen. Die Moduldatei allein erfordert keinen weiteren Firmware-Build.
5. Zum Rückbau die hinzugefügte Datei entfernen oder die gesicherte Datei wiederherstellen und den Editor neu laden.

## Installation als lokales Plugin

Das [lokale Plugin-Paket](https://github.com/docpayce/tessera-solcast/releases/download/v0.4.0/tessera-solcast-0.4.0.zip) enthält das kompilierte Modul im versteckten Ordner `.preview`. Die automatisch erzeugten GitHub-Quellcode-Archive enthalten es nicht.

1. Vor dem Wechsel der Plugin-Quelle das Layout sichern und eine vorhandene lokale Kopie außerhalb des Plugin-Ordners aufbewahren.
2. Den vollständigen Ordner `solcast_24h` aus dem Paket unter `/config/tessera-plugins/` ablegen. Beide Dateien müssen vorhanden sein.

   - `/config/tessera-plugins/solcast_24h/tessera-plugin.yaml`
   - `/config/tessera-plugins/solcast_24h/.preview/solcast_24h.wasm`

3. In Tessera das lokale Plugin als Quelle für das Testdisplay wählen. Eine bestehende GitHub-Zuordnung bleibt beim bloßen Kopieren aktiv. Der Quellenwechsel kann einen Firmware-Build auslösen. Pro Display nur eine Quelle für `solcast_24h` verwenden.
4. Das Layout neu öffnen. Wenn weiterhin „Plugin fehlt“ erscheint, zuerst Plugin-Version, Quelle, versteckten Ordner und Renderer-ABI prüfen.

## Testumfang

Die automatisierten Tests prüfen die Modulerkennung für GitHub-Link, Branch und lokalen Ordner in temporären Verzeichnissen. Der Tessera-Renderer zeichnet die Diagramme für heute, morgen und sieben Tage bei ausgeschaltetem Demo-Schalter. Die Tests verwenden keine private Home-Assistant-Installation.
