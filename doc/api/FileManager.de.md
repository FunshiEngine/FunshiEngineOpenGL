# API-Referenz — FileManager

[Español](FileManager.md) · [English](FileManager.en.md) · [Português](FileManager.pt.md) · [Русский](FileManager.ru.md) · **Deutsch** · [日本語](FileManager.ja.md)

Fassade des Datei-Explorers des Editors und zugehörige Systemdienste. Fasst `FileManager` (Besitzer des Dateibaums des Projekts und des Auswahlzustands), die Überwachung externer Änderungen auf der Festplatte, die Datei-Zwischenablage des Systems, den Empfang über dem Fenster abgelegter Dateien und das Starten externer Prozesse ohne Shell zusammen.

Jede Datei von `FunshiEngineGL/src/` wird mit ihren Klassen, Structs, Unions und Enums aufgeführt; unter jedem Typ listet eine Tabelle alle seine Memberfunktionen. Funktionen, die zu keinem Typ gehören (frei, auf Namespace-Ebene oder dateiintern), stehen am Ende jeder Datei.

## [`FileManager/Drop/IServicioDrop.h`](../../FunshiEngineGL/src/FileManager/Drop/IServicioDrop.h)

### `class IServicioDrop`

Schnittstelle des Dienstes, der auf das Editorfenster gezogene Dateien empfängt. Erhält das Fenster als opakes Handle, sammelt die abgelegten Pfade in einer Warteschlange und ermöglicht es, sie aus dem GUI-Frame abzuholen; `ReceptorDropGlfw` implementiert sie mit GLFW.

| Funktion | Beschreibung |
|---|---|
| `virtual ~IServicioDrop() = default` | Virtueller Standarddestruktor. |
| `virtual void registrar(void * ventana) = 0` | Rein virtuelle Methode: Beginnt, auf Dateien zu lauschen, die über dem als opakes Handle angegebenen Systemfenster abgelegt werden. |
| `virtual std::vector<std::string> drenar() = 0` | Rein virtuelle Methode: gibt die seit dem letzten Aufruf abgelegten Pfade zurück und leert die Warteschlange. |
| `virtual void desregistrar() = 0` | Rein virtuelle Methode: hört auf, auf über dem Fenster abgelegte Dateien zu lauschen. |

## [`FileManager/Drop/ReceptorDropGlfw.h`](../../FunshiEngineGL/src/FileManager/Drop/ReceptorDropGlfw.h)

### `class ReceptorDropGlfw`

Implementierung von `IServicioDrop` mit GLFW. Installiert einen statischen Drop-Callback auf dem Fenster, speichert die aktive Instanz in einer dateilokalen Variable und stellt die empfangenen Pfade in einen durch einen mutex geschützten Vektor, damit die GUI sie in ihrem Frame abholt.

| Funktion | Beschreibung |
|---|---|
| `~ReceptorDropGlfw()` | Destruktor: ruft `desregistrar()` auf, um den GLFW-Callback zu entfernen und nicht mehr der aktive Empfänger zu sein. |
| `ReceptorDropGlfw()` | Standardkonstruktor: lässt die Warteschlange leer und ohne registriertes Fenster. |
| `ReceptorDropGlfw(const ReceptorDropGlfw &) = delete` | Gelöschter Kopierkonstruktor: `ReceptorDropGlfw` kann nicht kopiert werden. |
| `ReceptorDropGlfw & operator =(const ReceptorDropGlfw &) = delete` | Gelöschter Kopierzuweisungsoperator: `ReceptorDropGlfw` kann nicht kopiert werden. |
| `void registrar(void * ventana) override` | Speichert das Fenster, markiert sich als aktiven Empfänger der Datei und installiert `alSoltar` als GLFW-Drop-Callback auf diesem Fenster (unter Android wird kein Callback installiert). |
| `std::vector<std::string> drenar() override` | Sperrt den mutex, tauscht die Warteschlange ausstehender Pfade gegen einen leeren Vektor und gibt die angesammelten Pfade zurück. |
| `void desregistrar() override` | Entfernt den Drop-Callback des registrierten Fensters (außerhalb von Android), vergisst das Fenster und ist nicht länger der aktive Empfänger, falls er es war. |
| `static void alSoltar(GLFWwindow * ventana,int conteo,const char ** rutas)` | Statischer Drop-Callback von GLFW: kopiert die empfangenen nicht-null Pfade und stellt sie im aktiven Empfänger in die Warteschlange. Tut nichts, wenn kein aktiver Empfänger vorhanden ist, die Anzahl null ist oder die Liste leer ist. |
| `void encolar(const std::vector<std::string> & rutas)` | Hängt die Pfade unter dem mutex an das Ende der Warteschlange ausstehender Pfade an. |

