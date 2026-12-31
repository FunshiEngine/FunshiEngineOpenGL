# API-Referenz — States

[Español](States.md) · [English](States.en.md) · [Português](States.pt.md) · [Русский](States.ru.md) · **Deutsch** · [日本語](States.ja.md)

Globaler Zustand der Anwendung und Übergangsregeln zwischen Startmenü, Editor und Simulation. `ApplicationStateMachine` speichert den aktuellen Zustand, und `OrquestadorEstadoGUI` wendet die Regeln der Tasten Escape, F5, F6 und F7 sowie der Simulationsschaltflächen an, ohne von ImGui oder OpenGL abzuhängen.

Jede Datei von `FunshiEngineGL/src/` wird mit ihren Klassen, Structs, Unions und Enums aufgeführt; unter jedem Typ listet eine Tabelle alle seine Memberfunktionen. Funktionen, die zu keinem Typ gehören (frei, auf Namespace-Ebene oder dateiintern), stehen am Ende jeder Datei.

## [`States/ApplicationStateMachine.h`](../../FunshiEngineGL/src/States/ApplicationStateMachine.h)

### `enum ApplicationState`

Zustand der Anwendung: `MainMenu` (Startmenü), `Editing` (Editor), `Debugging` (bearbeitbare Simulation), `Playing` (Simulation im Spielmodus) und `Exiting` (Beenden).

### `class ApplicationStateMachine`

Minimale Zustandsmaschine der Anwendung: speichert den aktuellen `ApplicationState`, der mit `MainMenu` beginnt, und ermöglicht dessen Abfrage und Änderung ohne Validierung der Übergänge. Die Übergangsregeln wendet `OrquestadorEstadoGUI` an.

| Funktion | Beschreibung |
|---|---|
| `ApplicationState getState() const` | Gibt den aktuellen Zustand zurück. |
| `bool is(ApplicationState value) const` | Gibt `true` zurück, wenn der aktuelle Zustand `value` ist. |
| `void transitionTo(ApplicationState value)` | Ändert den aktuellen Zustand auf `value`, ohne den Übergang zu validieren. |

## [`States/OrquestadorEstadoGUI.h`](../../FunshiEngineGL/src/States/OrquestadorEstadoGUI.h)

### `class OrquestadorEstadoGUI`

Zustandsorchestrator der GUI: wendet auf eine nicht besitzende `ApplicationStateMachine` die Regeln an, die entscheiden, ob das Startmenü oder der Editor angezeigt wird und wie die Simulation gestartet, pausiert, neu gestartet und gestoppt wird. Stellt Abfragen pro Frame und nur einmal verbrauchbare Anforderungen (Zurücksetzen, Editor aus- und einblenden) bereit, die die Hauptschleife liest; hängt weder von ImGui noch von OpenGL ab.

| Funktion | Beschreibung |
|---|---|
| `explicit OrquestadorEstadoGUI(ApplicationStateMachine * maquina)` | Speichert den nicht besitzenden Zeiger auf die Zustandsmaschine, der nicht null sein darf (wird mit `assert` geprüft); alle Anforderungen und die Pause beginnen ausgeschaltet. |
| `void manejarTeclaEscape()` | Wendet die Escape-Taste an: in `Editing` wird zu `MainMenu` zurückgekehrt und die Anforderung zum Anzeigen des Editors abgebrochen; während der Simulation und im Menü geschieht nichts. |
| `bool iniciarEstudio()` | Wechselt von `MainMenu` zu `Editing`. Gibt `true` zurück, wenn ein Übergang stattfand, und `false`, wenn der aktuelle Zustand nicht das Startmenü war. |
| `void manejarTeclaSimulacion(TeclaSimulacion tecla)` | Wendet die Aktion `tecla` je nach Zustand an: `Depuracion` und `Juego` wechseln von `Editing` zu `Debugging` oder `Playing`, heben die Pause auf und fordern das Ausblenden des Editors an; `Pausa` schaltet die Pause um und `Reset` markiert nur während der Simulation eine Neustartanforderung; `Stop` kehrt zu `Editing` zurück und fordert das Anzeigen des Editors an. |
| `void alternarSimulacion()` | Stoppt die Simulation, falls sie läuft, oder startet andernfalls die Simulation im Debug-Modus. |
| `void iniciarJuego()` | Startet die Simulation im Spielmodus (`Playing`), wenn der aktuelle Zustand `Editing` ist. |
| `void solicitarReset()` | Markiert eine Anforderung zum Zurücksetzen der Szene, wenn eine Simulation läuft. |
| `bool consumirSolicitudReset()` | Gibt zurück, ob eine nicht verbrauchte Neustartanforderung vorlag, und löscht sie. |
| `bool consumirSolicitudOcultarEditor()` | Gibt zurück, ob eine nicht verbrauchte Anforderung zum Ausblenden der Editor-Panels (beim Starten der Simulation) vorlag, und löscht sie. |
| `bool consumirSolicitudMostrarEditor()` | Gibt zurück, ob eine nicht verbrauchte Anforderung zum Anzeigen der Editor-Oberfläche (beim Anhalten der Simulation) vorlag, und löscht sie. |
| `bool menuDebeEstarVisible() const` | Gibt `true` zurück, wenn der aktuelle Zustand `MainMenu` ist. |
| `bool escenaDebeCorrer() const` | Gibt in jedem Zustand außer `MainMenu` `true` zurück. |
| `bool cerrarMenuPendiente() const` | Gibt immer `false` zurück: der Übergang von `iniciarEstudio` erfolgt sofort und hinterlässt keine unangewendeten Schließanforderungen des Menüs. |
| `bool enSimulacion() const` | Gibt `true` zurück, wenn der Zustand `Debugging` oder `Playing` ist. |
| `bool enDepuracion() const` | Gibt `true` zurück, wenn der Zustand `Debugging` ist. |
| `bool enModoJuego() const` | Gibt `true` zurück, wenn der Zustand `Playing` ist. |
| `bool simulacionPausada() const` | Gibt zurück, ob die Simulation pausiert ist. |
| `bool dentroDelEditor() const` | Gibt `true` zurück, wenn der Zustand `Editing`, `Debugging` oder `Playing` ist, also jeder außer dem Startmenü und dem Beenden. |
| `ApplicationState getEstado() const` | Gibt den aktuellen Zustand des Zustandsautomaten zurück. |

### `enum OrquestadorEstadoGUI::TeclaSimulacion`

Angeforderte Simulationsaktion: `Ninguna`, `Depuracion` (F5, bearbeitbare Simulation; `Play` ist ein Alias), `Juego` (Simulation ohne Bearbeitung), `Pausa` (F6), `Reset` (Szene auf den Beginn der Simulation zurücksetzen) und `Stop` (F7, zum Editor zurückkehren).
