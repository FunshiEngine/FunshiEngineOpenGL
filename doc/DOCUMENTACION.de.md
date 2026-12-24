# Technische Dokumentation des Editors

[Español](DOCUMENTACION.md) · [English](DOCUMENTACION.en.md) · [Português](DOCUMENTACION.pt.md) · [Русский](DOCUMENTACION.ru.md) · **Deutsch** · [日本語](DOCUMENTACION.ja.md)

## 11. Ordnerstruktur MotorGrafico/

Die Engine legt ihre Daten neben der ausführbaren Datei ab
(`{app}/MotorGrafico/`):

```
MotorGrafico/
├── Proyects/
│   └── <proyecto>/
│       ├── Memory/
│       │   ├── Binarios/Scene
│       │   ├── Interfaces/
│       │   ├── ConfiguracionProyecto.json
│       │   └── imgui.ini
│       └── src<proyecto>/
│           ├── modelos/
│           ├── Sonidos/
│           └── Scripts/
├── Configuraciones/
│   └── Configuracion.json        ← global (ultimo proyecto, idioma, las dos
│                                   sensibilidades y la apariencia: tema claro/oscuro,
│                                   modo blanco y negro, acento y fondo)
└── Exportaciones/
    └── <nombreExportacion>/
        ├── <Juego>.exe / <Juego>
        ├── Assets/                ← recursos del proyecto (en la raíz)
        ├── scenes/                ← escenas del juego
        │   ├── Scene.db
        │   └── SceneDir/
        ├── scripts/               ← fuentes de usuario (C++, Java)
        ├── cache/                 ← binarios compilados de scripts
        ├── include/               ← cabeceras del motor (scripts en runtime)
        ├── lib/                   ← deps runtime (.so Linux)
        └── JuegoExportado.json    ← metadatos del proyecto
```

Beim Start legt `EditorConfig::asegurarEstructuraProyecto()` die Struktur an und
verschiebt alte Projekte (direkt unter `MotorGrafico/`) automatisch nach
`MotorGrafico/Proyects/` und die globale Konfiguration nach `Configuraciones/`.

## 1. Starten (ohne Terminal hinter dem Fenster)

Die ausführbare Datei braucht KEIN Terminal: Beim Start leitet sie die gesamte
Konsolenausgabe (stdout/stderr, cout/cerr, printf) in eine Logdatei um, sodass
kein Text in irgendeine Konsole geschrieben wird.

- **Doppelklick** auf die Binärdatei (oder Öffnen mit dem Dateimanager): ohne
  Terminal.
- **`./ejecutar.sh`** (nur Linux): baut bei Bedarf und startet den Editor
  losgelöst (im Hintergrund), mit Ausgabe ins Log. Unter Windows funktioniert
  es nicht (es ist ein Bash-Skript, das die Binärdatei `build/FunshiEngineGL`
  ohne `.exe` erwartet); der entsprechende Weg ist dort, `build\FunshiEngineGL.exe`
  wie unten beschrieben zu starten.
- **Linux-Desktop** (`.desktop` in `~/.local/share/applications/`):

  ```
  [Desktop Entry]
  Name=FunshiEngineGL
  Exec=/ruta/a/FunshiEngineGL/build/FunshiEngineGL
  Type=Application
  ```

Nur der **manuelle Start aus einem Terminal** (`./FunshiEngineGL`) behält dieses
Terminal als Elternprozess; selbst dann geht die Ausgabe bereits ins Log und das
Terminal zeigt keinen Müll.

### 1.1 Starten unter Windows

Die Windows-Binärdatei (`build\FunshiEngineGL.exe`, als GUI-Anwendung ohne
Konsole gebaut) wird wie unter Linux gestartet, aber der **Arbeitsordner
(`cwd`) ist wichtig**: Relative Assets —insbesondere der Ordner `Imagenes/` mit
den 36 Symbolen des Browsers— werden zuerst neben der ausführbaren Datei und
dann relativ zum `cwd` gesucht. Passt kein Pfad, öffnet sich der Editor und
funktioniert, aber das Symbolraster bleibt leer, und der einzige Hinweis sind
die Zeilen `[IconosGUI]` im Log. Deshalb:

