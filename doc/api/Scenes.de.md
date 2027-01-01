# API-Referenz — Scenes

[Español](Scenes.md) · [English](Scenes.en.md) · [Português](Scenes.pt.md) · [Русский](Scenes.ru.md) · **Deutsch** · [日本語](Scenes.ja.md)

Spiel- und Bearbeitungsszene der Engine. `GameScene` besitzt die Objekt-Registry, die Physik, die Assets, die Shader, den Renderer, das Audio, die Skripteingabe und die Partikel, schreitet die Simulation im Play-Modus fort, verwaltet Szenenwechsel und persistente Objekte, speichert und restauriert den Zustand vor der Simulation und zeichnet die Szene und die Fenster des Editors; `VigilanteEscenaExterna` erkennt auf der Festplatte von anderen Prozessen vorgenommene Änderungen.

Jede Datei von `FunshiEngineGL/src/` wird mit ihren Klassen, Structs, Unions und Enums aufgeführt; unter jedem Typ listet eine Tabelle alle seine Memberfunktionen. Funktionen, die zu keinem Typ gehören (frei, auf Namespace-Ebene oder dateiintern), stehen am Ende jeder Datei.

## Dateien im Stammverzeichnis von `Scenes/`

### [`Scenes/GameScene.h`](../../FunshiEngineGL/src/Scenes/GameScene.h)

#### `class GameScene`

Szene der Engine, die vom Editor und vom exportierten Spiel (ohne `GUIManager`) verwendet wird. Besitzt die `SceneRegistry`, die Physik, die Verwaltungen für Assets, Texturen, Materialien und shader, den `SceneRenderer`, den `EditorController`, die Serialisierung, das Audio, die Skripteingabe, die Partikel, die Kameras und die Spieloberfläche; schreitet die Simulation in `update` voran, zeichnet jeden Frame in `gameScene` und zeigt im Editor das Szenenpanel, das Gizmo und die Hilfsfenster an.

| Funktion | Beschreibung |
|---|---|
| `void asegurarGrilla()` | Erzeugt in Projekten, in denen das Gitter angelegt werden soll (3D), unter der Wurzel ein einfaches Objekt namens `Grilla` mit einem `Transform` bei y = -0.5 und einer Komponente `Grid`, falls die Szene noch kein Objekt mit diesem Namen hat. |
| `void configurarResolverObjetosScripts()` | Installiert in `ReflejoScripts` den Objektauflöser nach Name und den Komponentenauflöser, der `InterfaceComponent` und `Canvas` eines Objekts nach Name auflöst und den Namen des Besitzerobjekts einer Komponente ermittelt. |
| `void configurarResolverObjetosEditor()` | Installiert dieselben Objekt- und Komponentenauflöser wie im Play-Modus zur Verwendung im Editor (Serialisierung und Ziehen von Objekten auf Skriptfelder). |
| `void sincronizarAudioPlay(bool entrarEnPlay,bool conservarMusica=false)` | Injiziert die Audio-Engine in die `AudioSource` und `Musica` der Szene; beim Eintritt in Play werden die mit automatischer Wiedergabe abgespielt (ohne dieselbe Musikliste zu unterbrechen, wenn `conservarMusica`), beim Verlassen werden sie gestoppt, wobei zusätzlich die gesamte Musik gestoppt und die Lautstärken zurückgesetzt werden, sofern die Musik nicht erhalten bleibt. |
| `void recargarEscenaDesdeDisco()` | Lädt die aktuelle Szene erneut von der Festplatte, wobei zuvor ungenutzte Objekte, Meshes und Texturen freigegeben werden, und stellt die Auswahl und die aufgeklappten Knoten des Baums wieder her; bewirkt nichts, wenn die Szenendatei nicht existiert. Meldet das Neuladen in der Statusleiste. |
| `void limpiarDirtyEscena()` | Entfernt die Änderungsmarkierung von der Wurzel und von allen Objekten der Szene. |
| `bool guardarSnapshotSimulacion()` | Speichert die Szene im Speicher (Index und eine FOB2-Binärdatei pro Objekt, mit denselben Bytes wie beim Speichern auf die Festplatte und unter Neuvergabe der IDs 0 der lebenden Szene), um sie beim Anhalten oder Neustarten der Simulation oder bei der Rückkehr zur Startszene wiederherzustellen, und merkt sich die aktive Kamera. Prüft den Snapshot einmal beim Speichern. Gibt `false` zurück, wenn kein gültiger Snapshot erstellt werden konnte. |
| `bool snapshotSimulacionDisponible() const` | Gibt an, ob ein gültiger Simulations-Snapshot im Speicher vorhanden ist. |
| `bool restaurarSnapshotSimulacion()` | Prüft den Snapshot mit `snapshotSimulacionDisponible` und stellt ihn mit `restaurarSnapshotSimulacionValidado` wieder her. Gibt `false` zurück, wenn kein gültiger Snapshot vorhanden ist. |
| `bool restaurarSnapshotSimulacionValidado()` | Lädt die Szene aus dem Simulations-Snapshot, ohne ihn erneut zu prüfen, wobei die Spieloberfläche, die Canvas-Werkzeuge und die Caches des Renderers geleert werden, bereitet die Szene mit der gespeicherten aktiven Kamera vor und behält die Auswahl und die geöffneten Knoten des Baums bei. Wird vom Zurücksetzen verwendet, das den Snapshot vor dem Anhalten der Skripte prüft. Gibt `false` zurück, wenn kein Serialisierer vorhanden ist. |
| `void eliminarSnapshotSimulacion()` | Gibt den Simulations-Snapshot im Speicher frei, falls er existiert. |
| `void conectarEscenasScript()` | Legt fest, welche Szenen verfügbar sind, und stellt den Skripten die Szenendienste bereit (Wechsel nach Name oder Index anfordern, neu laden, aktuelle Szene abfragen, Objekte zwischen Szenen mitnehmen oder beibehalten); erlaubt außerdem dem Netzwerkserver, Szenenwechsel anzufordern. |
| `void inicializarSimulacionEscena(bool porCambioEscena)` | Bereitet die Simulation beim Wechsel in den Play-Modus oder nach einem Szenenwechsel vor: beim Start von Play werden die Rückgängig-Markierung und der Änderungsstatus gespeichert, der Szenenkatalog gestartet und der Snapshot erstellt (nur im Editor); danach werden die Rigid Bodies mit ihren Objekten synchronisiert, das Audio gestartet, die Skriptdienste injiziert und das Laden der Skripte in die Warteschlange gestellt. Die Körper kommen aus der `RigidBody`-Ansicht der Registry. |
| `void ejecutarInicioScriptsEscena()` | Ruft `iniciarSiNecesario` für jedes Skript der aktiven Objekte auf, wobei jedes Objekt per Handle aufgelöst wird, um Erstellungen und Löschungen während des Durchlaufs zu tolerieren. Die Objekte kommen aus der `Script`-Ansicht der Registry; ihre Handles werden vor dem Aufruf der Skripte kopiert. |
| `void sincronizarScriptsActivosEscena()` | Ruft `sincronizarEstadoActivo` in jedem Skript aller Objekte (aktiv oder nicht) auf, um `onEnable` und `onDisable` gemäß ihrem Zustand auszulösen, wobei jedes Objekt über sein Handle aufgelöst wird. Die Objekte kommen aus der `Script`-Ansicht der Registry; ihre Handles werden vor dem Aufruf der Skripte kopiert. |
| `void aplicarCambioEscenaPendiente()` | Wendet den von einem Skript angeforderten Szenenwechsel an: meldet das Entladen, entnimmt die persistenten oder mitzunehmenden Teilbäume, stoppt die Skripte der ausgehenden Szene, lädt die Zielszene (aus dem Snapshot, wenn es die Anfangsszene ist), entfernt Duplikate eindeutiger persistenter Objekte, stellt die übertragenen Teilbäume wieder her und startet die neue Szene mit ihren Skripten. |
| `void avisarEscenaCargadaSiCorresponde()` | Ist die Ladebenachrichtigung markiert und ist nichts mehr zu kompilieren, gibt sie an die Skripte die Benachrichtigung und das Ereignis „Szene geladen“ aus und gibt die während des Ladens zurückgehaltenen Netzwerknachrichten frei. |
| `bool cargarEscenaJuego(const CatalogoEscenasJuego::Escena & escena)` | Lädt eine Szene des Katalogs aus ihren Dateien und ihrem Asset-Manifest, bereitet sie mit ihrer aktiven Kamera vor und gibt ungenutzte Meshes und Texturen frei. Gibt `false` zurück, wenn kein Serialisierer vorhanden ist oder die Szenendatei nicht existiert. |
| `void prepararEscenaCargadaJuego(int camaraActivaId,bool preservarEstado=false)` | Registriert die Rigid Bodies der geladenen Szene, entfernt die Inspectors, verknüpft den Objektbaum erneut (wobei sein Zustand bei `preservarEstado` erhalten bleibt) ohne Auswahl, setzt den Cache und den Kamerazähler zurück und aktiviert die Kamera mit der angegebenen id. |
| `bool llevarObjetoAEscena(GameObject * objeto)` | Markiert das Objekt für die Übertragung in die nächste Szene. Gibt `false` außerhalb des Play-Modus zurück, wenn es die Wurzel ist oder nicht zur Szene gehört. |
| `bool mantenerObjetoEntreEscenas(GameObject * objeto,bool mantener)` | Fügt das Objekt der Liste der szenenübergreifend persistenten Objekte hinzu oder entfernt es daraus; beim Entfernen wird es auch aus den eindeutig persistenten Objekten genommen. Gibt `false` außerhalb des Play-Modus zurück, wenn es die Wurzel ist oder nicht zur Szene gehört. |
| `bool mantenerObjetoUnicoEntreEscenas(GameObject * objeto,const std::string & clave,bool reemplazarCopiasPorNombre=false)` | Registriert das Objekt als eindeutig persistent mit dem angegebenen Schlüssel. Ist bereits ein anderes lebendes Objekt mit diesem Schlüssel vorhanden, wird dieses deaktiviert, seine Zerstörung angefordert und `false` zurückgegeben; `false` wird auch außerhalb des Play-Modus, bei leerem Schlüssel oder ungültigem Objekt zurückgegeben. |
| `bool esObjetoPersistente(const GameObject * objeto) const` | Gibt an, ob das Objekt während des Play-Modus als szenenübergreifend persistent markiert ist: Eine Markierung speichert diese Adresse, und ihr Handle löst sich noch zu ihr auf. Der übergebene Zeiger wird nicht dereferenziert. |
| `void pintarPanelSceneView()` | Zeichnet das Fenster des Szenen-Panels des Editors mit der Steuerleiste, der Render-Textur (oder dem Rahmen des Telefonsimulators) und dem Statistik-Overlay und speichert sein Rechteck sowie, ob sich die Maus darüber befindet. Zeichnet nichts im Spielmodus oder bei ausgeblendeter GUI. |
| `void pintarViewportsGUI()` | Zeichnet für jede Kameravorschau ein Fenster mit ihrer vertikal gespiegelten Textur und akzeptiert das Ablegen von Dateien darauf, um das entsprechende Objekt zu erstellen. |
| `void pintarInterfacesJuego()` | Zeichnet im Play-Modus den Rahmen des Telefonsimulators, wenn er aktiv ist, und das Web-HUD der Spieloberfläche, das Eingaben erhält, wenn ImGui die Maus nicht erfasst. |
| `void actualizarInterfazNativa()` | Aktualisiert den Zustand der Widgets der nativen Oberfläche mit der aktiven Kamera und der Skripteingabe, bevor die Skripte des Frames laufen. |
| `void pintarInterfazNativa()` | Zeichnet die native Oberfläche (Bildschirm-Canvas) der Szene. |
| `VistaEscena vistaEscenaEditor(bool usarPanelSceneView) const` | Gibt die Szenenansicht des Editors zurück: das Rechteck des Szenen-Panels und ob sich die Maus darüber befindet, oder das gesamte Fenster und ob ImGui die Maus nicht erfasst. |
| `PantallaCanvasEditor pantallaCanvasEditor() const` | Gibt den festen Bildschirm des Telefonsimulators (Position, Skalierung und Auflösung) zurück, wenn er im Editor aktiv ist, andernfalls einen nicht festen Bildschirm. |
| `bool interfazNativaHabilitada() const` | Gibt an, ob die native Oberfläche aktiviert ist: im exportierten Spiel oder im Spielmodus. |
| `void pintarVistaInterfaz()` | Zeichnet das Oberflächen-Vorschaufenster des Editors für das ausgewählte Objekt. |
| `void pintarMenuContextualViewport()` | Zeichnet das Kontextmenü des Viewports mit den Aktionen zum Erstellen eines einfachen Objekts und zum Hinzufügen einer Kamera. |
| `void encolarScriptsIniciales()` | Reiht beim Start der Simulation die Skripte der Szene im Skript-Compiler ein. |
| `void procesarColaCompilacion()` | Rückt die Kompilierungs- und Ladewarteschlange der Skripte der Szene vor. |
| `void limpiarColaCompilacion()` | Leert die Kompilierungswarteschlange der Skripte der Szene. |
| `GameScene(GUIManager * managerGUI,Rendering::Backend::IRenderBackend & backend)` | Konstruiert die Szene mit allen ihren Subsystemen auf dem gegebenen Backend; mit `GUIManager` erzeugt sie außerdem das Gizmo, die Materialvorschau und den Änderungsverfolger und verknüpft die Editor-GUI. Stellt das Gitter sicher und installiert die Skript-Auflöser. |
| `~GameScene()` | Löst GUI und Compiler, entfernt die Skript-Resolver, löscht den Snapshot, gibt die Ressourcen des Renderers und der Spieloberfläche frei und leert die Szene. |
| `ListaDE<GameObject * > * getGameObjectsScene()` | Aktualisiert die Objektansicht der Registry und gibt die Liste der `GameObject` der Szene zurück. |
| `void saveScene(const std::string & filename)` | Speichert die Szene mit dem gegebenen Präfix, löscht die Änderungsmarkierungen, generiert das Asset-Manifest `SceneAssets.json` neu und registriert das Speichern im Änderungs-Tracker. |
| `bool isStart()` | Gibt an, ob die Simulation läuft (Play-Modus). |
| `void setStart(bool activo)` | Legt fest, ob die Simulation läuft; dies entscheidet die Zustandsmaschine zu Beginn jedes Frames. |
| `void setModoJuego(bool juego)` | Legt fest, ob sich die Szene im Spielmodus (ohne Editor-GUI) oder im Debug-Modus befindet. |
| `void solicitarResetSimulacion()` | Fordert an, die Simulation beim nächsten `update` auf ihren Anfangszustand zurückzusetzen, falls sie läuft. |
| `void cerrarSimulacionAntesDeGuardar()` | Beendet die Simulation vor dem Speichern: lief sie, wird ein Stopp-`update` ausgeführt, das den vorherigen Zustand wiederherstellt; andernfalls wird nur der Snapshot gelöscht. |
| `void limpiarRuntimeSimulacion(bool finPartida=true)` | Hält die Skripte an (`detener`), leert die Kompilierungswarteschlange, hält das Audio an und trennt die Skriptdienste; mit `finPartida` wird zusätzlich auf die Speichervorgänge gewartet, die Aufgaben werden abgebrochen, die persistenten Objekte gelöscht, das Netzwerk getrennt und die Partiedaten sowie die Ereignis-Listener geleert. |
| `bool isSimulacionPausada() const` | Gibt an, ob die Simulation pausiert ist. |
| `void setSimulacionPausada(bool pausada)` | Pausiert die Simulation oder setzt sie fort, ohne Play zu verlassen. |
| `void loadScene(const std::string & pathTxt,const std::string & semiPath)` | Lädt die Szene aus dem Index und dem Binärverzeichnis: leitet das Verzeichnis `Memory` des Projekts ab, wendet das Asset-Manifest an, registriert die Rigid Bodies, stellt im Editor das Raster sicher und repariert nicht existierende Pfade (und speichert, falls welche vorlagen), gibt ungenutzte Ressourcen frei und registriert das Laden im Änderungstracker. |
| `bool tieneCambiosSinGuardar() const` | Gibt an, ob der Änderungs-Tracker die Szene als ungespeichert geändert markiert. |
| `void limpiarDeshacer()` | Leert den Rückgängig-Verlauf des Editors und setzt die im Änderungstracker registrierte Größe zurück. |
| `static bool validarIndiceSnapshot(const std::string & indicePath,const std::string & directorioScene)` | Validiert einen Snapshot-Index: Die nicht leere Datei muss mindestens ein Objekt auflisten, und jeder aufgelistete Name (ohne Markierungen oder Kommentare) muss eine nicht leere Datei in `directorioScene` sein. |
| `void fijarFuenteEscenas(std::function<CatalogoEscenasJuego::Catalogo ()> fuente)` | Legt die Funktion fest, die beim Eintritt in den Play-Modus den Szenenkatalog des Spiels liefert. |
| `bool solicitarCambioEscena(const std::string & nombreOId)` | Fordert den Wechsel zur Szene mit diesem Namen oder dieser ID an; der Wechsel wird am Ende von `update` angewendet. Gibt außerhalb von Play oder wenn die Szene nicht verfügbar ist `false` zurück. |
| `const std::string & escenaJuegoActual() const` | Gibt die ID der Szene des aktuellen Spiels zurück. |
| `void configurarProyecto(const std::string & nombreProyecto)` | Konfiguriert das aktive Projekt: legt seinen Namen fest, erstellt sein Verzeichnis `Memory`, lädt von dort die Eingabeaktionen und die Leistungskonfiguration und ordnet das Git-Fenster dem Projekt zu. |
| `AudioEngine * getAudioEngine() const` | Gibt die Audio-Engine der Szene zurück. |
| `void GUI()` | Zeichnet die GUI des Editors: Objektbaum, Inspektor, Szenenpanel, Vorschauen, Hilfsfenster, Statusleiste, Szenenpanel, Menüleiste, Terminal, Texteditor und Effektwerkstatt, mit Transparenz entsprechend der Sichtbarkeit des Editors. Tut ohne `GUIManager` nichts. |
| `void pintarVentanaCamaras()` | Zeichnet das Kamerafenster mit der Liste der Kameras der Szene, um die aktive zu wählen, ihre Vorschau zu aktivieren oder sie zu löschen, sowie einer Schaltfläche zum Erstellen einer Kamera in der aktiven Ansicht. |
| `void pintarVentanaAccionesJuego()` | Zeichnet das Bearbeitungsfenster der Eingabeaktionen des Spiels. |
| `void pintarVentanaRendimiento()` | Zeichnet das Fenster der Leistungsschalter, das in der Projektdatei speichert. |
| `void pintarVentanaGit()` | Zeichnet das Fenster der Versionsverwaltung, das gesperrt ist, solange die Simulation läuft. |
| `void solicitarMenuContextualViewport(float x,float y)` | Fordert das Öffnen des Kontextmenüs des Viewports an der gegebenen Position an; wird im Spielmodus ignoriert. |
| `void update(float deltaTime)` | Schreitet einen Frame fort: Musik, Verfolgung externer Änderungen, native Oberfläche und Partikel; verwaltet das Zurücksetzen sowie die Übergänge beim Eintritt in Play und beim Verlassen (wobei der Snapshot wiederhergestellt wird); und schreitet in Play ohne Pause und ohne aktives Gizmo die Physik fort, meldet Kontakte und Kollisionen, verarbeitet Aufgaben, aktualisiert die Objekte und wendet von Skripten angeforderte Erstellungen, Entfernungen und Szenenwechsel an. Vor dem Ausstoßen der Partikel berechnet sie die globalen Transforms in Vorordnung mit `SceneRegistry::actualizarTransformsGlobales`. |
| `void emitirParticulas(float deltaTime)` | Lässt jeden aktiven `EmisorParticulas` von seiner globalen Position und Rotation aus emittieren, wobei die Emission nach dem Abstand zur Kamera des letzten Bildes reduziert wird, falls konfiguriert. Tut bei nicht positivem `deltaTime` nichts. Durchläuft die `EmisorParticulas`-Ansicht der Registry. |
| `void registrarTeclaScript(int key,int action)` | Registriert ein Tastaturereignis in der Skripteingabe und in der Spieloberfläche. |
| `void registrarMouseScript(double x,double y)` | Registriert die Mausbewegung in der Skripteingabe. |
| `void registrarBotonMouseScript(int button,int action)` | Registriert ein Maustastenereignis in der Skripteingabe. |
| `void registrarGamepadScript(const unsigned char * botones,int numBotones,const float * ejes,int numEjes)` | Aktualisiert den Zustand der Tasten und Achsen des Gamepads in der Skripteingabe. |
| `void descartarDeltaMouseScript()` | Verwirft die akkumulierte Mausbewegung in der Skripteingabe. |
| `InputScripts & getInputScripts()` | Gibt die Skripteingabe der Szene zurück. |
| `const InputScripts & getInputScripts() const` | Gibt die Skripteingabe der Szene als konstante Referenz zurück. |
| `bool cargarAccionesJuego(const std::string & rutaArchivo,bool esBase=true)` | Lädt Eingabeaktionen aus der Datei, als Basis oder als Spielerprofil. Gibt `true` zurück, wenn dies erfolgreich war. |
| `bool guardarAccionesJuego() const` | Speichert das Profil der Eingabeaktionen. Gibt bei Erfolg `true` zurück. |
| `bool cursorBloqueadoPorScripts() const` | Gibt an, ob die Skripte den Cursor gesperrt haben. |
| `bool ratonSobreInterfazNativa() const` | Gibt an, ob sich die Maus über einem Widget der nativen Oberfläche befindet. |
| `bool resolverCentroWidgetCanvas(const std::string & nombreWidget,float & outX,float & outY)` | Sucht in den Bildschirm-Canvases ein sichtbares Widget nach Namen, beginnend mit dem letzten, und schreibt seinen Mittelpunkt in Fensterkoordinaten (unter Berücksichtigung des Telefonsimulators). Gibt `false` zurück, wenn es nicht gefunden wird. |
| `void actualizarCanvas3D(const EntradaUI & entrada,Vec2UI raton,float anchoVista,float altoVista,bool capturado)` | Aktualisiert die Interaktion der 3D-Canvas mit der UI-Eingabe, der Mausposition und der Ansichtsgröße unter Verwendung der aktiven Kamera. |
| `void gameScene()` | Zeichnet den Frame: sammelt die Lichter, erstellt den `FrameContext`, entscheidet über das Ziel (Panel, Vollbild oder Übergang zwischen beiden), aktualisiert den Audio-Listener, rendert die Szene, verarbeitet die Werkzeuge für Tilemap, Terrain und Canvas, die Auswahl, die GUI, das Ziehen von Dateien, die Spieloberflächen, den Ladebildschirm und das Gizmo. Vor dem Sammeln der Lichter berechnet sie die globalen Transforms in Vorordnung mit `SceneRegistry::actualizarTransformsGlobales`. |
| `void setGizmoOperation(OperacionGizmo operation)` | Setzt die Operation des Gizmos (verschieben, drehen oder skalieren). |
| `void setProveedorAtajos(std::function<const MapaAtajosEditor * ()> proveedor)` | Setzt die Funktion, die dem Gizmo die Tastenkürzelzuordnung des Editors bereitstellt. |
| `OperacionGizmo getGizmoOperation() const` | Gibt die Operation des Gizmos zurück oder `Trasladar`, wenn kein Gizmo vorhanden ist. |
| `bool isGizmoGlobal() const` | Gibt an, ob das Gizmo in globalen Koordinaten arbeitet. |
| `void setGizmoGlobal(bool global)` | Legt fest, ob das Gizmo in globalen oder lokalen Koordinaten arbeitet. |
| `bool isGizmoCapturingInput() const` | Gibt an, ob das Gizmo die Eingabe erfasst. |
| `bool gizmoInUse() const` | Gibt an, ob das Gizmo manipuliert wird. |
| `void alternarGuiaEje(int eje)` | Schaltet die Führung der gegebenen Achse auf dem ausgewählten Objekt um; ohne Auswahl entfernt sie sie. |
| `int getGuiaEje() const` | Gibt die Achse der aktiven Führung zurück oder -1, wenn keine vorhanden ist. |
| `bool hayGuiaEje() const` | Gibt an, ob eine Achsenführung aktiv ist. |
| `void clearGuiaEje()` | Entfernt die aktive Achsenführung. |
| `void mostrarMensaje(const std::string & mensaje)` | Zeigt eine Meldung in der Statusleiste des Editors an; bewirkt nichts ohne `GUIManager`. |
| `GameObject * pickObject(float mouseX,float mouseY)` | Gibt das Objekt unter der Mausposition mit der Kamera des Viewports zurück oder `nullptr`, wenn kein Gizmo oder kein Objekt vorhanden ist. |
| `CameraComponent * getActiveCamera()` | Gibt die aktive Kamera des Spiels zurück und legt sie bei Bedarf entsprechend der Projektdimension an. |
| `CameraComponent * getEditorCamera()` | Gibt die freie Kamera des Editors zurück. |
| `GameObject * getEditorCameraObject()` | Gibt das Objekt der freien Kamera des Editors zurück. |
| `CameraComponent * getViewportCamera()` | Gibt die Kamera des Viewports zurück: im Spielmodus oder im exportierten Spiel die des Spiels, andernfalls die des Editors. |
| `GameObject * getViewportCameraObject()` | Gibt das Objekt der Viewport-Kamera nach demselben Kriterium wie `getViewportCamera` zurück. |
| `CamaraEdicion obtenerEstadoCamaraEdicion() const` | Gibt den speicherbaren Zustand der Editor-Kamera zurück. |
| `void aplicarEstadoCamaraEdicion(const CamaraEdicion & estado)` | Wendet einen gespeicherten Zustand auf die Editorkamera an. |
| `void setDimension(DimensionProyecto dimension)` | Setzt die Dimension des Projekts (2D oder 3D) und passt die Kameras daran an. |
| `DimensionProyecto getDimensionProyecto() const` | Gibt die Dimension des Projekts zurück. |
| `void setActiveCamera(GameObject * object)` | Setzt das Objekt der aktiven Kamera des Spiels. |
| `int getActiveCameraId() const` | Gibt die ID der aktiven Kamera zurück oder -1, wenn keine vorhanden ist. |
| `void setActiveCameraById(int id)` | Setzt die aktive Kamera über die Objekt-ID. |
| `GameObject * agregarCamaraEnVistaActiva()` | Erzeugt eine Kamera an der Position der aktiven Ansicht und gibt sie zurück oder `nullptr`, wenn dies nicht möglich war. |
| `GameObject * crearObjetoSimple()` | Erstellt über einen rückgängig machbaren Befehl ein einfaches Objekt unter der Wurzel und wählt es aus. Gibt im Spielmodus oder wenn Controller oder Registry fehlen `nullptr` zurück. |
| `void toggleEditorInterfaces()` | Schaltet die Sichtbarkeit der GUI des Editors um. |
| `void setMenuActivo(bool activo)` | Blendet die GUI des Editors ein oder aus. |
| `void habilitarEditorInmediato()` | Zeigt die GUI des Editors ohne Übergang des Viewports an. |
| `bool isEditorActivo() const` | Gibt an, ob die GUI des Editors sichtbar ist. |
| `bool isEditorGUIVisible() const` | Gibt an, ob die GUI des Editors sichtbar ist. |
| `float alphaEditorGUI() const` | Gibt die Deckkraft der Editor-GUI zurück: 0 im Spielmodus oder ohne Editor, eine weiche Kurve während des Viewport-Übergangs und 1 oder 0 je nach ihrer Sichtbarkeit. |
| `bool isModoJuego() const` | Gibt an, ob sich die Szene im Spielmodus befindet. |
| `bool ratonSobreSceneView() const` | Gibt an, ob das Szenen-Panel aktiv ist und sich die Maus darüber befindet. |
| `ModoViewport getModoViewport() const` | Gibt den Interaktionsmodus des Viewports zurück oder `Seleccion`, wenn kein Controller vorhanden ist. |
| `void setModoViewport(ModoViewport modo)` | Setzt den Interaktionsmodus des Viewports. |
| `bool viewportPanBloqueado() const` | Gibt an, ob die Verschiebung des Viewports gesperrt ist: Das Gizmo oder ein Canvas verwenden die Maus, oder das Terrain-Werkzeug oder das Tilemap-Werkzeug ist auf einem Objekt mit `Tilemap` aktiv. |
| `float altoViewportActivo() const` | Gibt die Höhe des Szenenpanels zurück, falls es aktiv ist, oder die des letzten Framebuffers (standardmäßig 720). |
| `void solicitarSeleccionClic(float x,float y,bool conShift)` | Registriert einen Auswahlklick an der gegebenen Position, mit oder ohne Umschalt, um ihn im nächsten Frame zu verarbeiten. |
| `void clearSelection()` | Entfernt die Auswahl aus dem Objektbaum. |
| `std::vector<GameObject * > objetosVisiblesArbol() const` | Gibt die Objekte in der sichtbaren Reihenfolge des Editor-Baums (ohne die Wurzel) zurück oder alle Objekte der Szene, wenn der Baum keine liefert. |
| `SistemaParticulas & getSistemaParticulas()` | Gibt das Partikelsystem der Szene zurück. |
| `const SistemaParticulas & getSistemaParticulas() const` | Gibt das Partikelsystem der Szene als konstante Referenz zurück. |
| `EditorController * getEditorController()` | Gibt den Controller des Editors zurück. |
| `const EditorController * getEditorController() const` | Gibt den Controller des Editors als konstanten Zeiger zurück. |
| `float getSensibilidadCamara() const` | Gibt die Rotationsempfindlichkeit der Editor-Kamera zurück (0.15 ohne Kameramanager). |
| `void setSensibilidadCamara(float sensibilidad)` | Setzt die Rotationsempfindlichkeit der Editorkamera. |
| `float getSensibilidadMovimientoCamara() const` | Gibt die Bewegungsempfindlichkeit der Editor-Kamera zurück (1 ohne Kameramanager). |
| `void setSensibilidadMovimientoCamara(float sensibilidad)` | Setzt die Bewegungsempfindlichkeit der Editorkamera. |
| `const Apariencia & getApariencia() const` | Gibt das Erscheinungsprofil der Szene zurück. |
| `void setApariencia(const Apariencia & valor)` | Ersetzt das Erscheinungsbildprofil der Szene. |
| `PropiedadesEscena * propiedadesEscena() const` | Gibt die Komponente `PropiedadesEscena` der Wurzel zurück oder `nullptr`, wenn sie nicht existiert. |
| `void colorFondo(float out[3]) const` | Schreibt die Hintergrundfarbe des Frames: den eigenen 2D-Hintergrund der Szene in 2D-Projekten, falls aktiviert, oder den effektiven Hintergrund des Erscheinungsprofils. |
| `void aplicarPropiedadesEscena()` | Wendet das Umgebungslicht der Szeneneigenschaften auf das Lichtsystem und ihre Schwerkraft auf die Physik an, wenn sie sich geändert hat. |
| `bool getVentanaCamarasAbierta() const` | Gibt an, ob das Kamerafenster geöffnet ist. |
| `void setVentanaCamarasAbierta(bool abierta)` | Öffnet oder schließt das Kamerafenster. |
| `bool getVentanaAccionesAbierta() const` | Gibt an, ob das Fenster für Spielaktionen geöffnet ist. |
| `void setVentanaAccionesAbierta(bool abierta)` | Öffnet oder schließt das Fenster der Spielaktionen. |
| `void setVentanaRendimientoAbierta(bool abierta)` | Öffnet oder schließt das Leistungsfenster. |
| `void setVentanaGitAbierta(bool abierta)` | Öffnet oder schließt das Fenster der Versionsverwaltung. |
| `void fijarGuardarProyecto(std::function<void ()> guardar)` | Legt die Speicherfunktion für Szene und Projekt fest, die das Git-Fenster aufruft, bevor eine Version registriert wird. |
| `bool cargarRendimiento(const std::string & rutaArchivo)` | Lädt die Leistungskonfiguration aus der Datei in `ConfigRendimiento::actual()` (Standardwerte, falls sie nicht existiert) und meldet Fehler über `stderr`. Gibt `true` bei Erfolg zurück. |
| `bool guardarRendimiento() const` | Speichert die aktuelle Leistungskonfiguration in der Projektdatei. Gibt `false` zurück, wenn kein Projekt konfiguriert ist oder das Schreiben fehlschlägt. |
| `void setMargenesSegurosUI(float izquierda,float derecha,float arriba,float abajo)` | Setzt die sicheren Bildschirmränder der Spieloberfläche. |
| `bool compilacionEnCurso() const` | Gibt an, ob Skripte kompiliert oder geladen werden. |
| `const std::string & cargaActual() const` | Gibt den Namen des Skripts zurück, das gerade geladen wird. |
| `std::size_t cargaHecha() const` | Gibt die Anzahl der im aktuellen Ladevorgang bereits geladenen Skripte zurück. |
| `std::size_t cargaTotal() const` | Gibt die Gesamtzahl der Skripte des aktuellen Ladevorgangs zurück. |
| `const std::vector<ScriptRuntime::ResultadoCarga> & resultadosCarga() const` | Gibt die Ladeergebnisse jedes Skripts zurück. |
| `void descargarScripts()` | Entlädt alle Skripte der Szene. |

