# API-Referenz — Input

[Español](Input.md) · [English](Input.en.md) · [Português](Input.pt.md) · [Русский](Input.ru.md) · **Deutsch** · [日本語](Input.ja.md)

Eingabe der Engine: der Eingabemanager des Editors auf Basis von GLFW (Tastenkürzel, Navigation und Orbit der Kamera, Cursorerfassung) und das von GLFW unabhängige Eingabemodul für Skripte, das Tastatur, Maus, Gamepad und Touch-Steuerelemente registriert. Enthält die Zuordnung semantischer Spielaktionen (Input Actions) mit kombinierbaren Bindings, Presets und Persistenz in JSON.

Jede Datei von `FunshiEngineGL/src/` wird mit ihren Klassen, Structs, Unions und Enums aufgeführt; unter jedem Typ listet eine Tabelle alle seine Memberfunktionen. Funktionen, die zu keinem Typ gehören (frei, auf Namespace-Ebene oder dateiintern), stehen am Ende jeder Datei.

## [`Input/Acciones/MapaAccionesJuego.h`](../../FunshiEngineGL/src/Input/Acciones/MapaAccionesJuego.h)

### `enum TipoAccionJuego`

Werttyp, den eine Spielaktion erzeugt: `Digital` (aktiv oder inaktiv), `Eje1D` (Wert in [-1, 1]) oder `Eje2D` (Vektor mit zwei Komponenten).

### `enum DispositivoEntrada`

Physischer Ursprung eines Eingabe-Bindings: `Teclado`, `MouseBoton`, `MouseEje`, `GamepadBoton`, `GamepadEje` oder `TactilVirtual`.

### `struct BindingEntrada`

Zuordnung zwischen einer Aktion und einer physischen Eingabe: Gerät, Code der Eingabe (zum Beispiel `SPACE`, `MOUSE_LEFT`, `LEFT_X`), vorzeichenbehaftete Skalierung, Komponente (0 = X, 1 = Y bei 2D-Achsen) und Totzone.

| Funktion | Beschreibung |
|---|---|
| `bool operator ==(const BindingEntrada & otro) const` | Vergleicht zwei Bindings: sie sind gleich, wenn Gerät, Code und Komponente übereinstimmen und sich Skalierung und Totzone um weniger als 1e-4 unterscheiden. |

### `struct AccionJuego`

Semantische Spielaktion: Name, Typ (`TipoAccionJuego`) und Liste der Bindings, die sie aktivieren.

### `struct ValorAccionEvaluada`

Ergebnis der Auswertung einer Aktion in einem Frame: Kennzeichen `activa` und die Werte `x` und `y`.

### `class MapaAccionesJuego`

Von GLFW und OpenGL unabhängige Zuordnung von Spielaktionen: speichert die Aktionen mit ihren Bindings, eine Basiskopie zum Zurücksetzen, vordefinierte Presets (`fps`, `platformer2d`, `topdown`) und die Persistenz in JSON pro Projekt (`InputActions.json`) sowie in Benutzerprofilen. Wertet jede Aktion aus, indem sie die Werte ihrer Bindings auf Basis einer generischen Eingabequelle kombiniert; verwendet von `InputScripts`.