```bat
cd FunshiEngineGL
build\FunshiEngineGL.exe
```

Ein Doppelklick im Explorer läuft auf dasselbe hinaus (der `cwd` ist der
Projektordner). Starten Sie die `.exe` nicht aus einem anderen Ordner in der
Erwartung, dass sie die Assets „von selbst findet“: Prüfen Sie in diesem Fall
im Log, wo `Imagenes/` aufgelöst wurde.

## 2. Logs

- Ordner: `logs/` **neben der ausführbaren Datei** (wird automatisch angelegt).
- Datei: `FunshiEngineGL_AAAAMMDD_HHMMSS.log` (eine pro Start, mit
  UTC-Zeitstempel), im Anhängemodus, falls sie schon existierte.
- Sie enthält die GPU-Diagnose, die `[diag]`-Meldungen des Renderers und alle
  Fehler (`[MeshRenderer]`, `[IconosGUI]` usw.).

Unter Windows wird die Binärdatei als GUI-Anwendung gebaut
(`WIN32_EXECUTABLE`): Sie öffnet keine Konsole; die Ausgabe geht ebenfalls ins
Log.

## 3. Steuerung des Editors

| Taste | Aktion |
|-------|--------|
| `E` | Schaltet die Oberflächen des Editors EIN/AUS. In der freien Navigation (AUS) wird der Cursor in der Mitte fixiert und ausgeblendet |
| Gehaltener `Rechtsklick` über der Szene | Navigieren/Umsehen im Editor bei sichtbaren Oberflächen (Cursor ist erfasst, solange gehalten; Loslassen gibt ihn frei) |
| `W` `A` `S` `D` | Vorwärts / links / zurück / rechts (Diagonalen erlaubt und normalisiert) |
| `Leertaste` / `Linke Umschalttaste` | Hoch / runter |
| `G` | Schaltet das Gizmo zwischen **Lokal** (Objektachsen) und **Global** (Weltachsen, dreht sich nicht mit dem Objekt) um |
| `1` oder `T` | Gizmo: verschieben (Translate) |
| `2` oder `R` | Gizmo: drehen (Rotate) |
| `3` oder `U` | Gizmo: skalieren (Scale) |
| `X` `Y` `Z` | Achsführung des ausgewählten Objekts (siehe Abschnitt 4b) |
| `F5` / `F6` / `F7` | Simulation starten / pausieren-fortsetzen / stoppen |
| `Strg+S` | Projekt im laufenden Betrieb speichern |
| `Strg+Z` / `Strg+Y` | Rückgängig / Wiederherstellen |
| `Escape` | Im Spielmodus: geht an das Spiel und stoppt die Simulation nicht (stoppen mit `F7` oder über das Simulationspanel). Beim Bearbeiten: zurück zum Hauptmenü |

Der Gizmo-Modus (Lokal/Global) lässt sich auch im Menü **„Gizmo“** der oberen
Leiste des Editors wählen und wird pro Projekt gespeichert.

## 4. Konfiguration (in JSON gespeichert)

- **Empfindlichkeit des Mausblicks (Kamera)**: standardmäßig 0.15. Einstellbar
  unter **Optionen** im Startmenü (allgemeine Konfiguration).
- **Bewegungsempfindlichkeit (WASD)**: standardmäßig 1.0. Nur unter
  **Optionen** im Startmenü einstellbar (allgemeine Konfiguration).
- **Gizmo**: Operation (`gizmoOperacion`) und Koordinatensystem
  (`gizmoGlobal`) werden pro Projekt gespeichert (Abschnitt `editor` von
  ConfiguracionProyecto.json).
- **Erscheinungsbild** (`apariencia` in Configuracion.json, allgemein):
  helles/dunkles Design (standardmäßig dunkel), Schwarzweißmodus,
  Akzentfarbe (RGB) und die Himmelsfarben, nämlich zwei: `fondoSuperior`
  (Zenit) und `fondoInferior` (Boden), mit `radioDifuminado` als halber Breite
  des Übergangs um den Horizont. Das Design erfasst die gesamte ImGui-Palette
  (`TemaEditor`) sowie den Hintergrund und die effektive Rasterfarbe
  (`AparienciaUtil`).

