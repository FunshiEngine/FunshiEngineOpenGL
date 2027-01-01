# API-Referenz — Principal

[Español](Principal.md) · [English](Principal.en.md) · [Português](Principal.pt.md) · [Русский](Principal.ru.md) · **Deutsch** · [日本語](Principal.ja.md)

Dateien der Wurzel des Quellcodes: der Einstiegspunkt der ausführbaren Datei und die Phasen Start, Konfiguration der Oberfläche, Hauptschleife und Beenden des Editors, zusammen mit dem GLFW-Fenster samt OpenGL-Kontext und der globalen Frame-Uhr. Sie orchestrieren die geordnete Erstellung und Zerstörung von Fenster, GUI, Szene, Skripten und Mods.

Jede Datei von `FunshiEngineGL/src/` wird mit ihren Klassen, Structs, Unions und Enums aufgeführt; unter jedem Typ listet eine Tabelle alle seine Memberfunktionen. Funktionen, die zu keinem Typ gehören (frei, auf Namespace-Ebene oder dateiintern), stehen am Ende jeder Datei.

## [`EngineTime.h`](../../FunshiEngineGL/src/EngineTime.h)

### `struct RelojCuadros`

Berechnung der Uhr pro Frame aus Zeitpunkten in Sekunden, getrennt von der Systemuhr, damit sie mit gewählten Zeitpunkten getestet werden kann. Sie speichert den Zeitpunkt des letzten Frames und den Beginn des FPS-Fensters als `double`, damit das Delta in langen Sitzungen seine Auflösung behält, und liefert das Delta und die FPS als `float`.

| Funktion | Beschreibung |
|---|---|
| `void iniciar(double ahora)` | Nimmt `ahora` als letzten Frame und Beginn des FPS-Fensters und setzt den Frame-Zähler und die FPS auf null. |
| `void avanzar(double ahora)` | Schreitet einen Frame voran: Das Delta ist `ahora` minus der letzte Frame, und wenn das FPS-Fenster mindestens eine Sekunde dauert, werden die FPS als Frames geteilt durch seine Dauer neu berechnet und das Fenster neu gestartet. |
| `double restante(int fpsObjetivo,double ahora) const` | Gibt die Sekunden zurück, die zu `ahora` noch fehlen, um einen Frame der Dauer `1/fpsObjetivo` ab dem letzten Frame zu vervollständigen; negativ, wenn sie bereits vergangen ist. |

### `class Time`

Globale Uhr der Engine mit statischem Zustand: misst die Zeit zwischen Frames, berechnet die pro Sekunde gemittelten FPS und begrenzt die Bildrate, indem sie den Thread schlafen legt. Verwendet von der Hauptschleife des Editors und des exportierten Spiels. Der Zustand liegt in einem statischen `RelojCuadros`.

| Funktion | Beschreibung |
|---|---|
| `static void start()` | Initialisiert die Uhr, wobei die aktuelle Zeit als Referenz für den letzten Frame und die FPS-Messung dient, und setzt den Framezähler und die FPS auf null. |
| `static void update()` | Schaltet die Uhr mit der aktuellen Zeit über `RelojCuadros::avanzar` um einen Frame weiter: Das Delta ist die seit dem vorherigen Frame vergangene Zeit, und wenn das FPS-Fenster mindestens eine Sekunde dauert, werden die FPS als Frames geteilt durch seine Dauer neu berechnet. |
| `static float getDeltaTime()` | Gibt die Zeit des letzten Frames in Sekunden zurück, mit einem Minimum von 0.0001, um Divisionen durch null zu vermeiden. |
| `static float getFPS()` | Gibt die im letzten Ein-Sekunden-Fenster berechneten FPS zurück. |
| `static void limitFPS(int targetFPS)` | Ist `targetFPS` positiv, schläft der aktuelle Thread die verbleibende Zeit bis zum Erreichen der Ziel-Frame-Dauer (mit einer halben Millisekunde Spielraum) und ruft dann `update` auf; bei nicht positivem `targetFPS` geschieht nichts. |

## [`EngineTime.cpp`](../../FunshiEngineGL/src/EngineTime.cpp)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `double tiempoActualSegundos()` | Gibt die aktuelle Zeit in Sekunden zurück: Unter Android wird sie mit `std::chrono::steady_clock` ab dem ersten Aufruf gemessen, auf den übrigen Plattformen wird `glfwGetTime()` zurückgegeben. |

