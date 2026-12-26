# Solcast im Tessera-Editor testen

**Teststand für Solcast 0.3.0 und Tessera Screen Manager 0.4.132** mit Vorschau-ABI `4488737092ecd333`. Bei einem anderen ABI muss das Modul neu gebaut werden. Umbenennen genügt dafür nicht.

Der Editor zeigt **DEMO** mit simulierten Werten. Änderungen an Farben, Zeitfenster und Anzahl der Tage sind in der Vorschau sichtbar. Die Solcast-Abfrage ist im Editor gesperrt. Am Display bleibt der Schalter „Demo mit Beispieldaten“ für echte Prognosen ausgeschaltet.

## Bestehende GitHub-Installation

Ein GitHub-Link allein liefert in dieser Tessera-Version kein Vorschaumodul. Für einen Test ohne Firmwarewechsel funktioniert der interne Modulordner des Screen Managers. Das ist ein manueller Testweg. Der Cache kann sich bei Updates ändern.

1. Im erfolgreichen GitHub-Actions-Lauf das Artefakt **solcast-0.3.0-editor-module** herunterladen und entpacken. Das Bild darin zeigt die drei Testkacheln im Tessera-Renderer.
2. Nur bei vorhandenem Zugriff auf den internen Datenordner des Tessera-Add-ons die enthaltene WASM-Datei unter folgendem Pfad ablegen. Eine bereits vorhandene Datei vor einer Änderung sichern.

   `/data/plugins/modules/solcast_24h-0.3.0-4488737092ecd333.wasm`

   Der Pfad gilt **im Tessera-Add-on**. Das Verzeichnis `/data` eines anderen Add-ons gehört diesem anderen Add-on. Der normale Home-Assistant-Konfigurationsordner ist dafür ungeeignet.
3. Den Editor im Browser vollständig neu laden und das Layout des Displays mit installiertem Solcast-Plugin öffnen. Bei passender Version erscheinen die Diagramme mit der Kennzeichnung DEMO. Die Firmware bleibt unverändert.
4. Zum Rückbau nur die hinzugefügte Datei entfernen bzw. die gesicherte Datei wiederherstellen und den Editor neu laden.

## Lokales Test-Plugin

Ist nur der Home-Assistant-Konfigurationsordner zugänglich, gibt es einen zweiten Weg. Er erfordert die Verwendung der lokalen Plugin-Quelle auf dem Testdisplay. Bei einem Quellenwechsel kann Tessera einen Firmware-Build anstoßen. Vorher das Layout sichern.

1. Das Artefakt **tessera-solcast-preview** aus dem Actions-Lauf verwenden. Im normalen GitHub-Quellcode-ZIP fehlt das kompilierte Modul.
2. Den vollständigen Ordner `solcast_24h` neben den anderen lokalen Plugins in `/config/tessera-plugins/` ablegen. Die Dateien `solcast_24h/tessera-plugin.yaml` und `solcast_24h/.preview/solcast_24h.wasm` müssen vorhanden sein. Beim Kopieren den versteckten Ordner `.preview` mitnehmen.
3. In Tessera das lokale Plugin als Quelle für das Testdisplay wählen. Eine bestehende GitHub-Zuordnung bleibt beim bloßen Kopieren des Ordners aktiv. Kein zweites Plugin mit derselben ID anlegen.

## Testumfang

Die Tests verwenden das Modul aus dem Build, die Modulprüfung des Add-ons und den WebAssembly-Renderer aus Tessera. Sie prüfen GitHub-Link, Branch und lokalen Ordner in temporären Testverzeichnissen. Das Testlayout enthält heute, morgen und sieben Tage. Am Bildschirm ist der Demo-Schalter im Test ausgeschaltet. Es gibt keine Verbindung zu einer laufenden Home-Assistant-Installation.