| Funktion | Beschreibung |
|---|---|
| `const std::vector<AccionJuego> & acciones() const` | Gibt die Liste der definierten Aktionen zurück. |
| `bool vacio() const` | Gibt `true` zurück, wenn keine Aktionen definiert sind. |
| `void limpiar()` | Entfernt alle aktuellen Aktionen und die Basiskopie. |
| `AccionJuego * buscar(const std::string & nombre)` | Gibt einen änderbaren Zeiger auf die Aktion mit diesem Namen zurück oder `nullptr`, wenn sie nicht existiert. |
| `const AccionJuego * buscar(const std::string & nombre) const` | Gibt einen konstanten Zeiger auf die Aktion mit diesem Namen zurück oder `nullptr`, wenn sie nicht existiert. |
| `bool definirAccion(const std::string & nombre,TipoAccionJuego tipo)` | Erstellt die Aktion mit dem angegebenen Namen und Typ oder ändert den Typ, falls sie bereits existiert. Gibt `false` zurück, wenn der Name leer ist. |
| `bool eliminarAccion(const std::string & nombre)` | Entfernt die Aktion mit diesem Namen; gibt `false` zurück, wenn sie nicht existierte. |
| `bool agregarBinding(const std::string & nombre,const BindingEntrada & binding)` | Fügt der Aktion das Binding hinzu und erzeugt sie als `Digital`, falls sie nicht existiert; hat sie bereits ein gleiches Binding, wird es nicht dupliziert. Gibt `false` zurück, wenn der Name oder der Code leer ist. |
| `bool eliminarBinding(const std::string & nombre,std::size_t indice)` | Entfernt das Binding an der Position `indice` der Aktion; gibt `false` zurück, wenn die Aktion nicht existiert oder der Index außerhalb des Bereichs liegt. |
| `bool eliminarBindingPorCodigo(const std::string & nombre,DispositivoEntrada disp,const std::string & codigo)` | Entfernt aus der Aktion alle Bindings mit dem angegebenen Gerät und Code; gibt `false` zurück, wenn die Aktion nicht existiert oder keines vorhanden war. |
| `bool reemplazarBindings(const std::string & nombre,const BindingEntrada & binding)` | Ersetzt alle Bindings der Aktion durch das angegebene Binding und erstellt die Aktion als `Digital`, wenn sie nicht existiert. Gibt `false` zurück, wenn der Name oder der Code leer ist. |
| `void fijarComoBase()` | Kopiert die aktuellen Aktionen als Basiskonfiguration für `restablecer`. |
| `bool restablecer()` | Stellt die Aktionen aus der Basiskopie wieder her; gibt `false` zurück, wenn keine Basis gespeichert ist. |
| `void fijarRutaArchivoBase(const std::string & ruta)` | Speichert den Pfad der Basis-Aktionsdatei des Projekts. |
| `const std::string & rutaArchivoBase() const` | Gibt den Pfad der Basisdatei der Aktionen zurück. |
| `void fijarRutaPerfil(const std::string & ruta)` | Speichert den Pfad der Benutzerprofildatei. |
| `const std::string & rutaPerfil() const` | Gibt den Pfad der Benutzerprofildatei zurück. |
| `bool aplicarPreset(const std::string & preset)` | Ersetzt die Aktionen je nach `preset` durch einen vordefinierten Satz (`fps`, `platformer2d`/`plataformas2d`/`2d` oder `topdown`/`top_down`) mit Tastatur-, Maus-, Gamepad- und Touch-Bindings und setzt ihn als Basis. Gibt `false` zurück, wenn das Preset nicht erkannt wird. |
| `nlohmann::json aJson() const` | Serialisiert die Aktionen in ein JSON-Objekt mit `version` und einer Liste `acciones`, die Name, Typ und Bindings jeder Aktion enthält. |
| `bool desdeJson(const nlohmann::json & j,bool actualizarBase=false)` | Lädt die Aktionen aus einem JSON-Objekt, wobei Einträge ohne Namen oder Bindings ohne Code übersprungen und für fehlende Felder Standardwerte verwendet werden; ist `actualizarBase` `true`, wird auch die Basis aktualisiert. Gibt `false` zurück, wenn die Liste `acciones` fehlt. |
| `std::string serializarJson() const` | Gibt die Aktionen serialisiert als JSON-Text mit 2 Leerzeichen Einrückung zurück. |
| `bool deserializarJson(const std::string & texto,bool actualizarBase=false)` | Interpretiert `texto` als JSON und lädt die Aktionen mit `desdeJson`; gibt `false` zurück, wenn der Text kein gültiges JSON ist oder nicht das erwartete Format hat. |
| `bool cargarDesdeArchivo(const std::string & ruta,bool esBase=true)` | Liest und lädt die Aktionen aus der Datei `ruta`; ist `esBase` `true`, setzt sie sie als Basis und merkt sich den Pfad. Gibt `false` zurück, wenn die Datei sich nicht öffnen lässt oder der Inhalt ungültig ist. |
| `bool guardarEnArchivo(const std::string & ruta) const` | Schreibt die Aktionen als JSON in eine temporäre `.tmp`-Datei neben `ruta` und benennt sie zum Ziel um (oder kopiert sie, wenn das Umbenennen fehlschlägt), wobei die nötigen Ordner erstellt werden. Gibt `false` zurück, wenn der Pfad leer ist oder das Schreiben fehlschlägt. |
| `bool guardarPerfil(const std::string & rutaOpcional="") const` | Speichert die Aktionen in `rutaOpcional` oder, wenn dieser leer ist, im Profilpfad bzw. im Pfad der Basisdatei. Gibt `false` zurück, wenn kein Pfad verfügbar ist oder das Schreiben fehlschlägt. |
| `template<typename Fuente> ValorAccionEvaluada evaluar(const AccionJuego & accion,const Fuente & fuente) const` | Wertet eine Aktion aus, indem bei `fuente` der Zustand jedes Bindings abgefragt wird, wendet Totzonen (mit Normalisierung der Gamepad-Achsen) und Skalierungen an und akkumuliert pro Komponente. Bei `Digital` wird aktiv zurückgegeben, wenn ein digitales Binding aktiv ist; `Eje1D` wird auf [-1, 1] begrenzt und `Eje2D` normalisiert, wenn sein Betrag 1 überschreitet. |

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `inline std::string aMinusculas(const std::string & texto)` | Gibt eine Kopie von `texto` zurück, in der alle Zeichen in Kleinbuchstaben umgewandelt sind. |
| `inline std::string aMayusculas(const std::string & texto)` | Gibt eine Kopie von `texto` zurück, in der alle Zeichen in Großbuchstaben umgewandelt sind. |
| `inline const char * nombreTipoAccion(TipoAccionJuego tipo)` | Gibt den textuellen Namen des Aktionstyps zurück: `digital`, `eje1d` oder `eje2d`. |
| `inline bool tipoAccionDesdeNombre(const std::string & texto,TipoAccionJuego & out)` | Interpretiert einen Aktionstypnamen ohne Unterscheidung von Groß- und Kleinschreibung (akzeptiert Aliase wie `button`, `axis1d` oder `2d`) und schreibt ihn in `out`. Gibt `false` zurück, wenn der Name nicht erkannt wird. |
| `inline const char * nombreDispositivoEntrada(DispositivoEntrada disp)` | Gibt den textuellen Namen des Geräts zurück: `teclado`, `mouse_boton`, `mouse_eje`, `gamepad_boton`, `gamepad_eje` oder `tactil_virtual`. |
| `inline bool dispositivoEntradaDesdeNombre(const std::string & texto,DispositivoEntrada & out)` | Interpretiert einen Gerätenamen ohne Unterscheidung der Groß- und Kleinschreibung (akzeptiert englische Aliase wie `keyboard`, `mouse`, `gamepad` oder `touch`) und schreibt ihn in `out`. Gibt `false` zurück, wenn er nicht erkannt wird. |