## [`FileManager/FileManager.h`](../../FunshiEngineGL/src/FileManager/FileManager.h)

### `class FileManager`

Fassade des Datei-Explorers des Editors. Besitzt das Modell `GestorDeArchivos`, den `FileSystemWatcher` des Projekts und den Navigationszustand `FileSelection`; stellt die Dateioperationen (Erstellen, Kopieren, Verschieben, Löschen), die vom Editor injizierten Zwischenablage- und Drop-Dienste sowie statische native Operationen (Auswahldialoge, Öffnen mit einer anderen Anwendung, Verzeichnisauflistung und Skriptvorlagen) bereit.

| Funktion | Beschreibung |
|---|---|
| `explicit FileManager(const std::string & pathProyect,const std::string & rootName="FunshiEngine-DATA")` | Konstruiert die Fassade für den Projektpfad und den Wurzelnamen (standardmäßig `FunshiEngine-DATA`, falls leer), erzeugt den `GestorDeArchivos` und, falls der Pfad nicht leer ist, einen `FileSystemWatcher` darauf. Der Watcher des Explorers meldet keine Inhaltsschreibvorgänge: Baum und Raster zeigen nur Pfade. |
| `~FileManager()` | Standarddestruktor: gibt den `GestorDeArchivos` und den `FileSystemWatcher` frei, die er besitzt. |
| `FileManager(const FileManager &) = delete` | Gelöschter Kopierkonstruktor: `FileManager` kann nicht kopiert werden. |
| `FileManager & operator =(const FileManager &) = delete` | Gelöschter Kopierzuweisungsoperator: `FileManager` kann nicht kopiert werden. |
| `FileSelection * getSelection()` | Gibt einen Zeiger auf den Navigationszustand `FileSelection` zurück, den die Panels des Explorers gemeinsam nutzen. |
| `ArbolEnlazado<File * > * getArbol()` | Gibt den aktuellen Dateibaum des `GestorDeArchivos` zurück. |
| `const std::string & getPathProyect() const` | Gibt den Pfad des Projekts zurück, das durchsucht und überwacht wird. |
| `const std::string & getRootName() const` | Gibt den Namen des Wurzelordners des Projekts zurück. |
| `const std::string & getDisplayRootName() const` | Gibt den sichtbaren Namen der Wurzel zurück oder den Wurzelnamen, wenn kein sichtbarer Name vorhanden ist. |
| `void setProyecto(const std::string & nuevoPath,const std::string & nuevoRootName,const std::string & nuevoNombreVisible="")` | Ändert die durchsuchte Projektwurzel. Ändert sich nur der sichtbare Name, wird er aktualisiert; ändert sich der Pfad oder die Wurzel, wird der Ordner auf der Festplatte erstellt, der `FileSystemWatcher` neu erstellt, der Baum neu aufgebaut, der Wurzelordner ausgewählt, die verzögerte Navigation geleert und `contadorCambios` erhöht. |
| `void refrescar()` | Scannt die Festplatte erneut, baut den Baum neu auf, falls er sich geändert hat, und löst den sichtbaren Ordner anhand von `rutaVisible` erneut auf; existiert er im neuen Baum nicht, wird die Projektwurzel ausgewählt. |
| `bool huboCambiosExternos()` | Fragt den `FileSystemWatcher`, ob außerhalb des Editors Änderungen auf der Festplatte vorgenommen wurden, und verbraucht die Markierung. Gibt `false` zurück, wenn kein Watcher vorhanden ist. |
| `bool crearCarpeta(const std::string & ruta)` | Erstellt den Ordner unter `ruta`, indem an `GestorDeArchivos` delegiert wird. Gibt `true` bei Erfolg zurück. |
| `bool eliminarCarpeta(const std::string & ruta)` | Entfernt den Ordner unter `ruta`, indem an `GestorDeArchivos` delegiert wird. Gibt `true` bei Erfolg zurück. |
| `bool eliminarArchivo(const std::string & ruta)` | Entfernt die Datei unter `ruta`, indem an `GestorDeArchivos` delegiert wird. Gibt `true` bei Erfolg zurück. |
| `bool crearArchivo(const std::string & ruta,const std::string & contenido)` | Erstellt die Datei unter `ruta` mit dem angegebenen `contenido`, indem an `GestorDeArchivos` delegiert wird. Gibt `true` bei Erfolg zurück. |
| `bool copiarCarpeta(const std::string & origen,const std::string & destino)` | Kopiert den Ordner `origen` nach `destino`, indem an `GestorDeArchivos` delegiert wird. Gibt `true` bei Erfolg zurück. |
| `bool copiarArchivo(const std::string & origen,const std::string & destino)` | Kopiert die Datei `origen` nach `destino`, indem an `GestorDeArchivos` delegiert wird. Gibt `true` bei Erfolg zurück. |
| `bool renombrar(const std::string & ruta,const std::string & nuevoNombre)` | Benennt die Datei oder den Ordner von `ruta` in `nuevoNombre` um, indem an `GestorDeArchivos` delegiert wird. Gibt bei Erfolg `true` zurück. |
| `bool mover(const std::string & origen,const std::string & destino)` | Verschiebt eine Datei oder einen Ordner an den vollständigen Pfad `destino` und delegiert dazu an `GestorDeArchivos`, das das Überschreiben eines vorhandenen Ziels oder das Verschieben eines Ordners in sich selbst ablehnt. Gibt bei Erfolg `true` zurück. |
| `void setPortapapeles(IServicioPortapapeles * servicio)` | Injiziert den Zwischenablagedienst des Systems (ohne Besitzübernahme); `nullptr` bedeutet, dass keiner vorhanden ist. |
| `IServicioPortapapeles * getPortapapeles() const` | Gibt den injizierten Zwischenablagedienst zurück oder `nullptr`, wenn keiner vorhanden ist. |
| `void setReceptorDrop(IServicioDrop * servicio)` | Injiziert den Dienst, der über dem Fenster abgelegte Dateien empfängt (ohne Besitzübernahme); `nullptr` bedeutet, dass keiner vorhanden ist. |
| `IServicioDrop * getReceptorDrop() const` | Gibt den injizierten Drop-Dienst zurück oder `nullptr`, wenn keiner vorhanden ist. |
| `static std::string nombreUnico(const std::string & carpetaDestino,const std::string & nombre)` | Gibt einen freien Namen in `carpetaDestino` für `nombre` zurück: denselben, wenn er nicht existiert, oder `cuerpo (N)extensión` mit dem ersten freien N zwischen 1 und 9999. Gibt den ursprünglichen Namen zurück, wenn er leer ist oder kein freier gefunden wird. |
| `Carpeta * buscarCarpetaPorRuta(const std::string & ruta)` | Sucht im aktuellen Baum in Preorder den Ordner mit diesem vollständigen Pfad. Gibt `nullptr` zurück, wenn der Baum leer ist oder der Pfad darin nicht existiert. |
| `static std::string seleccionarCarpetaSistema()` | Öffnet den nativen Ordnerauswahldialog (`SHBrowseForFolderA` unter Windows, `zenity` unter Linux) und blockiert, bis er geschlossen wird. Gibt den gewählten Pfad zurück oder eine leere Zeichenkette, wenn abgebrochen wurde. |
| `static std::string seleccionarArchivoSistema()` | Öffnet den nativen Dateiauswahldialog (`GetOpenFileNameA` unter Windows, `zenity` unter Linux) und blockiert, bis er geschlossen wird. Gibt den gewählten Pfad zurück oder eine leere Zeichenkette, wenn abgebrochen wurde. |
| `static bool abrirConAppPredeterminada(const std::string & ruta)` | Öffnet den Pfad mit der Standardanwendung des Systems: `ShellExecuteA` unter Windows oder doppeltes `fork` und `execl` von `xdg-open` ohne Shell unter Linux. Gibt `false` zurück, wenn der Start fehlschlägt. |
| `static bool abrirConAppExterna(const std::string & app,const std::string & ruta)` | Startet die ausführbare Datei `app` und übergibt ihr `ruta` als Argument (`ShellExecuteA` unter Windows, doppeltes `fork` und `execvp` ohne Shell unter Linux, wobei geerbte Deskriptoren geschlossen werden). Gibt `false` zurück, wenn ein Argument leer ist, wenn `app` ein nicht ausführbarer Pfad ist oder wenn der Start fehlschlägt. |
| `static bool listarDirectorio(const std::string & path,std::vector<EntradaDirectorio> & salida)` | Leert `salida` und füllt es mit einem `EntradaDirectorio` für jedes Element des Ordners, wobei symbolische Links und fehlerhafte Einträge ausgelassen werden. Gibt `false` zurück, wenn der Ordner nicht geöffnet werden kann. |
| `static std::filesystem::file_time_type mtimeDirectorio(const std::string & path)` | Gibt das Datum des letzten Schreibzugriffs auf das Verzeichnis zurück oder den Standardwert (Epoche), wenn es nicht gelesen werden kann. |
| `static bool esDirectorio(const std::string & path)` | Gibt an, ob der Pfad ein auf der Festplatte existierendes Verzeichnis ist. |
| `static std::string plantillaScript(const std::string & clase,bool esJava)` | Gibt die Java-Skriptvorlage zurück, wenn `esJava` wahr ist, andernfalls die C++-Vorlage, und delegiert dazu an `plantillaScriptLenguaje`. |
| `static std::string plantillaScriptLenguaje(const std::string & clase,const std::string & lenguaje)` | Gibt den anfänglichen Quellcode eines Skripts für die angegebene Sprache zurück (`rust`/`rs`, `kotlin`/`kt`, `java` oder standardmäßig C++), wobei `clase` als Klassenname verwendet wird; die C++-Vorlage verwendet die Makros `FUNSHI_NOMBRE_CLASE` und `FUNSHI_CREAR_COMPORTAMIENTO`. |