## 4b. Raster, Achsen und Achsführung (Viewport des Editors)

- Das Objekt **„Grilla“** erstellt die Engine beim Öffnen der Szene
  (`GameScene::asegurarGrilla`), falls es nicht existiert, mit der Komponente
  `Grid`. Gezeichnet wird nur das erste Objekt mit dieser Komponente, und sein
  Panel zeigt nur **Sichtbar** und **Farbe**: Das Raster ist unendlich und hat
  eine feste Dichte (Nebenlinien alle `kSeparacionMenor` = 1 Einheit, eine
  Hauptlinie alle `kMultiploMayor` = 5). Die Felder `tam`/`separacion` der
  Komponente werden weiterhin serialisiert, damit alte Szenen gleich gelesen
  werden, aber nicht zum Zeichnen verwendet.
- Den Radius dieses Kreises wählt der Benutzer (Optionen -> Ausblendradius, 20
  bis 600, standardmäßig 150); er gelangt über `Apariencia::radioDifuminado` in
  die Szene. `Difuminado` (ein reines CPU-Modul) macht daraus den
  undurchsichtigen Abschnitt und die Kurve: Der Beginn wird in konstantem
  Verhältnis aus dem Radius abgeleitet (`kProporcionInicio` = 40/150), und der
  Radius wird gleich dort begrenzt, sodass ein beschädigter Wert in der
  Konfiguration das Raster nicht ohne Horizont lässt. Raster und Achsführung
  erhalten DENSELBEN `Difuminado` (mit unterschiedlicher Unterteilung) und
  blenden deshalb immer im selben Horizontkreis aus.
- `GrillaRenderer` schneidet das Raster an diesem kameramittigen Kreis ab: Er
  ist zugleich Horizont und Zeichengrenze. Das Ausblenden ist radial und pro
  Vertex (Alpha pro Vertex, `LineBuilder` interpoliert zwischen den
  Endpunkten): volle Deckkraft bis `dif.inicio` und quadratischer Abfall auf 0
  bei `dif.fin`. Ein Linien-Batch pro Breite (Nebenlinien 1 px, Hauptlinien
  2 px, Achsen 3 px) = 3 Draws pro Frame.
- Die drei Achsen (X rot, Y grün, Z blau) stammen aus `GuiaEje::colorEje`: eine
  einzige Konvention für Raster, Achsführung und Gizmo. Raster und Führung
  passen diese Farbe an den Kontrast zum Untergrund an
  (`AparienciaUtil::ejeContraste`): die effektive Rasterfarbe für das Raster und
  dieselbe Farbe (oder den Hintergrund, wenn kein Raster sichtbar ist) für die
  Führung, sodass im Schwarzweißmodus der Kontrast gegen das tatsächliche Weiß
  oder Schwarz gemessen wird. Die Anpassung skaliert die Helligkeit, daher wird
  bei einer gesättigten Achse der minimale Luminanzunterschied von 0.35
  eventuell nicht erreicht.

- **Verlaufshimmel**: Er wird als erster Durchgang gezeichnet (vor Raster und
  Objekten), mit einem Fullscreen-Dreieck und einem Shader, der zwischen
  `fondoSuperior` (Zenit) und `fondoInferior` (Boden) je nach
  **Blickrichtung** interpoliert, nicht nach der Pixelposition: Der
  Fragment-Shader projiziert die NDC auf die ferne Ebene zurück, subtrahiert die
  Kamera und normalisiert, sodass sich der Himmel mit der Kamera bewegt (beim
  Blick nach oben nimmt die obere Farbe mehr Bildschirm ein, auch wenn das Pixel
  unten liegt). Die Farben werden mit `Cielo::coloresEfectivos` bestimmt, das
  die S/W-Logik (beide weiß/schwarz je nach Design) und den Normalmodus (achtet
  die gewählten Farben) anwendet. Der Durchgang verwendet Depth Test AN + Depth
  Mask AUS, damit der Himmel „hinter“ aller Geometrie bleibt, ohne Tiefe zu
  schreiben. Das Dreieck wird über `IRenderBackend::drawFullscreenTriangle`
  gezeichnet (das Backend besitzt das leere VAO, das das Core Profile für jeden
  Draw verlangt).
