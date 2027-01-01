# API-Referenz — WebUI

[Español](WebUI.md) · [English](WebUI.en.md) · [Português](WebUI.pt.md) · [Русский](WebUI.ru.md) · **Deutsch** · [日本語](WebUI.ja.md)

Subsystem für im Spiel eingebettete HTML-Oberflächen. `WebUIRuntime` leitet an ein `IWebUIBackend` (CEF, Android-WebView oder Null) weiter, `VistasWebUI` verwaltet den Lebenszyklus der Ansichten der Szene, und `EstadoInterfaces` tauscht Zustand und JSON-Ausgabe mit den Seiten aus.

Jede Datei von `FunshiEngineGL/src/` wird mit ihren Klassen, Structs, Unions und Enums aufgeführt; unter jedem Typ listet eine Tabelle alle seine Memberfunktionen. Funktionen, die zu keinem Typ gehören (frei, auf Namespace-Ebene oder dateiintern), stehen am Ende jeder Datei.

## [`WebUI/BackendAndroidWebView.h`](../../FunshiEngineGL/src/WebUI/BackendAndroidWebView.h)

### `class BackendAndroidWebView`

Implementierung von `IWebUIBackend` für Android auf Basis der System-`android.webkit.WebView` über eine JNI-Brücke zur Activity; die WebView wird als natives Overlay angezeigt, ohne OpenGL-Textur. Speichert pro Ansicht den Pfad, den zuletzt übergebenen Zustand, die von JavaScript empfangene Ausgabe und die Größe; kompiliert auch auf dem Desktop mit der simulierten Brücke.

| Funktion | Beschreibung |
|---|---|
| `const char * nombre() const override` | Gibt den Namen des Backends zurück: `android_webview`. |
| `int ejecutarSubproceso(int argc,char ** argv) override` | Gibt -1 zurück: die Android-WebView startet keine Unterprozesse neu. |
| `bool inicializar(int argc,char ** argv) override` | Markiert das Backend als initialisiert und gibt `true` zurück. |
| `void bombear() override` | Tut nichts: Die Nachrichten der WebView verarbeitet die Android-Hauptschleife. |
| `bool cargar(VistaWebUI & vista,const std::string & rutaHtml,int ancho,int alto,std::string & error) override` | Registriert eine neue Ansicht mit einem internen Handle, dem Pfad des HTML und der Größe und lässt die `VistaWebUI` geladen. Gibt `false` mit dem Grund in `error` zurück, wenn der Pfad leer ist oder die Größe nicht positiv ist. |
| `void redimensionar(VistaWebUI & vista,int ancho,int alto) override` | Aktualisiert die gespeicherte Größe der Ansicht und die der `VistaWebUI`; ignoriert nicht positive Größen oder unbekannte Ansichten. |
| `void actualizar(VistaWebUI & vista,float deltaTime) override` | Tut nichts. |
| `void establecerEstado(VistaWebUI & vista,const std::string & jsonEstado) override` | Speichert das Zustands-JSON als zuletzt an die Ansicht übergebenen Zustand. |
| `std::string leerSalida(VistaWebUI & vista) override` | Gibt die von JavaScript für die Ansicht empfangene Ausgabe zurück und leert sie oder gibt eine leere Zeichenkette zurück, wenn keine vorhanden ist oder die Ansicht nicht existiert. |
| `std::uint64_t render(VistaWebUI & vista) override` | Gibt das Textur-Handle zurück, das die Ansicht bereits besitzt, ohne etwas hochzuladen: Die WebView wird als native Überlagerung gezeichnet. |
| `void ratonMover(VistaWebUI & vista,int x,int y) override` | Bewirkt nichts: die Eingabe empfängt die native WebView. |
| `void ratonBoton(VistaWebUI & vista,BotonRatonWebUI boton,bool abajo) override` | Bewirkt nichts: die Eingabe empfängt die native WebView. |
| `void ratonRueda(VistaWebUI & vista,float delta) override` | Bewirkt nichts: die Eingabe empfängt die native WebView. |
| `void tecla(VistaWebUI & vista,int codigo,bool abajo,bool repetir) override` | Tut nichts: Die Eingabe empfängt die native WebView. |
| `void foco(VistaWebUI & vista,bool activo) override` | Tut nichts. |
| `void descargar(VistaWebUI & vista) override` | Entfernt den internen Zustand der Ansicht und setzt sie auf eine leere `VistaWebUI` zurück. |
| `void apagar() override` | Entfernt alle registrierten Ansichten und markiert das Backend als nicht initialisiert. |
| `void registrarSalidaDesdeJni(void * handleInterno,const std::string & json)` | Speichert das per JNI empfangene JSON von `FunshiUI.salida` als Ausgabe der Ansicht mit diesem internen Handle, falls vorhanden. |