## [`Input/AtajosEditor.h`](../../FunshiEngineGL/src/Input/AtajosEditor.h)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `inline bool debeGuardar(bool campoDeTextoActivo)` | Gibt an, ob das Speichern-Tastenkürzel des Editors ausgeführt werden soll; gibt immer `true` zurück, unabhängig davon, ob ein Textfeld aktiv ist. |
| `inline bool cedeAlCampoDeTexto(bool campoDeTextoActivo)` | Gibt an, ob die Tastenkürzel für Rückgängig und Wiederholen an das Textfeld abgegeben werden sollen; gibt `true` zurück, wenn ein Textfeld aktiv ist. |

## [`Input/EditorInput.h`](../../FunshiEngineGL/src/Input/EditorInput.h)

### `class EditorInput`

Eingabeverwaltung des Editors auf Basis von GLFW: übersetzt Tastatur-, Maus- und Mausradereignisse in Editoraktionen (konfigurierbare Tastenkürzel, Gizmo, Rückgängig, Auswahl, Simulation), hält den Zustand der Kamerabewegungstasten und der Navigation mit Rechtsklick, Orbit und Verschieben und leitet die Eingabe an die Skripte weiter. Fragt einen `IEstadoInterfaz` ab, um zu erfahren, ob Tastatur oder Maus zu einem Widget gehören; es gibt eine einzige Instanz, auf die die statischen Callbacks umleiten.

