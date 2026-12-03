# Architektur: Zustände, äußere GUI (Menü) und Innenleben des Editors

[Español](ARQUITECTURA_ESTADOS_GUI.md) · [English](ARQUITECTURA_ESTADOS_GUI.en.md) · [Português](ARQUITECTURA_ESTADOS_GUI.pt.md) · [Русский](ARQUITECTURA_ESTADOS_GUI.ru.md) · **Deutsch** · [日本語](ARQUITECTURA_ESTADOS_GUI.ja.md)

Analyse und Designvorschlag für den Branch `feature/estados-gui`.
Ziel: **die internen GUIs des Editors untereinander und mit der äußeren GUI
(dem Startmenü) verbinden**, sodass ein einziger Mechanismus (ein
Zustandsautomat) beide Oberflächen steuert. Grundlage sind Beobachtungen am
tatsächlichen Code, bewährte Praktiken für große Projekte und Muster etablierter
Editoren (im Internet recherchiert, siehe §3).

Das Dokument beschreibt das Design und den Fahrplan in Phasen. **Die Phasen 1,
2 und 3 sind bereits umgesetzt** (GUI-Zustandsorchestrator, EditorEventBus und
Menüoptionen); Phase 4 bleibt ein Plan. Jede Phase landet in einer eigenen
Revision auf `main`.

---

## 1. Aktueller Stand (was der Code bereits löst)

- `ApplicationStateMachine` (`src/States/ApplicationStateMachine.{h,cpp}`)
  existiert bereits als oberste Quelle der Wahrheit: `MainMenu`, `Editing`,
  `Debugging`, `Playing`, `Exiting`. `Debugging` hält die Simulation
  bearbeitbar; `Playing` steht für das Spiel, das die Bearbeitung sperrt. Die
  Verwendung ist ein einfaches `transitionTo` + eine `is`-Abfrage, ohne
  Unterautomat und ohne Übergangsereignisse.
- `main.cpp` **entscheidet von Hand, was gezeichnet wird**: Ist der Zustand
  `MainMenu`, zeichnet es die Fassade des Pakets `MenusGUI` (MVP-Menü,
  `MenuModel`/`MenuView`/`MenuGUI`), und während `Editing`, `Debugging` oder
  `Playing` hält es die interne Fassade am Leben (`GUIManager` +
  `DockSpaceGUI`). E blendet die Panels aus, unterdrückt aber weder die Fenster
  noch den DockSpace.
- Die Persistenz der internen Fenster ist bereits gelöst und zentralisiert:
  `EditorConfig` (`estadoVentanas`) mit `obtenerEstadosVentanas` /
  `restaurarEstadosVentanas`, dazu Erscheinungsbild, aktive Kamera, Gizmo,
  Sprache und Empfindlichkeit. `GUIManager` ist die Fassade dieser Fenster (sein
  internes Paket ist `GUI/`).
- Sie kommunizieren bereits „nach innen“: der Editor (Optionen →
  Szene/Raster/Hintergrund; `editorConfig` → `GUIManager`), und „nach außen“:
  das Menü (Menüoptionen → `EditorConfig.apariencia`/`idioma`/`sensibilidad`).
- Es gibt einen `EventBus` (`src/Events/EventBus.{h,cpp}`) mit `subscribe`/
  `publish`/`unsubscribe`, der heute für Szenenereignisse verwendet wird.

## 2. Die zwei Lücken, die zu schließen sind

1. **`main` ist der Klebstoff**: Der Übergang Menü↔Editor und welche Fenster
   gezeichnet werden, wird in `main.cpp` entschieden (`ConsultarCierre`,
   `Escape`, `menuReflejado`). Dieses Wissen sollte im Zustandsautomaten (oder
   in einem Controller, der ihn nutzt) liegen, nicht in der
   Anwendungsschleife.
2. **Die internen GUIs sprechen nicht deklarativ miteinander**: Das
   Status-Fenster und das Lade-Overlay sind bereits unabhängig (in einer
   früheren Sitzung festgestellt), aber der Rest reicht Zeiger / Daten direkt
   weiter (z. B. wird „aktive Kamera“ Editor→Vorschauen weitergegeben,
   „Erscheinungsbild“ Menü→Editor) ohne gemeinsamen Kanal. Mit wachsendem
   Umfang koppelt das die Pakete wieder.

## 3. Recherchierte Optionen (Internet) und Bewertung