## [`MainArranque.cpp`](../../FunshiEngineGL/src/MainArranque.cpp)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `static std::string redirigirSalidaALog(char * argv0)` | Leitet `stdout` und `stderr` in eine im Anhängemodus geöffnete Datei `FunshiEngineGL_<fechaUTC>.log` um, wobei der Reihe nach die Kandidatenordner von `RutasLog` (Datenwurzel, Ordner der ausführbaren Datei und temporärer Ordner) probiert und bei Bedarf erstellt werden. Schreibt einen Start-Header und gibt den Pfad des Logs zurück oder eine leere Zeichenkette, wenn es in keinem davon erstellt werden konnte. |
| `static void registrarExcepcionNoCapturada()` | Handler für `std::terminate`: Ermittelt die aktuelle Ausnahme (Typ, Meldung und Stacktrace, falls `RuntimeException`), registriert sie einmalig als kritisches Ereignis in `RegistroDiagnosticos`, leert `std::cout` und `stdout`, damit die letzten Zeilen des Logs nicht verloren gehen, gibt sie auf `stderr` aus und bricht den Prozess mit `std::abort` ab. |

## [`MainDetalle.h`](../../FunshiEngineGL/src/MainDetalle.h)

### `struct ArgumentosEditor`

Argumente und Ergebnis der Phase vor dem Erstellen des Fensters: über die Befehlszeile angefordertes Projekt, Pfad der geöffneten `.fnep`, Fehler bei ihrer Auflösung, Pfad der Logdatei und ob der Prozess als exportiertes Spiel startet.

### `struct ContextoEditor`

Zwischen den Editorphasen (`configurarGUI`, `ejecutarBucle` und `cerrarEditor`) geteilter Kontext: Zeiger auf das Fenster, den `GUIManager`, die Szene, das Menü, die Dateipanels, die Eingabe, die Konfiguration, die Projektverwaltung, das aktuelle Projekt, die geladenen Mods und die Startargumente sowie das FPS-Limit und ob das OpenGL-Backend von ImGui initialisiert wurde.

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `int prepararArranque(int argc,char * argv[],ArgumentosEditor & a)` | Erste Phase des Starts: führt mit CEF die Rolle des Unterprozesses aus oder initialisiert die Web-Engine, installiert den Handler für nicht abgefangene Ausnahmen, registriert den Hauptthread, interpretiert `--proyecto`, `--juego` oder einen `.fnep`-Pfad, erkennt das Manifest `JuegoExportado.json` und leitet die Ausgabe in das Log um. Gibt einen Exit-Code größer oder gleich 0 zurück, wenn der Prozess dort enden soll, oder -1, wenn der Start fortgesetzt wird. |
| `void configurarGUI(ContextoEditor & c)` | Konfigurationsphase der Oberfläche: erstellt den ImGui-Kontext, lädt die Schriftarten und die Skalierung, abonniert beim Editor-Ereignisbus die Handler für Erscheinungsbild, Sprache, Skalierung, Fenster, Empfindlichkeit, Lautstärke, Tastenkürzel, Zurücksetzen der Konfiguration und verschobene Dateien, initialisiert die GLFW- und OpenGL-Backends von ImGui, verbindet das Szenenpanel mit dem Projektmanager und lädt die Szene des geöffneten Projekts. |
| `void ejecutarBucle(ContextoEditor & c)` | Hauptschleife des Editors bis zum Schließen des Fensters: verarbeitet Ereignisse und den lokalen Steuerkanal, begrenzt die FPS, wendet die Kamerabewegung an, spiegelt den Zustand des Orchestrators in der Szene, aktualisiert Szene und Mods, verwaltet den Übergang zwischen Startmenü und Editor, zeichnet die Panels und Arbeitsbereiche mit ImGui, rendert und präsentiert den Frame. |
| `int cerrarEditor(ContextoEditor & c)` | Abschlussphase: speichert das Projekt, entlädt die Skripte und fährt die JVM herunter, entlädt die Mods, wartet auf die asynchronen Speichervorgänge und fährt den Thread-Pool herunter, zerstört Eingabe, Szene und GUI in umgekehrter Reihenfolge ihrer Erstellung, fährt CEF, ImGui und das Grafik-Backend herunter, beendet GLFW und beendet den Prozess mit `std::_Exit(0)`. |

## [`Ventana.h`](../../FunshiEngineGL/src/Ventana.h)

### `class Ventana`

Auf GLFW implementiertes Hauptfenster der Engine (unter Android delegiert es an das Grafik-Backend). Erzeugt den OpenGL-Kontext, verwaltet Auflösung, Vollbild und Vsync und erfasst oder stellt seinen Zustand wieder her; der Zugriff erfolgt als im Konstruktor registrierte einzige Instanz.