#### `struct GameScene::ObjetoRetenido`

Über Frames hinweg markiertes Objekt, das in die nächste Szene mitgenommen oder szenenübergreifend behalten wird: seine Adresse und sein `ObjetoHandle`. Es bleibt nur gültig, solange die Registry dieses Handle zur selben Adresse auflöst.

#### `struct GameScene::PersistenteUnico`

Eintrag eines eindeutigen, szenenübergreifend persistenten Objekts: Schlüssel, Objekt, ID der Ursprungsszene, ursprüngliche ID und ursprünglicher Name und ob die Kopien mit demselben Namen in der Zielszene gelöscht werden sollen. Das Objekt wird mit seinem `ObjetoHandle` gespeichert und zählt, solange die Registry dieses Handle zur selben Adresse auflöst.

### [`Scenes/GameSceneEscenasJuego.cpp`](../../FunshiEngineGL/src/Scenes/GameSceneEscenasJuego.cpp)

#### `struct GameScene::aplicarCambioEscenaPendiente::SubarbolTransferido`

Aus der ausgehenden Szene entnommener Objektteilbaum mit dem Besitz seiner Objekte, um ihn in der Zielszene wiederherzustellen.

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `bool archivosEscenaExisten(const CatalogoEscenasJuego::Escena & escena)` | Gibt an, ob die Indexdatei der Szene existiert. |
| `bool esDescendienteDeAlguno(const GameObject * candidato,const std::unordered_set<const GameObject * > & conjunto)` | Gibt an, ob ein Vorfahre des Objekts zur Menge gehört. |
| `bool esElMismo(GameObject * objeto,ObjetoHandle handle,const GameObject * vivo)` | Gibt an, ob die gespeicherte Instanz (Adresse und Handle) das lebende Objekt `vivo` ist: gleiche Adresse und gleiches Handle. |
| `void quitarRigidBodiesDeSubarbol(GameObject * raiz,PhysicsEngine * fisica)` | Entfernt die Rigid Bodies des Objekts und aller seiner Nachkommen aus der Physik. |
| `void refrescarRigidBodiesDeSubarbol(GameObject * raiz,EditorController * editor)` | Registriert die Rigid Bodies des Objekts und aller seiner Nachkommen erneut in der Physik. |
| `bool subarbolContiene(const GameObject * raiz,const GameObject * buscado)` | Gibt an, ob `buscado` die Wurzel des Teilbaums oder einer ihrer Nachfahren ist. |

### [`Scenes/GameSceneSimulacion.cpp`](../../FunshiEngineGL/src/Scenes/GameSceneSimulacion.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `std::unordered_set<std::string> recolectarRutasTexturaEscena(ListaDE<GameObject * > * objs)` | Gibt die absoluten Pfade aller von der Szene verwendeten Texturen zurück: Material-Maps, Sprites, Tilesets, Partikel, Terrain-Ebenen und Skybox-Flächen. |

### [`Scenes/VigilanteEscenaExterna.h`](../../FunshiEngineGL/src/Scenes/VigilanteEscenaExterna.h)

#### `class VigilanteEscenaExterna`

Überwacht die Szenendateien auf der Festplatte (Index, Manifest und `.db`-Binärdateien), um von anderen Prozessen vorgenommene Änderungen mit Debounce zu erkennen, und pflegt das Flag `Memory/.editor_dirty` mit der PID des Editors, wenn ungespeicherte lokale Änderungen vorliegen.

| Funktion | Beschreibung |
|---|---|
| `VigilanteEscenaExterna()` | Standardkonstruktor: ohne konfigurierte Pfade. |
| `~VigilanteEscenaExterna()` | Destruktor: entfernt das Flag für ungespeicherte Änderungen. |
| `VigilanteEscenaExterna(const VigilanteEscenaExterna &) = delete` | Gelöschter Kopierkonstruktor: `VigilanteEscenaExterna` kann nicht kopiert werden. |
| `VigilanteEscenaExterna & operator =(const VigilanteEscenaExterna &) = delete` | Gelöschter Kopierzuweisungsoperator: `VigilanteEscenaExterna` kann nicht kopiert werden. |
| `void configurar(const std::string & directorioMemory,const std::string & pathTxt,const std::string & semiPath,float debounceSegundos=0.18f)` | Konfiguriert das Verzeichnis `Memory` und die zu überwachenden Szenenpfade, entfernt das vorherige Flag, erstellt einen `FileSystemWatcher` für `Memory/Binarios`, falls es existiert, und registriert den aktuellen Stempel als synchronisiert. |
| `void marcarSincronizadoConDisco()` | Verbraucht die ausstehenden Änderungen des Watchers und registriert den aktuellen Stempel der Festplatte als eigenen. |
| `void fijarCambiosSinGuardar(bool sucia)` | Ändert den Zustand ungespeicherter Änderungen; bleibt sie geändert, wird `.editor_dirty` mit `pid=<pid>` erstellt, andernfalls entfernt. |
| `bool tieneCambiosSinGuardar() const` | Gibt an, ob lokale ungespeicherte Änderungen vorhanden sind. |
| `void limpiarBanderaDirty()` | Markiert die Szene als unverändert und entfernt die Datei `.editor_dirty`. |
| `bool actualizarYDetectarCambioExterno(float dt)` | Lässt die Uhren voranschreiten und vergleicht bei einer Meldung des Überwachers oder nach Ablauf des Abfrageintervalls (2.5 s mit nativer Überwachung, 0.35 s ohne) den Stempel der Festplatte. Gibt genau einmal `true` zurück, wenn die Festplatte vom synchronisierten Stempel abweicht und sich während des Debounce-Fensters nicht geändert hat. |
| `static bool hayCambiosSinGuardarEnDisco(const std::string & directorioMemory,int * outPid=nullptr)` | Gibt an, ob `.editor_dirty` im Verzeichnis `Memory` existiert und zu einem lebenden Prozess gehört, und liefert dessen PID in `outPid`; existiert der Prozess nicht, wird die Datei gelöscht und `false` zurückgegeben. |
| `static std::string rutaBanderaDirty(const std::string & directorioMemory)` | Gibt den Pfad von `.editor_dirty` im Verzeichnis `Memory` zurück oder eine leere Zeichenkette, wenn das Verzeichnis leer ist. |
| `static SelloEscena calcularSelloDisco(const std::string & pathTxt,const std::string & semiPath)` | Berechnet den Stempel der Szene aus dem Index, ihrem Manifest `SceneAssets.json` und den `.db`-Dateien des Binärverzeichnisses. |

#### `struct VigilanteEscenaExterna::SelloEscena`

Stempel des Festplattenzustands einer Szene: maximales Änderungsdatum in Nanosekunden, Anzahl der Dateien und Gesamtbytes.

| Funktion | Beschreibung |
|---|---|
| `bool operator ==(const SelloEscena & otro) const` | Vergleicht die drei Felder des Stempels. |
| `bool operator !=(const SelloEscena & otro) const` | Gibt die Negation der Gleichheit zurück. |

### [`Scenes/VigilanteEscenaExterna.cpp`](../../FunshiEngineGL/src/Scenes/VigilanteEscenaExterna.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `int pidActual()` | Gibt die Kennung des aktuellen Prozesses zurück. |
| `bool procesoEstaVivo(int pid)` | Gibt an, ob ein lebender Prozess mit dieser Kennung existiert. |
| `void acumularArchivo(const fs::path & ruta,VigilanteEscenaExterna::SelloEscena & sello)` | Ist der Pfad eine reguläre Datei, aktualisiert sie den Stempel mit deren maximalem Änderungsdatum in Nanosekunden, addiert ihre Größe und erhöht die Anzahl der Dateien. |
| `std::string rutaManifiestoDesdeTxt(const std::string & pathTxt)` | Gibt den Pfad des Manifests `SceneAssets.json` zurück, das einem auf `BBDDObjetos.txt` endenden Index entspricht, oder eine leere Zeichenkette, wenn er dieses Suffix nicht hat. |

## Scenes/Editor

Logik des Szeneneditors: der Controller, der Auswahl, Erstellung und Löschung von Objekten, Komponenten, Physik und Rückgängig/Wiederherstellen zentralisiert; das Transformations-Gizmo mit Picking; die Bearbeitungswerkzeuge im Viewport (2D- und 3D-Canvas, Tilemap, Terrain); das Ziehen von Dateien in die Szene; die Mehrfachbearbeitung; die Verfolgung ungespeicherter Änderungen und mehrere Hilfsfenster des Editors (Git, Spielaktionen, Leistung).

### [`Scenes/Editor/ArrastreArchivos.h`](../../FunshiEngineGL/src/Scenes/Editor/ArrastreArchivos.h)

#### `struct ArrastreArchivos::Destino`

Ziel einer in der Szene abgelegten Datei: Elternobjekt (null für die Wurzel) und, falls bekannt, die Position in der Welt, an der sie abgelegt wurde.

#### `struct ArrastreArchivos::Resultado`

Ergebnis der Verwendung einer gezogenen Datei: ob sie erfolgreich war, das erzeugte oder geänderte Objekt und der Grund bei einem Fehlschlag.

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `bool aceptaEnEscena(TipoArchivo tipo)` | Gibt an, ob der Dateityp in der Szene abgelegt werden kann: jeder außer `Desconocido` und `Proyecto`. |
| `bool aceptaEnObjeto(TipoArchivo tipo)` | Gibt an, ob der Dateityp auf einem Objekt abgelegt werden kann; verwendet dasselbe Kriterium wie `aceptaEnEscena`. |
| `Resultado crearDesdeArchivo(EditorController & editor,const std::string & ruta,const Destino & destino)` | Erstellt in der Szene ein Objekt aus der abgelegten Datei: instanziiert Prefabs und prüft bei allen anderen den Inhalt, erstellt ein Objekt mit dem Dateinamen und der entsprechenden Komponente, platziert es am Ziel und fügt es über `CrearObjetoComando` ein, falls ein Befehlsmanager vorhanden ist. Gibt das `Resultado` mit dem erstellten Objekt oder dem Grund des Fehlschlags zurück. |
| `Resultado aplicarAObjeto(EditorController & editor,GameObject & objeto,const std::string & ruta)` | Wendet die abgelegte Datei auf ein vorhandenes Objekt an: instanziiert die Prefabs als Kinder oder konfiguriert die entsprechende Komponente und fügt sie, falls sie neu ist, mit `AgregarComponenteComando` hinzu, wenn eine Befehlsverwaltung vorhanden ist. Gibt das `Resultado` mit dem Objekt oder dem Grund des Fehlschlags zurück. |

### [`Scenes/Editor/ArrastreArchivos.cpp`](../../FunshiEngineGL/src/Scenes/Editor/ArrastreArchivos.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `Resultado fallo(const std::string & mensaje)` | Gibt ein fehlgeschlagenes `Resultado` mit der angegebenen Meldung zurück. |
| `bool contenidoValido(TipoArchivo tipo,const std::string & ruta,std::string & motivo)` | Prüft vor dem Erstellen, ob die Datei verwendet werden kann: 3D-Modelle müssen ein Format haben, das Assimp importiert, und Bilder müssen lesbar sein. Gibt andernfalls `false` mit dem Grund in `motivo` zurück. |
| `template<typename T> T * componenteDe(GameObject & objeto,std::unique_ptr<Component> & nuevo)` | Gibt die Komponente vom Typ `T` des Objekts zurück, falls sie bereits existiert; andernfalls wird eine neue erstellt, in `nuevo` abgelegt, ohne sie dem Objekt hinzuzufügen, und ihr Zeiger zurückgegeben. |
| `bool configurar(EditorController & editor,GameObject & objeto,TipoArchivo tipo,const std::string & ruta,std::unique_ptr<Component> & nuevo)` | Konfiguriert im Objekt die dem Dateityp entsprechende Komponente, die auf `ruta` verweist (Modell, Sprite, Audio, Tilemap mit einer Anfangsebene, Partikelemitter, Animator, Animationsgraph auf dem vorhandenen Animator, HTML-Oberfläche oder ein neues Skript). Muss die Komponente erstellt werden, wird sie in `nuevo` abgelegt; gibt `false` zurück, wenn der Typ nicht unterstützt wird. |
| `void colocar(GameObject * objeto,const Destino & destino)` | Verschiebt das Objekt an die Position des Ziels, wenn das Ziel eine Position hat und das Objekt ein `Transform` besitzt. |
| `Resultado instanciarPrefab(EditorController & editor,const std::string & ruta,GameObject * padre,const Destino & destino)` | Instanziiert das Prefab aus `ruta` aus der Prefab-Bibliothek des Editors unter `padre` und platziert es am Ziel. Gibt das `Resultado` mit dem instanziierten Objekt zurück oder einen Fehlschlag, wenn das Prefab nicht gelesen oder instanziiert werden kann. |

### [`Scenes/Editor/DropEscena.h`](../../FunshiEngineGL/src/Scenes/Editor/DropEscena.h)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `void procesar(EditorController & editor,CameraComponent * camara,ListaDE<GameObject * > * objetos,GizmoController * picking,bool modo2D,bool enPanelSceneView=false,bool sobreSceneView=false,float vpX=0.f,float vpY=0.f,float vpW=0.f,float vpH=0.f)` | Verarbeitet das Ziehen einer Datei über die Szenenansicht: zeichnet neben dem Cursor einen Hinweis auf die Aktion und fügt beim Ablegen das Skript dem Objekt unter der Maus hinzu oder erstellt ein Objekt am angegebenen Weltpunkt und wählt es aus. Ignoriert das Ziehen, wenn es sich über einem anderen Editorfenster befindet; meldet Fehler über `stderr`. |

### [`Scenes/Editor/DropEscena.cpp`](../../FunshiEngineGL/src/Scenes/Editor/DropEscena.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `bool puntoBajoMouse(CameraComponent * camara,bool modo2D,glm::vec3 & punto,bool enPanel,float vpX,float vpY,float vpW,float vpH)` | Berechnet in `punto` die Weltposition unter der Maus, indem der Kamerastrahl in 2D mit der Ebene Z = 0 oder in 3D mit Y = 0 geschnitten wird; schneidet er sie nicht, wird ein Punkt in festem Abstand auf dem Strahl verwendet. Gibt `false` zurück, wenn keine Kamera vorhanden ist, der Bereich null ist oder der Strahl nicht erstellt werden kann. |
| `bool esScript(TipoArchivo tipo)` | Gibt an, ob der Dateityp ein Skript ist (C++, Java, Rust oder Kotlin). |

### [`Scenes/Editor/EdicionCanvasComun.h`](../../FunshiEngineGL/src/Scenes/Editor/EdicionCanvasComun.h)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `inline GeometriaUI geometriaDe(const funshi::escena::RectTransformUI & d)` | Wandelt die serialisierten Daten eines `RectTransformUI` (Anker, Pivot, Position und Größe) in eine `GeometriaUI` um. |
| `inline void escribir(const GeometriaUI & g,funshi::escena::RectTransformUI & d)` | Kopiert Pivot, Position und Größe einer `GeometriaUI` in die Daten eines `RectTransformUI`, ohne die Anker zu ändern. |
| `inline bool iguales(const funshi::escena::RectTransformUI & a,const funshi::escena::RectTransformUI & b)` | Gibt an, ob zwei `RectTransformUI` exakt dieselben Anker, denselben Pivot, dieselbe Position und dieselbe Größe haben. |
| `inline GameObject * hijoHacia(GameObject * ancestro,GameObject * objeto)` | Gibt das direkte Kind von `ancestro` auf dem Weg zu `objeto` zurück oder `nullptr`, wenn `ancestro` `objeto` nicht enthält (durchläuft höchstens 256 Ebenen). |
| `inline GameObject * elegirDelMismoNivel(GameObject * canvas,GameObject * seleccionado,GameObject * arriba)` | Gibt das Element zurück, das ein Klick auf `arriba` (das oberste Element unter der Maus) auswählen soll: das Kind des gemeinsamen Vorfahren mit der Auswahl, das zu `arriba` führt, sodass ein Klick auf die Beschriftung einer Schaltfläche die Schaltfläche auswählt. |

### [`Scenes/Editor/EdicionMultiple.h`](../../FunshiEngineGL/src/Scenes/Editor/EdicionMultiple.h)

#### `class EdicionMultiple::Replicador`

Repliziert die an einer Komponente des Hauptobjekts vorgenommenen Änderungen auf die übrigen ausgewählten Objekte: erstellt vor dem Zeichnen des Panels eine Momentaufnahme seiner Variablen, vergleicht danach und schreibt die Unterschiede, wobei die Schreibvorgänge gesammelt werden, um einen einzigen Rückgängig-Befehl zu erzeugen.

| Funktion | Beschreibung |
|---|---|
| `void antes(Component & primario,const std::string & clave)` | Speichert den Schlüssel und eine Momentaufnahme der Variablen der Hauptkomponente vor dem Zeichnen ihres Panels. |
| `std::size_t despues(Component & primario,const std::vector<GameObject * > & otros,const AlEscribir & alEscribir)` | Vergleicht die aktuellen Variablen der Hauptkomponente mit dem Schnappschuss, schreibt jede geänderte Variable in dieselbe Komponente der anderen Objekte, wobei Ausgangs- und Endwert registriert werden, und aktualisiert den Schnappschuss. Gibt zurück, wie viele Variablen sich geändert haben. |
| `bool hayPendiente() const` | Gibt an, ob replizierte Schreibvorgänge ausstehen, die in einem Befehl abgeschlossen werden müssen. |
| `std::unique_ptr<IComando> cerrar(Localizar localizar,AlEscribir alEscribir)` | Erstellt einen bereits angewendeten Befehl mit den ausstehenden Schreibvorgängen, der die Objekte beim Rückgängigmachen oder Wiederholen über ihre Kennung findet, und leert die Liste. Gibt `nullptr` zurück, wenn keine Schreibvorgänge vorhanden sind. |
| `void descartar()` | Verwirft die ausstehenden Schreibvorgänge, ohne einen Befehl zu erstellen. |
| `const std::vector<Escritura> & escrituras() const` | Gibt die Liste der ausstehenden Schreibvorgänge zurück. |

#### `struct EdicionMultiple::Replicador::Escritura`

Replizierter Schreibvorgang auf einem Objekt: Kennung des Objekts, Schlüssel der Komponente, Name der Variable und ihr ursprünglicher und endgültiger Wert als Text.

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `std::string clave(Component & componente)` | Gibt den Schlüssel zurück, der dieselbe Komponente in verschiedenen Objekten identifiziert: den Typnamen und bei einem `Script` zusätzlich den Pfad seiner Datei. |
| `std::string tipoDeClave(const std::string & clave)` | Gibt den in einem Schlüssel enthaltenen Katalogtyp zurück, das heißt den Text vor dem ersten `:` (`"Script:ruta"` ergibt `"Script"`). |
| `Component * buscar(GameObject & objeto,const std::string & clave)` | Gibt die erste Komponente des Objekts mit dem angegebenen Schlüssel zurück oder `nullptr`, wenn es keine hat. |
| `std::vector<std::string> clavesComunes(const std::vector<GameObject * > & objetos)` | Gibt die Komponentenschlüssel zurück, die in allen Objekten vorhanden sind, in der Reihenfolge ihres Auftretens im ersten Objekt und ohne Wiederholungen. |
| `bool tieneVariables(const std::string & clave)` | Gibt an, ob der Eigenschaftskatalog Variablen für den Typ des Schlüssels kennt, das heißt, ob seine Änderungen repliziert werden können. |
| `Valores leer(Component & componente,const std::string & clave)` | Gibt die Paare (Name, Wert als Text) der Katalogvariablen für die Komponente zurück oder eine leere Liste, wenn der Typ keine Variablen hat. |