| Funktion | Beschreibung |
|---|---|
| `EditorInput(GameScene * escena,ApplicationStateMachine * maquina,OrquestadorEstadoGUI * orquestador,IEstadoInterfaz * estadoInterfaz=nullptr)` | Speichert die Szene, die Zustandsmaschine, den Orchestrator und die optionale Oberfläche und registriert die Instanz als Ziel der statischen Callbacks. |
| `~EditorInput()` | Hebt den Zeiger auf die globale Instanz auf, wenn er auf dieses Objekt zeigt. |
| `void registrarCallbacks(GLFWwindow * window)` | Registriert im GLFW-Fenster die statischen Callbacks für Tastatur, Cursorposition, Maustasten und Mausrad. Muss vor der Initialisierung des GLFW-Backends von ImGui aufgerufen werden, damit dieses sie verkettet. |
| `void aplicarMovimiento(float deltaTime)` | Protokolliert den Zustand der Tastaturerfassung und bewegt, wenn man sich im Editor außerhalb des Spielmodus befindet, ohne Tastaturerfassung, ohne Orbit und mit ausgeblendeter Oberfläche oder gehaltenem Rechtsklick, die Viewport-Kamera gemäß den aktiven Tasten. Kombiniert die Richtungen zu einem normalisierten Vektor (in 2D bewegen vorwärts und rückwärts in Y) und skaliert ihn mit `deltaTime` und der Bewegungsempfindlichkeit. |
| `void aplicarModoCursor(GLFWwindow * window)` | Berechnet, ob der Cursor ausgeblendet werden soll (Skripte, die ihn im Spiel sperren, Navigation mit Rechtsklick oder freier Cursor bei ausgeblendeter Oberfläche), und wendet `GLFW_CURSOR_DISABLED` oder `GLFW_CURSOR_NORMAL` an; beim Moduswechsel verwirft sie die akkumulierten Deltas. Im Spiel liest sie außerdem Gamepad 1 und leitet es an die Skripte weiter. |
| `void descartarDeltaLook()` | Markiert das nächste Mausereignis als initial, damit es keine Blickverschiebung erzeugt. |
| `void setAccionGuardar(std::function<void ()> accion)` | Speichert die Funktion, die mit dem Tastenkürzel zum Speichern des Projekts ausgeführt wird. |
| `void setEnEspacioEscena(std::function<bool ()> consulta)` | Speichert die Funktion, die angibt, ob sich der Editor im Arbeitsbereich Szene befindet; ohne sie wird dies angenommen. |
| `void setModoSoloJuego(bool activo)` | Aktiviert oder deaktiviert den reinen Spielmodus, in dem alle Tastenkürzel des Editors ignoriert und die Tasten nur an die Skripte weitergeleitet werden. |
| `bool esModoSoloJuego() const` | Gibt `true` zurück, wenn der Nur-Spiel-Modus aktiv ist. |
| `void setMapaAtajos(const MapaAtajosEditor & mapa)` | Ersetzt die Tastenkürzelzuordnung des Editors und gibt alle Bewegungstasten der Kamera frei. |
| `const MapaAtajosEditor & getMapaAtajos() const` | Gibt die verwendete Tastenkürzel-Zuordnung des Editors zurück. |
| `void deshacer()` | Macht den letzten Befehl des Editors rückgängig und zeigt in der Statusleiste an, was rückgängig gemacht wurde oder dass nichts rückgängig zu machen war; tut im Spielmodus nichts. |
| `void rehacer()` | Stellt den zuletzt rückgängig gemachten Befehl wieder her und zeigt in der Statusleiste an, was wiederhergestellt wurde oder dass nichts wiederherzustellen war; tut im Spielmodus nichts. |
| `void eliminarSeleccion()` | Löscht die Auswahl über rückgängig machbare Befehle: mit aktivem Tilemap-Pinsel und ausgewählten Zellen werden diese Tiles gelöscht; andernfalls werden die ausgewählten Objekte ohne ihre Nachkommen entfernt (in einem `ComandoAgrupado` gruppiert, wenn es mehrere sind) und in der Statusleiste gemeldet. Tut im Spielmodus nichts. |
| `void seleccionarAnterior()` | Wählt im Hierarchiebaum das sichtbare Objekt vor dem ausgewählten aus; tut im Spielmodus nichts. |
| `void seleccionarTodo()` | Wählt alle sichtbaren Objekte des Hierarchiebaums außer der Wurzel aus; tut im Spielmodus nichts. |
| `EstadoOrbita estadoOrbita() const` | Gibt einen `EstadoOrbita` mit dem aktiven Orbit, dem aktuellen Radius und dem minimalen und maximalen Radius von `CameraComponent` zurück. |
| `static void teclado_callback(GLFWwindow * window,int key,int scancode,int action,int mods)` | Statischer GLFW-Tastatur-Callback: leitet das Ereignis an `onKey` der aktiven Instanz weiter, falls vorhanden. |
| `static void mouse_callback(GLFWwindow * window,double xpos,double ypos)` | Statischer GLFW-Callback für die Cursorposition: leitet das Ereignis an `onMouse` der aktiven Instanz weiter. |
| `static void mouse_button_callback(GLFWwindow * window,int button,int action,int mods)` | Statischer GLFW-Callback für Maustasten: leitet das Ereignis an `onMouseButton` der aktiven Instanz weiter. |
| `static void scroll_callback(GLFWwindow * window,double xoffset,double yoffset)` | Statischer GLFW-Callback für das Mausrad: leitet das Ereignis an `onScroll` der aktiven Instanz weiter. |
| `void onKey(GLFWwindow * window,int key,int scancode,int action,int mods)` | Verarbeitet eine Taste: leitet sie an die Skripte weiter und löst außerhalb des reinen Spielmodus gemäß der Tastenkürzelbelegung Escape, freien Cursor, Speichern, Rückgängig, Wiederherstellen, Löschen, Auswählen, Simulationstasten, Achsenführungen, Oberfläche umschalten sowie Operation oder Raum des Gizmos auf. Außerdem registriert sie die Bewegungstasten der Kamera und passt mit Vorwärts und Rückwärts den Orbitradius an. |
| `void onMouseButton(GLFWwindow * window,int button,int action,int mods)` | Verarbeitet eine Maustaste: im Spiel gibt Strg plus Rechtsklick den Cursor frei; die Taste wird an die Skripte weitergeleitet, sofern sie sich nicht über der nativen Oberfläche befindet; mit der linken Taste im Schwenkmodus wird das Schwenken gestartet oder, wenn nicht gezogen wurde, eine Auswahl per Klick angefordert; mit der rechten wird Orbit oder Navigation gestartet, und beim Loslassen ohne Ziehen wird das Kontextmenü des Viewports geöffnet. |
| `void onMouse(GLFWwindow * window,double xpos,double ypos)` | Verarbeitet die Cursorbewegung: leitet sie im Spiel oder bei erfasstem Cursor an die Skripte weiter, berechnet das Delta zur vorherigen Position und schwenkt je nach Zustand die Ansichtsebene, lässt die Kamera kreisen oder aktualisiert ihren Yaw und Pitch; in 2D-Projekten wird die Kamera nicht gedreht. |
| `void onScroll(GLFWwindow * window,double xoffset,double yoffset)` | Verarbeitet das Mausrad im Szenenbereich außerhalb des Spielmodus: in 2D wird mit `Zoom2D` orthografisch gezoomt, und während des Orbits wird der Radius pro Schritt um 1 % geändert und die Kamera entlang der Radiusgeraden verschoben. |
| `bool dentroDelEditor() const` | Gibt laut Orchestrator `true` zurück, wenn die Editor-Tasten wirken sollen; ohne Orchestrator, wenn sich der Zustandsautomat im Bearbeitungsmodus befindet. |
| `bool modoJuegoActivo() const` | Gibt `true` zurück, wenn der Orchestrator angibt, dass der Spielmodus aktiv ist. |
| `bool enEspacioEscena() const` | Gibt das Ergebnis der Abfrage des Bereichs Escena zurück oder `true`, wenn keine konfiguriert wurde. |
| `void limpiarMovimientoCamara()` | Markiert die sechs Bewegungstasten der Kamera als losgelassen. |
| `void limpiarNavegacionTransitoria()` | Bricht die laufende Navigation ab: freier Cursor, Rechtsklick, Orbit und Schwenken mit links; lässt die Bewegungstasten los und verwirft das Blick-Delta. |
| `bool capturaTeclado() const` | Gibt `true` zurück, wenn die injizierte Oberfläche die Tastatur hält; ohne Oberfläche gibt sie `false` zurück. |
| `bool capturaMouse() const` | Gibt `true` zurück, wenn die injizierte Oberfläche die Maus hält; ohne Oberfläche gibt sie `false` zurück. |
| `std::string motivoCaptura() const` | Gibt den von der Oberfläche gemeldeten Grund für die Tastaturerfassung zurück oder `sin captura`, wenn keine Oberfläche vorhanden ist. |
| `void trazarCapturaDeTeclado() const` | Schreibt den Zustand der Tastaturerfassung, ihren Grund und den Zustand der Anwendung auf die Standardausgabe, wenn sie sich ändern; Änderungen des Grundes ohne Änderung der Erfassung werden höchstens alle 0,25 s protokolliert. |