| Funktion | Beschreibung |
|---|---|
| `Ventana()` | Konstruktor: registriert diese Instanz als globale Instanz von `Ventana`. |
| `~Ventana()` | Destruktor: zerstört das GLFW-Fenster, falls vorhanden (außerhalb von Android), und hebt die globale Instanz auf, wenn sie auf dieses Objekt zeigt. |
| `static Ventana & getInstance()` | Gibt eine Referenz auf die globale Instanz von `Ventana` zurück; die Instanz muss zuvor erstellt worden sein. |
| `static Ventana * getInstanceOrNull()` | Gibt einen Zeiger auf die globale Instanz von `Ventana` zurück oder `nullptr`, wenn sie nicht existiert. |
| `GLFWwindow * getWindow()` | Gibt den Zeiger auf das GLFW-Fenster zurück oder `nullptr`, wenn es noch nicht erstellt wurde. |
| `int getWidth() const` | Gibt die aktuelle Breite des Framebuffers des Fensters in Pixeln zurück. |
| `int getHeight() const` | Gibt die aktuelle Höhe des Framebuffers des Fensters in Pixeln zurück. |
| `bool setResolucion(int ancho,int alto)` | Ändert die Auflösung auf `ancho` × `alto`: Im Vollbildmodus wird der primäre Monitor mit dieser Auflösung neu konfiguriert, im Fenstermodus wird die Größe des Fensters geändert. Gibt `false` zurück, wenn die Auflösung kleiner als 320 × 240 ist. |
| `bool setPantallaCompleta(bool activo)` | Aktiviert oder deaktiviert den Vollbildmodus auf dem primären Monitor: Beim Aktivieren werden Position und Größe des Fensters gespeichert und der Videomodus des Monitors verwendet; beim Deaktivieren werden sie wiederhergestellt. Gibt `true` zurück. |
| `bool esPantallaCompleta() const` | Gibt an, ob sich das Fenster im Vollbildmodus befindet. |
| `bool setVsync(bool activo)` | Speichert die Einstellung für die vertikale Synchronisation und wendet sie mit `glfwSwapInterval` an, falls das Fenster existiert. Gibt `true` zurück. |
| `bool esVsync() const` | Gibt an, ob die vertikale Synchronisierung aktiviert ist. |
| `EstadoVentana capturarEstado() const` | Gibt einen gültigen `EstadoVentana` mit der Auflösung, dem Modus, dem Vsync und, falls das Fenster existiert, der Angabe, ob es maximiert ist, sowie seiner tatsächlichen Position und Größe im Fenstermodus zurück. |
| `void restaurarEstado(const EstadoVentana & estado)` | Wendet einen gültigen `EstadoVentana` an: Stellt Position und Größe des Fensters wieder her (oder maximiert es), ändert den Vollbildmodus und die Auflösung, falls sie abweichen, und wendet VSync an. Ignoriert ungültige Zustände. |
| `int initVentana(const std::string & titulo="FunshiEngineGL",bool cargarIconoEditor=true)` | Initialisiert GLFW und erstellt das Fenster mit OpenGL-Core-Kontext, wobei zuerst 4.3, dann 3.3 und zuletzt 3.3 ohne MSAA versucht wird; aktiviert den Kontext, wendet VSync und optional das Editor-Symbol an, lädt die OpenGL-Funktionen und protokolliert die Grafikfähigkeiten. Gibt 0 bei Erfolg oder -1 bei einem Fehler zurück; unter Android wird nur das Grafik-Backend initialisiert. |
| `void redimension(int ventanaWidthEjeX,int ventanaHeightEjeY)` | Aktualisiert die gespeicherte Breite und Höhe (auch die Größe im Fenstermodus, wenn nicht im Vollbild) und setzt den Viewport des Grafik-Backends auf die volle Größe. |

### `struct Ventana::EstadoVentana`

Serialisierbare Momentaufnahme des Fensterzustands: Auflösung, Position und Größe im Fenstermodus, Vollbild, maximiert, Vsync und ein Gültigkeits-Flag.

## [`Ventana.cpp`](../../FunshiEngineGL/src/Ventana.cpp)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `std::string directorioEjecutable()` | Gibt den Ordner der ausführbaren Datei mit abschließendem Trennzeichen zurück (über `GetModuleFileNameA` unter Windows oder `/proc/self/exe` unter Linux) oder eine leere Zeichenkette, wenn er nicht bestimmt werden kann. |
| `std::string ubicarLogoVentana()` | Sucht die Logodatei der Engine in den Ordnern `Imagenes/` neben der ausführbaren Datei, in übergeordneten Ebenen und relativ zum Arbeitsverzeichnis. Gibt den ersten existierenden Pfad zurück oder eine leere Zeichenkette. |
| `void aplicarIconoVentana(GLFWwindow * window)` | Lädt das Logo der Engine mit stb_image und weist es als Symbol des GLFW-Fensters zu; tut nichts unter macOS oder wenn das Logo nicht gefunden oder nicht dekodiert werden kann. |

## [`main.cpp`](../../FunshiEngineGL/src/main.cpp)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `static int EjecutarMotor(int argc,char * argv[])` | Einstiegspunkt der Engine: führt `prepararArranque` aus, erzeugt die `Ventana`, den `GUIManager`, die `GameScene`, die Editoreingabe und die Projektverwaltung, lädt die Konfiguration, ermittelt das Anfangsprojekt, erkennt und lädt die Mods und wendet die gespeicherten Einstellungen an. Anschließend verkettet er `configurarGUI`, `ejecutarBucle` und `cerrarEditor`; gibt -1 zurück, wenn das Fenster nicht erzeugt werden kann. |