- **Skybox (Cubemap aus sechs Flächen)**: Gibt es eine sichtbare
  `Skybox`-Komponente mit allen 6 zugewiesenen Flächen, ersetzt ihre Cubemap
  den Verlauf. Die Flächen werden nur einmal pro Satz aus Pfaden und
  Änderungsdaten dekodiert und hochgeladen (`CacheCubemap::claveDeCaras`
  entscheidet über die Invalidierung), und ein fehlgeschlagener Versuch wird
  erst wiederholt, wenn sich eine Datei ändert; die Warnung erscheint einmal
  pro Schlüssel, nicht pro Frame.
- Die Achsführung (`X`/`Y`/`Z` am ausgewählten Objekt) verwendet dieselben
  Ausblendkonstanten (`SceneRenderer::dibujarGuiaEje` liest sie aus
  `GrillaRenderer`), mit mehr Unterteilungen (24), weil die Gerade viel länger
  ist als eine Rasterlinie.

## 5. Bewegung per Zustandsautomat (Input/EditorInput)

- Die GLFW-Callbacks (Tastatur/Maus) liegen in `src/Input/EditorInput.{h,cpp}`,
  außerhalb von `main.cpp`.
- `onKey` speichert NUR den Tastenzustand (PRESS/RELEASE). In jedem Frame ruft
  die Schleife `EditorInput::aplicarMovimiento(dt)` auf, das die aktiven
  Richtungen zu einem Vektor `[rechts, oben, vorwärts]` kombiniert und
  normalisiert: Diagonalen (`W+A`, `W+D`, ...) bewegen sich mit derselben
  Geschwindigkeit wie eine einzelne Achse.
- Die Bewegung gilt nur im Zustand **Editing** und wenn ImGui die Tastatur nicht
  erfasst (Tippen in ein Textfeld bewegt die Kamera nicht).
- Der Pitch der Kamera ist auf ±89 Grad begrenzt (`kPitchMaxGrados` in
  `CameraComponent.cpp`), damit sie sich nicht „überschlägt“.

## 6. GameObject „Scene“ (Wurzel der Szene)

Jede Szene hat jetzt ein Wurzelobjekt namens **„Scene“** (Typ `ObjetoEscena`,
abgeleitet von `SimpleObject` ohne Geometrie). Dieses Objekt ist das
strukturelle Elternobjekt **aller Entitäten** der Szene: 3D-Objekte, Lichter,
Kameras usw. Es wird beim Öffnen oder Erstellen einer Szene automatisch
angelegt (`SceneRegistry::createDefaultRoot`) und wie jedes GameObject
serialisiert (ID 0, ohne Mesh). Die im Browser/Inspektor sichtbare Hierarchie
spiegelt diese Struktur wider: Ohne Eltern erstellte Objekte hängen an
„Scene“. Das ist mit älteren Szenen kompatibel: Beim Laden einer alten
Wurzel-Binärdatei (mit Mesh gespeichert) bleiben die überzähligen Bytes
ungelesen (EOF) und beschädigen das Format nicht.

## 7. Audiosystem (AudioEngine + AudioSource)

- **AudioEngine** (`src/Audio/`): nebenläufige Audio-Engine mit eigenem Thread
  (`bucleAudio`). Sie empfängt Befehle über eine mutexgeschützte Warteschlange
  (`reproducir`, `detener`, `detenerTodo`). Als Backend dient **MiniAudio**;
  gibt es beim Start kein Audiogerät, bleibt die Engine stumm (alle Aufrufe
  geben -1 zurück), ohne etwas kaputtzumachen.