### `struct BackendAndroidWebView::EstadoVista`

Interner Zustand einer Ansicht der Android-WebView: Pfad des HTML, zuletzt übergebener JSON-Zustand, empfangene JSON-Ausgabe und Größe.

## [`WebUI/BackendCef.h`](../../FunshiEngineGL/src/WebUI/BackendCef.h)

### `class BackendCefWebUI`

Implementierung von `IWebUIBackend` auf CEF (Chromium Embedded Framework) mit Offscreen-Browsern: Jede Ansicht erhält ihren BGRA-Frame, der in RGBA umgewandelt und in eine Textur des Grafik-Backends hochgeladen wird. Die Nachrichtenschleife von CEF wird vom Hauptthread aus gepumpt, Zustand und Ausgabe werden per JavaScript mit `window.FunshiUI` ausgetauscht, und die CEF-Header bleiben hinter einem pimpl verborgen.

| Funktion | Beschreibung |
|---|---|
| `BackendCefWebUI()` | Erzeugt das Backend ohne internen Zustand. |
| `int ejecutarSubproceso(int argc,char ** argv) override` | Führt `CefExecuteProcess` mit den Argumenten des Prozesses aus. Gibt den Exit-Code zurück, wenn dieser Prozess ein Unterprozess von CEF ist, oder -1, wenn es der Hauptprozess ist. |
| `bool inicializar(int argc,char ** argv) override` | Initialisiert CEF einmal pro Prozess mit Offscreen-Rendering, externer Nachrichtenpumpe, ohne Sandbox und mit reiner Fehlerprotokollierung. Gibt `true` zurück, wenn es bereits initialisiert war oder initialisiert wurde, und `false`, wenn `CefInitialize` fehlschlug. |
| `void bombear() override` | Verarbeitet die anstehende Arbeit der CEF-Nachrichtenschleife mit `CefDoMessageLoopWork`, falls CEF initialisiert ist. |
| `const char * nombre() const override` | Gibt den Namen des Backends zurück: `cef`. |
| `bool cargar(VistaWebUI & vista,const std::string & rutaHtml,int ancho,int alto,std::string & error) override` | Erzeugt den internen Zustand und den Client der Ansicht und öffnet einen Offscreen-Browser mit 60 Frames pro Sekunde mit der `file://`-URL des HTML, wobei die Ansicht ohne Textur geladen bleibt. Gibt `false` mit dem Grund in `error` zurück, wenn CEF nicht initialisiert ist, der Pfad leer ist oder der Browser nicht erzeugt werden konnte. |
| `void redimensionar(VistaWebUI & vista,int ancho,int alto) override` | Aktualisiert die interne Größe (mindestens 1) und die der Ansicht und benachrichtigt den Browser über die Größenänderung. |
| `void actualizar(VistaWebUI & vista,float deltaTime) override` | Führt im Hauptframe ein JavaScript aus, das mit einem Wächterpräfix das serialisierte `FunshiUI.salida` auf die Konsole schreibt, damit der Client es als Ausgabe der Ansicht erfasst. |
| `void establecerEstado(VistaWebUI & vista,const std::string & jsonEstado) override` | Führt auf der Seite `FunshiUI.actualizar(estado)` mit dem empfangenen JSON aus, sofern die Funktion existiert; ignoriert leere Zustände oder Ansichten ohne Browser. |
| `std::string leerSalida(VistaWebUI & vista) override` | Gibt die zuletzt erfasste Ausgabe der Seite zurück oder eine leere Zeichenkette, wenn die Ansicht nicht zu diesem Backend gehört. |
| `std::uint64_t render(VistaWebUI & vista) override` | Wenn ein gemalter Frame vorhanden ist, wird er von BGRA nach RGBA umgewandelt und die 2D-Textur im aktiven Grafik-Backend erstellt oder aktualisiert, wobei Textur und ImGui-Deskriptor der Ansicht aktualisiert werden. Gibt das Handle der Textur zurück oder 0, wenn noch keine vorhanden ist. |
| `void ratonMover(VistaWebUI & vista,int x,int y) override` | Speichert die Mausposition und sendet an den Browser ein Bewegungsereignis. |
| `void ratonBoton(VistaWebUI & vista,BotonRatonWebUI boton,bool abajo) override` | Sendet an den Browser das Drücken oder Loslassen der angegebenen Taste an der letzten Mausposition. |
| `void ratonRueda(VistaWebUI & vista,float delta) override` | Sendet an den Browser an der letzten Mausposition einen vertikalen Mausrad-Bildlauf von etwa 53 Pixeln pro Einheit von `delta`. |
| `void tecla(VistaWebUI & vista,int codigo,bool abajo,bool repetir) override` | Übersetzt die GLFW-Taste und sendet dem Browser beim Drücken `KEYDOWN` (plus `CHAR` für druckbare Zeichen) oder beim Loslassen `KEYUP`, ohne Modifikatoren; ignoriert Tasten ohne Übersetzung. |
| `void foco(VistaWebUI & vista,bool activo) override` | Gibt dem Browser der Ansicht den Fokus oder entzieht ihn. |
| `void descargar(VistaWebUI & vista) override` | Entkoppelt den Client, schließt den Browser, zerstört die Textur im Grafik-Backend, gibt den internen Zustand frei und setzt die Ansicht zurück. |
| `void apagar() override` | Fährt CEF mit `CefShutdown` herunter, falls es initialisiert war. |
| `BackendCefImpl * vistaDe(const VistaWebUI & vista) const` | Gibt den internen Zustand der Ansicht zurück, wenn sie von diesem Backend (`cef`) erstellt wurde, andernfalls `nullptr`. |
| `~BackendCefWebUI()` | Gibt den internen Zustand des Backends frei. |