## [`Input/EditorInput.cpp`](../../FunshiEngineGL/src/Input/EditorInput.cpp)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `std::string nombreDeEstado(const ApplicationStateMachine * appState)` | Gibt einen lesbaren Namen des Zustands der Anwendungszustandsmaschine zurück (`menu`, `edicion`, `depuracion`, `juego` oder `salida`) oder `desconocido`, wenn der Zeiger null ist; wird in den Traces der Tastaturerfassung verwendet. |

## [`Input/EditorInputDetalle.h`](../../FunshiEngineGL/src/Input/EditorInputDetalle.h)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `void trazarTeclaDescartada(const char * tecla,const std::string & motivo)` | Schreibt auf die Standardausgabe, dass die angegebene Taste verworfen wurde, und den Grund. |

## [`Input/EstadoOrbita.h`](../../FunshiEngineGL/src/Input/EstadoOrbita.h)

### `struct EstadoOrbita`

Daten des Kameraorbits des Editors, die die Eingabe an die GUI übergibt: ob er aktiv ist, der aktuelle Radius sowie der minimal und maximal zulässige Radius.

## [`Input/IEstadoInterfaz.h`](../../FunshiEngineGL/src/Input/IEstadoInterfaz.h)

### `class IEstadoInterfaz`

Schnittstelle, die den Eingabemodulen mitteilt, ob die grafische Oberfläche Tastatur oder Maus hält (Textfeld in Bearbeitung, modales Popup oder fokussiertes Widget), und den Grund der Erfassung. Ermöglicht es `EditorInput`, Entscheidungen zu treffen, ohne von der GUI-Bibliothek abzuhängen.