### `struct FileManager::EntradaDirectorio`

Eintrag einer Verzeichnisauflistung, die das Raster des Explorers zeichnet: Name, vollständiger Pfad, ob es ein Ordner ist, und Dateiendung (mit dem Punkt, leer bei Ordnern).

## [`FileManager/FileManager.cpp`](../../FunshiEngineGL/src/FileManager/FileManager.cpp)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `Carpeta * buscarPreOrden(ArbolEnlazado<File * > * arbol,Position<File * > * current,const std::string & ruta)` | Durchläuft den Dateibaum ab `current` in Preorder und gibt den ersten `Carpeta` zurück, dessen vollständiger Pfad (Stammverzeichnis + Name) gleich `ruta` ist, wobei als `std::filesystem::path` verglichen wird. Gibt `nullptr` zurück, wenn er nicht gefunden wird oder der übereinstimmende Knoten kein Ordner ist. |
| `std::unique_ptr<FileSystemWatcher> crearVigilanteArbol(const std::string & raiz)` | Erzeugt den `FileSystemWatcher` des Explorers für `raiz` mit dem Standardintervall und ohne das Schreiben von Dateiinhalten zu überwachen. |

## [`FileManager/FileSelection.h`](../../FunshiEngineGL/src/FileManager/FileSelection.h)