### 3.1 Der Trugschluss „ein Zustand pro Fenster“
Der typische Fehler ist, jedes Fenster zu einem Zustand des Automaten zu machen
(ein offenes Fenster = ein Zustand). Probleme: eine Explosion von
Kombinationen, bedeutungslose Übergänge und schwierige Persistenz (wie
serialisiert man „Zustand = {Inspektor offen, Status geschlossen, ...}“?). Die
Community der ImGui-Editoren (z. B. die zweite Referenz-Engine,
*gkNextEditor*: `EditorInterface` orchestriert Panels, `EditorUiState` speichert,
was sichtbar ist) zeigt das Gegenteil: **Die Sichtbarkeit von Fenstern ist KEIN
Zustand, sondern Oberflächenkonfiguration**.

### 3.2 Das Muster, das sich in allen ernsthaften Editoren wiederholt (ImGui
1.91 und Referenzeditoren)
- Ein **globaler UI-Zustand** (aktives Fenster / sichtbare Fassade) + ein
  **Konfigurationszustand pro Fenster** (offen/geschlossen, Dock, Größe). ImGui
  1.91 führt `GetStateStorage()` pro Fenster/Panel ein und skizziert „panel
  state“ genau dafür: Zustand pro Panel im `ImGuiContext`, getrennt von der
  Geschäftslogik.
- Ein **einziger Einstiegspunkt fürs Rendern**: Der Zustand der Anwendung
  bestimmt, welche Fassade `main` aufruft (Menü oder Editor), und im Editor ist
  jedes Panel eine Funktion/ein Objekt, das gezeichnet wird, wenn
  `EditorUiState` es sagt.
- **Mediator/EventBus**, damit sich die Pakete nicht über Zeiger kennen: Der
  Erscheinungsbild-Editor muss nicht wissen, wer der Szenenmanager ist.

### 3.3 Was BEREITS zum Projekt passt (keine Neuimplementierung nötig)
- `ApplicationStateMachine` = Keimzelle des Orchestrators (Fassadenzustand).
- `GUIManager` = Fassade der internen GUIs (hat bereits Fensterpersistenz).
- `MenusGUI` (MVP) = äußere Fassade, bereits per MVP entkoppelt.
- `EventBus` = bereits vorhandener Kommunikationskanal.
- `EditorConfig` = einzige Quelle der Persistenz.

## 4. Vorschlag: ein GUI-Zustandsautomat + ein Ereigniskanal

### 4.1 Modell (was sich NICHT ändert)
- `MainMenu`, `Editing`, `Debugging`, `Playing` und `Exiting` sind
  Anwendungszustände. Die Sichtbarkeit der Fenster bleibt GUI-Konfiguration,
  unabhängig vom Simulationsmodus.

### 4.2 Zwei neue Bausteine (klein, stimmig mit dem Bestehenden)

**A) `OrquestadorEstadoGUI` wird der Einzige, der den Automaten berührt und
pro Frame die GUI-Fassade bestimmt.** Er liegt im Paket `States` (rein: ohne
ImGui/GLFW, daher headless testbar wie `EditorConfig`). Seine Aufgaben:
- Menüereignisse empfangen (`manejarTeclaEscape` = „ZurückZumMenü“ aus dem
  Editor, `iniciarEstudio` = „Studio starten“ aus dem Startmenü) über die API
  der Fassade und den `ApplicationStateMachine`,
- sie in `ApplicationStateMachine.transitionTo(...)` abbilden,
- `menuDebeEstarVisible()` / `escenaDebeCorrer()` bereitstellen, die `main` in
  der Schleife zum Zeichnen abfragt.

**B) Ein interner `EditorEventBus`** (nutzt den vorhandenen `EventBus` oder
einen typisierten, von `EditorConfig` losgelösten Bus) mit deklarativen
Nachrichten:
- `VentanaEstadoCambio(open)` — das Status-Fenster aktualisiert seine eigene
  Sichtbarkeit (bereits unabhängig) und veröffentlicht sie.
- `AparienciaCambio(perfil)` — Menü ↔ Editor teilen das Profil ohne Zeiger.
- `CamaraActivaCambio(id)` — Inspektor/Vorschauen erfahren davon.
- `IdiomaCambio(locale)` — alle Beschriftungen aktualisieren sich über ein
  `onLanguageChanged`.
- `SensibilidadCambio(valor)` — der Schieberegler in Optionen veröffentlicht;
  main wendet ihn auf die Szene an und speichert ihn (ersetzt das Lesen pro
  Frame).
- `ReiniciarConfiguracion` — „Einstellungen zurücksetzen“ veröffentlicht; main
  wendet die allgemeinen und projektbezogenen Standardwerte erneut an und
  behält den Projektnamen.

Der endgültige Katalog steht in `EditorEventBus.h` (die aus §4.2B + diese zwei
aus Phase 3; `VentanaActivaCambio` bleibt für ein künftiges `Settings`
reserviert).

Jedes Fenster **abonniert, was es braucht**, und **veröffentlicht, was es
erzeugt**; keines reicht einem anderen einen Zeiger. Es ist das
Mediator/Observer-Muster, das das Projekt bereits punktuell nutzt, jetzt aber
**für alle GUIs festgelegt**.