| Funktion | Beschreibung |
|---|---|
| `virtual ~IEstadoInterfaz() = default` | Virtueller Standarddestruktor. |
| `virtual bool capturaTeclado() const = 0` | Rein virtuelle Methode, die `true` zurückgibt, wenn die Taste zu einem Widget der Oberfläche und nicht zum Editor gehört. |
| `virtual bool capturaMouse() const = 0` | Rein virtuelle Methode, die `true` zurückgibt, wenn der Klick oder das Mausrad zu einem Widget der Oberfläche gehört. |
| `virtual std::string motivoCapturaTeclado() const = 0` | Rein virtuelle Methode, die einen lesbaren Grund der Tastaturerfassung für das Log zurückgibt oder `sin captura`, wenn keine vorliegt. |

## [`Input/InputScripts.h`](../../FunshiEngineGL/src/Input/InputScripts.h)

### `class InputScripts`

Aus den Spielskripten abfragbarer Eingabezustand ohne Abhängigkeit von GLFW in seiner Schnittstelle: Tasten, Maustasten und ihr Bewegungsdelta, Standard-Gamepad mit 15 Buttons und 6 Achsen, virtuelle Touch-Steuerelemente und physische Berührungen. Erkennt pro Frame Flanken für Drücken und Loslassen, unterstützt simulierte Aktionen und wertet die semantischen Aktionen seiner `MapaAccionesJuego` aus.

