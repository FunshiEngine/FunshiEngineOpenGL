# Steuerkanal des Editors

[Español](CANAL_CONTROL_EDITOR.md) · [English](CANAL_CONTROL_EDITOR.en.md) · [Português](CANAL_CONTROL_EDITOR.pt.md) · [Русский](CANAL_CONTROL_EDITOR.ru.md) · **Deutsch** · [日本語](CANAL_CONTROL_EDITOR.ja.md)

Der geöffnete Editor nimmt Anfragen lokaler Werkzeuge an (die CLI, ein Agent,
ein Testskript), um den Spielmodus und das Debugging zu steuern, ohne das
Fenster zu berühren: starten, pausieren, Bilder weiterschalten, Tasten drücken,
die Maus bewegen, Screenshots machen und die Konsole lesen.

---

## 1. Ein- und ausschalten

- Der Editor öffnet den Kanal beim Start. Es muss nichts eingerichtet werden.
- `FUNSHI_CONTROL_EDITOR=0` in der Umgebung lässt ihn ausgeschaltet.
- Ein exportiertes Spiel öffnet den Kanal nie.

---

## 2. Registrierung und Sicherheit

Beim Öffnen des Kanals schreibt der Editor `<FUNSHI_HOME>/registry/engine-control.json`
(derselbe Registrierungsordner des Ökosystems, den die CLI verwendet):

```json
{
  "tool": "engine-control",
  "protocol": 1,
  "host": "127.0.0.1",
  "port": 50123,
  "token": "32 Hexadezimalzeichen",
  "pid": 12345,
  "version": "0.6.37"
}
```

- Er lauscht nur auf `127.0.0.1`, an einem UDP-Port, den das System wählt.
- Das Token ist zufällig (128 Bit) und ändert sich bei jedem Start. Nur der
  Benutzer kann die Datei lesen.
- Eine Anfrage ohne das richtige Token bekommt überhaupt keine Antwort.
- Wird der Editor normal geschlossen, wird die Datei gelöscht. Stürzt der
  Prozess ab, bleibt sie; die Werkzeuge prüfen die `pid` vor der Verwendung.

---

## 3. Protokoll

Jede Anfrage und jede Antwort ist ein einzelnes JSON-Datagramm (höchstens 60 KiB):

```json
{"version": 1, "token": "…", "id": "7", "cmd": "step", "args": {"frames": 30}}
{"version": 1, "id": "7", "ok": true, "result": {"state": "playing", "paused": true, "framesRun": 30}}
```

- `id` ist frei wählbar und kommt in der Antwort unverändert zurück.
- Bei einem Fehler: `"ok": false` und `"error": {"code": "…", "message": "…"}`.
- Anfragen werden zu Beginn jedes Editor-Bildes bearbeitet, bis zu 64 pro Bild.

---

## 4. Befehle

| Befehl | Argumente | Was er macht |
|---|---|---|
| `status` | — | Zustand: `menu`, `editing`, `debugging` oder `playing`; `paused`, Projekt, Szene, Bild, gehaltene Tasten |
| `play` / `debug` | — | Startet den Spielmodus oder das Debugging (wie der Knopf oder F5) |
| `pause` / `resume` | — | Pausiert oder setzt fort (F6) |
| `stop` | — | Stoppt die Simulation und kehrt zum Bearbeiten zurück (F7) |
| `reset` | — | Startet die Simulation vom Anfangszustand der Szene neu |
| `step` | `frames` (1 bis 10000) | Lässt so viele Bilder laufen und pausiert wieder |
| `keys` | `hold`, `tap`, `release` (Namenslisten), `releaseAll` | Tasten für die Skripte, mit denselben Namen, die sie verwenden (`W`, `SPACE`, `LEFT_SHIFT`…) |
| `mouse` | `dx`, `dy`, `button` (`left`, `right`, `middle` oder 0 bis 7), `action` (`press`, `release`, `click`) | Mausbewegung und Maustasten für die Skripte |
| `screenshot` | `path` (absoluter Pfad) | Speichert ein PNG des Fensters, so wie es aussieht |
| `console` | `limit` (1 bis 500), `module` (Standard `Script`; leer = alle), `contains`, `since` (`play`, `session`, `all`) | Letzte Zeilen der Konsole |
| `stats` | — | Leistungszähler: `frame` (letztes Bild) und `average` (Mittel aus bis zu 60) mit Draw-Calls, Dreiecken, gezeichneten und verworfenen Objekten, Schattendurchgängen und -meshes, ms für Bild, Zeichnen und Physik sowie aktiven und schlafenden Körpern und Broadphase-Paaren; `otherDrawCalls` zählt die Vorschauen des Editors; `clusters`, die gezeichneten und verworfenen Stücke großer Meshes (`dibujado.clusteres`); `graphics`, die tatsächliche OpenGL-Version und ob Compute, indirektes Zeichnen, Multi-Draw und asynchrones Auslesen verfügbar sind |

`play`, `debug`, `pause`, `resume` und `stop` liefern zusätzlich `changed`.

---

## 5. Bilder, Tasten und Screenshots

- `step` antwortet, wenn die angeforderten Bilder fertig sind. Solange es läuft,
  liefern die anderen Befehle (außer `status` und `console`) `busy`.
- Eine Taste oder ein Knopf mit `tap`/`click` wird nach einem Bild losgelassen,
  in dem die Simulation lief: ein Skript sieht sie einmal gedrückt, auch wenn
  die Anfrage in der Pause kam.
- Gehaltene Tasten werden beim Stoppen der Simulation automatisch losgelassen.
- `screenshot` liest das fertig gezeichnete Bild, bevor es angezeigt wird.
- `console` mit `since=play` (Standard) zeigt nur die letzte Simulation; das
  Protokoll speichert auch frühere Sitzungen (`since=all`).

---

## 6. Fehler

| Code | Wann |
|---|---|
| `invalid_json`, `invalid_request`, `unsupported_version` | Fehlerhafte Anfrage oder andere Protokollversion |
| `unknown_command`, `invalid_args`, `invalid_key` | Unbekannter Befehl, Argumente oder Tastenname |
| `not_in_editor` | Kein Projekt geöffnet (Zustand `menu`) |
| `not_simulating` | Der Befehl braucht den Spielmodus oder das Debugging |
| `busy` | Ein `step` läuft gerade |
| `simulation_stopped` | Die Simulation wurde während eines `step` gestoppt |
| `capture_failed` | Der Screenshot konnte nicht gelesen oder gespeichert werden |
| `editor_closing` | Der Editor wurde mit offener Anfrage geschlossen |
| `unavailable` | Der Editor ist noch nicht bereit oder die Szene hat keine Skripteingabe |

---

## 7. Verwendung über die CLI

FunshiEngineCLI hat für jeden einen Befehl (`editor.status`, `editor.play`,
`editor.step`, `editor.keys`, `editor.screenshot`, `editor.console`…):

```bash
FunshiCLI editor.play
FunshiCLI editor.pause
FunshiCLI editor.keys hold=W
FunshiCLI editor.step frames=120
FunshiCLI editor.screenshot output=/tmp/captura.png
FunshiCLI editor.console contains="[Prueba]"
FunshiCLI editor.stop
```

Ohne geöffneten Editor antwortet die CLI mit `editor_not_running`.