## [`WebUI/BackendCef.cpp`](../../FunshiEngineGL/src/WebUI/BackendCef.cpp)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `bool teclaDeGlfw(int codigo,int & windowsKey)` | Übersetzt einen GLFW-Tastencode in den `windows_key_code` von CEF (druckbares ASCII mit Großbuchstaben, Eingabe, Tab, Rücktaste, Escape, Entf, Pfeiltasten, Pos1, Ende, Bild auf und ab, F1 bis F12 und Modifikatoren). Gibt `false` zurück, wenn die Taste keine Übersetzung hat. |
| `std::string urlDeArchivo(const std::string & ruta)` | Wandelt den Pfad in einen absoluten Pfad mit normalen Schrägstrichen um und gibt die entsprechende `file://`-URL zurück, gültig für POSIX- und Windows-Pfade. |

## [`WebUI/BackendCefDetalle.h`](../../FunshiEngineGL/src/WebUI/BackendCefDetalle.h)

### `struct BackendCefImpl`

Interner Zustand einer CEF-Ansicht: Browser und Client, Größe, Pfad, ob das Laden abgeschlossen ist, buffer des letzten BGRA-Frames und seiner RGBA-Umwandlung mit ihren Abmessungen und Flags für neue Frames, Textur des Grafik-Backends, letzte Ausgabe der Seite und letzte Mausposition.

### `class ClienteCef`

CEF-Client einer Ansicht, der die Handler für Offscreen-Rendering, Anzeige, Laden und Lebenszyklus implementiert: kopiert jeden gemalten Frame in die `BackendCefImpl`, erfasst die Ausgabe der Seite über die Konsole und registriert den erzeugten Browser und das Ende des Ladens.

| Funktion | Beschreibung |
|---|---|
| `explicit ClienteCef(BackendCefImpl * dueno)` | Erzeugt den Client, der dem internen Zustand der besitzenden Ansicht zugeordnet ist. |
| `CefRefPtr<CefRenderHandler> GetRenderHandler() override` | Gibt diesen Client als Render-Handler zurück. |
| `CefRefPtr<CefDisplayHandler> GetDisplayHandler() override` | Gibt diesen Client als Display-Handler zurück. |
| `CefRefPtr<CefLoadHandler> GetLoadHandler() override` | Gibt diesen Client als Lade-Handler zurück. |
| `CefRefPtr<CefLifeSpanHandler> GetLifeSpanHandler() override` | Gibt diesen Client als Lebenszyklus-Handler zurück. |
| `void OnAfterCreated(CefRefPtr<CefBrowser> browser) override` | Speichert den soeben erzeugten Browser im Zustand der Ansicht. |
| `void GetViewRect(CefRefPtr<CefBrowser>,CefRect & rect) override` | Meldet CEF das Rechteck der Ansicht mit der gespeicherten Größe (mindestens 1x1). |
| `bool GetScreenInfo(CefRefPtr<CefBrowser>,CefScreenInfo & info) override` | Meldet CEF einen Bildschirm mit Skalierungsfaktor 1 und der Größe der Ansicht; gibt `true` zurück. |
| `void OnPaint(CefRefPtr<CefBrowser>,PaintElementType type,const RectList &,const void * buffer,int width,int height) override` | Kopiert den BGRA-buffer der Hauptansicht mit seinen Abmessungen in den Frame des internen Zustands und markiert ihn als neu und gemalt; ignoriert andere Elemente oder ungültige buffer. |
| `bool OnConsoleMessage(CefRefPtr<CefBrowser>,cef_log_severity_t,const CefString & message,const CefString &,int) override` | Beginnt die Konsolenmeldung mit dem Wächterpräfix, speichert sie den Rest als Ausgabe der Ansicht; gibt `true` zurück, um die Meldung zu unterdrücken (oder `false`, wenn der Client keine Ansicht hat). |
| `void OnLoadingStateChange(CefRefPtr<CefBrowser>,bool isLoading,bool,bool) override` | Markiert die Ansicht als geladen, wenn der Browser das Laden beendet. |