### 4.3 Warum es die beste Option für dieses Projekt ist
- **Minimale Änderung, maximale Entkopplung**: Engine, Szene und
  Serialisierung bleiben unberührt. Es stützt sich auf die bereits vorhandenen
  Fassaden und den `EventBus`.
- **Skalierbar**: einen neuen Zustand hinzufügen (z. B. ein globales
  `Settings`) = ein Wert im Enum + ein Zweig in `EditorController`; ein Panel
  hinzufügen = subscribe/publish.
- **Eindeutige Persistenz**: Der Fensterzustand bleibt eine
  Konfigurationszuordnung (`EditorConfig.estadoVentanas`), keine Zustände des
  Automaten. Die Wiederherstellung der Sitzung (bereits umgesetzt) bleibt
  unberührt.
- **Testbar**: `EditorController` und der Bus sind rein (ohne ImGui) und lassen
  sich headless testen wie die Tests von `EditorConfig`.
- So machen es die großen Editoren aus der Recherche (globaler UI-Zustand +
  Zustand pro Fenster + MessageBus), und es entspricht der Richtung, die ImGui
  1.91 bereits eingeschlagen hat (Zustandsspeicher pro Fenster).

## 5. Plan in Phasen (jede ohne etwas kaputtzumachen)

1. **Phase 0 (aktueller Branch, bereits erledigt)**: Branch
   `feature/estados-gui` auf `master`, Menübindung und Konfiguration aktuell.
2. **Phase 1 — GUI-Zustandsorchestrator (umgesetzt in `feature/estados-gui`)**:
   - Reine Klasse **`OrquestadorEstadoGUI`** (Paket `src/States/`, headless,
     ohne ImGui/GLFW), die die früher verstreuten REGELN bündelt:
     - `manejarTeclaEscape()` — Übergang `Editing -> MainMenu` (hing früher am
       Tastatur-Callback von `main`); Schutz: harmlos, wenn wir schon im Menü
       sind.
     - `iniciarEstudio()` — Übergang `MainMenu -> Editing`, wenn das Menü das
       Schließen angefordert hat (`ConsultarCierre` der Fassade); die
       Anforderung wird nur einmal pro Frame verbraucht (neuer
       _double-consume_-Schutz).
     - `menuDebeEstarVisible()`, `escenaDebeCorrer()` — Abbilder pro Frame,
       die `main` in der Schleife abfragt; sie ersetzen die verstreuten
       `appStateMachine.is(...)` (der Automat sickert nicht mehr ins Paket
       `MenuGUI`).
   - `main` wird zum Vermittler zwischen Fassaden: Es fragt `MenuGUI` nach dem
     Schließen, ruft den Orchestrator auf (Quelle der Wahrheit für die
     Entscheidung) und bildet sein Urteil in `SetMenuActivo(...)` ab, mit
     demselben Änderungsschutz wie zuvor (damit der Benutzer nicht in jedem
     Frame aus den Unteransichten geworfen wird).
   - Prüfung: bauen, `ctest` (headless Tests des Orchestrators zusammen mit
     `configuracion-tests`), starten und Menü→Studio starten→Escape→Menü
     testen.
3. **Phase 2 — Interne GUIs über `EditorEventBus` verbunden (umgesetzt in
   `feature/gui-internas-bus`)**:
   - Die 4-5 Kernnachrichten aus §4.2B festlegen. Sie stehen bereits in
     `src/Events/EditorEventBus.{h,cpp}`: `VentanaEstadoCambio`,
     `AparienciaCambio`, `CamaraActivaCambio`, `IdiomaCambio` und
     `VentanaActivaCambio` (reserviert für ein künftiges Settings).
   - Bekannte direkte Verbindungen auf den Bus umstellen:
     - `AparienciaCambio` — das Menü (Fassade `MenuGUI::setApariencia`)
       veröffentlicht das Profil; main abonniert und wendet sofort den
       ImGui-Stil + Hintergrund/Raster der Szene + Persistenz an (früher las es
       das Profil in jedem Frame neu). Der Stil gilt für die **gesamte** Palette:
       Der Akzent wird in alle visuellen Rollen eingespeist, und die
       werkseitigen bläulichen Grautöne von Dear ImGui (`FrameBg`,
       `Tab`/`TabDimmed`, `Border`/`Separator`, `TableHeaderBg`, `TextLink`,
       `DragDropTarget`) werden aus dem Akzent abgeleitet oder neutral grau;
       siehe `GUI/Tema/TemaEditor.cpp` und `tema-tests`.
     - `IdiomaCambio` — das Menü veröffentlicht; main speichert sofort.
     - `CamaraActivaCambio` — „Diese Kamera verwenden (Navigation + Ansicht)“
       im Fenster „Kameras“ veröffentlicht das Objekt; GUIManager (Besitzer des
       Busses) wählt das Objekt für den Inspektor aus (früher rief GameScene
       `EditorController` direkt auf).
     - `VentanaEstadoCambio` — das Status-Fenster veröffentlicht seine eigene
       Sichtbarkeit (das Schließen mit „X“ ändert `stateGUI`, ohne dass es
       sonst jemand sieht); main speichert sie in `estadoVentanas`.
   - Der Bus gehört dem `GUIManager` (`getEditorEventBus()`); Menü, Szene und
     main veröffentlichen/abonnieren, ohne sich zu kennen.
   - Prüfung: `eventbus-tests` (headless) + Erscheinungsbild/Sprache/
     Kamera/Fenster live ändern, sofort speichern, neu starten und prüfen, dass
     alles erhalten bleibt.