### `struct FileSelection`

Zwischen dem Baum- und dem Inhaltspanel des Explorers geteilter Navigationszustand: sichtbarer Ordner und sein Pfad, aufgeschobener Navigationspfad, der im nächsten Frame angewendet wird, Änderungszähler, der das erneute Scannen des Baums erzwingt, und Flag, das das Erstellen eines neuen Skripts anfordert.

## [`FileManager/FileSystemWatcher.h`](../../FunshiEngineGL/src/FileManager/FileSystemWatcher.h)

### `class FileSystemWatcher`

Überwacht das Projektverzeichnis, um außerhalb des Editors vorgenommene Änderungen zu erkennen. Unter Linux verwendet er einen einzigen nicht blockierenden `inotify`-Deskriptor mit einem Watch pro Ordner, der vom GUI-Thread aus abgefragt wird; auf anderen Plattformen vergleicht er alle `intervalo` (standardmäßig 3 s) die `mtime` des Stammverzeichnisses. Mit `vigilarContenido` auf `false` zählt das Schreiben des Inhalts einer Datei (`IN_MODIFY`) nicht als Änderung; das Polling hängt nicht von dieser Option ab.

| Funktion | Beschreibung |
|---|---|
| `explicit FileSystemWatcher(const std::string & raiz,std::chrono::milliseconds intervalo=INTERVALO_POLLING_DEFECTO,bool vigilarContenido=true)` | Konstruiert den Überwacher für `raiz`. Unter Linux öffnet er `inotify` im nicht blockierenden Modus und fügt dem gesamten Zweig Watches hinzu (bleibt bei einem Fehlschlag mit `fd_ == -1` inaktiv); auf anderen Plattformen speichert er das Intervall und die aktuelle `mtime` des Stammverzeichnisses. Mit `vigilarContenido` auf `false` lässt die `inotify`-Maske `IN_MODIFY` weg. |
| `~FileSystemWatcher()` | Destruktor: schließt den `inotify`-Deskriptor, falls er geöffnet ist. |
| `FileSystemWatcher(const FileSystemWatcher &) = delete` | Gelöschter Kopierkonstruktor: `FileSystemWatcher` kann nicht kopiert werden. |
| `FileSystemWatcher & operator =(const FileSystemWatcher &) = delete` | Gelöschter Kopierzuweisungsoperator: `FileSystemWatcher` kann nicht kopiert werden. |
| `bool huboCambiosYConsumir()` | Leert unter Linux die `inotify`-Ereignisse und gibt `true` zurück, wenn Änderungen vorlagen, wobei die Markierung gelöscht wird. Auf anderen Plattformen wird nach Ablauf des Intervalls die `mtime` der Wurzel mit der vorherigen verglichen und `true` zurückgegeben, wenn sie sich geändert hat. |
| `bool tieneVigilanciaNativa() const` | Gibt an, ob ein aktiver `inotify`-Deskriptor vorhanden ist. |
| `bool vigilaContenido() const` | Gibt an, ob das Schreiben des Inhalts einer Datei als Änderung zählt. |
| `void aplicarVigilanciaRecursiva()` | Fügt dem Stammordner und allen seinen Unterordnern Watches hinzu. |
| `void agregarWatch(const std::string & rutaCarpeta)` | Fügt unter Linux dem Ordner einen `inotify`-Watch mit der Maske für Erstellen, Löschen und Verschieben hinzu, dazu die für Inhaltsänderungen, wenn `vigilarContenido` aktiv ist, und registriert den dem Pfad zugeordneten Watch-Deskriptor. |
| `void agregarWatchRama(const std::string & raizRama)` | Fügt dem Ordner einen Watch hinzu und durchläuft rekursiv seine Unterverzeichnisse, wobei jedem einer hinzugefügt wird. Tut nichts, wenn der Pfad leer ist oder kein aktiver Deskriptor vorhanden ist. |
| `void leerEventos()` | Liest alle verfügbaren Ereignisse des `inotify`-Deskriptors: markiert, dass Änderungen vorlagen, entfernt die vom Kernel verworfenen Watches und fügt den neu erstellten Ordnern Watches hinzu; ein Überlauf der Warteschlange zählt ebenfalls als Änderung. |