### `class AppCef`

Minimale CEF-Anwendung ohne eigene Handler, die an `CefExecuteProcess` und `CefInitialize` übergeben wird.

| Funktion | Beschreibung |
|---|---|
| `AppCef() = default` | Standardkonstruktor. |

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `std::string directorioEjecutable(char ** argv)` | Gibt das absolute, normalisierte Verzeichnis der ausführbaren Datei auf Basis von `argv[0]` zurück oder eine leere Zeichenkette, wenn es nicht verfügbar ist oder eine Ausnahme auftritt. |

## [`WebUI/BackendNull.h`](../../FunshiEngineGL/src/WebUI/BackendNull.h)

### `class BackendNullWebUI`

Web-Oberflächen-Backend ohne Web-Engine mit leeren Operationen: `cargar` lässt die Ansicht geladen, aber ohne Textur, und `render` gibt 0 zurück, sodass der Ansichtszyklus ohne CEF und ohne GPU funktioniert.

| Funktion | Beschreibung |
|---|---|
| `const char * nombre() const override` | Gibt den Namen des Backends zurück: `null`. |
| `int ejecutarSubproceso(int,char **) override` | Gibt -1 zurück: es gibt keine Unterprozesse. |
| `bool inicializar(int,char **) override` | Startet nichts und gibt `true` zurück. |
| `void bombear() override` | Tut nichts. |
| `void apagar() override` | Tut nichts. |
| `bool cargar(VistaWebUI & vista,const std::string & rutaHtml,int ancho,int alto,std::string & error) override` | Füllt die Ansicht mit dem Pfad, dem Namen `null`, der Größe und ohne Textur oder Handle, markiert sie als geladen, löscht die Fehler und gibt `true` zurück. |
| `void redimensionar(VistaWebUI & vista,int ancho,int alto) override` | Aktualisiert Breite und Höhe der Ansicht. |
| `void actualizar(VistaWebUI &,float) override` | Tut nichts. |
| `void establecerEstado(VistaWebUI &,const std::string &) override` | Tut nichts. |
| `std::string leerSalida(VistaWebUI &) override` | Gibt immer eine leere Zeichenkette zurück. |
| `std::uint64_t render(VistaWebUI &) override` | Gibt immer 0 zurück (keine Textur). |
| `void ratonMover(VistaWebUI &,int,int) override` | Bewirkt nichts. |
| `void ratonBoton(VistaWebUI &,BotonRatonWebUI,bool) override` | Bewirkt nichts. |
| `void ratonRueda(VistaWebUI &,float) override` | Bewirkt nichts. |
| `void tecla(VistaWebUI &,int,bool,bool) override` | Tut nichts. |
| `void foco(VistaWebUI &,bool) override` | Tut nichts. |
| `void descargar(VistaWebUI & vista) override` | Setzt die Ansicht auf eine leere `VistaWebUI` zurück. |

## [`WebUI/ColocacionInterfaz.h`](../../FunshiEngineGL/src/WebUI/ColocacionInterfaz.h)

### `struct RectInterfaz`

Rechteck in Pixeln, in das eine Web-Oberfläche innerhalb ihres Containers gezeichnet wird: obere linke Ecke, Breite und Höhe.

| Funktion | Beschreibung |
|---|---|
| `bool contiene(float px,float py) const` | Gibt `true` zurück, wenn der Punkt innerhalb des Rechtecks liegt, wobei der linke und obere Rand eingeschlossen und der rechte und untere ausgeschlossen sind. |

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `void fraccionAncla(AnclaInterfaz ancla,float & fx,float & fy)` | Schreibt in `fx` und `fy` die Ankeranteile (0 links oder oben, 0.5 Mitte, 1 rechts oder unten) entsprechend seiner Spalte und Zeile; ein Wert außerhalb des Bereichs wird als Mitte behandelt. |
| `RectInterfaz calcular(AnclaInterfaz ancla,float desplazamientoX,float desplazamientoY,float anchoVista,float altoVista,float anchoContenedor,float altoContenedor)` | Gibt das Rechteck einer Ansicht innerhalb des Containers zurück: den freien Raum multipliziert mit den Anteilen des Ankers plus den Versatz in Pixeln. |

