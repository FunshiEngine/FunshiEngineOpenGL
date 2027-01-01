# API-Referenz — Diagnosticos

[Español](Diagnosticos.md) · [English](Diagnosticos.en.md) · [Português](Diagnosticos.pt.md) · [Русский](Diagnosticos.ru.md) · **Deutsch** · [日本語](Diagnosticos.ja.md)

Strukturiertes Diagnoseregister der Engine. Speichert Ereignisse mit Stufe, Modul, Meldung, Ausnahmetyp und Stacktrace im Speicher und in JSON-Lines-Dateien pro Projekt oder global und bietet Hilfsfunktionen zum Registrieren von Ausnahmen und Fehlern, ohne Fehler weiterzugeben.

Jede Datei von `FunshiEngineGL/src/` wird mit ihren Klassen, Structs, Unions und Enums aufgeführt; unter jedem Typ listet eine Tabelle alle seine Memberfunktionen. Funktionen, die zu keinem Typ gehören (frei, auf Namespace-Ebene oder dateiintern), stehen am Ende jeder Datei.

## [`Diagnosticos/EscritorDiagnosticos.h`](../../FunshiEngineGL/src/Diagnosticos/EscritorDiagnosticos.h)

### `class EscritorDiagnosticos`

Schreibt die JSON-Zeilen des Diagnoseprotokolls in seine Datei. Jeder Schreibvorgang erreicht das Betriebssystem, bevor er zurückkehrt, und meldet, ob geschrieben werden konnte. Im persistenten Modus (nur POSIX, `kPersistenteDisponible`) hält er die Datei zwischen Schreibvorgängen mit `O_APPEND` offen und öffnet sie neu, wenn sich der Pfad ändert oder der Pfad nicht mehr dieselbe Datei benennt (gleiches Gerät und gleicher Inode); unter Windows öffnet, schreibt und schließt er bei jedem Schreibvorgang, sodass die Datei nicht offen bleibt und der Projektordner gelöscht oder umbenannt werden kann.

| Funktion | Beschreibung |
|---|---|
| `explicit EscritorDiagnosticos(bool persistente=kPersistenteDisponible)` | Erzeugt den Schreiber; der persistente Modus wird nur aktiviert, wenn er angefordert wird und die Plattform ihn unterstützt. |
| `~EscritorDiagnosticos()` | Destruktor: schließt die Datei, falls sie offen geblieben ist. |
| `EscritorDiagnosticos(const EscritorDiagnosticos &) = delete` | Gelöschter Kopierkonstruktor: `EscritorDiagnosticos` kann nicht kopiert werden. |
| `EscritorDiagnosticos & operator =(const EscritorDiagnosticos &) = delete` | Gelöschter Kopierzuweisungsoperator: `EscritorDiagnosticos` kann nicht kopiert werden. |
| `bool agregar(const std::filesystem::path & archivo,const std::string & texto)` | Hängt `texto` an das Ende von `archivo` an und legt bei Bedarf den Ordner an. Im persistenten Modus verwendet er die offene Datei weiter, wenn der Pfad gleich ist und weiterhin dieselbe Datei benennt; andernfalls öffnet er sie neu. Gibt `false` zurück, wenn der Ordner nicht angelegt oder die Datei nicht geöffnet oder beschrieben werden konnte. |
| `bool reemplazar(const std::filesystem::path & archivo,const std::string & contenido)` | Gibt die offene Datei frei und lässt in `archivo` genau `contenido` stehen (kürzt und schreibt), wobei bei Bedarf der Ordner angelegt wird; im persistenten Modus bleibt die Datei für die folgenden Schreibvorgänge offen. Gibt bei einem Fehler `false` zurück. |
| `void cerrar()` | Schließt die offene Datei, falls vorhanden; der nächste Schreibvorgang öffnet sie erneut. |
| `bool persistente() const` | Gibt an, ob der Schreiber die Datei zwischen Schreibvorgängen offen hält. |
| `bool abierto() const` | Gibt an, ob eine Datei geöffnet ist. |
| `std::size_t aperturas() const` | Gibt zurück, wie oft seit der Erzeugung des Schreibers eine Datei geöffnet wurde. |
| `bool abrir(const std::filesystem::path & archivo,bool truncar)` | Unter POSIX legt sie den Ordner von `archivo` an, öffnet die Datei mit `O_WRONLY`, `O_CREAT`, `O_APPEND`, `O_CLOEXEC` (und `O_TRUNC`, wenn `truncar`), speichert Gerät und Inode und zählt das Öffnen. Gibt bei einem Fehler `false` zurück. |
| `bool sigueSiendoElMismo() const` | Gibt unter POSIX `true` zurück, wenn der geöffnete Pfad weiterhin dieselbe Datei benennt (gleiches Gerät und gleicher Inode laut `stat`); `false`, wenn sie gelöscht, umbenannt oder ersetzt wurde. |