### [`Scenes/Editor/EdicionMultiple.cpp`](../../FunshiEngineGL/src/Scenes/Editor/EdicionMultiple.cpp)

#### `class EdicionMultiple::(anonym)::ComandoReplica`

Rückgängig-Befehl, der einen Satz replizierter Schreibvorgänge auf mehreren Objekten anwendet: Beim Ausführen schreibt er die Endwerte, beim Rückgängigmachen stellt er die Originalwerte in umgekehrter Reihenfolge wieder her und findet die Objekte anhand ihrer Kennung.

| Funktion | Beschreibung |
|---|---|
| `ComandoReplica(std::vector<Replicador::Escritura> escrituras,Replicador::Localizar localizar,Replicador::AlEscribir alEscribir)` | Konstruktor: speichert die Schreibvorgänge, die Funktion, die Objekte anhand ihrer Kennung findet, und den Callback, der nach jedem Schreibvorgang aufgerufen wird. |
| `void ejecutar() override` | Schreibt in jedes Objekt den Endwert jedes replizierten Schreibvorgangs. |
| `void deshacer() override` | Stellt in umgekehrter Reihenfolge den ursprünglichen Wert jedes replizierten Schreibvorgangs wieder her. |
| `std::string descripcion() const override` | Gibt die Beschreibung des Befehls für den Verlauf zurück: „Editar varios objetos“. |
| `void aplicar(const Replicador::Escritura & e,const std::string & valor)` | Findet das Objekt des Schreibvorgangs, schreibt den angegebenen Wert hinein und ruft bei erfolgreichem Schreiben den nachfolgenden Callback auf. |

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `template<typename F> void recorrer(GameObject & objeto,F && f)` | Durchläuft die Komponenten des Objekts, ruft `f` mit jeder auf und hält an, wenn `f` `true` zurückgibt. |
| `bool escribirEn(GameObject & objeto,const std::string & k,const std::string & variable,const std::string & valor)` | Schreibt `valor` mithilfe des Eigenschaftskatalogs in die Variable `variable` der Komponente mit Schlüssel `k` des Objekts. Gibt `false` zurück, wenn Komponente oder Eigenschaft nicht existieren oder das Schreiben fehlschlägt. |

### [`Scenes/Editor/EditorController.h`](../../FunshiEngineGL/src/Scenes/Editor/EditorController.h)

#### `struct PrefabLibraryDeleter`

Im `.cpp` definierter Deleter für `std::unique_ptr<PrefabLibrary>`, der es erlaubt, den Zeiger zu verwenden, ohne die vollständige Definition im Header einzubinden.

| Funktion | Beschreibung |
|---|---|
| `void operator ()(PrefabLibrary * ptr)` | Zerstört die angegebene `PrefabLibrary`. |

#### `struct GizmoTarget`

Ziel des Gizmos: der zu bearbeitende lokale `Transform`, der globale Transform des Elternkontexts, mit dem er zusammengesetzt wird, und das besitzende Objekt, dessen `RigidBody` am Ende synchronisiert wird. Ermöglicht es, mit demselben Gizmo den Transform eines Objekts oder den lokalen Versatz einer Komponente wie eines Colliders zu bearbeiten.

#### `class EditorController`

Controller der Editoroperationen auf der Szene, der weder das Register noch die Physikwelt besitzt, sondern sie injiziert erhält. Ist die einzige Quelle für Einfach- und Mehrfachauswahl, das Ziel des Gizmos und die Achsenführung; erzeugt, löscht, verschiebt und dupliziert Objekte, fügt Komponenten hinzu und entfernt sie bei synchron gehaltener Physik, veröffentlicht Szenenereignisse und enthält die Befehlsverwaltung, die Tilemap- und Terrainwerkzeuge und die Prefab-Bibliothek.

| Funktion | Beschreibung |
|---|---|
| `bool proyectoEs2D() const` | Gibt gemäß dem injizierten Dimensionsanbieter an, ob das aktuelle Projekt 2D ist. |
| `void notificarCambioSeleccion(GameObject * anteriorPrimario)` | Hat sich das Hauptobjekt geändert, werden das Gizmo-Ziel und die Achsenführung zurückgesetzt; anschließend wird das Ereignis `ObjectSelected` mit dem aktuellen Hauptobjekt veröffentlicht. |
| `void depurarSeleccionSubarbol(GameObject * raizSubarbol)` | Entfernt die angegebene Wurzel und alle ihre Nachkommen aus der Auswahl und wählt, wenn das Hauptobjekt darunter war, das letzte verbleibende als Hauptobjekt und benachrichtigt über die Änderung. |
| `EditorController(SceneRegistry * scene,PhysicsEngine * physics=nullptr,EventBus * events=nullptr,AssetManager * assetsManager=nullptr)` | Konstruktor: speichert das injizierte Szenenregister, die Physik-Engine, den Ereignisbus und die Asset-Verwaltung und erzeugt die Prefab-Bibliothek. |
| `void setScene(SceneRegistry * scene)` | Ändert die Szenen-Registry und leert die Auswahl und das Ziel des Gizmos. |
| `SceneRegistry * getScene() const` | Gibt das zugehörige Szenenregister zurück. |
| `void setDimensionProvider(std::function<DimensionProyecto ()> provider)` | Injiziert den Provider der Projektdimension; ohne ihn nimmt der Controller 3D an und schränkt keine Achsen ein. |
| `void setEventBus(EventBus * events)` | Weist den Ereignisbus zu, auf dem die Änderungen der Szene veröffentlicht werden. |
| `void setAssetManager(AssetManager * assetsManager)` | Weist den Mesh-Asset-Manager zu, der an die erstellten Modelle weitergegeben wird. |
| `AssetManager * getAssetManager() const` | Gibt den Mesh-Asset-Manager zurück, den die Panels abfragen, die Modelldaten benötigen. |
| `PrefabLibrary * getPrefabLibrary()` | Gibt die Prefab-Bibliothek des Editors zurück. |
| `const PrefabLibrary * getPrefabLibrary() const` | Gibt die Prefab-Bibliothek des Editors schreibgeschützt zurück. |
| `GameObject * createGameObject(std::unique_ptr<GameObject> object,GameObject * parent=nullptr)` | Injiziert den Asset-Manager in das `Model` des Objekts, falls es eines hat, fügt das Objekt unter `parent` in die Szene ein und veröffentlicht `ObjectCreated`. Gibt das eingefügte Objekt (nicht besitzender Zeiger) zurück oder `nullptr`, wenn keine Szene vorhanden ist. |
| `bool deleteGameObject(GameObject * object)` | Löscht ein Objekt zusammen mit seinem vollständigen Teilbaum aus der Szene (ist es die Wurzel, wird die Szene geleert) mithilfe von `extraerSubarbol` und zerstört die Knoten von den Kindern zum Elternknoten hin. Gibt `false` zurück, wenn das Objekt nicht in der Szene ist. |
| `bool deleteObjectByID(int id)` | Sucht ein Objekt anhand seiner Kennung unter den Objekten der Szene und der Wurzel und löscht es mit `deleteGameObject`. Gibt `false` zurück, wenn es nicht gefunden wird oder nicht gelöscht werden kann. |
| `bool reparentGameObject(GameObject * object,GameObject * parent)` | Ändert das Elternobjekt des Objekts in der Szene und baut, falls es sich geändert hat, seinen physischen Körper neu auf, damit er die Pose beibehält, und veröffentlicht `ObjectReparented`. Gibt `true` zurück, wenn sich das Elternobjekt geändert hat. |
| `GameObject * duplicarObjeto(GameObject * original,GameObject * parent)` | Kopiert das Objekt und seinen Teilbaum tief mit eindeutigen Namen als Kind von `parent` (oder der Wurzel), fügt jede Kopie ein und baut die Physikkörper derjenigen mit `RigidBody` neu auf. Gibt die Kopie der Wurzel zurück oder `nullptr`, wenn das Original ungültig ist oder die Wurzel der Szene ist. |
| `std::vector<std::unique_ptr<GameObject>> extraerSubarbol(GameObject * object)` | Löst den Teilbaum des Objekts heraus, ohne ihn zu zerstören, damit er beim Rückgängigmachen wiederhergestellt werden kann: entfernt seine Körper aus der Physikwelt, bereinigt die Auswahl und das Ziel des Gizmos, nimmt ihn aus der Registry und veröffentlicht für jedes Objekt `ObjectDeleted`. Gibt die herausgelösten Knoten zurück oder eine leere Liste, wenn das Objekt ungültig oder die Wurzel ist. |
| `GameObject * restaurarSubarbol(std::vector<std::unique_ptr<GameObject>> nodos,GameObject * parent)` | Stellt einen extrahierten Teilbaum unter `parent` wieder her (die Wurzel, wenn null oder nicht in der Szene), registriert seine physischen Körper erneut und veröffentlicht `ObjectCreated`. Gibt die wiederhergestellte Wurzel zurück oder `nullptr` bei einem Fehler. |
| `void clearScene()` | Entfernt die Körper aller Objekte aus der Physikwelt, leert die Szene, die Auswahl und das Ziel des Gizmos und veröffentlicht `SceneCleared` und eine leere Auswahl. |
| `bool addComponent(GameObject * object,std::unique_ptr<Component> component)` | Fügt die Komponente dem Objekt hinzu, wenn der Komponentenkatalog es erlaubt: injiziert die Asset-Verwaltung in die Modelle, beschränkt in 2D-Projekten die `RigidBody` auf die Ebene und registriert sie in der Physik, markiert das Objekt als geändert und veröffentlicht `ComponentStructureChanged`. Gibt `false` zurück, wenn sie nicht hinzugefügt werden konnte. |
| `bool removeComponent(GameObject * object,Component * component)` | Entfernt und zerstört die Komponente des Objekts mithilfe von `extraerComponente`. Gibt `true` zurück, wenn sie am Objekt vorhanden war. |
| `std::unique_ptr<Component> extraerComponente(GameObject * object,Component * component)` | Löst die Komponente aus dem Objekt heraus, ohne sie zu zerstören, zum Rückgängigmachen: leert zuvor das Ziel des Gizmos, wenn es auf sie zeigt, entkoppelt den Collider vom `RigidBody` des Objekts und entfernt die betroffenen Körper aus der Physikwelt; veröffentlicht `ComponentStructureChanged`. Gibt die herausgelöste Komponente zurück oder `nullptr`, wenn sie nicht vorhanden war. |
| `bool aplicarBytesComponente(GameObject * object,Component * target,const std::vector<char> & bytes)` | Wendet eine binäre Momentaufnahme der Komponenten-Zwischenablage auf eine vorhandene Komponente des Objekts an, wobei zuvor dessen `RigidBody` aus der Physikwelt entfernt und anschließend je nach Typ Physik, Collider, Transform oder Tilemap synchronisiert werden. Gibt `true` zurück, wenn die Anwendung erfolgreich war. |
| `void registerSceneRigidBodies()` | Durchläuft alle Objekte der Szene einschließlich der Wurzel und baut den Körper derjenigen mit `RigidBody` neu auf und registriert ihn in der Physikwelt; wird nach dem Laden einer Szene verwendet. |
| `void refreshRigidBody(GameObject * object)` | Baut den Physikkörper des Objekts neu auf: invalidiert die zwischengespeicherte Kollisionsform, wendet gegebenenfalls die 2D-Einschränkungen an, entfernt den alten Körper aus der Welt, erstellt einen neuen und fügt ihn wieder hinzu. Bewirkt nichts, wenn das Objekt keinen `RigidBody` hat. |
| `void sincronizarTerrenos(ListaDE<GameObject * > * objetos)` | Bringt die Kollision der Terrains der Liste auf den neuesten Stand: Hat sich eine Region geändert, wird der Körper erneut in der Welt registriert, hat er sich vollständig geändert, wird er neu aufgebaut. Wird einmal pro Frame aufgerufen. Mit der linearen Ansicht ihrer Szene durchläuft sie die `TerrenoCollider`-Ansicht der Registry. |
| `void sincronizarTilemaps(ListaDE<GameObject * > * objetos)` | Baut den physischen Körper der Objekte der Liste neu auf, deren `TilemapCollider` Änderungen an Zellen, Ebenen oder Kollisionsformen meldet. Gibt es im Prozess keinen lebenden `TilemapCollider`, kehrt sie zurück, ohne die Liste zu durchlaufen. Mit der linearen Ansicht ihrer Szene durchläuft sie die `TilemapCollider`-Ansicht der Registry. |
| `GameObject * getSelectedObject() const` | Gibt das Hauptobjekt der Auswahl zurück oder `nullptr`, wenn keine Auswahl besteht. |
| `const std::vector<GameObject * > & getSeleccion() const` | Gibt die Mehrfachauswahl in Reihenfolge zurück; sie enthält das Hauptobjekt, sofern vorhanden. |
| `std::size_t cantidadSeleccion() const` | Gibt die Anzahl der ausgewählten Objekte zurück. |
| `bool estaSeleccionado(const GameObject * object) const` | Gibt an, ob das Objekt Teil der Auswahl ist. |
| `void selectObject(GameObject * object)` | Wählt ausschließlich das angegebene Objekt aus (oder leert die Auswahl mit `nullptr`) und meldet die Änderung; ignoriert Objekte, die nicht zur Szene gehören. |
| `void agregarASeleccion(GameObject * object)` | Fügt das Objekt der Mehrfachauswahl hinzu und macht es zum Hauptobjekt, wobei die Wurzel entfernt wird, falls sie enthalten war; ist das Objekt die Wurzel, wählt sie diese allein aus. Ignoriert Objekte, die nicht in der Szene sind. |
| `void quitarDeSeleccion(GameObject * object)` | Entfernt das Objekt aus der Auswahl und wählt, wenn es das Hauptobjekt war, das letzte verbleibende als Hauptobjekt; meldet die Änderung nur, wenn das Objekt ausgewählt war. |
| `void alternarSeleccion(GameObject * object)` | Entfernt das Objekt aus der Auswahl, wenn es bereits darin war, oder fügt es andernfalls hinzu. |
| `void seleccionarLista(const std::vector<GameObject * > & objetos,GameObject * primario=nullptr)` | Ersetzt die Auswahl durch die gültigen Objekte der Liste, ohne die Wurzel und ohne Objekte außerhalb der Szene, und verwendet `primario` als Hauptobjekt, wenn es enthalten ist, andernfalls das letzte; meldet die Änderung. |
| `std::vector<GameObject * > seleccionSinDescendientes() const` | Gibt die Auswahl ohne die Wurzel, ohne Objekte außerhalb der Szene und ohne die Objekte zurück, deren Vorfahre ebenfalls ausgewählt ist, um Stapeloperationen anzuwenden. |
| `void clearSelection()` | Leert die Auswahl. |
| `void setGizmoTarget(const GizmoTarget & target)` | Setzt den Transform, den das Gizmo anstelle des Transforms des ausgewählten Objekts bearbeiten soll. |
| `void clearGizmoTarget()` | Setzt das Ziel des Gizmos auf leer zurück. |
| `bool hasGizmoTarget() const` | Gibt an, ob ein externes Gizmo-Ziel mit lokaler Transform vorhanden ist. |
| `const GizmoTarget & getGizmoTarget() const` | Gibt das aktuelle Ziel des Gizmos zurück. |
| `int getGuiaEje() const` | Gibt die Achse der aktiven Führung zurück (0 = X, 1 = Y, 2 = Z) oder -1, wenn keine Führung vorhanden ist. |
| `bool hayGuiaEje() const` | Gibt an, ob eine Achsenführung aktiv ist. |
| `void setGuiaEje(int eje)` | Setzt die angegebene Achsenführung; jeder Wert außerhalb von 0 bis 2 deaktiviert sie. |
| `void alternarGuiaEje(int eje)` | Aktiviert die Führung der angegebenen Achse oder deaktiviert sie, wenn es bereits diese Achse war; ignoriert Werte außerhalb von 0 bis 2. |
| `void clearGuiaEje()` | Deaktiviert die Achsenführung. |
| `GestorComandos * getGestorComandos()` | Gibt den Manager der Rückgängig- und Wiederholen-Befehle des Editors zurück. |
| `HerramientaTilemap & getHerramientaTilemap()` | Gibt das Tilemap-Malwerkzeug zurück, das sich das Tilemap-Panel und die Szene teilen. |
| `HerramientaTerreno & getHerramientaTerreno()` | Gibt das Terrain-Pinselwerkzeug zurück, das sich das Terrain-Panel und die Szene teilen. |
| `ModoViewport getModoViewport() const` | Gibt den aktuellen Modus des Viewports zurück. |
| `void setModoViewport(ModoViewport modo)` | Ändert den Modus des Viewports. |
| `void retenerFoco()` | Markiert, dass ein Inspektor-Panel in diesem Frame den Fokus hält, sodass ein Klick in der Szene die Auswahl nicht ändert. |
| `bool tomarFocoRetenido()` | Gibt zurück, ob ein Panel im Frame den Fokus gehalten hat, und verbraucht den Hinweis. |
| `std::string deshacer()` | Macht den letzten Befehl rückgängig und gibt seine Beschreibung zurück oder eine leere Zeichenkette, wenn nichts rückgängig zu machen war. |
| `std::string rehacer()` | Stellt den zuletzt rückgängig gemachten Befehl wieder her und gibt seine Beschreibung zurück oder eine leere Zeichenkette, wenn nichts wiederherzustellen war. |
| `bool puedeDeshacer() const` | Gibt an, ob Befehle zum Rückgängigmachen vorhanden sind. |
| `bool puedeRehacer() const` | Gibt an, ob Befehle zum Wiederherstellen vorhanden sind. |

### [`Scenes/Editor/EditorController.cpp`](../../FunshiEngineGL/src/Scenes/Editor/EditorController.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `void cuerposDeSubarbol(GameObject * raiz,std::vector<RigidBody * > & salida)` | Fügt `salida` die `RigidBody` der Wurzel und aller ihrer Nachkommen hinzu. |
| `void objetosDeSubarbol(GameObject * raiz,std::vector<GameObject * > & salida)` | Fügt `salida` die Objekte des Teilbaums in Preorder hinzu, beginnend mit der Wurzel. |
| `bool estaDentro(GameObject * nodo,GameObject * ancestro)` | Gibt an, ob `ancestro` ein strikter Vorfahre von `nodo` ist. |

### [`Scenes/Editor/EditorControllerSeleccion.cpp`](../../FunshiEngineGL/src/Scenes/Editor/EditorControllerSeleccion.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `bool esDescendienteDe(const GameObject * nodo,const GameObject * ancestro)` | Gibt an, ob `ancestro` ein strikter Vorfahre von `nodo` in der Hierarchie ist. |

### [`Scenes/Editor/GizmoController.h`](../../FunshiEngineGL/src/Scenes/Editor/GizmoController.h)

#### `class GizmoController`

Controller des Transformations-Gizmos des Editors auf Basis von ImGuizmo. Verarbeitet in jedem Frame die Auswahl per Klick mit Picking auf der Szene und zeichnet und manipuliert bei aktivem Editor das Gizmo auf dem entsprechenden Ziel (externes Ziel, Tilemap-Ebene, Collider oder Transform des Objekts), wobei pro Ziehvorgang ein `TransformComando` registriert und die Physik am Ende synchronisiert wird.

| Funktion | Beschreibung |
|---|---|
| `void tomarFotoTransform(Transform * t,EstadoTransform & destino) const` | Kopiert die aktuelle Position, Rotation und Skalierung des Transforms nach `destino`; tut nichts, wenn `t` null ist. |
| `static bool transformDistinguible(const EstadoTransform & a,const EstadoTransform & b)` | Gibt an, ob sich zwei Transform-Momentaufnahmen in einer Komponente um mehr als eine Toleranz von 1e-4 unterscheiden. |
| `GizmoController(EditorController * controlador,SceneRegistry * registro,SceneSelectedInterface * seleccion)` | Konstruktor: speichert den injizierten Editor-Controller, das Szenenregister und die Auswahloberfläche. |
| `~GizmoController()` | Standarddestruktor, im `.cpp` definiert, um den laufenden Ziehbefehl mit seinem vollständigen Typ zu zerstören. |
| `void setGizmoOperation(OperacionGizmo operation)` | Ändert die Operation des Gizmos (verschieben, drehen, skalieren oder keine). |
| `void setProveedorAtajos(std::function<const MapaAtajosEditor * ()> proveedor)` | Weist die Funktion zu, die die Tastenkürzelzuordnung des Editors zurückgibt, mit der der Modifikator für die Mehrfachauswahl erkannt wird. |
| `OperacionGizmo getGizmoOperation() const` | Gibt die aktuelle Operation des Gizmos zurück. |
| `void setGizmoGlobal(bool global)` | Wählt, ob das Gizmo die globalen Weltachsen (`true`) oder die lokalen Achsen des Objekts (`false`) verwendet. |
| `void setViewportRect(float x,float y,float w,float h,bool enPanel,bool hovered,ImDrawList * drawList=nullptr)` | Speichert das Rechteck des aktiven Viewports, ob er sich in einem Panel befindet, ob sich die Maus darüber befindet und die Zeichenliste, in die das Gizmo gemalt wird. |
| `bool isGizmoGlobal() const` | Gibt an, ob das Gizmo globale Achsen verwendet. |
| `bool isCapturingInput() const` | Gibt an, ob das Gizmo in diesem Frame die Maus erfasst, weil sich der Zeiger darüber befindet oder es gezogen wird. |
| `bool gizmoInUse() const` | Gibt an, ob das Gizmo gerade gezogen wird. |
| `void setCambioSeleccionBloqueado(bool bloqueado)` | Sperrt oder entsperrt Auswahländerungen per Klick in der Szene, zum Beispiel während ein Panel den Fokus hält. |
| `void procesarSeleccion(ImGuiIO & io,CameraComponent * camara,ListaDE<GameObject * > * objetos)` | Bereitet ImGuizmo für den Frame vor (Rechteck, orthografische Projektion, Zeichenliste und Aktivierung) und verarbeitet den Klick auf die Szene: wählt das Objekt unter der Maus aus, schaltet es mit dem Mehrfachauswahl-Modifikator um oder leert die Auswahl bei einem Klick auf einen leeren Bereich. Ändert die Auswahl nicht, wenn sie gesperrt ist, ein Popup geöffnet ist oder das Gizmo die Maus erfasst. |
| `void seleccionarEnPosicion(float mouseX,float mouseY,bool conShift,CameraComponent * camara,ListaDE<GameObject * > * objetos)` | Wählt das Objekt unter der angegebenen Position aus (oder schaltet es um, wenn `conShift`) oder leert die Auswahl, wenn keines vorhanden ist und Umschalt nicht gedrückt ist; war die Operation `Ninguna`, wird zum Verschieben gewechselt. Wird für verzögerte Klicks verwendet, zum Beispiel im Verschiebemodus. |
| `void apagar()` | Deaktiviert das Gizmo für den aktuellen Frame. |
| `void dibujarYRastrear(ImGuiIO & io,CameraComponent * camara,bool modo2D)` | Zeichnet und bedient das Gizmo am Ziel mit der höchsten Priorität: wendet die Achsenführung als Translation entlang einer einzigen Achse an, beschränkt die Rotation in 2D auf Z, entfernt vor der Manipulation die Skalierung und stellt sie danach wieder her, verwirft nicht endliche Matrizen, schreibt das Ergebnis in das lokale Transform, registriert beim Loslassen einen `TransformComando`, falls Änderungen vorlagen, und synchronisiert die Physikkörper, einschließlich derer der Kinder. |
| `GameObject * pickObject(float mouseX,float mouseY,CameraComponent * camara,ListaDE<GameObject * > * objetos)` | Wirft einen Strahl von der Bildschirmposition und gibt das nächstgelegene Objekt zurück, dessen lokale Bounding Box (die des Modells, des Sprites oder des Colliders oder standardmäßig ein Einheitswürfel) geschnitten wird, oder `nullptr`, wenn keines vorhanden ist. |
| `bool * direccionGizmoGlobal()` | Gibt einen Zeiger auf den Indikator für globale Achsen zurück, den das Editormenü direkt ändert. |

#### `struct GizmoController::EstadoTransform`

Momentaufnahme von Position, Rotation und Skalierung eines Transforms, aufgenommen zu Beginn und am Ende eines Gizmo-Ziehvorgangs.

### [`Scenes/Editor/GizmoControllerDetalle.h`](../../FunshiEngineGL/src/Scenes/Editor/GizmoControllerDetalle.h)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `static bool matrizNoFinita(glm::mat4 m)` | Gibt an, ob die 4×4-Matrix ein nicht endliches Element (NaN oder unendlich) enthält. |
| `static bool intersectRayAABB(const glm::vec3 & rayOrigin,const glm::vec3 & rayDir,const glm::vec3 & boxMin,const glm::vec3 & boxMax,float & tHit)` | Berechnet den Schnitt eines Strahls mit einer achsenausgerichteten Box nach der Slab-Methode. Gibt `false` zurück, wenn er sie nicht trifft oder der Treffer hinter dem Ursprung liegt; trifft er sie, wird in `tHit` die Eintrittsentfernung geschrieben (0, wenn der Ursprung innen liegt). |

### [`Scenes/Editor/HerramientaCanvas.h`](../../FunshiEngineGL/src/Scenes/Editor/HerramientaCanvas.h)

#### `struct PantallaCanvasEditor`

Position des Canvas-Bildschirms in der Szenenansicht: Ist `fija` `true` (Telefonsimulator), werden die angegebene Position, Skalierung und Größe verwendet; andernfalls passt das Werkzeug die Referenzauflösung des Canvas in die Ansicht ein.

#### `class HerramientaCanvas`

Bearbeitungswerkzeug für Canvas im Bildschirmmodus in der Szenenansicht: zeigt den Rahmen des Bildschirms mit der Oberfläche so, wie sie im Spiel aussehen wird, und ermöglicht es, Elemente per Klick auszuwählen (wobei das Element derselben Ebene wie die Auswahl gewählt und per Doppelklick in das Kind gewechselt wird), sie zu verschieben, mit Anfassern in der Größe zu ändern und ihren Pivot zu ändern. Jeder Ziehvorgang wird als `AjustarRectUIComando` registriert.