## [`WebUI/EstadoInterfaces.h`](../../FunshiEngineGL/src/WebUI/EstadoInterfaces.h)

### `class EstadoInterfaces`

Laufzeitzustand der Web-Oberflächen einer Szene. Speichert für jedes `InterfaceComponent` den JSON-Baum, den die Engine an die Seite übergibt (`FunshiUI.actualizar`), und den, den die Seite zurückgibt (`FunshiUI.salida`), zugänglich über Pfade im Stil von JSON Pointer; erzeugt von `GameScene` und verwendet von der Szene und `VistasWebUI`.

| Funktion | Beschreibung |
|---|---|
| `EstadoInterfaces()` | Erzeugt den internen Zustand ohne registrierte Oberflächen. |
| `~EstadoInterfaces()` | Standarddestruktor; gibt den Zustand aller Oberflächen frei. |
| `EstadoInterfaces(const EstadoInterfaces &) = delete` | Gelöschter Kopierkonstruktor: `EstadoInterfaces` kann nicht kopiert werden. |
| `EstadoInterfaces & operator =(const EstadoInterfaces &) = delete` | Gelöschter Kopierzuweisungsoperator: `EstadoInterfaces` kann nicht kopiert werden. |
| `bool establecerEstado(InterfaceComponent * interfaz,const std::string & json)` | Ersetzt den Zustandsbaum der Oberfläche durch das empfangene JSON und markiert ihn zum Senden. Gibt `false` zurück, wenn die Oberfläche null ist oder der Text kein gültiges JSON ist. |
| `bool establecerValor(InterfaceComponent * interfaz,const std::string & ruta,const std::string & valorJson)` | Weist das JSON-Literal dem normalisierten Pfad im Zustand der Oberfläche zu, erstellt Zwischenobjekte und markiert es zum Senden. Gibt `false` zurück, wenn die Oberfläche null ist, das Literal ungültig ist oder der Pfad nicht aufgelöst werden kann. |
| `const std::string * estadoPendiente(const InterfaceComponent * interfaz)` | Hat sich der Zustand der Oberfläche seit dem letzten Senden geändert, wird er serialisiert und ein Zeiger auf den Text zurückgegeben, gültig bis zur nächsten Änderung; gibt `nullptr` zurück, wenn keine Änderungen vorliegen oder die Oberfläche nicht registriert ist. |
| `void marcarEnviado(const InterfaceComponent * interfaz)` | Markiert den Zustand der Oberfläche als bereits an die Seite gesendet. |
| `void definirSalida(InterfaceComponent * interfaz,const std::string & json)` | Ersetzt den Ausgabebaum der Oberfläche durch das empfangene JSON; ignoriert Null-Oberflächen und ungültigen Text. |
| `const char * valor(InterfaceComponent * interfaz,const std::string & ruta)` | Gibt den Wert des Pfads in der Ausgabe der Oberfläche als JSON serialisiert zurück, gültig bis zum nächsten Lesen oder Ändern, oder `nullptr`, wenn die Oberfläche oder der Pfad nicht existieren. |
| `void olvidar(const InterfaceComponent * interfaz)` | Verwirft den Zustand und die Ausgabe der Oberfläche. |
| `void vaciar()` | Verwirft den Zustand und die Ausgabe aller Oberflächen. |
| `static std::string normalizarRuta(const std::string & ruta)` | Gibt den Pfad mit vorangestelltem Schrägstrich zurück, falls dieser fehlt; ein leerer Pfad bleibt leer (die Wurzel). |

## [`WebUI/EstadoInterfaces.cpp`](../../FunshiEngineGL/src/WebUI/EstadoInterfaces.cpp)

### `struct EstadoInterfaces::Impl`

Interner Zustand von `EstadoInterfaces`: eine Zuordnung jedes `InterfaceComponent` zu seinem Zustands- und Ausgabeeintrag.

### `struct EstadoInterfaces::Impl::Entrada`