- **AudioSource** (Component): an ein GameObject angehängt. Speichert den
  Clipnamen (String, entspricht einer Datei in `Sonidos/` des Projekts),
  Lautstärke (0-1), Schleife und automatische Wiedergabe. Beim Wechsel in den
  **Play**-Modus (`GameScene::sincronizarAudioPlay`) injiziert die Szene die
  `AudioEngine` in jede `AudioSource` und startet die mit automatischer
  Wiedergabe. Beim Verlassen des Spielmodus stoppt sie alle.
- **Inspektor**: Das Panel `SettingsAudioSource` erlaubt es, Clip,
  Lautstärke, Schleife und Auto-Play zu bearbeiten und Wiedergabe/Stopp im
  Editor zu testen.
- **Persistenz**: wird längenpräfixiert (String + Floats + Bools) zusammen mit
  dem GameObject serialisiert; kompatibel mit alten Szenen (neue Felder am Ende
  lesen 0/false).

## 8. Oberflächen-Ersteller (CreadorDeInterfaces)

Editorfenster (über das Menü **Fenster > UI-Ersteller** erreichbar) zum
Anlegen von UI-Assets in `Memory/Interfaces/<Name>.json` des aktuellen
Projekts. Funktionen:

- **Liste der Oberflächen**: zeigt alle Oberflächen des Projekts; ein Klick
  lädt sie in den Bearbeitungsbereich.
- **Bearbeiten von Widgets**: 5 Typen — Beschriftung, Schaltfläche,
  Kontrollkästchen, Schieberegler, Texteingabe. Jedes Widget kann einen **Ton**
  haben (Dropdown mit Clips aus `Sonidos/`).
- **Speichern**: schreibt das JSON auf die Festplatte.
- **Im Canvas aktivieren**: Die Oberfläche des Entwurfs wird zur „aktiven“ und
  erscheint im `CanvasInterface` (andockbares Fenster zum Testen).
- **Verwendung im Spiel**: siehe Abschnitt 9 (InterfaceComponent).

JSON-Format: Name, Titel, Breite/Höhe (px), Array von Widgets (Typ,
Beschriftung, Werte, Ton). Das `CanvasInterface` zeichnet den Zustand von
Kontrollkästchen/Schieberegler/Text live.

## 9. InterfaceComponent (Spieler-UI / HUD)

Die Komponente `InterfaceComponent` lässt sich an JEDES GameObject anhängen.
Sie hat ein Feld: **Name der Oberfläche** (Asset in `Memory/Interfaces/`).
Beim Wechsel in den **Play-Modus** (`start == true`) sucht `GameScene::GUI` das
erste Objekt mit `InterfaceComponent`, dessen Name nicht leer ist, ruft
`CreadorDeInterfaces::activarInterfaz(nombre)` auf (lädt das JSON, falls es
nicht aktiv ist) und übergibt diese `UserInterfaceCustom` an das
`CanvasInterface`. Da das Canvas im Spielmodus ein **Vollbild-Overlay** ist
(`setModoPlay(true)`), wird die Oberfläche **direkt vor der Hauptkamera**
gezeichnet (das HUD des Spiels).

Der bearbeitbare Zustand (Kontrollkästchen, Schieberegler, Text) bleibt
zwischen Frames erhalten, solange dieselbe Oberfläche aktiv ist (die Instanz
`interfazActiva_` des Erstellers bleibt bestehen).

Zum Hinzufügen: Rechtsklick im Inspektor > **Oberfläche hinzufügen** > den
Namen des Assets bearbeiten.

## 10. Spiel exportieren (eigenständige Distribution)

Im Editor: Menü **Datei > Spiel exportieren** (obere Leiste). Es öffnet sich ein
modaler Dialog mit der Konfiguration:

| Feld | Beschreibung |
|---|---|
| **Name der ausführbaren Datei** | Name der endgültigen Binärdatei (ohne Endung). |
| **Name des exportierten Projekts** | Name des Ordners unter `MotorGrafico/Exportaciones/`. |
| **Zielplattform** | Linux (nativ) oder Windows (MinGW-Cross-Compile). |

Beim Drücken von **Exportieren** arbeitet die Engine in einem eigenen Thread
(blockiert den Editor nicht, unbestimmter Fortschrittsindikator im Dialog):