## [`Diagnosticos/EscritorDiagnosticos.cpp`](../../FunshiEngineGL/src/Diagnosticos/EscritorDiagnosticos.cpp)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `bool crearCarpetaDe(const std::filesystem::path & archivo)` | Legt den übergeordneten Ordner von `archivo` an, falls es einen hat; gibt `false` zurück, wenn er nicht angelegt werden konnte. |
| `bool escribirDeUnaVez(const std::filesystem::path & archivo,const std::string & texto,bool truncar)` | Öffnet `archivo` mit einem `std::ofstream` (anhängend oder kürzend je nach `truncar`), schreibt `texto`, leert den Puffer und schließt. Gibt `false` zurück, wenn das Öffnen oder Schreiben fehlschlägt. |
| `bool escribirTodo(int descriptor,const std::string & texto)` | Schreibt den gesamten `texto` mit `write` in den Deskriptor und wiederholt bei `EINTR` und Teilschreibvorgängen. Nur unter POSIX. |

## [`Diagnosticos/RegistroDiagnosticos.h`](../../FunshiEngineGL/src/Diagnosticos/RegistroDiagnosticos.h)

### `enum NivelDiagnostico`

Schweregrad eines Diagnoseereignisses: `Depuracion`, `Informacion`, `Advertencia`, `Error` und `Critico`.

### `struct EventoDiagnostico`

Einzelnes Diagnoseereignis: UTC-Datum, Stufe, Ursprungsmodul, Meldung, Projekt, Ausnahmetyp und Stacktrace. Ist die Einheit, die `RegistroDiagnosticos` speichert und persistiert.

### `class RegistroDiagnosticos`

Durch einen mutex geschützter Speicher für strukturierte Diagnosen, der die letzten Ereignisse im Speicher hält und sie an eine JSON-Lines-Datei anhängt. Jedes Projekt schreibt in seine eigene Datei unter seinem Ordner `Memory/Diagnosticos`, und ohne Projekt wird eine globale Datei im Ordner `logs` der Engine verwendet; stellt eine globale Instanz und einen Revisionszähler zur Erkennung von Änderungen bereit. Die Zeilen werden unter dem mutex mit einem `EscritorDiagnosticos` geschrieben.

| Funktion | Beschreibung |
|---|---|
| `explicit RegistroDiagnosticos(std::filesystem::path archivo,std::size_t maximoEnMemoria=2000)` | Erzeugt das der angegebenen Datei zugeordnete Register und lädt bis zu `maximoEnMemoria` vorhandene Ereignisse dieser Datei in den Speicher (mindestens 1). |
| `bool registrar(EventoDiagnostico evento)` | Sperrt den Mutex, fügt das Ereignis im Speicher hinzu und hängt es an die Datei an. Gibt `false` zurück, wenn der Ordner nicht erstellt oder die Zeile nicht geschrieben werden konnte. |
| `bool registrarUnaVez(EventoDiagnostico evento,const std::string & clave,std::chrono::milliseconds intervaloMinimo=std::chrono::seconds (3))` | Registriert das Ereignis nur, wenn innerhalb von `intervaloMinimo` kein anderes mit demselben `clave` registriert wurde; wird es wegen Wiederholung verworfen, gibt die Funktion `true` zurück, ohne zu schreiben. Andernfalls verhält sie sich wie `registrar`. |
| `std::vector<EventoDiagnostico> ultimos(std::size_t limite=100) const` | Gibt eine Kopie der letzten `limite` Ereignisse im Speicher in chronologischer Reihenfolge zurück. |
| `std::vector<EventoDiagnostico> todos() const` | Gibt eine Kopie aller Ereignisse im Speicher zurück. |
| `Resumen resumen() const` | Durchläuft die Ereignisse im Speicher unter dem Mutex und gibt eine `Resumen` mit der Anzahl der Fehler und Warnungen und dem letzten Ereignis zurück. |
| `std::filesystem::path archivo() const` | Gibt den Pfad der verwendeten JSON-Lines-Datei zurück. |
| `bool limpiarTodo()` | Leert die Ereignisse im Speicher, erhöht die Revision und kürzt die Datei auf der Festplatte. Gibt `false` zurück, wenn der Ordner nicht erstellt oder die Datei nicht geöffnet werden konnte. |
| `bool insertarAntes(std::vector<EventoDiagnostico> eventos)` | Stellt die empfangenen Ereignisse den bereits im Speicher befindlichen voran, kürzt auf das konfigurierte Maximum und schreibt die gesamte Datei neu. Gibt `false` zurück, wenn das Schreiben fehlschlägt. |
| `std::uint64_t revision() const` | Gibt den Revisionszähler zurück, der bei jeder Änderung von Ereignissen oder der Datei steigt. |
| `void cambiarArchivo(std::filesystem::path archivo,std::string proyecto=std::string ())` | Lädt die Ereignisse der neuen Datei, gibt die offene Datei frei und verwendet die neue zum Lesen und Schreiben; speichert `proyecto` als Standardwert für Ereignisse ohne Projekt, vergisst die Deduplizierungsschlüssel und erhöht die Revision. |
| `void usarProyecto(const std::string & nombre)` | Wechselt zur Diagnosedatei des Projekts `nombre` oder zur globalen, wenn `nombre` leer ist. |
| `std::string proyecto() const` | Gibt den Namen des aktiven Projekts zurück, gelesen unter dem mutex. |
| `static RegistroDiagnosticos & global()` | Gibt die globale Instanz des Registers zurück, die beim ersten Mal auf Basis von `archivoPorDefecto()` erstellt wird. |
| `static std::filesystem::path archivoPorDefecto()` | Gibt den Pfad der globalen Datei zurück: `logs/FunshiEngineGL_diagnosticos.jsonl` innerhalb des Basisverzeichnisses der Engine. |
| `static std::filesystem::path archivoDeProyecto(const std::string & nombre)` | Gibt den Pfad `Diagnosticos/diagnosticos.jsonl` innerhalb des Ordners `Memory` des Projekts `nombre` zurück oder die globale Datei, wenn der Name leer ist. |
| `static std::vector<EventoDiagnostico> leerArchivo(const std::filesystem::path & archivo,std::size_t limite=100)` | Liest eine JSON-Lines-Datei und gibt höchstens die letzten `limite` Ereignisse zurück; ignoriert leere Zeilen oder solche, die kein gültiges JSON sind, und gibt einen leeren Vektor zurück, wenn die Datei nicht geöffnet werden kann. |
| `static std::string nombreNivel(NivelDiagnostico nivel)` | Gibt den in der Datei verwendeten textuellen Namen der Stufe zurück: `debug`, `info`, `warning`, `error` oder `critical`. |
| `bool guardarBajoBloqueo(EventoDiagnostico evento)` | Ergänzt fehlendes Datum und Projekt, fügt das Ereignis im Speicher hinzu und kürzt dabei auf das Maximum, erhöht die Revision und hängt die JSON-Zeile an die Datei an, wobei der Ordner bei Bedarf erstellt wird. Muss mit gehaltenem mutex aufgerufen werden; gibt `false` zurück, wenn das Schreiben fehlschlägt. |