| Funktion | Beschreibung |
|---|---|
| `bool procesar(EditorController & editor,SceneRegistry * registro,const VistaEscena & vista,const PantallaCanvasEditor & pantalla)` | Verarbeitet die Maus vor der Klickauswahl der Szene: setzt das laufende Ziehen (Verschieben, Griff oder Pivot) fort, schreibt die neue Geometrie und schließt es beim Loslassen ab; mit einem Klick wird ein Ziehen am Pivot oder an einem Griff des ausgewählten Elements gestartet, mit Doppelklick in das Kind gewechselt, ein anderes Element oder der Canvas selbst ausgewählt. Gibt `true` zurück, wenn die Maus dieses Frames dem Werkzeug gehört. |
| `void dibujar(ImDrawList * dibujo,UIRenderer * renderer,GameObject * seleccionado,const VistaEscena & vista,const PantallaCanvasEditor & pantalla,const float acento[4])` | Zeichnet über die Ansicht den Bildschirmrahmen (mit Schleier und Auflösungsbeschriftung, wenn kein Simulator vorhanden ist), die wie im Spiel gerenderte Oberfläche, den Umriss jedes Elements und für das ausgewählte dessen Rechteck, Griffe, Anker und Pivot in der Akzentfarbe, wobei der Cursor je nach dem, was sich unter der Maus befindet, angepasst wird. |
| `static bool mostrarTodoEnRaiz(const GameObject * seleccionado,const GameObject * raiz)` | Gibt an, ob die zusammengesetzte Ansicht aller Oberflächen angezeigt werden soll, was der Fall ist, wenn das ausgewählte Objekt die Wurzel der Szene ist. |
| `void dibujarEscenaCompleta(ImDrawList * dibujo,UIRenderer * renderer,ListaDE<GameObject * > * objetos,const VistaEscena & vista,const PantallaCanvasEditor & pantalla)` | Überlagert die Szenenansicht ohne Schleier und Griffe mit allen Canvas im Modus Pantalla und den aktiven Ebenen der grafischen Oberflächen der Szene, innerhalb des Bildschirm- oder Simulatorbereichs. |
| `bool activa() const` | Gibt an, ob ein Canvas bearbeitet wird; in diesem Fall wird das 3D-Gizmo nicht mit seinen Elementen verwendet. |
| `void reiniciar()` | Vergisst das in Bearbeitung befindliche Canvas und bricht das laufende Ziehen ab, ohne es zu registrieren. |
| `void preparar(GameObject * seleccionado,const VistaEscena & vista,const PantallaCanvasEditor & pantalla)` | Ermittelt den Wurzel-Canvas des ausgewählten Objekts, sofern es zu einem Canvas im Modus Bildschirm gehört, berechnet den Rahmen, in dem er angezeigt wird (den des Simulators oder die in die Ansicht eingepasste Referenzauflösung), die Skalierung des Canvas und die Rechtecke seiner Elemente. |
| `const RecolectorCanvas::ElementoCanvas * elementoDe(const GameObject * objeto) const` | Gibt das aufgelöste Canvas-Element zurück, das dem angegebenen Objekt entspricht, oder `nullptr`, wenn es nicht vorhanden ist. |
| `void terminarArrastre(EditorController & editor,SceneRegistry * registro)` | Schließt das laufende Ziehen ab und führt, wenn sich die Daten des `RectTransformUI` gegenüber dem Beginn geändert haben, einen `AjustarRectUIComando` mit den Anfangs- und Endwerten aus. |

#### `enum HerramientaCanvas::Arrastre`

Laufender Ziehvorgangstyp des Canvas-Werkzeugs: `Nada`, `Mover`, `Asa` oder `Pivote`.

### [`Scenes/Editor/HerramientaCanvas.cpp`](../../FunshiEngineGL/src/Scenes/Editor/HerramientaCanvas.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `float lado(float inicio,float largo,int cual)` | Gibt die Koordinate einer Seite des Griffs in der Ansicht zurück: `inicio`, wenn `cual` negativ ist, `inicio + largo`, wenn es positiv ist, und den Mittelpunkt bei 0. |
| `ImGuiMouseCursor cursorDe(LadosAsaUI lados)` | Gibt den ImGui-Größenänderungscursor zurück, der dem Griff entspricht: vertikal, horizontal oder diagonal je nach den Seiten, die er bewegt. |
| `ImU32 colorAcento(const float c[4],float alfa)` | Wandelt die angegebene RGBA-Farbe in einen `ImU32` um und multipliziert ihren Alphawert mit `alfa`. |

### [`Scenes/Editor/HerramientaCanvas3D.h`](../../FunshiEngineGL/src/Scenes/Editor/HerramientaCanvas3D.h)

#### `class HerramientaCanvas3D`

Bearbeitungswerkzeug für Canvas im Kamera- und Weltmodus innerhalb der 3D-Szene: Ein Klick wählt das Element unter der Maus im nächstgelegenen getroffenen Canvas aus (mit derselben Ebenenregel wie im Bildschirmmodus) oder den Canvas, wenn er in einen leeren Bereich fällt, und das Ziehen des ausgewählten Elements verschiebt es auf der Ebene des Canvas, wobei die Änderung im Rückgängig-Verlauf festgehalten wird.

| Funktion | Beschreibung |
|---|---|
| `bool procesar(EditorController & editor,SceneRegistry * registro,const VistaEscena & vista,CameraComponent * camaraEditor,ListaDE<GameObject * > * objetos,GameObject * camaraJuego)` | Verarbeitet die Maus vor der Klickauswahl der Szene: während eines Ziehens wird das Element auf der Ebene des Canvas bewegt und das Ziehen beim Loslassen abgeschlossen; mit einem Klick werden die vom Strahl getroffenen Canvas gesucht, das entsprechende Element oder der Canvas gewählt, ausgewählt und das Ziehen gestartet. Gibt `true` zurück, wenn die Maus dieses Frames dem Werkzeug gehört. |
| `void reiniciar()` | Bricht das laufende Ziehen ab, ohne es zu registrieren. |
| `bool rayo(const VistaEscena & vista,CameraComponent * camara,glm::vec3 & origen,glm::vec3 & direccion) const` | Berechnet den Mausstrahl in Weltkoordinaten anhand der Editor-Kamera und der Szenenansicht. Gibt `false` zurück, wenn keine Kamera vorhanden ist, die Ansicht ungültig ist oder der Strahl nicht erstellt werden kann. |
| `void terminarArrastre(EditorController & editor,SceneRegistry * registro)` | Schließt das laufende Ziehen ab und führt, wenn sich die Daten des `RectTransformUI` geändert haben, einen `AjustarRectUIComando` mit den Anfangs- und Endwerten aus. |

### [`Scenes/Editor/HerramientaCanvas3D.cpp`](../../FunshiEngineGL/src/Scenes/Editor/HerramientaCanvas3D.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `bool pixelEnPlano(const PlanoCanvas & plano,const glm::vec3 & origen,const glm::vec3 & direccion,float & x,float & y)` | Schneidet den Strahl mit der Ebene des Canvas und schreibt in `x` und `y` das entsprechende Pixel des Canvas, auch wenn es außerhalb seines Rechtecks liegt. Gibt `false` zurück, wenn der Strahl die Ebene nicht schneidet. |

### [`Scenes/Editor/HerramientaTerreno.h`](../../FunshiEngineGL/src/Scenes/Editor/HerramientaTerreno.h)

#### `class HerramientaTerreno`

Werkzeug für Terrainpinsel in der Szene, aktiv, solange das Terrain-Panel des ausgewählten Objekts aufgeklappt ist und ein Pinsel gewählt ist. Überführt den Mausstrahl in den lokalen Raum des Terrains, wendet den Pinsel bei gehaltenem Klick an (Umschalt kehrt den Modus um, Strg + Klick mit Fijar übernimmt die Höhe, `[` und `]` ändern den Radius, Esc wählt den Pinsel ab) und registriert jeden Strich als Rückgängig-Befehl.

| Funktion | Beschreibung |
|---|---|
| `bool activa() const` | Gibt an, ob das Werkzeug im zuletzt verarbeiteten Frame aktiv war. |
| `void marcarPanelAbierto()` | Markiert, dass das Terrain-Panel in diesem Frame gezeichnet wurde; der Inspector ruft dies in jedem Frame auf. |
| `bool hayPincel() const` | Gibt an, ob ein Pinsel ausgewählt ist. |
| `void elegir(ModoPincelTerreno modo)` | Wählt den angegebenen Pinselmodus und aktiviert den Pinsel. |
| `void soltar()` | Lässt den Pinsel los und deaktiviert das Werkzeug. |
| `OpcionesPincelTerreno & opciones()` | Gibt die Pinseloptionen (Modus, Radius, Ebene, Höhe usw.) zur Bearbeitung zurück. |
| `const OpcionesPincelTerreno & opciones() const` | Gibt die Pinseloptionen schreibgeschützt zurück. |
| `bool procesar(CameraComponent * camara,GameObject * seleccionado,SceneRegistry * escena,GestorComandos * comandos,Rendering::TerrenoRenderer * renderer,const VistaEscena & vista)` | Verarbeitet einen Frame des Werkzeugs: entscheidet, ob es aktiv ist, schließt den Strich ab, wenn sich das Objekt geändert hat, verarbeitet die Tasten, schneidet den Strahl mit dem Terrain in dem Zustand, den es beim Start des Strichs hatte, zeigt den Pinselring im Renderer und wendet den Pinsel an, solange der Klick gehalten wird. Gibt `true` zurück, wenn die Maus verbraucht wurde, sodass die Szene weder Picking ausführt noch das Gizmo bewegt. |
| `void terminarTrazo(GameObject * objeto,SceneRegistry * escena,GestorComandos * comandos)` | Schließt den laufenden Strich ab und führt, wenn er Änderungen erzeugt hat, einen `PincelTerrenoComando` mit den resultierenden Höhen- und Maländerungen aus; hat das Objekt kein Terrain, wird der Strich abgebrochen. |

### [`Scenes/Editor/HerramientaTerreno.cpp`](../../FunshiEngineGL/src/Scenes/Editor/HerramientaTerreno.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `bool rayoLocal(CameraComponent * camara,GameObject * objeto,const VistaEscena & vistaEscena,Rayo & salida)` | Berechnet den Mausstrahl im lokalen Raum des Objekts, wobei die Maus von der Ecke der Ansicht aus gezählt und deren Seitenverhältnis verwendet wird; die Richtung wird nicht normalisiert. Gibt `false` zurück, wenn Kamera oder Transform fehlen, die Ansicht ungültig ist oder die Richtung null ist. |
| `ModoPincelTerreno invertido(ModoPincelTerreno modo)` | Gibt den entgegengesetzten Pinselmodus zurück (Anheben und Absenken, Vertiefen und Auffüllen); die übrigen Modi werden unverändert zurückgegeben. |
| `glm::vec3 colorAnillo(const Terreno & terreno,const OpcionesPincelTerreno & o)` | Gibt die Farbe des Pinselrings je nach Modus zurück: die Farbe der gewählten Ebene beim Malen und feste Farben für Loch, Abdecken, Absenken und die übrigen Modi. |

### [`Scenes/Editor/HerramientaTilemap.h`](../../FunshiEngineGL/src/Scenes/Editor/HerramientaTilemap.h)

#### `class HerramientaTilemap`

Werkzeug zum Malen von Tilemaps in der Szene mit den Modi Pinsel, Radierer, Füllen und Rechteck sowie rechteckiger Zellauswahl mit Umschalt. Schneidet den Mausstrahl im lokalen Raum mit der Ebene Z = 0 der Ebene und registriert jeden Strich und jedes Löschen einer Auswahl als `PintarTilesComando`; sein Zustand wird vom Inspektor-Panel und der Szene über den `EditorController` geteilt.

| Funktion | Beschreibung |
|---|---|
| `bool activa() const` | Gibt an, ob das Werkzeug im zuletzt verarbeiteten Frame aktiv war. |
| `void marcarPanelAbierto()` | Markiert, dass das Tilemap-Panel in diesem Frame gezeichnet wurde; der Inspector ruft dies in jedem Frame auf. |
| `void pausar()` | Pausiert das Werkzeug: deaktiviert es, hebt die Zellenauswahl auf und verwirft den laufenden Strich, ohne ihn zu registrieren. |
| `void retomar()` | Setzt das Werkzeug nach einer Pause fort. |
| `bool pausado() const` | Gibt an, ob das Werkzeug pausiert ist. |
| `bool haySeleccion() const` | Gibt an, ob eine rechteckige Zellenauswahl besteht. |
| `void limpiarSeleccion()` | Hebt die Zellenauswahl auf. |
| `void setSeleccion(CeldaTilemap a,CeldaTilemap b)` | Setzt die rechteckige Auswahl zwischen den Zellen `a` und `b`. |
| `bool borrarSeleccion(GameObject * objeto,SceneRegistry * escena,GestorComandos * comandos)` | Löscht die Tiles der Auswahl in der aktiven Ebene als einen einzigen `PintarTilesComando` und entfernt die Auswahl. Gibt `false` zurück, wenn keine Auswahl, Tilemap oder Befehlsverwaltung vorhanden ist oder keine Tiles zu löschen waren. |
| `Modo modo() const` | Gibt den aktuellen Modus des Werkzeugs zurück. |
| `void setModo(Modo valor)` | Ändert den Modus des Werkzeugs. |
| `std::uint32_t tile() const` | Gibt die Kennung des Tiles zurück, mit dem gemalt wird. |
| `void setTile(std::uint32_t valor)` | Ändert die Kennung des Tiles, mit dem gemalt wird. |
| `int capa() const` | Gibt den Index der aktiven Ebene zurück. |
| `void setCapa(int valor)` | Ändert die aktive Ebene; negative Werte werden in 0 umgewandelt. |
| `bool procesar(CameraComponent * camara,GameObject * seleccionado,SceneRegistry * escena,GestorComandos * comandos,const VistaEscena & vista,ImDrawList * drawList=nullptr)` | Verarbeitet einen Frame des Werkzeugs: hebt den Bereich der aktiven Ebene hervor, entscheidet, ob es aktiv ist (Panel geöffnet, keine Pause und kein Ebenen-Gizmo), verarbeitet Esc, die Auswahl mit Umschalt und das Malen je nach Modus, sammelt die Änderungen des Strichs und wendet das Rechteck beim Loslassen an. Gibt `true` zurück, wenn die Maus verbraucht wurde. |
| `void terminarTrazo(GameObject * objeto,SceneRegistry * escena,GestorComandos * comandos)` | Beendet den Strich und führt, wenn er Änderungen enthält, einen `PintarTilesComando` mit ihnen auf dem angegebenen Objekt aus; anschließend wird der Strich geleert. |
| `void cortarTrazo()` | Verwirft den laufenden Strich und die laufende Auswahl, ohne einen Befehl zu registrieren. |

#### `enum HerramientaTilemap::Modo`

Modus des Tilemap-Werkzeugs: `Pincel`, `Borrador`, `Relleno` oder `Rectangulo`.

### [`Scenes/Editor/HerramientaTilemap.cpp`](../../FunshiEngineGL/src/Scenes/Editor/HerramientaTilemap.cpp)

#### `struct (anonym)::Matrices`

Matrizen und Daten zum Malen einer Tilemap in der Szene: Ansicht mal Projektion, Modellmatrix der Ebene, Mausstrahl im lokalen Raum, ob der Strahl gültig ist, und die Szenenansicht.

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `bool calcular(CameraComponent * camara,GameObject * objeto,const Tilemap * tilemap,int indiceCapa,const VistaEscena & vistaEscena,Matrices & m)` | Berechnet in `m` die Matrix Ansicht mal Projektion, die mit der der Ebene kombinierte Modellmatrix des Objekts und den Mausstrahl im normalisierten lokalen Raum. Gibt `false` zurück, wenn Kamera oder Transform fehlen oder die Ansicht ungültig ist; schlägt nur der Strahl fehl, gibt sie `true` mit dem als ungültig markierten Strahl zurück. |
| `bool aPantalla(const Matrices & m,glm::vec3 local,ImVec2 & salida)` | Projiziert einen lokalen Punkt der Ebene in Bildschirmkoordinaten innerhalb der Ansicht. Gibt `false` zurück, wenn der Punkt hinter der Kamera liegt. |
| `void dibujarCeldas(const Matrices & m,ImDrawList * lista,int x0,int y0,int x1,int y1,ImU32 color,float grosor)` | Zeichnet, auf die Ansicht beschnitten, den Umriss des Zellrechtecks [`x0`, `x1`] × [`y0`, `y1`] der Ebene mit der angegebenen Farbe und Stärke. |
| `void dibujarAreaCapa(const Matrices & m,ImDrawList * lista,const CapaTilemap & capa,bool gizmoActivo)` | Hebt das gesamte Rechteck der aktiven Ebene mit einer weichen Füllung, einem Raster mit an die Bildschirmgröße angepasster Schrittweite, einem hervorgehobenen Rand und einer Eckbeschriftung hervor, auf die Ansicht beschnitten. |

### [`Scenes/Editor/MenuContextualViewportGUI.h`](../../FunshiEngineGL/src/Scenes/Editor/MenuContextualViewportGUI.h)

#### `struct MenuContextualViewportGUI::Contexto`

Daten, die das Kontextmenü des Viewports benötigt: GUI-Verwaltung, Editor-Controller, Szenenregister, ob der Spielmodus aktiv ist, Zeiger auf die Kennzeichen für aktives Menü, geöffnetes Kamerafenster und angeforderte Menüöffnung, Position, an der es geöffnet werden soll, und Callbacks zum Erstellen eines einfachen Objekts oder einer Kamera.

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `void dibujar(const Contexto & ctx)` | Öffnet und zeichnet das Kontextmenü des Viewports an der angegebenen Position: ein einfaches Objekt, eine Kamera oder ein Oberflächenelement erstellen, Editor-Panels (einschließlich der von Mods) durch Veröffentlichen von Ereignissen ein- oder ausblenden, Panels wiederherstellen und die Oberfläche ein- oder ausblenden. Tut im Spielmodus oder bei fehlenden Daten nichts. |

### [`Scenes/Editor/ModoViewport.h`](../../FunshiEngineGL/src/Scenes/Editor/ModoViewport.h)

#### `enum ModoViewport`

Interaktionsmodus des Linksklicks auf den Szenen-Viewport: `Seleccion` (wählt aus oder manipuliert das Gizmo) oder `Pan` (Ziehen verschiebt die Kamera).

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `inline bool esPan(ModoViewport modo)` | Gibt an, ob der Viewport-Modus `Pan` ist. |
| `inline bool superoUmbralArrastre(float acumuladoPx)` | Gibt an, ob die akkumulierte Mausverschiebung endlich ist und den Zieh-Schwellenwert in Pixeln erreicht. |
| `inline void desplazamientoMundo(float dxPx,float dyPx,bool ortografica,float orthoSize,float altoViewportPx,float sensibilidadMovimiento,float & outDerecha,float & outArriba)` | Wandelt eine Mausbewegung in Pixeln in eine Kameraverschiebung (rechts, oben) in entgegengesetzter Richtung um: bei orthografischer Projektion wird nach der orthografischen Größe und der Höhe des Viewports skaliert, bei perspektivischer nach der Bewegungsempfindlichkeit. Bei nicht endlichen Eingaben wird 0 zurückgegeben. |

### [`Scenes/Editor/OpcionesVistaEscena.h`](../../FunshiEngineGL/src/Scenes/Editor/OpcionesVistaEscena.h)

#### `struct OpcionesVistaEscena`

Optionen der Leiste der Szenenansicht: schattierte Darstellung oder Drahtgitter, Gitter, Gizmos (Pfeile, Achsenführung und Markierungen) und Kasten mit Leistungsstatistiken.

#### `struct AyudasVistaEscena`

Editorhilfen, die der Hauptdurchlauf gemäß den Optionen der Ansicht zeichnet: Gitter, Gizmos und Drahtgitteransicht.

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `inline AyudasVistaEscena resolverAyudasVistaEscena(const OpcionesVistaEscena & opciones,bool modoJuego,bool mallaDisponible)` | Berechnet die zu zeichnenden Hilfen aus den Optionen der Ansicht: Im Spielmodus werden alle deaktiviert, und die Gitteransicht wird nur aktiviert, wenn das Backend Kanten zeichnen kann. |

### [`Scenes/Editor/OperacionGizmo.h`](../../FunshiEngineGL/src/Scenes/Editor/OperacionGizmo.h)

#### `enum OperacionGizmo`

Gizmo-Operation mit denselben Werten wie die Masken von ImGuizmo, die in der Konfiguration gespeichert werden: `Ninguna`, `Trasladar`, `Rotar`, `Escalar` und `Universal`.

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `OperacionGizmo operacionDesdeNumero(int valor)` | Wandelt die persistierte Nummer in eine `OperacionGizmo` um; ein unbekannter Wert liefert `Trasladar`. |
| `int numeroDeOperacion(OperacionGizmo operacion)` | Gibt die persistierte Nummer der Gizmo-Operation zurück. |

### [`Scenes/Editor/RastreadorCambiosEscena.h`](../../FunshiEngineGL/src/Scenes/Editor/RastreadorCambiosEscena.h)

#### `class RastreadorCambiosEscena`

Editor-exklusives Subsystem, das die Änderungen der Szene verfolgt: abonniert den Ereignisbus, um ungespeicherte Änderungen oder Bearbeitungen während der Simulation zu markieren, überwacht die Szenendateien auf der Festplatte, um externe Änderungen zu erkennen, und bietet einen RAII-Guard, der die Verfolgung während des Ladens aussetzt.

| Funktion | Beschreibung |
|---|---|
| `static GuardCarga guardCargaDe(RastreadorCambiosEscena * rastreador)` | Gibt einen Lade-Guard über das Flag des angegebenen Trackers zurück oder einen wirkungslosen Guard, wenn dieser null ist. |
| `RastreadorCambiosEscena(EventBus & events,std::function<bool ()> enSimulacion,std::function<bool ()> enModoJuego)` | Konstruktor: erzeugt den Dateiüberwacher und abonniert den Ereignisbus, damit das Erstellen, Löschen, Verschieben oder Ändern von Komponenten die Szene als ungespeichert geändert oder, bei einer Simulation außerhalb des Spielmodus, als während des Debuggings bearbeitet markiert; ignoriert die Ereignisse während des Ladens. |
| `~RastreadorCambiosEscena()` | Destruktor: kündigt das Abonnement des Ereignisbusses und löscht das Änderungs-Flag des Watchers. |
| `GuardCarga guardCarga()` | Gibt einen Lade-Guard über das eigene Flag zurück. |
| `VigilanteEscenaExterna * vigilante()` | Gibt den Watcher für externe Änderungen der Szene zurück. |
| `const VigilanteEscenaExterna * vigilante() const` | Gibt den Watcher für externe Änderungen der Szene schreibgeschützt zurück. |
| `bool actualizarFrame(float dt,bool enSimulacion,bool gizmoEnUso,std::size_t tamUndo,SceneRegistry * registry,ListaDE<GameObject * > * objetos)` | Wertet einmal pro Frame aus, ob Änderungen vorliegen (Gizmo in Verwendung, Änderung der Größe des Rückgängig-Verlaufs oder markierte Objekte), registriert sie je nach Simulation als ungespeicherte Änderungen oder als Bearbeitung während des Debuggings und fragt den Festplattenüberwacher ab. Gibt `true` zurück, wenn die Szene sofort neu geladen werden muss; während der Simulation markiert sie das Neuladen für später. |
| `void configurarDisco(const std::string & directorioMemory,const std::string & rutaEscenaTxt,const std::string & directorioEscena)` | Konfiguriert die vom Überwacher beobachteten Pfade (Ordner `Memory`, Szenendatei und deren Ordner) und setzt die ungespeicherten Änderungen und die Markierung für externes Neuladen zurück. |
| `void registrarGuardado(std::size_t tamUndo)` | Registriert, dass die Szene gespeichert wurde: Löscht die ungespeicherten Änderungen, markiert die Festplatte als synchronisiert, hebt die Markierung für externes Neuladen sowie die Bearbeitungsmarkierungen auf und speichert die aktuelle Größe des Verlaufs. |
| `void registrarCarga(std::size_t tamUndo)` | Registriert, dass die Szene geladen wurde: Löscht die Bearbeitungsmarkierungen und speichert die aktuelle Größe des Verlaufs. |
| `void registrarRecarga()` | Registriert, dass die Szene von der Festplatte neu geladen wurde: Löscht die ungespeicherten Änderungen, markiert die Festplatte als synchronisiert und hebt die Markierung für externes Neuladen auf. |
| `bool tieneCambiosSinGuardar() const` | Gibt laut Watcher an, ob die Szene ungespeicherte Änderungen hat. |
| `void fijarCambiosSinGuardar(bool dirty)` | Markiert die Szene im Überwacher als mit ungespeicherten Änderungen oder hebt die Markierung auf. |
| `void limpiarBanderaDirty()` | Löscht das Änderungsflag des Watchers. |
| `bool recargaExternaPendiente() const` | Gibt an, ob ein während der Simulation erkanntes Neuladen von der Festplatte vorgemerkt wurde, das beim Anhalten erfolgen soll. |
| `void setRecargaExternaPendiente(bool v)` | Setzt die Markierung für externes Neuladen von der Festplatte. |
| `bool cambiosAntesDeSimulacion() const` | Gibt an, ob vor dem Start der Simulation ungespeicherte Änderungen vorlagen. |
| `void setCambiosAntesDeSimulacion(bool v)` | Legt fest, ob vor dem Start der Simulation ungespeicherte Änderungen vorhanden waren. |
| `bool edicionEnDepuracion() const` | Gibt an, ob die Szene während der Simulation im Debug-Modus bearbeitet wurde. |
| `void setEdicionEnDepuracion(bool v)` | Legt fest, ob die Szene während der Simulation im Debug-Modus bearbeitet wurde. |
| `std::size_t ultimoTamUndo() const` | Gibt die zuletzt registrierte Größe des Rückgängig-Verlaufs zurück. |
| `void setUltimoTamUndo(std::size_t v)` | Setzt die zuletzt registrierte Größe des Rückgängig-Verlaufs. |

#### `class RastreadorCambiosEscena::GuardCarga`

RAII-Guard, der das Flag für das Laden der Szene während seiner Lebensdauer auf `true` setzt und bei seiner Zerstörung den vorherigen Wert wiederherstellt; kann nur verschoben werden.