Daten einer Oberfläche: JSON-Baum für Zustand und Ausgabe, ob ungesendeter Zustand vorliegt, und die Zeichenketten, in die der Zustand und der zuletzt gelesene Wert serialisiert werden.

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `bool esIndice(const std::string & token)` | Gibt `true` zurück, wenn das Token nicht leer ist und nur Ziffern enthält. |
| `std::vector<std::string> separarRuta(const std::string & ruta)` | Teilt einen Pfad im Stil von JSON Pointer in durch `/` getrennte Tokens, wobei der führende Schrägstrich ignoriert wird und leere Zwischentokens erhalten bleiben; ein leerer Pfad ergibt ein einziges leeres Token. |
| `bool fijarEnRuta(json & raiz,const std::string & ruta,json valor)` | Weist `valor` dem Pfad innerhalb von `raiz` zu und erstellt fehlende Zwischenobjekte (ein leerer Pfad ersetzt die Wurzel). Gibt `false` zurück, wenn der Pfad einen Skalar oder einen Array-Index außerhalb des Bereichs durchquert. |
| `const json * leerEnRuta(const json & raiz,const std::string & ruta)` | Gibt einen Zeiger auf den JSON-Knoten des Pfads zurück (die Wurzel für `""` oder `/`), wobei Objektschlüssel und Array-Indizes durchlaufen werden, oder `nullptr`, wenn der Pfad nicht existiert. |

## [`WebUI/IWebUIBackend.h`](../../FunshiEngineGL/src/WebUI/IWebUIBackend.h)

### `enum BotonRatonWebUI`

Maustaste in Begriffen der Engine, die jedes Backend in die seiner Web-Engine übersetzt: `Izquierdo`, `Derecho` oder `Medio`.

### `class IWebUIBackend`

Schnittstelle der eingebetteten Web-Engine, die HTML-, CSS- und JavaScript-Oberflächen ausführt: global Unterprozess, Start, Pumpen von Nachrichten und Beenden, und pro Ansicht Laden, Größe, Fortschreiten, Austausch von JSON-Zustand und -Ausgabe, Rendern in eine Textur, Eingabe und Entladen. Der Zustand jeder Ansicht wird in `VistaWebUI` transportiert; implementiert von `BackendCefWebUI`, `BackendAndroidWebView` und `BackendNullWebUI`.

| Funktion | Beschreibung |
|---|---|
| `virtual ~IWebUIBackend() = default` | Virtueller Standarddestruktor. |
| `virtual const char * nombre() const = 0` | Gibt den kurzen und stabilen Namen des Backends zurück (zum Beispiel `null` oder `cef`). |
| `virtual int ejecutarSubproceso(int argc,char ** argv) = 0` | Führt die Unterprozessrolle der Web-Engine aus, wenn der Prozess als solcher neu gestartet wurde. Gibt in diesem Fall den Exit-Code (0 oder größer) zurück oder -1, wenn die Engine weiter starten soll; wird zu Beginn von `main` aufgerufen. |
| `virtual bool inicializar(int argc,char ** argv) = 0` | Startet die globale Web-Engine einmal pro Prozess bei bereitem Grafikkontext. Gibt `false` zurück, wenn sie nicht starten konnte. |
| `virtual void bombear() = 0` | Verarbeitet die Nachrichtenschleife der Web-Engine; wird einmal pro Frame im Hauptthread aufgerufen. |
| `virtual bool cargar(VistaWebUI & vista,const std::string & rutaHtml,int ancho,int alto,std::string & error) = 0` | Erzeugt die Ansicht, lädt das HTML und reserviert den Zeichenbereich; bei Erfolg bleibt die Ansicht geladen. Gibt `false` mit dem Grund in `error` zurück, wenn dies nicht möglich war. |
| `virtual void redimensionar(VistaWebUI & vista,int ancho,int alto) = 0` | Ändert den Bereich der Ansicht. |
| `virtual void actualizar(VistaWebUI & vista,float deltaTime) = 0` | Lässt die Ansicht um einen Frame voranschreiten; `deltaTime` in Sekunden. |
| `virtual void establecerEstado(VistaWebUI & vista,const std::string & jsonEstado) = 0` | Übergibt der Seite den von der Engine vorbereiteten JSON-Zustand (`FunshiUI.actualizar(estado)`). |
| `virtual std::string leerSalida(VistaWebUI & vista) = 0` | Gibt die aktuelle Ausgabe der Seite (`FunshiUI.salida`) als JSON-Text zurück oder eine leere Zeichenkette, wenn keine vorhanden ist. |
| `virtual std::uint64_t render(VistaWebUI & vista) = 0` | Lädt den aktuellen Frame in die Textur der Ansicht hoch, aktualisiert `textura` und `handleImGui` und gibt das Handle zurück (0, wenn noch kein Frame vorhanden ist). |
| `virtual void ratonMover(VistaWebUI & vista,int x,int y) = 0` | Sendet an die Ansicht die Mausbewegung in lokalen Koordinaten. |
| `virtual void ratonBoton(VistaWebUI & vista,BotonRatonWebUI boton,bool abajo) = 0` | Sendet an die Ansicht das Drücken (`abajo`) oder Loslassen einer Maustaste. |
| `virtual void ratonRueda(VistaWebUI & vista,float delta) = 0` | Sendet an die Ansicht einen Mausrad-Bildlauf. |
| `virtual void tecla(VistaWebUI & vista,int codigo,bool abajo,bool repetir) = 0` | Sendet der Ansicht eine Taste per GLFW-Code, gedrückt oder losgelassen und mit Angabe der automatischen Wiederholung. |
| `virtual void foco(VistaWebUI & vista,bool activo) = 0` | Benachrichtigt die Ansicht, dass sie den Fokus erhält oder verliert. |
| `virtual void descargar(VistaWebUI & vista) = 0` | Gibt die Ansicht und ihren Zustand im Backend frei und macht die `VistaWebUI` ungültig. |
| `virtual void apagar() = 0` | Fährt die globale Web-Engine herunter; muss nach dem Entladen aller Ansichten aufgerufen werden. |