1. Sie erzeugt ein temporäres CMake-Projekt mit `BUILD_RUNTIME=ON`: Die Wurzel
   der Engine baut **nur ihre Bibliothek** (ohne Editor-Executable und Tests),
   und `FUNSHI_JAVA=ON` schließt die Unterstützung für Java-Skripte über JNI ein
   (die `.java`-Skripte des Projekts werden mitgenommen und zur Laufzeit
   ausgeführt).
2. Sie baut die Bibliothek und die ausführbare Datei des Spiels. Die
   Binärdatei verwendet einen eigenen Einstiegspunkt (`main_juego.cpp`), der
   **KEINEN Editor-Code enthält** (GUIManager, MenuGUI, Panels): nur die
   Laufzeit des Spiels (Szene, Physik, Skripte, Rendering, Eingabe). Beim Start
   liest sie die daneben liegende `JuegoExportado.json` und geht direkt in den
   Spielmodus. ImGui wird für die Laufzeit initialisiert (Basiskontext), ohne
   die GUI-Infrastruktur des Editors.
3. Sie packt alles in `MotorGrafico/Exportaciones/<Name>/` mit
   **vereinfachter** Struktur (ohne die Hierarchie des Editors nachzubilden):
   - Ausführbare Datei (`<Name>.exe` unter Windows, `<Name>` unter Linux).
   - `Assets/` direkt im Stammverzeichnis (Modelle, Texturen usw. des
     Projekts).
   - `scenes/` mit der Szene des Projekts (`Scene.db` und `SceneDir/`).
   - `scripts/` mit den Quellen des Benutzers (C++ und Java).
   - `cache/` mit kompilierten Skript-Binärdateien (falls vorhanden).
   - `include/` mit den Engine-Headern, die `BackendCpp` beim Kompilieren der
     C++-Skripte beim ersten Start verwendet.
   - `lib/` mit den System-`.so` unter Linux (Bullet, miniaudio, GLFW); unter
     Windows liegen die DLLs neben der `.exe`, wo der Loader sie sucht.
   - `JuegoExportado.json` mit den Metadaten des Projekts.
   
   Dateien des Editors werden **NICHT aufgenommen**: `Memory/Interfaces/`,
   `ConfiguracionProyecto.json`, `imgui.ini` und die Struktur
   `MotorGrafico/Proyects/`.

Während der Export läuft, **lässt sich der Dialog nicht schließen** (weder mit
dem X noch mit Schließen); danach bleibt er offen und zeigt das Ergebnis, bis
der Benutzer ihn schließt.

**C++-Skripte des exportierten Spiels:** Die Quellen reisen mit dem Projekt,
und `BackendCpp` kompiliert sie beim **ersten Start** auf der Maschine, auf der
das Spiel läuft, mit der Klasse, die die Szene deklariert. Auf dieser Maschine
ist ein C++-Compiler nötig (`g++`/`cl` im PATH oder die Variable
`FUNSHI_CXX`); die Engine-Header liegen in `include/`. Spätere Starts
verwenden das bereits kompilierte Artefakt.

**Voraussetzungen für den Windows-Cross-Compile:** die MinGW-Toolchain
(`x86_64-w64-mingw32-g++`, `x86_64-w64-mingw32-gcc`, `windres`) und die
Abhängigkeiten der Engine (GLFW, Bullet, Assimp, ncurses), für MinGW gebaut und
über `find_package` erreichbar. Der Exporter schreibt die Toolchain
(`toolchain-mingw.cmake`) und übergibt sie dem Configure mit
`-DCMAKE_TOOLCHAIN_FILE`.

**Das exportierte Spiel starten:**
```bash
# Linux
./MotorGrafico/Exportaciones/MiJuego/MiJuego

# Windows
MotorGrafico\Exportaciones\MiJuego\MiJuego.exe
```

Die exportierte Binärdatei startet direkt im Spielmodus (Doppelklick, ohne
Argumente). In einer Engine-Binärdatei gelten auch die üblichen Flags:
`--proyecto <Name>` öffnet das Projekt im Editormodus, und `--juego` erzwingt
den Spielmodus ohne Manifest.