| Funktion | Beschreibung |
|---|---|
| `explicit GuardCarga(bool * b)` | Konstruktor: Ist das Flag nicht null, speichert er dessen Wert und setzt es auf `true`. |
| `~GuardCarga()` | Destruktor: stellt den vorherigen Wert des Flags wieder her, wenn der Guard es steuert. |
| `GuardCarga(const GuardCarga &) = delete` | Gelöschter Kopierkonstruktor: `GuardCarga` kann nicht kopiert werden. |
| `GuardCarga & operator =(const GuardCarga &) = delete` | Gelöschter Kopierzuweisungsoperator: `GuardCarga` kann nicht kopiert werden. |
| `GuardCarga(GuardCarga && otro)` | Move-Konstruktor: übernimmt die Kontrolle über das Flag von `otro`, das es nicht mehr wiederherstellt. |
| `GuardCarga & operator =(GuardCarga &&) = delete` | Gelöschter Verschiebezuweisungsoperator: `GuardCarga` kann nicht neu zugewiesen werden. |

### [`Scenes/Editor/RastreadorCambiosEscena.cpp`](../../FunshiEngineGL/src/Scenes/Editor/RastreadorCambiosEscena.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `bool hayAlgunObjetoDirty(SceneRegistry * registry,ListaDE<GameObject * > * objetos)` | Gibt an, ob die Wurzel oder ein Objekt der Liste die Änderungsmarkierung trägt. |

### [`Scenes/Editor/RayoPantalla.h`](../../FunshiEngineGL/src/Scenes/Editor/RayoPantalla.h)

#### `struct Rayo`

Strahl in Weltkoordinaten mit Ursprung und Einheitsrichtung; wird vom Objekt-Picking, vom Malen von Tiles und vom Ziehen von Dateien verwendet, um festzustellen, was sich unter der Maus befindet.

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `bool desdePixel(float x,float y,float ancho,float alto,const glm::mat4 & vista,const glm::mat4 & proyeccion,Rayo & salida)` | Berechnet in `salida` den Strahl durch das Pixel (`x`, `y`) eines Bildschirms von `ancho` × `alto` mit Ursprung oben links, indem die Nah- und Fernebene mit der Inversen von Projektion mal View rückprojiziert werden. Gibt `false` zurück, wenn der Bildschirm leer ist, die Matrix singulär ist oder die Richtung null ist. |
| `bool cortarPlano(const Rayo & rayo,const glm::vec3 & normal,float distancia,glm::vec3 & punto)` | Berechnet in `punto` den Schnitt des Strahls mit der Ebene `dot(normal, p) = distancia`. Gibt `false` zurück, wenn der Strahl parallel zur Ebene verläuft oder der Schnittpunkt hinter dem Ursprung liegt. |

### [`Scenes/Editor/ReglasSimulacion.h`](../../FunshiEngineGL/src/Scenes/Editor/ReglasSimulacion.h)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `inline bool debeRestaurarSnapshotAlDetener(bool eraModoJuego,bool cambioDeEscena)` | Gibt an, ob beim Anhalten der Simulation der beim Start erstellte Snapshot wiederhergestellt wird; gibt immer `true` zurück, sowohl im Spiel- als auch im Debug-Modus und mit oder ohne Szenenwechsel. |

### [`Scenes/Editor/SeleccionMultiple.h`](../../FunshiEngineGL/src/Scenes/Editor/SeleccionMultiple.h)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `template<typename T> bool contiene(const std::vector<T> & lista,const T & valor)` | Gibt an, ob die Liste den Wert enthält. |
| `template<typename T> void agregar(std::vector<T> & lista,const T & valor)` | Hängt den Wert am Ende der Liste an, falls er nicht bereits enthalten ist. |
| `template<typename T> bool quitar(std::vector<T> & lista,const T & valor)` | Entfernt den Wert aus der Liste. Gibt `true` zurück, wenn er enthalten war. |
| `template<typename T> bool alternar(std::vector<T> & lista,const T & valor)` | Entfernt den Wert, falls vorhanden, oder hängt ihn am Ende an, falls nicht. Gibt `true` zurück, wenn er hinzugefügt wurde. |
| `template<typename T> std::vector<T> calcularRango(const std::vector<T> & ordenVisible,const T & ancla,const T & destino)` | Gibt die Elemente von `ordenVisible` zwischen `ancla` und `destino` zurück, beide eingeschlossen und in sichtbarer Reihenfolge; ist der Anker nicht vorhanden, gibt sie nur das Ziel zurück, und ist das Ziel nicht vorhanden, gibt sie eine leere Liste zurück. |
| `template<typename T,typename EsDescendienteFn> std::vector<T> filtrarRaices(const std::vector<T> & seleccion,EsDescendienteFn && esDescendiente)` | Gibt die Elemente der Auswahl zurück, die nicht von einem anderen ausgewählten Element abstammen, ohne Wiederholungen, gemäß der Funktion `esDescendiente`. |

### [`Scenes/Editor/TransicionViewport.h`](../../FunshiEngineGL/src/Scenes/Editor/TransicionViewport.h)

#### `struct TransicionViewport::RectViewport`

Rechteck eines Viewports in Pixeln (Position und Größe), das beim Übergang zwischen dem Szenenpanel und dem Vollbild verwendet wird.

| Funktion | Beschreibung |
|---|---|
| `bool valido() const` | Gibt an, ob das Rechteck eine Breite und Höhe größer als 1 Pixel hat. |

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `inline float smoothstep(float t)` | Wendet die Smoothstep-Kurve auf den auf [0, 1] begrenzten Wert an; gibt 0 zurück, wenn der Wert nicht endlich ist. |
| `inline float avanzar(float actual,float objetivo,float dt,float duracion=kDuracionSeg)` | Lässt den Fortschritt des Übergangs von `actual` zu `objetivo` (beide auf [0, 1] beschnitten) mit einer Geschwindigkeit von `dt / duracion` voranschreiten, ohne darüber hinauszugehen. Bei nicht endlichen Werten oder einer nicht positiven Dauer springt sie zum Ziel; bei nicht positivem `dt` schreitet sie nicht voran. |
| `inline RectViewport interpolar(const RectViewport & panel,const RectViewport & completo,float t)` | Interpoliert zwischen dem Rechteck des Panels und dem des Vollbilds gemäß dem mit Smoothstep geglätteten `t`. |
| `inline bool enCurso(float t)` | Gibt an, ob der Übergang läuft, das heißt, ob `t` endlich ist und strikt zwischen 0 und 1 liegt. |

### [`Scenes/Editor/VentanaAccionesJuegoGUI.h`](../../FunshiEngineGL/src/Scenes/Editor/VentanaAccionesJuegoGUI.h)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `void dibujar(bool & abierta,MapaAccionesJuego & mapa,const std::function<bool ()> & guardar,const std::function<void (const std::string &)> & mostrarMensaje)` | Zeichnet das Fenster der Spielaktionen: Voreinstellungen (FPS, Plattformer, Draufsicht), die beim Anklicken angewendet und gespeichert werden, eine Speichern-Schaltfläche und die bearbeitbare Liste der Aktionen mit Name, Typ (digital oder Achse) und Zuordnungen von Gerät, Code, Komponente und Skalierung, einschließlich der Tastenerfassung. Tut nichts, wenn das Fenster geschlossen ist. |

### [`Scenes/Editor/VentanaGitGUI.h`](../../FunshiEngineGL/src/Scenes/Editor/VentanaGitGUI.h)

#### `class VentanaGit`

Fenster „Projekt-Git“ des Editors: aktiviert ein Repository, speichert Versionen, konfiguriert den Autor, verbindet sich mit einem Remote oder erstellt eines auf GitHub, lädt hoch, holt Änderungen und zeigt den Verlauf an. Die git-Operationen werden im Thread von `ControlVersiones::ServicioGit` ausgeführt, und das Fenster zeigt den zuletzt gelesenen Zustand an.

| Funktion | Beschreibung |
|---|---|
| `void fijarProyecto(const std::string & carpeta,const std::string & nombre)` | Ordnet das Fenster dem Ordner und Namen des geöffneten Projekts zu; ändern sie sich, wird der Ordner des Git-Dienstes aktualisiert und der Zustand und die Felder des Fensters werden zurückgesetzt. |
| `void fijarGuardarProyecto(std::function<void ()> guardar)` | Weist die Funktion zu, die Szene und Projekt speichert, bevor eine Version gespeichert wird. |
| `void dibujar(bool & abierta,bool jugando,const std::function<void (const std::string &)> & mostrarMensaje)` | Zeichnet das Fenster, wenn es geöffnet ist: fordert den Anfangszustand beim Git-Dienst an, meldet einmal das Ergebnis jeder abgeschlossenen Operation und zeigt den Zustand des Repositorys mit den Steuerelementen jeder Operation an, die deaktiviert sind, solange der Dienst beschäftigt ist; mit `jugando` ist weder Speichern noch Abrufen von Änderungen erlaubt. |

### [`Scenes/Editor/VentanaGitGUI.cpp`](../../FunshiEngineGL/src/Scenes/Editor/VentanaGitGUI.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `void recortar(std::string & s)` | Entfernt Zeilenumbrüche, Wagenrückläufe und Leerzeichen am Ende der Zeichenkette. |
| `void filaDato(const char * label,const char * valor)` | Zeichnet eine Zeile mit einer Beschriftung und ihrem Wert als Text. |

### [`Scenes/Editor/VentanaRendimientoGUI.h`](../../FunshiEngineGL/src/Scenes/Editor/VentanaRendimientoGUI.h)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `void dibujar(bool & abierta,ConfigRendimiento & config,const std::function<bool ()> & guardar,const std::function<void (const std::string &)> & mostrarMensaje)` | Zeichnet das Leistungsfenster: Profilauswahl (niedrig, mittel, hoch oder benutzerdefiniert), Schaltflächen zum Speichern und Wiederherstellen der Standardwerte und Abschnitte mit den Optionen für Rendering, Schatten, LOD, Impostoren, Animation außerhalb der Kamera, Physik und Kollisionsebenen. Tut nichts, wenn das Fenster geschlossen ist. |

### [`Scenes/Editor/VentanaRendimientoGUI.cpp`](../../FunshiEngineGL/src/Scenes/Editor/VentanaRendimientoGUI.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `void sinEfecto()` | Zeichnet neben dem vorherigen Steuerelement die Markierung "(sin efecto)", die anzeigt, dass diese Leistungsoption in der Engine keine Wirkung hat. |
| `bool editarCapas(ConfigRendimiento::Fisica & f)` | Zeichnet den Abschnitt der Kollisionsebenen: den Namen jeder Ebene und die Dreiecksmatrix aus Kontrollkästchen, die angibt, welche Ebenenpaare kollidieren, mit Schaltflächen zum Hinzufügen und Entfernen von Ebenen. Gibt `true` zurück, wenn sich etwas geändert hat. |

### [`Scenes/Editor/VistaEscena.h`](../../FunshiEngineGL/src/Scenes/Editor/VistaEscena.h)

#### `struct VistaEscena`

Bildschirmbereich, in dem die Szene zu sehen ist (das Panel der Szenenansicht oder das ganze Fenster), mit seiner Position, Größe und der Angabe, ob sich die Maus über der Szene befindet; verwendet von den Werkzeugen, die mit der Maus auf der Szene arbeiten.

| Funktion | Beschreibung |
|---|---|
| `bool valida() const` | Gibt an, ob die Ansicht eine Breite und Höhe größer als 1 Pixel hat. |
| `float aspecto() const` | Gibt das Seitenverhältnis Breite/Höhe der Ansicht zurück. |

### [`Scenes/Editor/Zoom2D.h`](../../FunshiEngineGL/src/Scenes/Editor/Zoom2D.h)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `inline float aplicar(float orthoSize,float yoffset)` | Berechnet die neue orthografische Größe der 2D-Kamera beim Zoomen mit dem Mausrad, indem sie mit 0.9 hoch der Verschiebung multipliziert und auf [0.1, 200] begrenzt wird. Bei Verschiebung 0, nicht endlichen Eingaben oder nicht positiver Größe gibt sie den aktuellen Wert zurück. |

## Scenes/Indice

Für ein laufendes Spiel (Play im Editor oder exportiertes Spiel) verfügbare Szenen und von Skripten angeforderter Szenenwechsel. `CatalogoEscenasJuego` erstellt die Szenenliste mit ihren Dateien und ihrer aktiven Kamera aus dem Projektindex oder aus `Escenas.json` des exportierten Spiels, und `CambioEscenaJuego` registriert die geöffnete Szene und die Wechselanforderung für das Ende des Frames; keine von beiden hängt von OpenGL oder dem Editor ab.

### [`Scenes/Indice/CambioEscenaJuego.h`](../../FunshiEngineGL/src/Scenes/Indice/CambioEscenaJuego.h)

#### `class CambioEscenaJuego`

Zustand der Szenen eines laufenden Spiels: Katalog, Anfangsszene, geöffnete Szene und der für das Ende des Frames angeforderte Wechsel. Akzeptiert nur die erste Anforderung jedes Frames (die folgenden geben `false` zurück und werden über `std::cerr` gemeldet) und kann vor dem Akzeptieren einer Szene eine Verfügbarkeitsfunktion abfragen.

| Funktion | Beschreibung |
|---|---|
| `void fijarDisponible(Disponible disponible)` | Registriert die Funktion, die angibt, ob eine Szene des Katalogs geöffnet werden kann (zum Beispiel, ob sie gespeicherte Dateien hat). |
| `void iniciar(CatalogoEscenasJuego::Catalogo catalogo)` | Beginnt ein Spiel mit dem angegebenen Katalog: die geöffnete und die Startszene ist `catalogo.actual`, und jede Anforderung wird verworfen. |
| `void terminar()` | Beendet das Spiel, indem Katalog, Start- und geöffnete Szene sowie die wartende Anforderung geleert werden. |
| `bool enJuego() const` | Gibt `true` zurück, wenn ein Spiel läuft. |
| `bool solicitar(const std::string & nombreOId)` | Fordert an, am Ende des Frames zur nach Namen (ohne Unterscheidung von Groß- und Kleinschreibung) oder ID angegebenen Szene zu wechseln; auch die geöffnete Szene ist zulässig, um sie neu zu laden. Gibt `false` zurück und meldet den Grund über `std::cerr`, wenn kein Spiel vorhanden ist, die Szene nicht existiert, im Frame bereits eine Anforderung vorliegt oder sie nicht verfügbar ist. |
| `bool solicitarIndice(int indice)` | Fordert den Wechsel zur Szene an der Position `indice` des Katalogs an. Gibt `false` zurück, wenn der Index außerhalb des Bereichs liegt oder die Anforderung abgelehnt wird. |
| `bool recargar()` | Fordert das Neuladen der geöffneten Szene von Anfang an an. Gibt `false` zurück, wenn keine Szene geöffnet ist oder die Anforderung abgelehnt wird. |
| `bool hayPendiente() const` | Gibt `true` zurück, wenn ein Szenenwechsel angefordert wurde. |
| `std::string tomarPendiente()` | Gibt die ID der angeforderten Szene zurück (leer, wenn keine vorhanden ist) und löscht die Anforderung. |
| `void fijarActual(const std::string & id)` | Registriert die ID der geöffnet gebliebenen Szene. |
| `const CatalogoEscenasJuego::Catalogo & catalogo() const` | Gibt den Szenenkatalog des Spiels zurück. |
| `const std::string & inicioId() const` | Gibt die id der Szene zurück, mit der das Spiel begonnen hat. |
| `const std::string & actualId() const` | Gibt die ID der geöffneten Szene zurück. |
| `const std::string & actualNombre() const` | Gibt den Namen der geöffneten Szene zurück oder eine leere Zeichenkette, wenn keine vorhanden ist. |
| `int actualIndice() const` | Gibt die Position der geöffneten Szene im Katalog zurück oder -1, wenn keine vorhanden ist. |
| `int cantidad() const` | Gibt die Anzahl der Szenen des Katalogs zurück. |
| `const std::string & nombre(int indice) const` | Gibt den Namen der Szene an der Position `indice` zurück oder eine leere Zeichenkette, wenn sie außerhalb des Bereichs liegt. |
| `const std::string & nombreDe(const std::string & id) const` | Gibt den Namen der Szene mit dieser id zurück oder eine leere Zeichenkette, wenn sie nicht existiert. |
| `bool existe(const std::string & nombreOId) const` | Gibt `true` zurück, wenn eine Szene mit diesem Namen (ohne Unterscheidung der Groß- und Kleinschreibung) oder dieser ID vorhanden ist. |

### [`Scenes/Indice/CatalogoEscenasJuego.h`](../../FunshiEngineGL/src/Scenes/Indice/CatalogoEscenasJuego.h)

#### `struct CatalogoEscenasJuego::Escena`

Szene des Spielkatalogs: ID, Name, Pfad des Objektindex, Objektordner und ID der aktiven Kamera (-1, falls keine vorhanden ist).

#### `struct CatalogoEscenasJuego::Catalogo`

Szenenliste eines Spiels und die ID der geöffneten Szene.

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `const Escena * porId(const Catalogo & catalogo,const std::string & id)` | Gibt die Szene mit dieser id zurück oder `nullptr`, wenn sie nicht existiert. |
| `const Escena * actual(const Catalogo & catalogo)` | Gibt die geöffnete Szene des Katalogs zurück oder `nullptr`. |
| `const Escena * buscar(const Catalogo & catalogo,const std::string & nombreOId)` | Sucht eine Szene nach Namen ohne Unterscheidung von Groß- und Kleinschreibung und, falls nicht gefunden, nach exakter ID; gibt `nullptr` zurück, wenn es keine Übereinstimmung gibt. |
| `Catalogo desdeIndice(const IndiceEscenas::Indice & indice,const std::string & actual,const std::map<std::string,int> & camaras,std::string (* prefijoAbsoluto)(const std::string & proyecto,const std::string & relativo),const std::string & proyecto)` | Erstellt den Katalog eines Editor-Projekts aus seinem Index: berechnet für jede Szene mit `prefijoAbsoluto` die Pfade ihres Objektindex und Ordners und übernimmt ihre aktive Kamera aus `camaras`. |
| `nlohmann::json exportadoAJson(const IndiceEscenas::Indice & indice,const std::map<std::string,int> & camaras)` | Gibt das JSON von `Escenas.json` eines exportierten Spiels zurück: Formatnummer, ID der Startszene und die Liste der Szenen mit ID, Name und aktiver Kamera. |
| `bool leerExportado(const std::string & carpetaScenes,Catalogo & out,std::string & error)` | Liest die Szenen eines exportierten Spiels aus `Escenas.json` in `carpetaScenes` (oder, falls nicht vorhanden, eine einzige Szene aus `Scene.db`), verwirft Einträge mit ungültiger id oder ohne Namen und lässt die Startszene geöffnet. Gibt `false` mit dem Grund in `error` zurück, wenn keine verwendbaren Szenen vorhanden sind oder das JSON unlesbar ist. |