## [`WebUI/VistaWebUI.h`](../../FunshiEngineGL/src/WebUI/VistaWebUI.h)

### `struct VistaWebUI`

Von einem Backend eingebundene Web-Oberfläche, die die Engine aufbewahrt und bei jedem Aufruf an das Backend zurückgibt: Pfad des HTML, Name des Backends, opakes Handle, Textur-Handle und Deskriptor für ImGui, Größe des Bereichs, ob sie geladen ist, letzter Fehler und Änderungsstempel des HTML für das Hot-Reloading.

| Funktion | Beschreibung |
|---|---|
| `bool valida() const` | Gibt `true` zurück, wenn die Ansicht fertig geladen ist. |

## [`WebUI/VistasWebUI.h`](../../FunshiEngineGL/src/WebUI/VistasWebUI.h)

### `class VistasWebUI`

Satz lebender Web-Ansichten einer Szene, eine pro aktivem `InterfaceComponent`. Verwaltet ihren Lebenszyklus über `WebUIRuntime`: Laden, Neuladen bei Änderung des Pfads oder der Datei auf der Festplatte, Größenanpassung, Fortschreiten und Rendern pro Frame, Zustandsaustausch mit `EstadoInterfaces` und Entladen der Oberflächen, die verschwinden.

| Funktion | Beschreibung |
|---|---|
| `void sincronizar(const std::vector<InterfaceComponent * > & interfaces,int anchoContenedor,int altoContenedor,float deltaTime,EstadoInterfaces * estado=nullptr)` | Lädt für jede aktive Oberfläche ihre Ansicht, lädt sie neu, wenn sich der Pfad oder das Datum des HTML geändert hat, oder ändert ihre Größe; anschließend wird sie fortgeschrieben, erhält den nicht gesendeten Zustand, ihre Ausgabe wird in `estado` gespeichert (falls nicht null) und sie wird gerendert. Am Ende werden die Ansichten der nicht in der Liste aufgeführten Oberflächen entladen und deren Zustand vergessen. |
| `const VistaWebUI * buscar(const InterfaceComponent * interfaz) const` | Gibt die lebende Ansicht der Oberfläche zurück oder `nullptr`, wenn sie keine hat. |
| `VistaWebUI * buscar(const InterfaceComponent * interfaz)` | Gibt die lebende Ansicht der Oberfläche mit Schreibzugriff zurück oder `nullptr`, wenn sie keine hat; erzeugt keine Ansichten. |
| `void vaciar()` | Entlädt alle Ansichten und leert die Menge. |

## [`WebUI/VistasWebUI.cpp`](../../FunshiEngineGL/src/WebUI/VistasWebUI.cpp)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `void medidasDe(const InterfaceComponent * interfaz,int anchoContenedor,int altoContenedor,int & ancho,int & alto)` | Berechnet den Ansichtsbereich einer Oberfläche: den gesamten Container, wenn sie die automatische Größe verwendet, oder die feste Größe der Komponente. |
| `SelloEscrituraWebUI selloDe(const std::string & rutaHtml)` | Gibt das Datum der letzten Änderung des HTML in Nanosekunden zurück oder `std::nullopt`, wenn der Pfad leer ist oder die Datei nicht gelesen werden kann. |
| `void sellar(VistaWebUI & vista)` | Speichert in der Ansicht den aktuellen Änderungsstempel ihres HTML. |