## [`FileManager/Portapapeles/IServicioPortapapeles.h`](../../FunshiEngineGL/src/FileManager/Portapapeles/IServicioPortapapeles.h)

### `class IServicioPortapapeles`

Schnittstelle der Datei-Zwischenablage des Betriebssystems: meldet, welche Dateien und Ordner außerhalb des Editors kopiert wurden und ob die Zwischenablage abgefragt werden kann. `PortapapelesSistema` implementiert sie für die Host-Plattform.

| Funktion | Beschreibung |
|---|---|
| `virtual ~IServicioPortapapeles() = default` | Virtueller Standarddestruktor. |
| `virtual std::vector<std::string> archivosEnPortapapeles() const = 0` | Rein virtuelle Methode: gibt die absoluten Pfade der Dateien und Ordner der System-Zwischenablage zurück oder einen leeren Vektor, wenn keine vorhanden sind. |
| `virtual bool disponible(std::string * motivo=nullptr) const = 0` | Rein virtuelle Methode: gibt an, ob die System-Zwischenablage abgefragt werden kann; andernfalls kann sie die Erklärung in `motivo` schreiben, sofern dieses nicht null ist. |

## [`FileManager/Portapapeles/PortapapelesParsers.h`](../../FunshiEngineGL/src/FileManager/Portapapeles/PortapapelesParsers.h)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `inline std::string decodificarPorcentajes(const std::string & texto)` | Dekodiert die `%XX`-Sequenzen einer URI in Bytes; ein `%`, auf das keine zwei Hexadezimalziffern folgen, wird unverändert kopiert. |
| `inline std::string utf16aUtf8(const std::u16string & entrada)` | Wandelt eine UTF-16-Zeichenkette in UTF-8 um, wobei Surrogatpaare zusammengeführt und einzelne Surrogate durch U+FFFD ersetzt werden. |
| `inline std::string recortar(const std::string & texto)` | Gibt den Text ohne Leerzeichen und Tabulatoren am Anfang und am Ende zurück. |
| `inline std::string rutaDesdeUri(const std::string & uri)` | Wandelt eine `file://`-URI in einen Systempfad um, wobei Prozentkodierungen dekodiert und der Schrägstrich vor einem Laufwerksbuchstaben entfernt wird. Gibt eine leere Zeichenkette zurück, wenn es keine Datei-URI ist oder sie auf einen anderen Host als `localhost` verweist. |
| `inline std::vector<std::string> parsearUriList(const std::string & texto)` | Interpretiert eine `text/uri-list` (eine URI pro Zeile) und gibt die Pfade der Zeilen zurück, die gültige `file://`-URIs sind, wobei der Rest verworfen wird. |
| `inline bool esRutaAbsoluta(const std::string & ruta)` | Gibt an, ob der Pfad absolut ist: beginnt mit `/` oder `\` oder hat die Form eines Windows-Laufwerks `X:\` oder `X:/`. |
| `inline std::vector<std::string> parsearRutasSeparadas(const std::string & texto)` | Interpretiert einen Text mit einem Pfad pro Zeile und gibt nur die absoluten Pfade zurück, gekürzt und ohne Wagenrücklauf. |
| `inline std::vector<std::string> parsearDropFiles(const unsigned char * datos,std::size_t tam)` | Interpretiert einen Windows-Block `DROPFILES` (Inhalt von `CF_HDROP`): liest den Offset der Liste und das Breitzeichen-Flag aus dem 20-Byte-Header und gibt die ANSI- oder UTF-16-Pfade (in UTF-8 umgewandelt) bis zur doppelten Null zurück. Gibt einen leeren Vektor zurück, wenn die Daten null oder zu kurz sind. |

## [`FileManager/Portapapeles/PortapapelesSistema.h`](../../FunshiEngineGL/src/FileManager/Portapapeles/PortapapelesSistema.h)

### `class PortapapelesSistema`

Implementierung von `IServicioPortapapeles` für die Host-Plattform. Unter Windows liest sie das Format `CF_HDROP`; unter Linux liest sie den Text der GLFW-Zwischenablage über das Fenster und interpretiert URIs oder einfache Pfade; unter Android meldet sie keine Dateien.

| Funktion | Beschreibung |
|---|---|
| `explicit PortapapelesSistema(void * ventana=nullptr)` | Konstruiert den Dienst und speichert das Fenster (`GLFWwindow*` als opakes Handle), über das unter Linux die Zwischenablage abgefragt wird. |
| `PortapapelesSistema(const PortapapelesSistema &) = delete` | Gelöschter Kopierkonstruktor: `PortapapelesSistema` kann nicht kopiert werden. |
| `PortapapelesSistema & operator =(const PortapapelesSistema &) = delete` | Gelöschter Kopierzuweisungsoperator: `PortapapelesSistema` kann nicht kopiert werden. |
| `std::vector<std::string> archivosEnPortapapeles() const override` | Gibt die Dateipfade der Zwischenablage zurück: unter Windows aus `CF_HDROP`; unter Linux interpretiert sie den Text als `text/uri-list` und, falls keine URIs vorhanden sind, als zeilenweise getrennte absolute Pfade; unter Android gibt sie einen leeren Vektor zurück. |
| `bool disponible(std::string * motivo=nullptr) const override` | Gibt an, ob die Zwischenablage abgefragt werden kann: unter Windows, wenn das Format `CF_HDROP` vorhanden ist; unter Linux, wenn ein Fenster zugeordnet ist (andernfalls wird der Grund geschrieben); unter Android immer `false`. |
| `~PortapapelesSistema() = default` | Standarddestruktor. |

## [`FileManager/Portapapeles/PortapapelesSistema.cpp`](../../FunshiEngineGL/src/FileManager/Portapapeles/PortapapelesSistema.cpp)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `std::vector<std::string> leerPortapapelesWindows(std::string * motivo)` | Öffnet unter Windows die Zwischenablage, liest den Block `CF_HDROP` und interpretiert ihn mit `parsearDropFiles`. Gibt einen leeren Vektor zurück, wenn keine Dateien vorhanden sind oder die Zwischenablage belegt ist; in diesem Fall wird die Erklärung in `motivo` geschrieben. |
| `bool hayPortapapelesWindows(std::string * motivo)` | Gibt unter Windows an, ob die Zwischenablage das Format `CF_HDROP` bereitstellt. |

## [`FileManager/Procesos/Proceso.h`](../../FunshiEngineGL/src/FileManager/Procesos/Proceso.h)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `inline std::string citar(const std::string & ruta)` | Setzt ein Argument für die Windows-Befehlszeile in Anführungszeichen: maskiert innere Anführungszeichen als `\"` und verdoppelt nur die abschließenden Backslashes. |
| `inline std::string lineaDeArgumentos(const std::vector<std::string> & argv)` | Gibt die Windows-Befehlszeile zurück, die aus jedem mit `citar` zitierten und durch ein Leerzeichen getrennten Argument gebildet wird. |
| `inline bool esScriptBatchWindows(const std::string & ejecutable)` | Gibt an, ob die ausführbare Datei ohne Unterscheidung der Groß- und Kleinschreibung auf `.bat` oder `.cmd` endet. |
| `inline std::string lineaParaEjecutableWindows(const std::vector<std::string> & argv)` | Erstellt die Befehlszeile für `CreateProcessW`; ist die ausführbare Datei ein Batch-Skript, wird sie in `cmd.exe /d /s /c "..."` eingeschlossen. |
| `int ejecutar(const std::vector<std::string> & argv,const std::string & log=std::string (),const std::string & cwd=std::string (),const std::vector<std::pair<std::string,std::string>> & entornoExtra={},bool truncarLog=true,const std::string & stdinArchivo=std::string ())` | Startet `argv[0]` mit seinen Argumenten ohne Shell (`CreateProcessW` oder `fork`+`execvp`) und blockiert bis zum Ende, mit optionalem Log von stdout/stderr, Arbeitsverzeichnis, zusätzlichen Umgebungsvariablen und stdin aus einer Datei. Gibt den Exit-Code zurück oder -1 (127, wenn unter POSIX `exec` fehlschlägt), wenn der Prozess nicht startete. |
| `int ejecutarConBloque(const std::vector<std::string> & argv,const std::wstring & bloqueEntorno,const std::string & log=std::string (),const std::string & cwd=std::string ())` | Nur Windows: wie `ejecutar`, aber mit einem bereits erstellten vollständigen UTF-16-Umgebungsblock. Gibt den Exit-Code zurück oder -1, wenn `argv` leer ist oder der Prozess nicht startete. |
| `int ejecutarCmdCrudo(const std::string & receta,const std::string & log)` | Nur Windows: startet `cmd.exe` mit dem Rezept unverändert, ohne es in Anführungszeichen zu setzen, leitet die Ausgabe in das Log um und wartet auf das Ende. Gibt den Exit-Code zurück oder -1, wenn der Prozess nicht startete. |