### [`Scenes/Indice/CatalogoEscenasJuego.cpp`](../../FunshiEngineGL/src/Scenes/Indice/CatalogoEscenasJuego.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `std::string minusculas(std::string s)` | Gibt die in Kleinbuchstaben umgewandelte Zeichenkette zurück. |
| `bool idValido(const std::string & id)` | Gibt `true` zurück, wenn die id zwischen 1 und 32 Zeichen hat, die alle alphanumerisch, `-` oder `_` sind. |
| `std::string conBarra(const std::string & ruta)` | Gibt den mit `/` endenden Pfad zurück und hängt es an, wenn er nicht bereits auf `/` oder `\` endet; ein leerer Pfad wird unverändert zurückgegeben. |
| `std::string textoDe(const nlohmann::json & j,const char * clave)` | Gibt den Textwert des Schlüssels im JSON-Objekt zurück oder eine leere Zeichenkette, wenn er fehlt oder kein Text ist. |
| `int camaraDe(const std::map<std::string,int> & camaras,const std::string & id)` | Gibt die für die Szene `id` registrierte aktive Kamera zurück oder -1, wenn keine vorhanden ist. |

## Scenes/Juego

Dienste der Spielszene, die vom Play-Modus des Editors und der exportierten Runtime gemeinsam genutzt werden. Verwaltet die aktive und die Bearbeitungskamera, die Kompilierwarteschlange der Skripte mit ihren Fortschrittshinweisen, die Synchronisation der globalen Szeneneigenschaften mit Beleuchtung und Physik sowie die Spieloberfläche: Weboberflächen, natives HUD, Umwandlung von Canvas in Widgets sowie Platzierung und Eingabe von Canvas in den Modi Kamera und Welt.

### [`Scenes/Juego/AplicadorPropiedadesEscena.h`](../../FunshiEngineGL/src/Scenes/Juego/AplicadorPropiedadesEscena.h)

#### `class AplicadorPropiedadesEscena`

Synchronisiert die globalen Eigenschaften der Szenenwurzel mit den Systemen des Spiels: 2D-Hintergrundfarbe, Umgebungslicht in `LightSystem` und Schwerkraft in `PhysicsEngine`. Merkt sich die zuletzt angewendete Schwerkraft, um sie nicht erneut zu setzen, solange sich Szene, Physik-Engine oder Wert nicht ändern.

| Funktion | Beschreibung |
|---|---|
| `PropiedadesEscena * propiedades(SceneRegistry * registry) const` | Gibt die Komponente `PropiedadesEscena` der Wurzel von `registry` zurück oder `nullptr`, wenn sie nicht existiert. |
| `void colorFondo(SceneRegistry * registry,DimensionProyecto dimension,const Apariencia & apariencia,float out[3]) const` | Schreibt die Hintergrundfarbe in `out`: in 2D-Projekten, deren Szeneneigenschaften einen eigenen Hintergrund definieren, wird diese Farbe verwendet; andernfalls der effektive Hintergrund der `Apariencia`. |
| `void aplicar(SceneRegistry * registry,LightSystem & lightSystem,PhysicsEngine * physics)` | Wendet das Umgebungslicht der Szeneneigenschaften auf `lightSystem` an und setzt, falls eine Physik-Engine vorhanden ist, die Schwerkraft nur dann, wenn sich Engine, Eigenschaften oder Schwerkraftvektor gegenüber der letzten Anwendung ändern. Tut nichts, wenn die Wurzel keine Eigenschaften hat. |
| `void reiniciarCache()` | Vergisst die synchronisierte Physik-Engine, die Eigenschaften und die Schwerkraft, sodass der nächste Aufruf von `aplicar` die Schwerkraft erneut setzt. |

### [`Scenes/Juego/CameraFrameSafety.h`](../../FunshiEngineGL/src/Scenes/Juego/CameraFrameSafety.h)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `inline CameraComponent * validarCamara(const SceneRegistry * escena,GameObject * propietario,CameraComponent * camara)` | Gibt `camara` nur zurück, wenn die Szene `propietario` enthält und die `CameraComponent` dieses Objekts genau `camara` ist; in jedem anderen Fall oder wenn ein Argument null ist, wird `nullptr` zurückgegeben. |

### [`Scenes/Juego/Canvas3D.h`](../../FunshiEngineGL/src/Scenes/Juego/Canvas3D.h)

#### `enum Canvas3D::Modo`

Zeichenmodus eines Canvas: `Pantalla` (über die Ansicht gelegt), `Camara` (auf einer Ebene vor einer Kamera) oder `Mundo` (auf der lokalen XY-Ebene seines Objekts).

#### `struct Canvas3D::Impacto`

Schnittpunkt des Mausstrahls mit einem 3D-Canvas: das Canvas-Objekt, das Pixel (`x`, `y`) seiner Oberfläche und die Entfernung `t` entlang des Strahls.

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `int modoDe(GameObject & canvas)` | Gibt den Modus der Komponente `Canvas` des Objekts zurück; `Pantalla`, wenn es keinen Canvas hat oder der gespeicherte Wert weder `Camara` noch `Mundo` ist. |
| `std::vector<GameObject * > recolectarPantalla(ListaDE<GameObject * > * objetos,SceneRegistry * registro=nullptr)` | Gibt die Wurzel-Canvas der Szene im Modus `Pantalla` zurück, in der Zeichenreihenfolge von `RecolectorCanvas`. Mit `registro` (dem Besitzer von `objetos`) durchläuft sie dessen `Canvas`-Ansicht. |
| `std::vector<GameObject * > recolectar(ListaDE<GameObject * > * objetos,SceneRegistry * registro=nullptr)` | Gibt die Wurzel-Canvas der Szene zurück, die in 3D gezeichnet werden (Modi `Camara` und `Mundo`), in der Zeichenreihenfolge von `RecolectorCanvas`. Mit `registro` (dem Besitzer von `objetos`) durchläuft sie dessen `Canvas`-Ansicht. |
| `void recolectarPorModo(ListaDE<GameObject * > * objetos,std::vector<GameObject * > & pantalla,std::vector<GameObject * > & escena,SceneRegistry * registro=nullptr)` | Führt eine einzige Sammlung mit `RecolectorCanvas` durch und teilt sie stabil auf: `pantalla` erhält die Canvas im Modus `Pantalla` und `escena` die in `Camara` und `Mundo`, in derselben Reihenfolge wie `recolectarPantalla` und `recolectar`. Ersetzt den Inhalt beider Vektoren und behält ihre Kapazität. Mit `registro` (dem Besitzer von `objetos`) durchläuft sie dessen `Canvas`-Ansicht. |
| `GameObject * camaraDe(GameObject & canvas,ListaDE<GameObject * > * objetos,GameObject * camaraJuego)` | Gibt das Objekt zurück, dessen Name mit der im Canvas angegebenen Kamera übereinstimmt und das ein `CameraComponent` hat; benennt der Canvas keine oder wird sie nicht gefunden, gibt sie `camaraJuego` zurück. |
| `void tamano(GameObject & canvas,float anchoVista,float altoVista,float & ancho,float & alto)` | Berechnet die Größe der Canvas-Oberfläche in Pixeln: die Referenzauflösung (mindestens 1) im Modus `Mundo` und die Größe der Ansicht in den übrigen Modi. |
| `bool plano(GameObject & canvas,GameObject * camara,float anchoVista,float altoVista,PlanoCanvas & salida)` | Berechnet in `salida` die Ebene des Canvas in der Welt: im Modus `Mundo` aus der globalen Transformation des Objekts und im Modus `Camara` vor der Kamera, im Abstand des Canvas und nicht näher als die nahe Clippingebene. Gibt `false` zurück, wenn Canvas, Kamera oder Transformation fehlen, die Größe leer ist oder die Ebene ungültig ist. |
| `void ordenarImpactos(std::vector<Impacto> & impactos)` | Sortiert die Treffer stabil: zuerst die von Canvas im Modus `Camara` und innerhalb jeder Gruppe nach aufsteigender Entfernung. |
| `std::vector<Impacto> impactos(const std::vector<GameObject * > & canvases,ListaDE<GameObject * > * objetos,GameObject * camaraJuego,const GameObject * soloCamara,const glm::vec3 & origen,const glm::vec3 & direccion,float anchoVista,float altoVista)` | Gibt die vom Strahl geschnittenen Canvas aus `canvases` bereits sortiert zurück. Die im Modus `Camara` verwenden ihre Kamera oder `camaraJuego`, und wenn `soloCamara` angegeben ist, zählen nur die dieser Kamera; Treffer, die weiter entfernt sind als der nächstgelegene Collider, werden verworfen. |
| `float distanciaColisionador(ListaDE<GameObject * > * objetos,const glm::vec3 & origen,const glm::vec3 & direccion)` | Gibt den Abstand entlang des Strahls zum nächstgelegenen Kugel-, Kapsel- oder Würfel-Collider zurück, die als an ihren lokalen Achsen ausgerichtete Boxen behandelt werden, wobei Objekte, die zu einem Canvas gehören, ignoriert werden. Gibt das Maximum von `float` zurück, wenn keiner geschnitten wird. |

### [`Scenes/Juego/Canvas3D.cpp`](../../FunshiEngineGL/src/Scenes/Juego/Canvas3D.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `bool cortarCaja(const glm::vec3 & o,const glm::vec3 & d,const glm::vec3 & min,const glm::vec3 & max,float & t)` | Berechnet den Schnitt eines Strahls mit einer achsenausgerichteten Box im Raum der Box mit der Slab-Methode. Gibt `false` zurück, wenn kein Schnitt vorliegt; andernfalls wird in `t` der Eintrittsabstand abgelegt, oder 0, wenn der Ursprung innerhalb liegt. |

### [`Scenes/Juego/CapaInterfazJuego.h`](../../FunshiEngineGL/src/Scenes/Juego/CapaInterfazJuego.h)

#### `class CapaInterfazJuego`

Zwischen dem Play-Modus des Editors und der exportierten Runtime geteilte HUD-Schicht des Spiels: verwaltet die Web-Oberflächen (über `OverlayInterfaces`), das native HUD von Canvas im Bildschirmmodus und von `InterfazGrafica` sowie die von der aktiven Kamera aus projizierten 3D-Canvas. Verteilt die Mauseingabe und die Berührungen auf die Ebenen, wendet sichere Ränder und den Telefonsimulator an und zeichnet mit einem eigenen `UIRenderer`.

| Funktion | Beschreibung |
|---|---|
| `CapaInterfazJuego(Rendering::Backend::IRenderBackend & backend,TextureManager * textureManager)` | Erzeugt den `UIRenderer` auf dem Render-Backend und weist ihm die Texturverwaltung zu. |
| `~CapaInterfazJuego()` | Entlädt alle Webansichten der Oberflächen. |
| `void actualizarNativa(ListaDE<GameObject * > * objetos,bool habilitada,bool esEditor,const SimuladorTelefonoGUI * simuladorTelefono,CameraComponent * camaraActiva,GameObject * objetoCamaraActiva,const InputScripts * inputScripts=nullptr,SceneRegistry * registro=nullptr)` | Sammelt die Bildschirm-Canvas, die 3D-Canvas und die aktiven `InterfazGrafica` ein und baut, falls aktiviert, die Oberflächeneingabe aus ImGui (mit dem Telefonsimulator oder den sicheren Rändern) und den Berührungen auf. Verteilt die Eingabe von oben nach unten auf Oberflächen und Canvas, synchronisiert den Zustand der Web-Ebenen und aktualisiert die 3D-Canvas. Mit `registro`, dem Besitzer von `objetos`, kommen die Canvas aus dessen `Canvas`-Ansicht. |
| `void actualizarCanvas3D(ListaDE<GameObject * > * objetos,const EntradaUI & entrada,Vec2UI raton,float anchoVista,float altoVista,bool capturado,CameraComponent * camaraActiva,GameObject * objetoCamaraActiva)` | Baut die 3D-Canvas mit ihrer Größe auf und verteilt sie und sendet, falls die Maus nicht von einer anderen Ebene erfasst wurde, einen Strahl von der aktiven Kamera aus, um die Eingabe in lokalen Pixeln der Reihe nach an jeden getroffenen Canvas zu übergeben; die übrigen erhalten eine blockierte Eingabe. |
| `void pintarNativa(ListaDE<GameObject * > * objetos,bool habilitada,bool esEditor,const SimuladorTelefonoGUI * simuladorTelefono,SceneRegistry * registro=nullptr)` | Zeichnet, sofern aktiviert, in der ImGui-Vordergrundliste die Bildschirm-Canvas und die aktiven nativen Ebenen jeder `InterfazGrafica` (wobei die Platzhalter `{{...}}` mit ihrem Zustand aufgelöst werden), innerhalb des Bildschirms des Telefonsimulators oder der sicheren Ränder. Mit `registro`, dem Besitzer von `objetos`, kommen die Canvas aus dessen `Canvas`-Ansicht. |
| `void pintarWebHud(ListaDE<GameObject * > * objetos,float deltaTime,bool recibeInput)` | Zeichnet das Web-HUD der Oberflächen der Szene und übergibt ihnen die Eingabe, wenn `recibeInput` wahr ist. |
| `void pintarVistaPreviaEditor(GameObject * seleccionado,bool modoJuego,float deltaTime,const char * nombreVentana)` | Zeigt im Fenster des Editors die Web-Vorschau der Oberfläche des ausgewählten Objekts an; im Spielmodus wird der Zustand der Oberflächen nicht geteilt. |
| `bool ratonSobreInterfazNativa() const` | Gibt an, ob sich die Maus über einem Element eines Bildschirm-Canvas, eines 3D-Canvas oder einer interaktiven `InterfazGrafica` befindet. |
| `void tecla(int key,int action)` | Leitet eine GLFW-Taste an die fokussierte Weboberfläche weiter. |
| `void descargarHud()` | Entlädt nur die Webansichten des HUD. |
| `void limpiarEstadoSimulacion()` | Leert den Zustand der Oberflächen, die Webansichten, die gesammelten Listen und die Texturen des Renderers und aktiviert das Warten auf das Loslassen des Zeigers. |
| `void vaciar()` | Entlädt die Webansichten, leert die gesammelten Listen und die Texturen des Renderers und deaktiviert das Warten auf die Freigabe des Zeigers. |
| `void filtrarEntradaTrasCambioEscena(EntradaUI & entrada)` | Solange nach einem Szenenwechsel auf das Loslassen des Zeigers gewartet wird, werden Tastendrücke und Klicks der Eingabe annulliert; das Warten endet im ersten Bild ohne gedrückte Taste oder Berührung. |
| `bool esperandoLiberacionPuntero() const` | Gibt an, ob nach einem Szenenwechsel darauf gewartet wird, dass der Zeiger losgelassen wird. |
| `UIRenderer * uiRenderer()` | Gibt den `UIRenderer` der Ebene zurück. |
| `EstadoInterfaces & estadoInterfaces()` | Gibt eine veränderbare Referenz auf den gemeinsamen Zustand der Oberflächen zurück. |
| `const EstadoInterfaces & estadoInterfaces() const` | Gibt eine konstante Referenz auf den gemeinsamen Zustand der Oberflächen zurück. |
| `const std::vector<GameObject * > & canvases3D() const` | Gibt die bei der letzten Aktualisierung gesammelten 3D-Canvas zurück. |
| `void setMargenesSeguros(float izquierda,float derecha,float arriba,float abajo)` | Setzt die sicheren Ränder; negative Werte werden als 0 behandelt. |

#### `struct CapaInterfazJuego::MargenesSeguros`

Sichere Ränder des Bildschirms (links, rechts, oben, unten) in Pixeln, die das native HUD außerhalb des Editors respektiert.

### [`Scenes/Juego/CompiladorScriptsEscena.h`](../../FunshiEngineGL/src/Scenes/Juego/CompiladorScriptsEscena.h)

#### `class CompiladorScriptsEscena`

Kompilierwarteschlange der Skripte der Szene in zwei Phasen pro Frame (Name des Skripts anzeigen und es dann kompilieren) mit dem Fortschritt und den Ladeergebnissen sowie Timern für die Fortschritts- und Ergebnishinweise der Statusleiste. Abonniert den `EventBus` der Szene, um Einträge gelöschter Objekte oder Komponenten zu verwerfen.

| Funktion | Beschreibung |
|---|---|
| `GameObject * resolverEntradaValida(const CargaPendiente & item,ListaDE<GameObject * > * objs) const` | Gibt das Besitzerobjekt des Eintrags zurück, wenn es noch existiert (über das Handle in der Registry aufgelöst oder in `objs` gesucht) und das Skript noch enthält; andernfalls wird `nullptr` zurückgegeben. |
| `bool avanzarHastaSiguienteValido(ListaDE<GameObject * > * objs)` | Schreitet den Index der Warteschlange voran und verwirft dabei Einträge, deren Besitzer oder Skript nicht mehr gültig sind; gibt `true` zurück, wenn an der aktuellen Position ein gültiger Eintrag verbleibt. |
| `void invalidarPorObjeto(ObjetoHandle handle)` | Leert die Einträge der Warteschlange, deren Besitzer das angegebene Handle hat. |
| `void invalidarComponentesMuertos(ObjetoHandle handle)` | Leert die Einträge der Warteschlange (eines Objekts, wenn `handle` gültig ist, oder aller), deren Besitzer nicht mehr existiert oder das Skript nicht mehr enthält. Bewirkt nichts ohne verknüpftes Register. |
| `void descartarColaSinDesreferenciar()` | Leert die Warteschlange und setzt Index, Phase, den Indikator für laufende Kompilierung und den Namen des aktuellen Skripts zurück, ohne auf die eingereihten Skripte zuzugreifen. |
| `CompiladorScriptsEscena() = default` | Standardkonstruktor: ohne verknüpfte Szene und mit leerer Warteschlange. |
| `~CompiladorScriptsEscena()` | Kündigt das Ereignisabonnement mittels `desvincularEscena`. |
| `CompiladorScriptsEscena(const CompiladorScriptsEscena &) = delete` | Gelöschter Kopierkonstruktor: `CompiladorScriptsEscena` kann nicht kopiert werden. |
| `CompiladorScriptsEscena & operator =(const CompiladorScriptsEscena &) = delete` | Gelöschter Kopierzuweisungsoperator: `CompiladorScriptsEscena` kann nicht kopiert werden. |
| `void vincularEscena(SceneRegistry * registry,EventBus * events)` | Verknüpft die Registry und den Ereignisbus der Szene und abonniert die Ereignisse geleerte Szene, gelöschtes Objekt und Änderung der Komponentenstruktur, um Einträge der Warteschlange zu invalidieren. |
| `void desvincularEscena()` | Kündigt das Abonnement beim Ereignisbus und vergisst Registry und Bus. |
| `void encolarIniciales(ListaDE<GameObject * > * objs,bool inmediato=false)` | Durchläuft die Skripte der Szene, die kompiliert werden müssen: lädt im selben Bild die im Cache vorhandenen (oder alle, wenn `inmediato` wahr ist) und reiht die übrigen mit verzögertem Laden ein. Setzt Zähler und Ergebnisse zurück und belässt die Kompilierung als laufend, wenn gültige Einträge verbleiben. Während des Aufrufs hält sie eine `CacheArtefactosCpp::SesionHuellas` offen, sodass die Cache-Abfrage und das Laden aller Instanzen einer Quelldatei einen einzigen Include-Fingerabdruck teilen. |
| `void procesar(ListaDE<GameObject * > * objs,bool enSimulacion,bool esRuntimeExportado=false)` | Leert außerhalb der Simulation die Warteschlange. In der Simulation werden bei leerer Warteschlange Skripte gesucht, die kompiliert werden müssen (außer in der exportierten Runtime); mit Einträgen wird pro Frame abwechselnd der Name des aktuellen Skripts veröffentlicht und es geladen, wobei das Ergebnis protokolliert und zum nächsten gültigen Eintrag übergegangen wird. Jeder Schritt hält eine `CacheArtefactosCpp::SesionHuellas` nur während des Aufrufs offen. |
| `void limpiarCola(ListaDE<GameObject * > * objs=nullptr)` | Hebt den Ladeaufschub der noch in der Warteschlange befindlichen, weiterhin gültigen Skripte auf und leert die Warteschlange. |
| `void descargarTodos(ListaDE<GameObject * > * objs)` | Leert die Warteschlange, bereinigt alle Kotlin-Oberflächen und gibt das Verhalten jedes `Script` der Objekte der Szene frei. |
| `void notificarInicioPlay()` | Zeigt den Fortschrittshinweis für die Mindestdauer `kOverlayProgresoMin` an und markiert, dass am Ende das Ergebnis angezeigt werden soll. |
| `void actualizarOverlay(float dt)` | Aktualisiert die Timer der Hinweise: hält den Fortschritt sichtbar, solange eine Kompilierung läuft, blendet ihn nach Abschluss nach der Mindestzeit aus und zeigt das Ergebnis `kOverlayResultadoSeg` Sekunden lang an. |
| `bool enCurso() const` | Gibt an, ob eine Skriptkompilierung läuft. |
| `bool colaVacia() const` | Gibt an, ob die Kompilierungswarteschlange leer ist. |
| `const std::string & cargaActual() const` | Gibt den Pfad des Skripts zurück, das gerade verarbeitet wird. |
| `std::size_t cargaHecha() const` | Gibt die Anzahl der im aktuellen Durchgang bereits geladenen Skripte zurück. |
| `std::size_t cargaTotal() const` | Gibt die Gesamtzahl der Skripte des aktuellen Durchgangs zurück. |
| `const std::vector<ScriptRuntime::ResultadoCarga> & resultados() const` | Gibt die Ladeergebnisse des aktuellen Durchgangs zurück. |
| `bool overlayProgresoVisible() const` | Gibt an, ob der Fortschrittshinweis der Kompilierung angezeigt werden soll. |
| `bool overlayResultadoVisible() const` | Gibt an, ob der Ergebnishinweis der Kompilierung angezeigt werden soll. |

#### `struct CompiladorScriptsEscena::CargaPendiente`

Eintrag der Kompilierwarteschlange: Zeiger auf das `Script`, Handle des besitzenden Objekts und Zeiger auf den Besitzer, der verwendet wird, wenn kein gültiges Handle vorhanden ist.

#### `enum CompiladorScriptsEscena::FaseCarga`

Verarbeitungsphase des aktuellen Skripts der Warteschlange: `Mostrar` (veröffentlicht seinen Namen) oder `Compilar` (lädt es).

### [`Scenes/Juego/CompiladorScriptsEscena.cpp`](../../FunshiEngineGL/src/Scenes/Juego/CompiladorScriptsEscena.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `bool objetoContieneScript(GameObject * owner,const Script * script)` | Gibt an, ob die Komponentenliste von `owner` genau die Komponente `script` enthält; gibt `false` zurück, wenn eines davon null ist oder das Objekt keine Komponenten hat. |

### [`Scenes/Juego/GestorCamarasEscena.h`](../../FunshiEngineGL/src/Scenes/Juego/GestorCamarasEscena.h)

#### `class GestorCamarasEscena`

Kameraverwaltung der Szene: ermittelt die aktive Spielkamera (die angeforderte, die erste der Szene oder eine neu erzeugte, falls keine vorhanden ist), hält die freie Kamera des Editor-Viewports außerhalb des Registers, speichert und wendet ihren Zustand an, passt sie an 2D- oder 3D-Projekte an und speichert die Navigationsempfindlichkeiten.

| Funktion | Beschreibung |
|---|---|
| `void asegurarCamaraEdicion(DimensionProyecto dimension)` | Erzeugt die Bearbeitungskamera, falls sie noch nicht existiert: ein `SimpleObject` namens `CamaraEdicion` mit `Transform` an der Anfangsposition entsprechend der Dimension und einem `CameraComponent` (orthografisch in 2D), das nicht zum Szenenregister hinzugefügt wird. |
| `void fijarCamaraSolicitada(GameObject * object)` | Speichert das Objekt zusammen mit seinem `ObjetoHandle` als angeforderte Kamera; `nullptr` hebt die Anforderung auf. |
| `bool camaraSolicitadaVigente() const` | Gibt an, ob eine Kamera angefordert ist und die Registry ihr Handle noch zur selben Adresse auflöst; ein gelöschtes Objekt zählt nicht mehr, auch wenn ein anderes seine Adresse belegt. |
| `GestorCamarasEscena(SceneRegistry * registry,EditorController * editor)` | Speichert die Zeiger auf das Szenenregister und den Editor-Controller. |
| `~GestorCamarasEscena()` | Standarddestruktor: gibt die eigene Bearbeitungskamera frei. |
| `CameraComponent * getActiveCamera(DimensionProyecto dimension)` | Gibt die aktive Kamera des Spiels zurück: die angeforderte, sofern sie noch in der Szene ist, andernfalls die erste mit `CameraComponent`, und ist keine vorhanden, wird über den Editor ein Objekt `CamaraPrincipal` mit Kamera an der Anfangsposition erstellt (orthografisch in 2D). Gibt `nullptr` zurück, wenn keine Registry und keine Möglichkeit zur Erstellung vorhanden ist. Die angeforderte Kamera wird per Handle geprüft. |
| `GameObject * getActiveCameraObject() const` | Gibt das Objekt der beim letzten Aufruf von `getActiveCamera` aufgelösten aktiven Kamera zurück. |
| `GameObject * getRequestedActiveCamera() const` | Gibt das Objekt der als aktiv angeforderten Kamera zurück oder `nullptr`. |
| `void limpiarSiEsSolicitada(const GameObject * objeto)` | Setzt die angeforderte Kamera zurück, wenn sie mit `objeto` übereinstimmt. |
| `void reiniciarContadorCamaras()` | Setzt den Zähler, der zur Nummerierung neuer Kameras verwendet wird, auf 0 zurück. |
| `CameraComponent * getEditorCamera(DimensionProyecto dimension)` | Gibt die `CameraComponent` der Bearbeitungskamera zurück und erstellt sie bei Bedarf. |
| `GameObject * getEditorCameraObject(DimensionProyecto dimension)` | Gibt das Objekt der Bearbeitungskamera zurück und erstellt es bei Bedarf. |
| `CameraComponent * getViewportCamera(bool usarCamaraJuego,DimensionProyecto dimension)` | Gibt die im Viewport verwendete Kamera zurück: die aktive Spielkamera, wenn `usarCamaraJuego` wahr ist, andernfalls die Bearbeitungskamera. |
| `GameObject * getViewportCameraObject(bool usarCamaraJuego,DimensionProyecto dimension)` | Gibt das Objekt der im Viewport verwendeten Kamera zurück: das der aktiven Spielkamera oder das der Bearbeitungskamera. |
| `CamaraEdicion obtenerEstadoCamaraEdicion() const` | Gibt den als konfiguriert markierten Zustand der Bearbeitungskamera (Position, Rotation, Sichtfeld, orthografische Größe und Projektion) zurück oder einen Standardzustand, wenn die Kamera oder ihre Komponenten nicht existieren. |
| `void aplicarEstadoCamaraEdicion(const CamaraEdicion & estado,DimensionProyecto dimension)` | Wendet einen gespeicherten Zustand auf die Bearbeitungskamera an; in 2D erzwingt sie die orthografische Projektion, die neutrale Rotation und eine gültige Z-Entfernung. Ohne konfigurierten Zustand setzt sie sie an die Anfangsposition mit Sichtfeld 45 und orthografischer Größe 5. |
| `void ajustarDimension(DimensionProyecto dimension)` | Ist das Projekt 2D, setzt sie die Bearbeitungskamera mit neutraler Rotation, passt ihre Z-Entfernung an, wenn sie kleiner oder gleich 1 ist, und erzwingt die orthografische Projektion. |
| `void setActiveCamera(GameObject * object)` | Fordert das gegebene Objekt als aktive Kamera an, wenn es in der Szene ist und eine `CameraComponent` hat; andernfalls wird die Anforderung aufgehoben. |
| `int getActiveCameraId() const` | Gibt die ID des Objekts der als aktiv angeforderten Kamera zurück oder -1, wenn keine vorhanden ist oder sie nicht mehr in der Szene ist. |
| `void setActiveCameraById(int id)` | Fordert die Kamera, deren Objekt die gegebene ID hat, als aktive an; bei negativer ID oder ohne Übereinstimmung wird die Anforderung aufgehoben. |
| `void limpiarCacheCamaraActiva()` | Vergisst die aufgelöste aktive Kamera, ihr Objekt und die angeforderte Kamera. |
| `GameObject * agregarCamaraEnVistaActiva(bool usarCamaraJuego,DimensionProyecto dimension)` | Erzeugt über den Editor ein Objekt mit sichtbarem `CameraComponent` an der Position und Rotation der Viewport-Kamera mit einem nicht wiederholten Namen `Camara N`; fordert es als aktive Kamera an, wählt es aus und gibt es zurück oder gibt `nullptr` zurück, wenn kein Editor oder Register vorhanden ist. |
| `float getSensibilidadCamara() const` | Gibt die Rotationsempfindlichkeit der Editor-Kamera zurück. |
| `void setSensibilidadCamara(float valor)` | Setzt die Rotationsempfindlichkeit der Kamera; ignoriert nicht positive Werte. |
| `float getSensibilidadMovimientoCamara() const` | Gibt die Verschiebungsempfindlichkeit der Editor-Kamera zurück. |
| `void setSensibilidadMovimientoCamara(float valor)` | Setzt die Verschiebeempfindlichkeit der Kamera; ignoriert nicht positive Werte. |

### [`Scenes/Juego/InterfacesJuego.h`](../../FunshiEngineGL/src/Scenes/Juego/InterfacesJuego.h)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `std::vector<InterfaceComponent * > recolectarDeEscena(ListaDE<GameObject * > * objetos)` | Gibt die aktiven `InterfaceComponent` mit HTML-Pfad der in der Hierarchie aktiven Objekte zurück, einschließlich der Adapter der aktiven Web-Ebenen jeder `InterfazGrafica`, stabil nach aufsteigendem `z` sortiert. |
| `std::vector<InterfazGrafica * > recolectarInterfacesGraficas(ListaDE<GameObject * > * objetos)` | Gibt die aktiven `InterfazGrafica`-Komponenten der in der Hierarchie aktiven Objekte zurück, stabil nach aufsteigendem `z` sortiert. |

### [`Scenes/Juego/OverlayInterfaces.h`](../../FunshiEngineGL/src/Scenes/Juego/OverlayInterfaces.h)

#### `class OverlayInterfaces`

Zeichnet die Web-Oberflächen (HTML) der Szene als HUD über dem Spielbildschirm und ihre Vorschau in einem Editorfenster, mit getrennten Ansichtssätzen `VistasWebUI`. Leitet die Maus an die Ansicht mit dem höchsten `z` unter dem Cursor weiter, die den Tastaturfokus übernimmt.

| Funktion | Beschreibung |
|---|---|
| `void pintarHud(ListaDE<GameObject * > * objetos,EstadoInterfaces * estado,float deltaTime,bool recibeInput)` | Sammelt die aktiven Oberflächen, synchronisiert ihre Ansichten mit der Bildschirmgröße und dem Zustand der Skripte, platziert sie gemäß ihrem Anker, zeichnet sie in die Vordergrundliste und leitet, wenn `recibeInput` wahr ist, die Maus weiter; andernfalls wird der Fokus freigegeben. |
| `void pintarVistaPrevia(GameObject * seleccionado,EstadoInterfaces * estado,float deltaTime,const char * nombreVentana)` | Zeigt im Fenster `nombreVentana` die auf die verfügbare Breite skalierte Webansicht der Oberfläche des ausgewählten Objekts oder Meldungen zu Laden, Fehler oder fehlender Textur an; leitet Maus und Fokus weiter, solange sich der Cursor über dem Bild befindet. Hat das Objekt keine Oberfläche mit HTML, wird die Vorschau entladen. |
| `void tecla(int codigo,int action)` | Sendet die GLFW-Taste an die fokussierte Ansicht; `action` 0 ist Loslassen, 1 Drücken und 2 Wiederholung. |
| `void descargarHud()` | Gibt den Fokus ab und entlädt die Ansichten des HUD. |
| `void vaciar()` | Gibt den Fokus frei und entlädt die Ansichten des HUD und der Vorschau. |
| `void enrutarRaton(const std::vector<InterfaceComponent * > & interfaces)` | Sucht von größtem zu kleinstem `z` die geladene Ansicht, deren Rechteck die Maus enthält, gibt ihr den Fokus und leitet die Maus in lokalen Koordinaten an sie weiter; enthält keine die Maus, wird der Fokus abgegeben. |
| `void soltarFoco()` | Entzieht der Ansicht, die ihn hatte, den Tastaturfokus und vergisst die fokussierte Oberfläche. |

### [`Scenes/Juego/OverlayInterfaces.cpp`](../../FunshiEngineGL/src/Scenes/Juego/OverlayInterfaces.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `ImTextureID aTextura(void * handle)` | Wandelt ein generisches Textur-Handle in eine `ImTextureID` um. |
| `void reenviarRaton(VistaWebUI & vista,int x,int y)` | Leitet an die Webansicht die Mausposition in lokalen Koordinaten, das Drücken und Loslassen der drei Tasten und das Mausrad weiter. |

### [`Scenes/Juego/PlanoCanvas.h`](../../FunshiEngineGL/src/Scenes/Juego/PlanoCanvas.h)

#### `struct PlanoCanvas`

Position der Oberfläche eines Canvas im Modus `Camara` oder `Mundo` in der Welt: der Punkt des Pixels (0, 0), die Verschiebungen in der Welt pro Pixel nach rechts und nach unten und die Größe der Oberfläche in Pixeln. Verwendet vom Zeichnen, von der Mauseingabe und vom Editor.

| Funktion | Beschreibung |
|---|---|
| `glm::vec3 punto(float x,float y) const` | Gibt den dem Pixel (`x`, `y`) entsprechenden Weltpunkt zurück. |
| `glm::vec3 centro() const` | Gibt den Weltpunkt der Flächenmitte zurück. |
| `glm::vec3 normal() const` | Gibt die Einheitsnormale der Seite zurück, von der aus der Canvas korrekt lesbar ist; sind die Achsen entartet, wird (0, 0, 1) zurückgegeben. |
| `bool valido() const` | Gibt an, ob die Ebene eine positive Größe und nicht verschwindende, nicht parallele Achsen hat. |

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `void tamanoPlanoCamara(bool ortografica,float fovGrados,float mediaAlturaOrto,float aspecto,float distancia,float & ancho,float & alto)` | Berechnet Breite und Höhe des Frustum-Schnitts bei `distancia` in Welteinheiten: Orthografisch ist die Höhe das Doppelte von `mediaAlturaOrto`, perspektivisch hängt sie vom vertikalen Sichtfeld ab (auf 1 bis 179 Grad begrenzt); die Breite ist die Höhe mal das Seitenverhältnis. |
| `PlanoCanvas deCamara(const glm::mat4 & vista,bool ortografica,float fovGrados,float mediaAlturaOrto,float aspecto,float distancia,float anchoPx,float altoPx)` | Erstellt die Ebene eines Canvas im Modus `Camara`: zentriert vor der durch die View-Matrix definierten Kamera in `distancia`, das gesamte Frustum ausfüllend und mit einer Oberfläche von `anchoPx` mal `altoPx` Pixeln. |
| `PlanoCanvas deMundo(const glm::mat4 & modelo,float anchoPx,float altoPx,float pixelesPorUnidad)` | Erstellt die Ebene eines Canvas im Modus `Mundo`: in der lokalen XY-Ebene des Objekts, zentriert an seinem Ursprung, mit `pixelesPorUnidad` Pixeln pro Einheit (100, wenn der Wert nicht positiv ist) vor der Skalierung des Objekts. |
| `bool cortar(const PlanoCanvas & plano,const glm::vec3 & origenRayo,const glm::vec3 & direccionRayo,float & x,float & y,float & t)` | Schneidet einen Strahl mit Einheitsrichtung mit der Ebene und legt in `x`, `y` das Pixel und in `t` den Abstand ab. Gibt `false` zurück, wenn die Ebene ungültig ist, der Strahl parallel verläuft, der Schnittpunkt hinter dem Ursprung liegt oder der Punkt außerhalb des Rechtecks fällt. |
| `void pixelDe(const PlanoCanvas & plano,const glm::vec3 & punto,float & x,float & y)` | Projiziert einen Weltpunkt auf die Ebene und legt in `x`, `y` die Koordinaten des entsprechenden Pixels ab. |

### [`Scenes/Juego/PlanoCanvas.cpp`](../../FunshiEngineGL/src/Scenes/Juego/PlanoCanvas.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `float largo2(const glm::vec3 & v)` | Gibt das Quadrat der Länge des Vektors zurück. |

### [`Scenes/Juego/RecolectorCanvas.h`](../../FunshiEngineGL/src/Scenes/Juego/RecolectorCanvas.h)

#### `struct RecolectorCanvas::ElementoCanvas`

Bereits aufgelöstes Element eines Canvas: Objekt, Rechteck in Bildschirmpixeln, Rechteck des Elternelements, in dem es platziert wurde, akkumuliertes Alpha und Interaktivität.

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `std::vector<GameObject * > recolectar(ListaDE<GameObject * > * objetos,SceneRegistry * registro=nullptr)` | Gibt die in der Hierarchie aktiven Objekte mit `Canvas` zurück, die sich nicht in einem anderen Canvas befinden, stabil nach der Reihenfolge des Canvas sortiert. Mit `registro` (dem Besitzer von `objetos`) durchläuft sie dessen `Canvas`-Ansicht. |
| `void construir(GameObject & canvas,float ancho,float alto,LienzoUI & salida)` | Ersetzt die Widgets von `salida` durch die der Canvas-Elemente, aufgelöst für einen Bildschirm von `ancho` mal `alto` Pixeln; die ID jedes Widgets ist der Name des Objekts. |
| `void sincronizarDesdeSistema(GameObject & canvas,const SistemaUI & sistema)` | Kopiert die Werte, die sich im `SistemaUI` durch Interaktion geändert haben, zurück in die Komponenten `DeslizadorUI`, `CasillaUI` und `DesplegableUI` des Canvas. |
| `float escalaDe(GameObject & canvas,float ancho,float alto)` | Gibt den Skalierungsfaktor des Canvas für einen Bildschirm von `ancho` mal `alto` Pixeln zurück oder 1, wenn das Objekt keinen Canvas hat. |
| `std::vector<ElementoCanvas> resolver(GameObject & canvas,float ancho,float alto)` | Gibt die auf dem Bildschirm von `ancho` mal `alto` aufgelösten Elemente des Canvas in Zeichenreihenfolge zurück, ausgehend von Alpha und Interaktivität der `GrupoUI` des Canvas selbst. Gibt eine leere Liste zurück, wenn das Objekt kein Canvas hat. |
| `GameObject * canvasRaiz(GameObject & objeto)` | Gibt den äußersten Canvas zwischen dem Objekt und seinen Vorfahren zurück (das Objekt selbst, wenn es das einzige ist) oder `nullptr`, wenn keiner einen Canvas hat. |
| `bool enCanvasDePantalla(GameObject & objeto)` | Gibt an, ob der Wurzel-Canvas, der das Objekt enthält, im Modus Pantalla ist. |
| `bool sinTransformacion(GameObject & objeto)` | Gibt an, ob die 3D-Transformation des Objekts nicht verwendet wird, weil ein Canvas es platziert: Dies gilt für die Elemente jedes Canvas und für das Canvas selbst, außer für ein Wurzel-Canvas im Modus Welt. |
| `GameObject * elementoPorNombre(GameObject & canvas,const std::string & nombre)` | Gibt das erste Canvas-Element in Hierarchiereihenfolge zurück, dessen Name mit `nombre` übereinstimmt, oder `nullptr`. |
| `std::vector<std::string> nombresDeElementos(GameObject & canvas)` | Gibt die Namen der Elemente des Canvas in Hierarchiereihenfolge zurück. |

### [`Scenes/Juego/RecolectorCanvas.cpp`](../../FunshiEngineGL/src/Scenes/Juego/RecolectorCanvas.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `Vec2UI vec2(const float (& v)[2])` | Wandelt ein Array aus zwei Gleitkommawerten in einen `Vec2UI` um. |
| `ColorUI color(const float (& c)[4])` | Wandelt ein RGBA-Array aus vier Gleitkommazahlen in eine `ColorUI` um. |
| `ColorUI multiplicar(const ColorUI & a,const ColorUI & b)` | Gibt das kanalweise Produkt zweier Farben zurück. |
| `ColorUI aplicarAlfa(ColorUI c,float alfa)` | Gibt die Farbe zurück, deren Alpha mit dem auf [0, 1] begrenzten `alfa` multipliziert ist. |
| `GeometriaUI geometriaDe(const funshi::escena::RectTransformUI & rt)` | Wandelt die Daten eines `RectTransformUI` (Anker, Pivot, Position und Größe) in eine `GeometriaUI` um. |
| `EscaladoCanvas escaladoDe(const funshi::escena::Canvas & c)` | Wandelt die Skalierungsdaten einer Komponente `Canvas` in eine `EscaladoCanvas` um (konstante Pixel oder Skalierung mit dem Bildschirm, Referenzauflösung, Mischung und fester Faktor). |
| `WidgetUI widgetBase(const std::string & id,TipoWidgetUI tipo,const RectUI & r)` | Erstellt ein `WidgetUI` mit der gegebenen ID und dem gegebenen Typ, oben links verankert und mit dem Versatz und der Größe des bereits aufgelösten Rechtecks. |
| `void agregarWidgets(GameObject & objeto,const RectUI & r,float escala,float alfaGrupo,bool interactivoGrupo,LienzoUI & salida)` | Fügt `salida` die Widgets hinzu, die den Oberflächenkomponenten des Objekts entsprechen (Panel, durch sein Bild getönte Schaltfläche, Bild, Schieberegler, Kontrollkästchen, Dropdown und Text), wobei Alpha und Interaktivität der Gruppen geerbt und die Schriftgrößen skaliert werden. |
| `void recorrer(GameObject & padre,const RectUI & rectPadre,float escala,float alfaPadre,bool interactivoPadre,std::vector<ElementoCanvas> & salida,int profundidad)` | Durchläuft rekursiv die aktiven Kinder von `padre` bis zur maximalen Tiefe, akkumuliert Alpha und Interaktivität der `GrupoUI` und löst das Rechteck jedes Kindes mit `RectTransformUI` innerhalb des Rechtecks seines Elternteils auf; fügt jedes Element in Zeichenreihenfolge `salida` hinzu. |
| `template<typename Visitante> bool visitarElementos(GameObject & padre,Visitante && visitar,int profundidad)` | Durchläuft rekursiv die Nachfahren von `padre` mit `RectTransformUI` in Hierarchiereihenfolge und ruft `visitar` mit jedem auf; hält an und gibt `true` zurück, sobald der Besucher `true` zurückgibt. |

## Scenes/Registro

Strukturelle Registry der Szene. `SceneRegistry` besitzt alle `GameObject`, hält die Hierarchie in einem verketteten Baum, eine bei Bedarf neu aufgebaute lineare Ansicht und Indizes nach ID, Handle, Position und Tag vor und bietet Erstellung, Löschung, Umhängen sowie Extraktion und Wiederherstellung von Teilbäumen für das Rückgängigmachen; enthält außerdem den Zugriff auf die Szeneneigenschaften der Wurzel und die Richtlinie für die anfängliche Befüllung je nach Dimension des Projekts. Außerdem hält sie Ansichten pro Komponententyp vor: dichte Listen von Paaren (Objekt, Komponente) in der Reihenfolge der linearen Ansicht, die Systeme durchlaufen, um nur die Objekte eines Typs zu besuchen.

### [`Scenes/Registro/PropiedadesEscenaRaiz.h`](../../FunshiEngineGL/src/Scenes/Registro/PropiedadesEscenaRaiz.h)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `PropiedadesEscena * de(SceneRegistry * escena)` | Gibt die Komponente `PropiedadesEscena` der Szenenwurzel zurück oder `nullptr`, wenn die Szene null ist, keine Wurzel hat oder die Wurzel sie nicht besitzt. |
| `PropiedadesEscena * de(GameObject * raiz)` | Gibt die Komponente `PropiedadesEscena` des Wurzelobjekts zurück oder `nullptr`, wenn die Wurzel null ist oder sie nicht besitzt. |
| `PropiedadesEscena * garantizar(SceneRegistry & escena)` | Stellt sicher, dass die Wurzel `PropiedadesEscena` besitzt: existiert sie nicht, wird eine Instanz erstellt, die den Nebel der ersten sichtbaren `Skybox` der Szene übernimmt, und der Wurzel hinzugefügt. Gibt die Eigenschaften zurück oder `nullptr`, wenn keine Wurzel vorhanden ist. |

### [`Scenes/Registro/RecorridoComponentes.h`](../../FunshiEngineGL/src/Scenes/Registro/RecorridoComponentes.h)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `template<typename T,typename F> void recorrerConComponente(ListaDE<GameObject * > * objetos,SceneRegistry * registro,F && visitar)` | Ruft `visitar(objeto, componente)` für jedes Objekt aus `objetos` auf, das eine Komponente `T` hat, in der Reihenfolge der Liste, und übergibt die erste in Einfügereihenfolge (dieselbe, die `getComponent<T>` zurückgibt). Ist `registro` der Besitzer von `objetos` (seine lineare Ansicht), durchläuft sie die `T`-Ansicht der Registry und besucht nur die Objekte mit der Komponente; andernfalls durchläuft sie die Liste und fragt jedes Objekt ab. Beim Durchlauf über die Ansicht darf `visitar` weder die Szene noch die Komponenten der registrierten Objekte verändern. |

### [`Scenes/Registro/SceneRegistry.h`](../../FunshiEngineGL/src/Scenes/Registro/SceneRegistry.h)

#### `class SceneRegistry`

Besitzer aller `GameObject` einer Szene: speichert sie als `std::unique_ptr` und hält die Hierarchie in einem `ArbolEnlazado`, eine lineare, nur nach Mutationen neu aufgebaute Preorder-Ansicht und Indizes nach Handle, ID, Position im Baum und Tag. Verwendet durch Löschungen freigegebene IDs wieder und stellt nur nicht besitzende Zeiger bereit. Weist jedem registrierten Objekt einen dichten Slot zu, einen Index in einem Vektor, der das Objekt und sein `ObjetoHandle` speichert: Der Slot wird frei, wenn das Objekt die Szene verlässt, und vom nächsten registrierten Objekt übernommen; da sich ein Handle nie wiederholt, dient es als Generation des Slots. Für jeden angeforderten Komponententyp hält sie eine Ansicht mit den Paaren (Objekt, Komponente) der Komponenten dieses oder eines abgeleiteten Typs vor, in Präorder und innerhalb eines Objekts in Einfügereihenfolge; jedes registrierte Objekt erhält den Komponenten-Änderungszähler der Registry, sodass die Ansichten nur neu aufgebaut werden, wenn sich die Struktur ändert oder ein registriertes Objekt Komponenten hinzufügt, entfernt oder herauslöst.

| Funktion | Beschreibung |
|---|---|
| `void createDefaultRoot()` | Erstellt die Standardwurzel: ein `ObjetoEscena` mit ID 0, ohne Elternobjekt, als Wurzel des Baums, und registriert seine Indizes. |
| `void refreshTransformOrigins(Position<GameObject * > * parent)` | Durchläuft rekursiv die Kinder von `parent` im Baum und setzt bei jedem Objekt seine Elternentität. |
| `void registrarIndicesObjeto(GameObject * obj,Position<GameObject * > * pos)` | Registriert das Objekt in den Indizes nach Position und ID, weist ihm einen Slot (den zuletzt freigegebenen oder einen neuen am Ende) mit seinem Handle zu, aktualisiert die höchste gesehene ID und erhöht die Strukturrevision. Verwendet bereits ein anderes registriertes Objekt die ID, wird vermerkt, dass es wiederholte IDs gibt (die Markierung löschen `clear` und `replaceRoot`). Beim Registrieren eines neuen Objekts übergibt sie ihm den Komponenten-Änderungszähler der Registry. |
| `void desregistrarIndicesObjeto(GameObject * obj)` | Entfernt das Objekt aus den Indizes nach Position und ID (den ID-Eintrag nur, wenn er auf das Objekt zeigt), gibt seinen Slot zur Wiederverwendung frei und erhöht die Strukturrevision. Das Objekt meldet seine Komponentenänderungen nicht mehr an die Registry. |
| `void vaciarIndices()` | Leert die Slots, die Liste freier Slots und die Indizes nach Handle, Position, ID und Tag. Vorher entfernt sie bei jedem registrierten Objekt den Komponenten-Änderungszähler. |
| `void asegurarIndiceEtiquetas() const` | Baut den Objektindex nach Tag neu auf, wenn sich die Strukturrevision oder die globale Tag-Revision von `GameObject` geändert hat, wobei die lineare Ansicht durchlaufen wird, wenn sie aktuell ist, andernfalls die besessenen Objekte. |
| `template<typename T> static bool esComponenteDe(const Component * componente)` | Filter der Ansicht von `T`: gibt an, ob die Komponente ein `T` ist oder von `T` abgeleitet ist (`dynamic_cast`). |
| `SceneRegistry()` | Konstruktor: erzeugt die Standardwurzel. |
| `~SceneRegistry()` | Leert die lineare Ansicht, löscht den Baum, leert die Indizes und zerstört alle besessenen Objekte. |
| `ArbolEnlazado<GameObject * > * getEntitysTree()` | Gibt einen nicht besitzenden Zeiger auf den Hierarchiebaum zurück. |
| `ListaDE<GameObject * > * getGameObjects()` | Gibt einen nicht besitzenden Zeiger auf die lineare Objektansicht zurück. |
| `void refreshGameObjectView()` | Gab es seit dem letzten Mal Mutationen, wird die lineare Ansicht in einem einzigen Preorder-Durchlauf (ohne die Wurzel) neu aufgebaut und die Elternentität jedes Objekts synchronisiert. Der Durchlauf verwendet `ArbolEnlazado::recorrerDescendientesPreorden`, das nicht jede Position unter ihren Geschwistern prüft. |
| `void iniciarCargaLote()` | Wechselt durch Erhöhen eines Zählers in den Stapelladen-Modus; solange er aktiv ist, bauen Einfügungen die lineare Ansicht nicht neu auf. |
| `void finalizarCargaLote()` | Verringert den Batch-Ladezähler und baut beim Erreichen von null die lineare Ansicht neu auf, falls sie veraltet ist. |
| `GameObject * getRoot() const` | Gibt das Wurzelobjekt des Baums zurück oder `nullptr`, wenn der Baum leer ist. |
| `bool contains(GameObject * object) const` | Gibt an, ob an dieser Adresse ein Objekt registriert ist. Ein neues Objekt an der Adresse eines gelöschten besteht die Prüfung ebenfalls: Wer einen Zeiger über Frames hinweg speichert, prüft ihn per Handle mit `contiene` oder `resolver`. |
| `GameObject * resolver(ObjetoHandle handle) const` | Gibt das mit diesem Handle registrierte Objekt in O(1) zurück, indem es seinen Slot sucht und das gespeicherte Handle vergleicht, oder `nullptr`, wenn das Handle ungültig oder nicht registriert ist. |
| `bool contiene(ObjetoHandle handle) const` | Gibt an, ob das Handle einem registrierten Objekt entspricht. |
| `std::uint32_t slotDe(const GameObject * object) const` | Gibt den Slot des Objekts in [0, `capacidadSlots()`) zurück oder `kSinSlot`, wenn es null oder nicht registriert ist. |
| `GameObject * objetoEnSlot(std::uint32_t slot) const` | Gibt das Objekt zurück, das den Slot belegt, oder `nullptr`, wenn er frei oder außerhalb des Bereichs ist. |
| `ObjetoHandle handleEnSlot(std::uint32_t slot) const` | Gibt das Handle des Objekts zurück, das den Slot belegt, oder ein ungültiges Handle, wenn er frei oder außerhalb des Bereichs ist. |
| `std::size_t capacidadSlots() const` | Gibt die Anzahl der Slots zurück, belegt und frei: eine obere Schranke jedes Slots plus eins, um parallele Strukturen pro Objekt zu dimensionieren. |
| `GameObject * createObject(std::unique_ptr<GameObject> object,GameObject * parent=nullptr)` | Übernimmt den Besitz des Objekts und fügt es als Kind von `parent` (oder der Wurzel) ein; ist der Baum leer, wird es zur Wurzel. Vergibt eine freie ID, wenn das Objekt die ID 0 hat, oder entfernt seine ID aus den freien IDs, und gibt den nicht besitzenden Zeiger zurück oder `nullptr`, wenn das Objekt null ist oder das Elternobjekt nicht registriert ist. |
| `int siguienteIdDisponible() const` | Gibt, ohne sie zu reservieren, die kleinste freigegebene ID zurück oder, falls keine vorhanden ist, die nächste unbenutzte ID ab der höchsten gesehenen (mindestens 1). |
| `int reservarSiguienteId()` | Entnimmt und gibt die kleinste freigegebene ID zurück oder, falls keine vorhanden ist, die nächste verfügbare ID, wobei die höchste gesehene ID aktualisiert wird. |
| `bool cambiarId(GameObject * object,int nuevoId)` | Ändert die ID eines registrierten Objekts und aktualisiert den ID-Index: entfernt den Eintrag der bisherigen ID, wenn er auf das Objekt zeigt, nimmt die neue ID aus den freigegebenen IDs heraus und aktualisiert die höchste gesehene ID; die bisherige ID wird nicht freigegeben. Gibt `true` zurück, wenn das Objekt diese ID bereits hatte, und `false`, wenn das Objekt nicht registriert ist, die ID negativ ist oder ein anderes Objekt sie verwendet. |
| `bool replaceRoot(std::unique_ptr<GameObject> root)` | Leert die Szene und ersetzt die Wurzel durch das empfangene Objekt, wobei alle Indizes und Zähler zurückgesetzt werden. Gibt `false` zurück, wenn das Objekt null ist. |
| `bool deleteObject(GameObject * object)` | Löscht das Objekt und seinen vollständigen Teilbaum und gibt deren IDs frei; ist es die Wurzel, wird die Szene geleert. Gibt `false` zurück, wenn das Objekt nicht registriert ist. |
| `bool deleteObjectByID(int id)` | Löscht das Objekt mit der angegebenen ID und seinen Teilbaum. Gibt `false` zurück, wenn es nicht existiert. |
| `bool reparent(GameObject * object,GameObject * parent,bool preservarPoseMundial=true)` | Verschiebt das Objekt, sodass es ein Kind von `parent` wird; standardmäßig wird seine lokale Transformation neu geschrieben, um die Weltpose beizubehalten. Wird das Objekt verschoben, erhöht sich die Strukturrevision, sodass der Tag-Index der neuen Preorder folgt. Gibt `false` zurück, wenn eines nicht registriert ist, beide dasselbe Objekt sind, das Objekt die Wurzel ist oder `parent` ein Nachfahre des Objekts ist. |
| `void clear()` | Leert die Szene: entfernt den Baum, die Ansicht, die Indizes, die freigegebenen IDs und alle Objekte und erstellt eine neue Standardwurzel. Die Slots beginnen mit der neuen Wurzel von vorn. |
| `GameObject * getObjectByID(int id) const` | Gibt das Objekt mit der angegebenen ID über den ID-Index zurück und, falls es dort nicht steht, durch Durchlaufen der besessenen Objekte; gibt `nullptr` zurück, wenn es nicht existiert. |
| `bool indicePorIdCoincideConVista() const` | Gibt `true` zurück, wenn die lineare Ansicht aktuell ist und keine ID wiederholt vorkommt; dann ist das von `getObjectByID` zurückgegebene Objekt das erste der Ansicht mit dieser ID oder die Wurzel, die die Ansicht nicht enthält. |
| `const std::vector<GameObject * > & obtenerObjetosPorEtiqueta(const std::string & etiqueta) const` | Gibt die Liste der Objekte mit dem angegebenen Tag zurück und baut den Tag-Index nur dann neu auf, wenn sich die Struktur oder ein Tag geändert hat; gibt eine leere Liste zurück, wenn es keine Treffer gibt. |
| `template<typename T> const std::vector<ParComponente> & vistaComponentes()` | Bringt die lineare Ansicht auf den neuesten Stand und gibt die Ansicht des Typs `T` zurück: die Paare (Objekt, Komponente) jeder Komponente, die ein `T` ist oder von `T` abgeleitet ist, in der Reihenfolge der linearen Ansicht (Präorder, ohne die Wurzel) und innerhalb eines Objekts in Einfügereihenfolge; ein Objekt mit mehreren Komponenten des Typs liefert mehrere Paare. Die Ansichten werden nur neu aufgebaut, wenn sich die Struktur oder die Komponenten eines registrierten Objekts geändert haben. Die Liste ist bis zur nächsten Änderung der Szene gültig: Während sie durchlaufen wird, darf weder dieselbe Ansicht angefordert noch die Szene verändert werden. |
| `void actualizarTransformsGlobales()` | Bringt die lineare Ansicht auf den neuesten Stand und berechnet die globalen Transforms der Wurzel und jedes Objekts der Ansicht in Vorordnung, jedes aus dem im selben Durchlauf bereits berechneten globalen Transform seines Elternteils (`Entity::actualizarGlobalEnPasada`), und hält sie fest, bis sich eine `Transform`-Revision oder eine Hierarchie ändert. Die Ergebnisse sind dieselben, die `getGlobalTransform` Objekt für Objekt abgefragt liefert. Sie durchläuft nichts, wenn der letzte Durchlauf des Registers noch gültig ist und sich die Struktur nicht geändert hat. |
| `std::uint64_t revisionComponentes() const` | Gibt den Zähler der Hinzufügungen, Entfernungen und Herauslösungen von Komponenten in den registrierten Objekten zurück. |
| `std::uint64_t reconstruccionesVistasComponentes() const` | Gibt zurück, wie viele Aufbaudurchläufe der Ansichten pro Typ die Registry gemacht hat. |
| `std::vector<std::unique_ptr<GameObject>> takeSubtree(GameObject * object)` | Trennt das Objekt und seinen Teilbaum vom Baum, entfernt sie aus den Indizes, gibt ihre IDs frei und gibt ihre `std::unique_ptr` in Preorder zurück (Elternobjekt vor Kindern). Gibt einen leeren Vektor zurück, wenn das Objekt null ist, die Wurzel ist oder nicht registriert ist. Die entnommenen Objekte behalten ihr Handle, und ihre Slots werden frei. |
| `GameObject * restoreSubtree(std::vector<std::unique_ptr<GameObject>> objects,GameObject * parent)` | Fügt mit `takeSubtree` extrahierte Objekte unter `parent` (oder der Wurzel) wieder ein, wobei die internen Eltern-Kind-Beziehungen des Stapels erhalten bleiben und bereits verwendete IDs neu vergeben werden. Gibt das erste wiederhergestellte Objekt zurück oder `nullptr`, wenn der Stapel leer ist oder das Elternobjekt nicht registriert ist. Jedes wiederhergestellte Objekt behält sein Handle und belegt einen freien oder einen neuen Slot. |

#### `struct SceneRegistry::SlotObjeto`

Dichter Slot der Registry: das `GameObject`, das ihn belegt, und sein `ObjetoHandle`; ein freier Slot hat ein Null-Objekt und ein ungültiges Handle.

### [`Scenes/Registro/SiembraEscena.h`](../../FunshiEngineGL/src/Scenes/Registro/SiembraEscena.h)

#### `struct SiembraEscena::PosicionInicial`

Anfangsposition (`x`, `y`, `z`) der Hauptkamera, die in einer neuen Szene angelegt wird.

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `inline bool sembrarGrilla(DimensionProyecto dimension)` | Gibt an, ob eine neue Szene das Gitterraster enthalten soll: nur in `DimensionProyecto::TresD`-Projekten. |
| `inline PosicionInicial posicionCamaraInicial(DimensionProyecto dimension)` | Gibt die Anfangsposition der Kamera zurück: (0, 0, 40) in 2D-Projekten und (0, 8, 40) in 3D-Projekten. |

### [`Scenes/Registro/VistasComponentes.h`](../../FunshiEngineGL/src/Scenes/Registro/VistasComponentes.h)

#### `struct ParComponente`

Eine Komponente der Szene zusammen mit dem Objekt, das sie trägt.

#### `class VistasComponentes`

Ansichten pro Komponententyp einer Szene, die `SceneRegistry` besitzt. Für jeden angeforderten Typ hält sie eine dichte Liste von `ParComponente` mit den Komponenten dieses oder eines abgeleiteten Typs vor, in der Reihenfolge der linearen Ansicht und innerhalb eines Objekts in Einfügereihenfolge. Die Ansichten merken sich die Szenenrevision, mit der sie aufgebaut wurden: Bei einer anderen Revision werden alle bekannten Ansichten in einem einzigen Durchlauf über die Objekte neu aufgebaut, und ein erstmals angeforderter Typ ohne Szenenänderungen baut nur seine eigene Ansicht auf. Jede Ansicht liegt in einem eigenen Block, sodass das Anfordern eines neuen Typs die Listen der anderen nicht verschiebt.

| Funktion | Beschreibung |
|---|---|
| `const std::vector<ParComponente> & obtener(const std::type_info & tipo,Filtro filtro,ListaDE<GameObject * > & objetos,Revision revision)` | Gibt die über `objetos` (die bereits aktuelle lineare Ansicht) aufgebaute Ansicht von `tipo` zurück und legt sie beim ersten Mal an. Weicht `revision` von der gespeicherten ab, leert sie alle Ansichten und baut sie in einem Durchlauf neu auf; andernfalls baut sie bei einem neuen Typ nur dessen Ansicht auf. Die Liste ist bis zum nächsten Aufruf gültig, der sie neu aufbaut. |
| `std::uint64_t reconstrucciones() const` | Gibt die Anzahl der Aufbaudurchläufe seit dem Erzeugen des Objekts zurück. |
| `const TipoConcreto & clasificar(const Component & componente)` | Gibt die Ansichten zurück, zu denen der konkrete Typ der Komponente gehört, und prüft den Filter jeder Ansicht nur einmal pro konkretem Typ (auch den später hinzugefügter Ansichten). |
| `template<typename F> void recorrer(ListaDE<GameObject * > & objetos,F && f)` | Durchläuft der Reihe nach die Komponenten jedes Objekts aus `objetos` und ruft `f` mit dem Objekt, der Komponente und ihrem klassifizierten konkreten Typ auf. |

#### `struct VistasComponentes::Revision`

Szenenrevision, mit der eine Ansicht aufgebaut wird: die strukturelle der Registry (Hinzufügen, Entfernen und Umhängen) und die der Komponenten der registrierten Objekte; zwei Revisionen sind gleich, wenn beide übereinstimmen.

| Funktion | Beschreibung |
|---|---|
| `bool operator ==(const Revision & otra) const` | Gibt `true` zurück, wenn beide Revisionen in der strukturellen und in der Komponentenrevision übereinstimmen. |

#### `struct VistasComponentes::Vista`

Ansicht eines Typs: die `type_info` des angeforderten Typs, sein Filter und die Liste der Paare.

#### `struct VistasComponentes::TipoConcreto`

Bereits gesehener konkreter Komponententyp: seine `type_info`, die Indizes der Ansichten, zu denen er gehört, und wie viele Ansichten (die ersten) bereits mit ihm geprüft wurden.

## Scenes/Serializacion

Szenenpersistenz der Engine. Speichert den Baum der `GameObject` als Textindex in Preorder (`BBDDObjetos.txt` mit den Markierungen `=>` und `<=`) plus eine `.db`-Binärdatei pro Objekt, baut ihn beim Laden mit Validierung und Diagnose wieder auf und verwaltet ein JSON-Manifest der Asset-Pfade, das beim Laden erneut angewendet wird und das Neuschreiben oder Reparieren von Pfaden ermöglicht, wenn Dateien verschoben werden.

### [`Scenes/Serializacion/AdaptadorFlujo.h`](../../FunshiEngineGL/src/Scenes/Serializacion/AdaptadorFlujo.h)

#### `struct AdaptadorFlujo::detalle::LimiteLectura`

Ende des Payloads, das die Lesevorgänge von `leer` auf einem Stream begrenzt: der Stream, für den es gilt, und die absolute Position, an der das Payload endet. Bei einem Null-Stream gibt es keine Grenze.

#### `class AdaptadorFlujo::LimitePayload`

RAII-Guard, der während seiner Lebensdauer dafür sorgt, dass `leer` auf dem angegebenen Stream nur bis zum Ende des Payloads der Komponente (FOB2 v2) statt bis zum Ende des Streams kopiert. Bei seiner Zerstörung stellt er die vorherige Grenze wieder her und kann daher verschachtelt werden.

| Funktion | Beschreibung |
|---|---|
| `LimitePayload(const std::istream * flujo,std::streampos fin)` | Konstruktor: speichert die aktive Grenze und setzt `fin` als Grenze für Lesevorgänge auf `flujo`; ist `flujo` null, bleiben die Lesevorgänge unbegrenzt. |
| `~LimitePayload()` | Destruktor: stellt die Grenze wieder her, die bei der Konstruktion aktiv war. |
| `LimitePayload(const LimitePayload &) = delete` | Gelöschter Kopierkonstruktor: `LimitePayload` kann nicht kopiert werden. |
| `LimitePayload & operator =(const LimitePayload &) = delete` | Gelöschter Kopierzuweisungsoperator: `LimitePayload` kann nicht kopiert werden. |

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `inline void escribir(std::ostream * archivo,const funshi::escena::Escritor & out)` | Schreibt die im `Escritor` angesammelten Bytes in den Ausgabestream; tut nichts, wenn der Stream null oder der Writer leer ist. |
| `inline LimiteLectura & limiteActual()` | Gibt die im aktuellen Thread aktive Lesegrenze zurück (`thread_local`-Variable). |
| `template<class Decodificar> bool leer(std::istream * archivo,Decodificar && decodificar)` | Liest ab der aktuellen Position bis zum Ende des Streams oder, wenn für diesen Stream ein `LimitePayload` aktiv ist, nur bis zum Ende des Payloads, dekodiert es mit `decodificar(Lector&)` und setzt den Cursor direkt hinter das Verbrauchte. Ist der Block abgeschnitten oder ungültig, wird der Stream ans Ende bewegt, mit `failbit` markiert und `false` zurückgegeben. |

### [`Scenes/Serializacion/ManifiestoAssets.h`](../../FunshiEngineGL/src/Scenes/Serializacion/ManifiestoAssets.h)

#### `class ManifiestoAssets`

Asset-Manifest der Szene: ergänzt die `.db`-Binärdateien, indem es in einer lesbaren JSON (`SceneAssets.json`) die Asset-Pfade jedes Objekts relativ zum Projektstammverzeichnis speichert. Wird bei jedem Speichern neu erzeugt und hat beim Laden Vorrang vor den aus den `.db` gelesenen Pfaden.

| Funktion | Beschreibung |
|---|---|
| `static bool guardar(const std::string & rutaArchivo,ListaDE<GameObject * > * objetos)` | Erzeugt das Manifest neu mit den Pfaden aller Objekte der Liste, die mindestens einen beitragen, relativ zur Asset-Wurzel und nach id indiziert; bei leerer Liste wird ein leeres Manifest geschrieben. Gibt `false` zurück, wenn die Datei nicht geschrieben werden konnte. |
| `static bool cargar(const std::string & rutaArchivo,ListaDE<GameObject * > * objetos)` | Liest das Manifest und macht für jeden Eintrag, dessen ID in der Liste existiert, seine Pfade absolut und wendet sie nur dort auf das Objekt an, wo sie abweichen. Gibt `true` zurück, wenn mindestens ein Pfad angewendet wurde; `false`, wenn keine Objekte vorhanden sind, das Manifest nicht existiert oder nicht lesbar ist. |

### [`Scenes/Serializacion/ManifiestoAssets.cpp`](../../FunshiEngineGL/src/Scenes/Serializacion/ManifiestoAssets.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `EntradaAssets recogerDeObjeto(GameObject & objeto)` | Erstellt den `EntradaAssets` eines Objekts durch Durchlaufen seiner Komponenten: Mesh des `Model`, die vier Texturen des `Material`, Pfade der `Script`, Flächen der `Skybox`, HTML der Oberfläche, Texturen von `ImagenUI`, Partikelprofil und -textur sowie Clip und Zustandsgraph der Animatoren. |
| `int aplicarCampo(const std::string & persistida,const std::string & vigente,const std::function<void (const std::string &)> & asignar)` | Weist über `asignar` den persistierten Pfad zu, falls er nicht leer ist und vom aktuellen abweicht. Gibt 1 zurück, wenn zugewiesen wurde, und andernfalls 0. |
| `int aplicarEnObjeto(GameObject & objeto,const EntradaAssets & entrada)` | Wendet einen (bereits absolut gemachten) Manifest-Eintrag auf die Komponenten des Objekts an und weist dabei nur die Felder zu, die sich ändern; die Skripte werden nach der Reihenfolge ihres Auftretens zugeordnet. Gibt die Anzahl der zugewiesenen Pfade zurück. |

### [`Scenes/Serializacion/ManifiestoAssetsCore.h`](../../FunshiEngineGL/src/Scenes/Serializacion/ManifiestoAssetsCore.h)

#### `struct EntradaAssets`

Vom Manifest gespeicherte Asset-Pfade eines Objekts der Szene: Mesh, vier Materialtexturen (diffus, spekular, Normal und Emission), Skripte, sechs Seiten der Skybox-Cubemap, Oberflächen-HTML, UI-Texturen, Partikelprofil und -textur sowie Animationsclip und -graph.

| Funktion | Beschreibung |
|---|---|
| `EntradaAssets()` | Konstruiert einen Eintrag mit allen Pfaden leer. |

#### `class ManifiestoAssetsCore`

Statischer, zustandsloser und von `GameObject` unabhängiger Kern des Asset-Manifests: liest und schreibt die JSON, macht die Pfade einer `EntradaAssets` relativ und absolut und entscheidet, welcher Pfad angewendet wird. Verwendet von `ManifiestoAssets` und den Tests ohne Oberfläche.

| Funktion | Beschreibung |
|---|---|
| `static bool escribirArchivo(const std::string & ruta,const std::map<int,EntradaAssets> & entradas)` | Schreibt das JSON-Manifest mit `version`, `formatoEscena` und dem nach ID indizierten Objekt `assets` und überschreibt die Datei. Gibt `false` zurück, wenn sie nicht geöffnet oder geschrieben werden konnte. |
| `static bool leerArchivo(const std::string & ruta,std::map<int,EntradaAssets> & entradas)` | Liest das Manifest und fügt `entradas` jeden Eintrag mit numerischer id hinzu, wobei nicht numerische Schlüssel ignoriert werden. Gibt `false` ohne Ausnahme zurück, wenn die Datei nicht existiert, kein `assets` hat oder das JSON ungültig ist (in diesem Fall wird eine Diagnosewarnung protokolliert). |
| `static void relativizarEntrada(EntradaAssets & entrada)` | Wandelt alle Pfade des Eintrags mit `EditorConfig::relativizarRuta` in Pfade relativ zur Asset-Wurzel um. |
| `static void absolutizarEntrada(EntradaAssets & entrada)` | Wandelt alle Pfade des Eintrags mit `EditorConfig::absolutizarRuta` in absolute Pfade um; bereits absolute Pfade bleiben erhalten. |
| `static std::string resolverRuta(const std::string & persistida,const std::string & actual)` | Gibt den persistierten Pfad zurück, wenn er nicht leer ist und sich vom aktuellen unterscheidet; andernfalls wird der aktuelle zurückgegeben. |
| `static bool entradaVacia(const EntradaAssets & entrada)` | Gibt `true` zurück, wenn der Eintrag keinen nicht leeren Pfad enthält. |

### [`Scenes/Serializacion/ManifiestoAssetsCore.cpp`](../../FunshiEngineGL/src/Scenes/Serializacion/ManifiestoAssetsCore.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `std::array<std::string *,6> carasCubemap(EntradaAssets & entrada)` | Gibt ein Array änderbarer Zeiger auf die sechs Cubemap-Seiten des Eintrags in der Reihenfolge +X, -X, +Y, -Y, +Z, -Z zurück. |
| `std::array<const std::string *,6> carasCubemap(const EntradaAssets & entrada)` | Gibt ein Array konstanter Zeiger auf die sechs Cubemap-Seiten des Eintrags in der Reihenfolge +X, -X, +Y, -Y, +Z, -Z zurück. |
| `nlohmann::json entradaAJson(const EntradaAssets & entrada)` | Wandelt einen Eintrag in ein JSON-Objekt um: enthält immer die Liste `texturas` und fügt nur die nicht leeren Felder hinzu (Mesh, Skripte, Flächen, Oberfläche, UI-Texturen, Partikel und Animation). |
| `bool jsonAEntrada(const nlohmann::json & objeto,EntradaAssets & entrada)` | Füllt einen Eintrag mit den im JSON-Objekt vorhandenen Feldern des richtigen Typs; akzeptiert die Skripte als Liste `scripts` oder als Zeichenkette `script` und liest bis zu vier Texturen. Gibt `false` zurück, wenn der Wert kein Objekt ist. |

### [`Scenes/Serializacion/RutasReescritura.h`](../../FunshiEngineGL/src/Scenes/Serializacion/RutasReescritura.h)

#### `class RutasReescritura`

Statische Pflege der Asset-Pfade der Objekte der Szene: schreibt Präfixe um, wenn eine Datei oder ein Ordner im Explorer verschoben oder umbenannt wird, und repariert Referenzen auf nicht vorhandene Dateien, wenn ihr Basisname genau einmal unter dem Asset-Stammverzeichnis vorkommt.

| Funktion | Beschreibung |
|---|---|
| `static int reescribirEnEscena(ListaDE<GameObject * > * objetos,const std::string & anterior,const std::string & reemplazo)` | Schreibt in allen Objekten der Liste die Asset-Pfade um, die unter `anterior` fallen, indem dieses Präfix durch `reemplazo` ersetzt wird. Gibt die Anzahl der geänderten Referenzen zurück oder 0, wenn die Liste oder ein Präfix leer ist. |
| `static int sanarRutasInexistentes(ListaDE<GameObject * > * objetos)` | Repariert in allen Objekten die nicht existierenden Asset-Pfade, wenn ihr Basisname genau einmal unter der Asset-Wurzel vorkommt. Gibt die Anzahl der reparierten zurück; tut nichts, wenn keine Asset-Wurzel gesetzt ist. |

### [`Scenes/Serializacion/RutasReescritura.cpp`](../../FunshiEngineGL/src/Scenes/Serializacion/RutasReescritura.cpp)

#### `struct (anonym)::IndiceAssets`

Index der unter dem Asset-Stammverzeichnis vorhandenen Dateien, gruppiert nach Basisnamen, der nur einmal pro Reparaturvorgang und nur dann aufgebaut wird, wenn ein Pfad defekt ist.

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `int reescribirPath(const std::string & ruta,const std::string & anterior,const std::string & reemplazo,const std::function<void (const std::string &)> & asignar)` | Ersetzt im Pfad das Präfix `anterior` mit `EditorConfig::reemplazarPrefijoRuta` durch `reemplazo` und weist das Ergebnis, falls es sich ändert, mit `asignar` zu. Gibt 1 zurück, wenn umgeschrieben wurde, und 0, wenn nicht. |
| `void construirIndice(IndiceAssets & indice)` | Durchläuft das Asset-Stammverzeichnis rekursiv (wobei verweigerte Berechtigungen übersprungen werden) und registriert den Pfad jeder regulären Datei unter ihrem Basisnamen. Markiert den Index als erstellt, auch wenn kein Stammverzeichnis vorhanden ist oder die Iteration fehlschlägt. |
| `int sanarPath(const std::string & ruta,IndiceAssets & indice,const std::function<void (const std::string &)> & asignar)` | Existiert der Pfad nicht, wird sein Basisname im Index gesucht (der bei Bedarf aufgebaut wird) und nur bei genau einer Übereinstimmung zugewiesen und auf `stderr` gemeldet. Gibt 1 zurück, wenn repariert wurde, und 0, wenn der Pfad existiert, keine Übereinstimmungen vorhanden sind oder es mehrere gibt. |
| `template<typename Operar> int paraSlotsDe(Component & componente,Operar && operar)` | Wendet `operar(ruta, asignar)` je nach Typ auf jeden Asset-Pfad der Komponente an (`Material`, `Model`, `Script`, `AudioSource`, `Musica`, `Skybox`, `InterfaceComponent`, `ImagenUI`, `EmisorParticulas`, `Terreno`, `AnimadorTransform`, `Animador2D`, `AnimadorEsqueletico`) und gibt die Summe der Änderungen zurück. |
| `template<typename Operar> int paraSlotsDeObjeto(GameObject & objeto,Operar && operar)` | Wendet `paraSlotsDe` auf jede Komponente des Objekts an und gibt die Summe der Änderungen zurück. |
| `template<typename Operar> int paraCadaObjeto(ListaDE<GameObject * > * objetos,Operar && operar)` | Wendet `operar` auf jedes nicht-null Objekt der Szenenliste an und gibt die Summe der Ergebnisse zurück; 0, wenn die Liste null oder leer ist. |
| `int reescribirObjeto(GameObject & objeto,const std::string & anterior,const std::string & reemplazo)` | Schreibt das Präfix aller Asset-Pfade des Objekts um, die unter `anterior` fallen, und gibt zurück, wie viele geändert wurden. |
| `int sanarObjeto(GameObject & objeto,IndiceAssets & indice)` | Versucht, alle nicht existierenden Asset-Pfade des Objekts mithilfe des Index zu reparieren, und gibt zurück, wie viele repariert wurden. |

### [`Scenes/Serializacion/SceneSerializer.h`](../../FunshiEngineGL/src/Scenes/Serializacion/SceneSerializer.h)

#### `struct SnapshotEscena`

Im Speicher abgelegte Szene mit denselben Bytes, die `SceneSerializer::save` auf der Festplatte hinterlässt: `indice` ist der Text von `BBDDObjetos.txt` (durch `\n` getrennte Zeilen) und `objetos` ordnet jedem Namen `ObjectN<id>.db` die FOB2-Binärdatei dieses Objekts zu.

| Funktion | Beschreibung |
|---|---|
| `bool valido() const` | Wendet dieselbe Regel wie `GameScene::validarIndiceSnapshot` an: Der Index ist nicht leer, listet mindestens ein Objekt auf, und jeder aufgelistete Name (ohne Markierungen oder Kommentare) hat eine nicht leere Binärdatei. |
| `void clear()` | Leert den Index und die Binärdaten. |

#### `class SceneSerializer`

Speichert und lädt den Entitätsbaum einer `SceneRegistry`: schreibt einen Textindex in Preorder mit einer `.db`-Binärdatei pro Objekt und baut beim Laden die Objekte über den `EditorController` wieder auf (die Wurzel als `ObjetoEscena` und den Rest mit einer an den `AssetManager` gebundenen `Model`-Komponente), wobei Fehler in `RegistroDiagnosticos` veröffentlicht werden.

| Funktion | Beschreibung |
|---|---|
| `void savePreOrder(Position<GameObject * > * root,std::ostream & archive,const std::string & filename,SnapshotEscena * memoria)` | Speichert das Objekt von `root` und seine Nachkommen in Präorder: schreibt die Binärdatei jedes Objekts nach `filename` (oder nach `memoria->objetos`, wenn `memoria` nicht null ist) und seinen Namen `ObjectN<id>.db` in den Index, wobei die Kinder zwischen `=>` und `<=` eingeschlossen werden. Hat ein Kind die ID 0, reserviert es vor dem Speichern eine freie ID; schlägt die Binärdatei eines Objekts fehl, wird dieser Teilbaum ausgelassen. |
| `void loadPreOrder(std::istream & file,GameObject * parent,const std::string & semiPath,const SnapshotEscena * memoria,bool & cargaCompleta)` | Liest den Szenenindex rekursiv: Für jede gültige Zeile `ObjectN<id>.db` erzeugt es das Objekt, lädt seine Binärdatei aus `semiPath` (oder aus `memoria->objetos`, wenn `memoria` nicht null ist; fehlende Binärdaten schlagen wie eine nicht vorhandene Datei fehl), fügt es als Wurzel oder als Kind von `parent` ein und verarbeitet seinen `=>`/`<=`-Block von Kindern. Ungültige Zeilen, Kinder mit ID 0 sowie Lade- oder Einfügefehler werden als Diagnose veröffentlicht und setzen `cargaCompleta` auf `false`. |
| `bool reconstruir(std::istream & indice,const std::string & etiqueta,const std::string & semiPath,const SnapshotEscena * memoria)` | Leert die Szene und baut sie aus dem bereits geöffneten Index `indice` im Batch-Lademodus wieder auf, wobei die Eigenschaften der Wurzel sichergestellt werden; `etiqueta` benennt die Quelle in den Diagnosen. Gibt nur bei vollständigem Laden `true` zurück; fängt Ausnahmen ab und veröffentlicht sie als Diagnose. |
| `SceneSerializer(SceneRegistry * value,EditorController * controller,AssetManager * assetsManager=nullptr,RegistroDiagnosticos * registro=nullptr)` | Konstruiert den Serialisierer mit der Szene, dem Editor-Controller und optional dem `AssetManager` und dem Diagnoseregister (alles nicht besitzende Zeiger). |
| `void save(const std::string & filename)` | Speichert die gesamte Szene: Löscht verwaiste Binärdateien und schreibt `<filename>BBDDObjetos.txt` von Grund auf mit dem Versionsheader und dem Preorder-Durchlauf ab der Wurzel neu. Bei leerem Baum bleibt der Index leer, und dies wird auf `stderr` gemeldet. |
| `bool load(const std::string & pathTxt,const std::string & semiPath)` | Lädt die Szene aus dem Index `pathTxt` (binär geöffnet) und den Binärdateien aus `semiPath`: existiert der Index nicht, wird er leer erstellt und die Szene geleert; existiert er, wird die Szene geleert und im Stapelladen-Modus neu aufgebaut, wobei die Eigenschaften der Wurzel sichergestellt werden. Gibt nur dann `true` zurück, wenn das Laden vollständig war; fängt Ausnahmen ab und veröffentlicht sie als Diagnose. |
| `void save(SnapshotEscena & destino)` | Speichert die Szene in `destino` mit denselben Bytes wie `save(filename)` (Index und eine Binärdatei pro Objekt, ohne die Festplatte zu berühren) und mit derselben Wirkung auf die lebende Szene: Ein Kind mit ID 0 erhält vor dem Schreiben eine freie ID. Bei leerem Baum bleibt der Index leer und es wird in `stderr` gewarnt. |
| `bool load(const SnapshotEscena & origen)` | Baut die Szene aus `origen` genauso wieder auf wie `load(pathTxt, semiPath)` aus den Dateien, die `save(filename)` geschrieben hätte. Gibt nur bei vollständigem Laden `true` zurück. |

### [`Scenes/Serializacion/SceneSerializer.cpp`](../../FunshiEngineGL/src/Scenes/Serializacion/SceneSerializer.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `void recolectarIdsRecursivo(SceneRegistry * scene,Position<GameObject * > * root,std::unordered_set<int> & ids)` | Fügt `ids` die id des Objekts von `root` und rekursiv die aller seiner Nachkommen im Entitätsbaum der Szene hinzu. |
| `void limpiarBinariosHué limpiarBinariosHuérfanos(SceneRegistry * scene,const std::string & filename)` | Funktion `limpiarBinariosHuérfanos`: Löscht im Binärverzeichnis `Scene` die Dateien `ObjectN<id>.db`, deren ID nicht im aktuellen Baum der Szene vorkommt, wobei `ObjectN0.db` stets erhalten bleibt, und meldet jede Löschung oder jeden Fehler auf `stderr`. |

### [`Scenes/Serializacion/SceneSerializerCarga.cpp`](../../FunshiEngineGL/src/Scenes/Serializacion/SceneSerializerCarga.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `bool idDesdeLinea(const std::string & name,int & id)` | Extrahiert die id aus einem Namen mit dem strikten Muster `ObjectN<entero>.db` (negatives Vorzeichen erlaubt). Gibt `false` zurück, wenn das Muster nicht erfüllt ist, die id leer ist oder nicht in `int` passt. |
| `void saltarBloqueHijos(std::istream & file)` | Ist die nächste Zeile `=>`, wird der gesamte Block der Kinder bis zum zugehörigen `<=` verbraucht; andernfalls wird der Stream auf die vorherige Position zurückgesetzt. |

### [`Scenes/Serializacion/SceneSerializerDetalle.h`](../../FunshiEngineGL/src/Scenes/Serializacion/SceneSerializerDetalle.h)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `void recolectarIdsArbol(Position<GameObject * > * root,std::unordered_set<int> & ids)` | Leere Funktion: ignoriert ihre Parameter und fügt keine id hinzu. |
| `void publicarFalloEscena(RegistroDiagnosticos * diagnosticos,const std::string & codigo,const std::string & mensaje,NivelDiagnostico nivel)` | Protokolliert einen Diagnosefehler des Moduls `Scenes/SceneSerializer` mit dem angegebenen Code, der Meldung und der Stufe im angegebenen Register oder, wenn es `nullptr` ist, im globalen. |
| `bool getlineLimpio(std::istream & file,std::string & line)` | Liest eine Zeile mit `std::getline` und entfernt das abschließende `\r`, falls vorhanden. Gibt `false` zurück, wenn nicht gelesen werden konnte. |

### [`Scenes/Serializacion/SceneSerializerEscena.cpp`](../../FunshiEngineGL/src/Scenes/Serializacion/SceneSerializerEscena.cpp)

#### `struct SceneSerializer::reconstruir::GuardCargaLote`

Lokaler RAII-Guard von `SceneSerializer::reconstruir`, der die `SceneRegistry` für die Dauer des Wiederaufbaus der Szene in den Batch-Lademodus versetzt.

| Funktion | Beschreibung |
|---|---|
| `explicit GuardCargaLote(SceneRegistry * r)` | Startet das Batch-Laden im Szenenregister, falls dieses nicht null ist. |
| `~GuardCargaLote()` | Schließt das Batch-Laden in der Szenen-Registry ab, falls diese nicht null ist. |

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `void publicarExcepcionEscena(RegistroDiagnosticos * diagnosticos,const std::string & pathTxt,const std::exception & excepcion)` | Protokolliert eine beim Laden der Szene `pathTxt` aufgetretene Ausnahme als Diagnosefehler des Moduls `Scenes/SceneSerializer` mit dem Schlüssel `scene-load:<ruta>` im angegebenen oder im globalen Register. |