| Funktion | Beschreibung |
|---|---|
| `void onKey(int key,int action)` | Registriert ein Tastenereignis mit GLFW-Code: mit `action` 1 wird die Taste als gehalten markiert und, falls sie es noch nicht war, die Drückflanke und die zuletzt gedrückte Taste; mit 0 wird sie losgelassen und die Loslassflanke markiert. Negative Codes werden ignoriert. |
| `void onMouseMove(double x,double y)` | Akkumuliert das Maus-Delta gegenüber der vorherigen Position. Die erste Position nach der Initialisierung oder solange noch Frames ignoriert werden sollen, wird nur als Referenz gespeichert. |
| `void inyectarDeltaMouse(float dx,float dy)` | Addiert `dx` und `dy` zum akkumulierten Maus-Delta, ohne über die Cursorposition zu gehen. |
| `void onMouseButton(int button,int action)` | Registriert ein Maustastenereignis (0 links, 1 rechts, 2 Mitte): aktualisiert den Haltezustand und die Flanken und speichert den Namen als zuletzt gedrückte Taste. Tasten außerhalb des Bereichs werden ignoriert. |
| `void actualizarGamepad(const unsigned char * botones,int numBotones,const float * ejes,int numEjes)` | Aktualisiert den Gamepad-Zustand anhand einer Momentaufnahme von bis zu 15 Buttons und 6 Achsen, berechnet die Flanken der Buttons und speichert den soeben gedrückten Button mit dem Präfix `GP_` als letzte Taste. |
| `void inyectarTactilVirtual(const std::string & id,float valor)` | Setzt den Wert eines virtuellen Touch-Steuerelements; ein Wert 0 entfernt es. Wechselt es von 0 auf einen anderen Wert, wird die Kennung als zuletzt gedrückte Taste registriert. |
| `void limpiarTactilVirtual()` | Entfernt alle Werte virtueller Touch-Steuerelemente. |
| `void onToque(int pointerId,int accion,float x,float y)` | Registriert ein Touch-Zeigerereignis (0 drücken, 1 bewegen, 2 loslassen, 3 abbrechen) in der Liste der aktiven Berührungen; eine im selben Frame gedrückte und losgelassene Berührung bleibt bis `avanzarFrame` erhalten. |
| `const std::vector<ToqueUI> & toquesActivos() const` | Gibt die Liste der aktiven physischen Berührungen zurück. |
| `void inyectarAccionSimulada(const std::string & nombre,bool activa,float valorX=1.0f,float valorY=0.0f)` | Injiziert den Wert einer semantischen Aktion, der Vorrang vor den Bindings hat, solange sie aktiv ist; ist `activa` `false` und sind beide Werte 0, wird sie entfernt. |
| `void limpiarAccionesSimuladas()` | Entfernt alle simulierten Aktionen. |
| `void descartarDeltaMouse()` | Setzt das akkumulierte Maus-Delta zurück und bewirkt, dass die nächste Position nur als Referenz verwendet wird. |
| `void avanzarFrame()` | Schließt den Frame ab: speichert den Aktivzustand jeder Aktion, um im nächsten Frame Flanken zu erkennen, löscht die Flanken von Tasten, Maus und Gamepad, entfernt losgelassene Berührungen und setzt das Mausdelta und die zuletzt gedrückte Taste zurück. Muss einmal pro Spielframe aufgerufen werden. |
| `bool sostiene(const std::string & tecla) const` | Gibt `true` zurück, wenn die Taste mit diesem Namen gehalten wird; `false`, wenn der Name nicht existiert. |
| `bool presionada(const std::string & tecla) const` | Gibt `true` zurück, wenn die Taste mit diesem Namen in diesem Frame gedrückt wurde. |
| `bool soltada(const std::string & tecla) const` | Gibt `true` zurück, wenn die Taste mit diesem Namen in diesem Frame losgelassen wurde. |
| `bool botonMouseSostiene(int boton) const` | Gibt `true` zurück, wenn die Maustaste gehalten wird; `false`, wenn der Index außerhalb des Bereichs liegt. |
| `bool botonMousePresionado(int boton) const` | Gibt `true` zurück, wenn die Maustaste in diesem Frame gedrückt wurde. |
| `bool botonMouseSoltado(int boton) const` | Gibt `true` zurück, wenn die Maustaste in diesem Frame losgelassen wurde. |
| `float deltaMouseX() const` | Gibt die im Bild akkumulierte horizontale Mausbewegung zurück. |
| `float deltaMouseY() const` | Gibt die im Bild akkumulierte vertikale Mausbewegung zurück. |
| `bool gamepadBotonSostiene(const std::string & nombre) const` | Gibt `true` zurück, wenn die Gamepad-Taste mit diesem Namen (akzeptiert das Präfix `GP_` und Aliase wie `RB`, `LB`, `L3`, `R3`) gedrückt gehalten wird. |
| `float gamepadEje(const std::string & nombre) const` | Gibt den Wert der Gamepad-Achse mit diesem Namen zurück (akzeptiert das Präfix `GP_` und Aliase wie `LX`, `RY`, `LT`, `RT`) oder 0, wenn sie nicht erkannt wird. |
| `float tactilVirtual(const std::string & id) const` | Gibt den Wert des virtuellen Touch-Steuerelements zurück oder 0, wenn es keinen Wert hat. |
| `const std::string & ultimaTeclaPresionada() const` | Gibt den Namen der zuletzt im aktuellen Frame gedrückten Taste, Schaltfläche oder des zuletzt gedrückten Steuerelements zurück oder eine leere Zeichenkette. |
| `MapaAccionesJuego & mapaAcciones()` | Gibt die Aktionszuordnung des Projekts zur Bearbeitung zurück. |
| `const MapaAccionesJuego & mapaAcciones() const` | Gibt die Aktionszuordnung des Projekts schreibgeschützt zurück. |
| `bool accionActiva(const std::string & nombre) const` | Gibt `true` zurück, wenn die Aktion in diesem Frame aktiv ist. |
| `bool accionPresionada(const std::string & nombre) const` | Gibt `true` zurück, wenn die Aktion in diesem Frame gegenüber dem vorherigen aktiv geworden ist. |
| `bool accionSoltada(const std::string & nombre) const` | Gibt `true` zurück, wenn die Aktion in diesem Frame gegenüber dem vorherigen nicht mehr aktiv ist. |
| `float accionValor(const std::string & nombre) const` | Gibt den X-Wert der Aktion zurück (1 oder 0 für digitale, Achsenwert für `Eje1D`). |
| `void accionEje2D(const std::string & nombre,float & outX,float & outY) const` | Schreibt die Komponenten des Aktionswerts in `outX` und `outY`. |
| `void fijarCursorBloqueado(bool bloqueado)` | Registriert, ob die Skripte das Einfangen des Cursors anfordern; beim Aktivieren wird das akkumulierte Delta verworfen und die Bewegung der folgenden 3 Bilder ignoriert. |
| `bool cursorBloqueado() const` | Gibt `true` zurück, wenn die Skripte das Einfangen des Cursors angefordert haben. |
| `static int codigoDe(const std::string & tecla)` | Gibt den GLFW-Tastencode für einen Tastennamen zurück (eine einzelne Ziffer wird ebenfalls akzeptiert) oder -1, wenn der Name nicht existiert. |
| `static std::string nombreDe(int codigo)` | Gibt den einem GLFW-Code entsprechenden Tastennamen zurück oder eine leere Zeichenkette, wenn er nicht in der Tabelle steht. |
| `void reset()` | Setzt den gesamten transienten Zustand zurück (Tasten, Schaltflächen, Achsen, Touch-Punkte, Berührungen, simulierte Aktionen, Flanken, Cursor und Deltas), wobei die Aktionszuordnung erhalten bleibt. |
| `ValorAccionEvaluada evaluarAccionInterna(const std::string & nombre) const` | Wertet eine Aktion nach Namen aus: ist eine simulierte Aktion aktiv, wird deren Wert zurückgegeben; andernfalls wird sie in der Zuordnung gesucht und mit einem Adapter über den aktuellen Zustand ausgewertet. Gibt einen inaktiven Wert zurück, wenn die Aktion nicht existiert. |
| `static int indiceMouseBoton(const std::string & codigo)` | Wandelt einen Maustastencode (`MOUSE_LEFT`, `LEFT`, `0`, `MOUSE_<n>` usw.) in seinen Index um oder in -1, wenn er ungültig ist. |
| `static int indiceGamepadBoton(const std::string & codigo)` | Wandelt einen Gamepad-Tastennamen mit dem Präfix `GP_` und optionalen Aliasnamen in seinen Index von 0 bis 14 um oder in -1, wenn er nicht erkannt wird. |
| `static int indiceGamepadEje(const std::string & codigo)` | Wandelt einen Gamepad-Achsennamen mit dem Präfix `GP_` und optionalen Aliasnamen in seinen Index von 0 bis 5 um oder in -1, wenn er nicht erkannt wird. |