### `struct RegistroDiagnosticos::Resumen`

Zusammenfassung des Registerinhalts: Anzahl der Fehler (einschließlich kritischer), Anzahl der Warnungen und eine Kopie des letzten Ereignisses, wobei `hayUltimo` angibt, ob es existiert.

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `void registrarExcepcionDiagnostica(RegistroDiagnosticos & registro,const std::string & modulo,const std::exception & excepcion,NivelDiagnostico nivel=NivelDiagnostico::Error,const std::string & clave=std::string ())` | Registriert eine Ausnahme in `registro` mit der Meldung von `what()` und dem dynamischen Typ; handelt es sich um eine `RuntimeException`, werden deren Typ und Stacktrace verwendet. Dedupliziert nach `clave` oder nach der Meldung und wirft niemals Ausnahmen. |
| `void registrarExcepcionDiagnostica(const std::string & modulo,const std::exception & excepcion,NivelDiagnostico nivel=NivelDiagnostico::Error,const std::string & clave=std::string ())` | Wie die vorherige Überladung, registriert die Ausnahme jedoch in `RegistroDiagnosticos::global()`. |
| `void registrarFalloDiagnostico(RegistroDiagnosticos & registro,const std::string & modulo,const std::string & codigo,const std::string & mensaje,NivelDiagnostico nivel=NivelDiagnostico::Error)` | Registriert in `registro` einen Fehler mit einem Code (als Ausnahmetyp gespeichert) und einer Meldung, dedupliziert nach Modul, Code und Meldung; wirft niemals Ausnahmen. |
| `void registrarFalloDiagnostico(const std::string & modulo,const std::string & codigo,const std::string & mensaje,NivelDiagnostico nivel=NivelDiagnostico::Error)` | Wie die vorherige Überladung, registriert den Fehler jedoch in `RegistroDiagnosticos::global()`. |

## [`Diagnosticos/RegistroDiagnosticos.cpp`](../../FunshiEngineGL/src/Diagnosticos/RegistroDiagnosticos.cpp)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `std::string fechaUtcAhora()` | Gibt das aktuelle UTC-Datum und die aktuelle UTC-Uhrzeit im ISO-8601-Format mit Millisekunden zurück (`AAAA-MM-DDTHH:MM:SS.mmmZ`); gibt eine leere Zeichenkette zurück, wenn die Uhrzeit nicht in UTC umgewandelt werden kann. |
| `json serializar(const EventoDiagnostico & evento)` | Wandelt ein `EventoDiagnostico` in ein JSON-Objekt mit den Schlüsseln `timestamp`, `level`, `module`, `message`, `project`, `exception` und `stack` um. |
| `std::deque<EventoDiagnostico> aCola(std::vector<EventoDiagnostico> eventos)` | Verschiebt die Ereignisse des Vektors in derselben Reihenfolge in eine `std::deque` und gibt sie zurück. |
| `EventoDiagnostico deserializar(const json & valor)` | Erstellt ein `EventoDiagnostico` aus einem JSON-Objekt mit den Schlüsseln von `serializar`; fehlende Schlüssel bleiben leer und eine unbekannte Stufe wird als `Informacion` interpretiert. |