## [`WebUI/WebUIRuntime.h`](../../FunshiEngineGL/src/WebUI/WebUIRuntime.h)

### `class WebUIRuntime`

Einziger statischer Zugriffspunkt auf das Web-Oberflächen-Subsystem: hält das Register der Backends, wählt das aktive aus und leitet alle Operationen der Ansichten an dieses weiter. Gibt es kein echtes Backend oder startet das gewählte nicht, wird `BackendNullWebUI` verwendet.

| Funktion | Beschreibung |
|---|---|
| `static bool soporteBackendReal()` | Gibt `true` zurück, wenn ein anderes Backend als das Null-Backend registriert ist. |
| `static const char * nombreBackendActivo()` | Gibt den Namen des aktiven Backends zurück. |
| `static bool seleccionarBackend(const std::string & nombre)` | Wählt das Backend mit diesem Namen als aktives aus. Gibt `false` zurück und behält das aktuelle bei, wenn es nicht registriert ist. |
| `static IWebUIBackend & backendActivo()` | Gibt das aktive Backend zurück oder das Null-Backend, wenn das ausgewählte nicht registriert ist. |
| `static int ejecutarSubproceso(int argc,char ** argv)` | Fragt jedes registrierte Backend, ob dieser Prozess einer seiner Unterprozesse ist, und gibt den Exit-Code des ersten zurück, der ihn ausführt, oder -1, wenn keines. |
| `static bool inicializar(int argc,char ** argv)` | Initialisiert das aktive Backend; startet es nicht und ist es nicht das Null-Backend, wird das Null-Backend ausgewählt und initialisiert. Gibt zurück, ob ein initialisiertes Backend vorhanden ist. |
| `static void bombear()` | Pumpt die Nachrichtenschleife des aktiven Backends. |
| `static VistaWebUI cargar(const std::string & rutaHtml,int ancho,int alto,std::string & error)` | Erzeugt eine `VistaWebUI`, fordert das aktive Backend auf, das HTML mit der gegebenen Größe zu laden, und gibt sie zurück; schlägt dies fehl, bleibt die Ansicht ungeladen und der Grund steht in `error`. |
| `static void redimensionar(VistaWebUI & vista,int ancho,int alto)` | Leitet die Größenänderung der Ansicht an das aktive Backend weiter. |
| `static void actualizar(VistaWebUI & vista,float deltaTime)` | Leitet das Fortschreiten der Ansicht an das aktive Backend weiter. |
| `static void establecerEstado(VistaWebUI & vista,const std::string & jsonEstado)` | Leitet den JSON-Zustand für die Ansicht an das aktive Backend weiter. |
| `static std::string leerSalida(VistaWebUI & vista)` | Gibt die vom aktiven Backend gelesene JSON-Ausgabe der Ansicht zurück. |
| `static std::uint64_t render(VistaWebUI & vista)` | Leitet das Rendern der Ansicht an das aktive Backend weiter und gibt das Handle ihrer Textur zurück. |
| `static void ratonMover(VistaWebUI & vista,int x,int y)` | Leitet die Mausbewegung an das aktive Backend weiter. |
| `static void ratonBoton(VistaWebUI & vista,int boton,bool abajo)` | Wandelt den Tastenindex (1 rechts, 2 Mitte, jeder andere links) in `BotonRatonWebUI` um und leitet ihn an das aktive Backend weiter. |
| `static void ratonRueda(VistaWebUI & vista,float delta)` | Leitet den Mausrad-Bildlauf an das aktive Backend weiter. |
| `static void tecla(VistaWebUI & vista,int codigo,bool abajo,bool repetir)` | Leitet die Taste an das aktive Backend weiter. |
| `static void foco(VistaWebUI & vista,bool activo)` | Leitet die Fokusänderung an das aktive Backend weiter. |
| `static void descargar(VistaWebUI & vista)` | Leitet das Entladen der Ansicht an das aktive Backend weiter. |
| `static void apagar()` | Fährt alle registrierten Backends herunter. |

## [`WebUI/WebUIRuntime.cpp`](../../FunshiEngineGL/src/WebUI/WebUIRuntime.cpp)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `std::map<std::string,std::unique_ptr<IWebUIBackend>> & registro()` | Gibt die statische Registry der Backends nach Namen zurück; beim ersten Zugriff werden das Backend `null` und, falls mit CEF kompiliert, das Backend `cef` eingefügt. |
| `std::string & backendSeleccionado()` | Gibt eine Referenz auf den Namen des aktiven Backends zurück, der einmal mit dem ersten registrierten, von `null` verschiedenen Backend initialisiert wird, oder `null`, wenn kein anderes vorhanden ist. |