### `struct InputScripts::ToqueUI`

Aktive physische Berührung für die Oberfläche: Kennung des Zeigers, Position und ob sie gehalten wird, in diesem Frame gedrückt oder in diesem Frame losgelassen wurde.

### `struct InputScripts::EstadoBoton`

Zustand eines Buttons oder einer Taste: ob er gehalten wird und ob in diesem Frame eine Drück- oder Loslassflanke auftrat.

### `struct InputScripts::AccionSimulada`

Eingespeister Wert einer simulierten Aktion: ob sie aktiv ist, und ihre X- und Y-Komponente.

## [`Input/InputScripts.cpp`](../../FunshiEngineGL/src/Input/InputScripts.cpp)

### `struct InputScripts::evaluarAccionInterna::FuenteInput`

Lokaler Adapter von `evaluarAccionInterna`, der den Zustand eines `InputScripts` mit der Quellschnittstelle bereitstellt, die `MapaAccionesJuego::evaluar` erwartet: Tasten, Buttons und Achsen von Maus und Gamepad sowie virtuelle Touch-Steuerelemente.

| Funktion | Beschreibung |
|---|---|
| `bool teclaActiva(const std::string & codigo) const` | Gibt zurück, ob die Taste mit diesem Namen gehalten wird. |
| `bool mouseBotonActivo(const std::string & codigo) const` | Gibt zurück, ob die durch den Code angegebene Maustaste gehalten wird. |
| `float mouseEjeValor(const std::string & codigo) const` | Gibt das horizontale Maus-Delta für `MOUSE_X`, `DELTA_X` oder `X` zurück, das vertikale für `MOUSE_Y`, `DELTA_Y` oder `Y` und 0 für jeden anderen Code. |
| `bool gamepadBotonActivo(const std::string & codigo) const` | Gibt zurück, ob die Gamepad-Taste mit diesem Namen gedrückt gehalten wird. |
| `float gamepadEjeValor(const std::string & codigo) const` | Gibt den Wert der Gamepad-Achse mit diesem Namen zurück. |
| `float tactilVirtualValor(const std::string & codigo) const` | Gibt den Wert des virtuellen Touch-Steuerelements mit dieser Kennung zurück. |

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `const std::unordered_map<std::string,int> & tablaTeclas()` | Gibt die statische Tabelle zurück, die Tastennamen (Buchstaben, `SPACE`, Pfeiltasten, Funktionstasten, Ziffernblock, Modifikatoren und Ziffern `D0` bis `D9`) ihren GLFW-Tastencodes zuordnet. |
| `const std::unordered_map<int,std::string> & tablaCodigosATecla()` | Gibt die statische Umkehrtabelle von `tablaTeclas` zurück, von Tastencode zu Name, die bei der ersten Verwendung aufgebaut wird. |
| `std::string normalizarCodigo(const std::string & codigo)` | Gibt eine Kopie des Codes zurück, in der alle Zeichen in Großbuchstaben stehen. |
| `std::string nombreBotonMouse(int button)` | Gibt den Namen einer Maustaste zurück: `MOUSE_LEFT`, `MOUSE_RIGHT`, `MOUSE_MIDDLE` oder `MOUSE_<n>` für die übrigen. |