## [`FileManager/Procesos/Proceso.cpp`](../../FunshiEngineGL/src/FileManager/Procesos/Proceso.cpp)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `std::wstring ancho(const std::string & texto)` | Wandelt unter Windows eine Bytefolge mit der aktiven Codepage (`CP_ACP`) in `std::wstring` um. Gibt eine leere Zeichenkette zurück, wenn die Eingabe leer ist oder die Umwandlung fehlschlägt. |
| `std::wstring bloqueConExtra(const std::vector<std::pair<std::string,std::string>> & entornoExtra)` | Stellt unter Windows einen UTF-16-Umgebungsblock mit den Variablen des aktuellen Prozesses plus denen aus `entornoExtra` (die überschreiben) zusammen, alphabetisch sortiert und mit doppeltem Nullzeichen abgeschlossen, bereit für `CreateProcessW`. |
| `int lanzar(const std::wstring & linea,const std::string & log,const std::string & cwd,const wchar_t * bloque,bool truncarLog,const std::string & stdinArchivo=std::string ())` | Startet unter Windows die Befehlszeile mit `CreateProcessW` ohne Fenster, leitet stdin aus `stdinArchivo` (oder `NUL`) und stdout/stderr in die Logdatei um (abgeschnitten oder im Anhängemodus) und blockiert, bis sie beendet ist. Gibt den Exit-Code zurück oder -1, wenn die Dateien nicht geöffnet oder der Prozess nicht gestartet werden konnte. |