4. **Phase 3 — Menüoptionen verfeinern (umgesetzt in
   `feature/fase3-opciones-menu`)**:
   - **Observer in `MenuModel` (`Campo`/`setOnCampoCambio`)**: Die Fassade
     abonniert und übersetzt jede Änderung des Modells in ein Busereignis
     (`MenuGUI::publicarCambio`). Das schließt die Lücke aus Phase 2: Die
     Ansichten ändern das Modell direkt, und jetzt wird das auch auf dem Bus
     veröffentlicht (Änderungen in der Ansicht Optionen erreichen
     Szene/Persistenz live).
   - **`SensibilidadCambio`**: Der Schieberegler veröffentlicht, und main wendet
     den Wert auf die Szene an und speichert ihn in der allgemeinen
     Konfiguration; das Abfragen von `scene->setSensibilidadCamara(...)` in
     jedem Frame der Schleife wurde entfernt, der Wert wird beim Start gesetzt.
   - **Sprache mit Live-Wirkung**: `MenuModel::traducir(clave)` (deklaratives
     Wörterbuch es/en), und die Menübeschriftungen werden in der aktuellen
     Sprache gerendert (früher änderte der Wähler nichts Sichtbares).
     *Aktualisiert:* Heute ist es `MenuModel::traducir(Texto::Nombre)` auf
     Basis von `Localizacion/Textos.inc` (siehe „Texte und Sprachen“ in
     `PROJECT_STRUCTURE.de.md`).
   - **Konfiguration zurücksetzen**: Button „Einstellungen zurücksetzen“ in
     Optionen → `restablecerConfiguracion()` (Modell) +
     `ReiniciarConfiguracion` (Bus); main wendet die allgemeinen und
     projektbezogenen Standardwerte erneut an (`EditorConfig::restablecer`) und
     behält den Projektnamen (Ordner/Szene ändern sich nicht).
   - Die Optionen sind in der `README.md` des Pakets dokumentiert.
   - Prüfung: `menu-tests` (Übersetzung/Reset/Observer) + `eventbus-tests`
     (+Sensibilidad/Reiniciar) + `EditorConfigTests` (+`restablecer`); ctest
     10/10.
5. **Phase 4 — (künftig) übergeordnete Zustände**: Werden `Settings`/`About`
   als Bildschirme gebraucht, löst das derselbe Automat + ein Overlay, ohne die
   Fassaden anzufassen.

## 6. Risiken und Antworten

- **Risiko: Zu viele Eingriffe in `main` destabilisieren den Start.** → Phase 1
  behält dieselbe Render-Reihenfolge Frame für Frame bei; sie bündelt nur
  Entscheidungen.
- **Risiko: Viele Ereignisse = unlesbarer Ablauf.** → Den Nachrichtenkatalog
  klein (die aus §4.2B) und dokumentiert halten; der Bus ist typisiert, kein
  freies `std::any`.
- **Risiko: Verlust der Fensterpersistenz.** → `EditorConfig` bleibt die
  einzige Quelle des Fensterzustands; die Sichtbarkeit aus dem Automaten
  abzuleiten ist verboten.

## 7. Lektüre / Referenzen der Recherche
- Dear ImGui 1.91: *per-window / per-viewport state storage*
  (`GetStateStorage`), die offizielle Richtung für Panelzustand.
- Referenzeditoren (Muster `EditorInterface` + `EditorUiState`, Panels als
  Funktionen über Fassaden) — sie leiten die Trennung „Sichtbarkeit =
  Konfiguration, nicht Zustand“.
- Klassische Muster: State, Mediator, Observer/EventBus, Fassade (GoF) — alle
  bereits teilweise im Projekt vorhanden; der Vorschlag vervollständigt sie,
  ohne fremde Infrastruktur einzuführen.
