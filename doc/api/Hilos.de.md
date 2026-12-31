# API-Referenz — Hilos

[Español](Hilos.md) · [English](Hilos.en.md) · [Português](Hilos.pt.md) · [Русский](Hilos.ru.md) · **Deutsch** · [日本語](Hilos.ja.md)

Nebenläufigkeitsinfrastruktur der Engine. Registriert und fragt den Hauptthread ab (Thread-Affinität für OpenGL, ImGui und andere nicht threadsichere APIs), stellt den Thread-Pool `MotorHilos` und den Manager `TareasScript` bereit, der im Namen der Skriptverhaltensweisen Hintergrundarbeit, Aufrufe im Hauptthread und Wartevorgänge ausführt.

Jede Datei von `FunshiEngineGL/src/` wird mit ihren Klassen, Structs, Unions und Enums aufgeführt; unter jedem Typ listet eine Tabelle alle seine Memberfunktionen. Funktionen, die zu keinem Typ gehören (frei, auf Namespace-Ebene oder dateiintern), stehen am Ende jeder Datei.

## [`Hilos/HiloActual.h`](../../FunshiEngineGL/src/Hilos/HiloActual.h)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `void fijarHiloPrincipal()` | Registriert den aufrufenden Thread als Hauptthread der Engine und markiert, dass er festgelegt wurde. |
| `bool esHiloPrincipal()` | Gibt `true` zurück, wenn der aufrufende Thread der registrierte Hauptthread ist; `false`, wenn nicht, oder wenn `fijarHiloPrincipal` noch nicht aufgerufen wurde. |
| `bool hiloPrincipalFijado()` | Gibt `true` zurück, wenn der Hauptthread bereits mit `fijarHiloPrincipal` registriert wurde. |

## [`Hilos/MotorHilos.h`](../../FunshiEngineGL/src/Hilos/MotorHilos.h)

### `class MotorHilos`

Thread-Pool der Engine: eine Warteschlange von `std::function<void()>`-Aufgaben, die von einigen wenigen bei der Konstruktion erzeugten Threads ausgeführt werden. Jede Aufgabe wird einmal ausgeführt, Ausnahmen werden im Diagnosekanal protokolliert, ohne den Pool anzuhalten, und beim Schließen wird die Warteschlange abgearbeitet und auf die Threads gewartet. Wird dort injiziert, wo er verwendet wird, und bietet außerdem einen prozessweit gemeinsam genutzten Pool.

| Funktion | Beschreibung |
|---|---|
| `explicit MotorHilos(std::size_t numHilos=0,RegistroDiagnosticos * registro=nullptr)` | Erzeugt `numHilos` Worker-Threads (0 = aus der Hardware abgeleitete Anzahl), die auf Aufgaben warten; `registro` ist das Diagnoseregister für Fehlschläge (`nullptr` = das globale). |
| `~MotorHilos()` | Ruft `cerrar` auf: nimmt keine Aufgaben mehr an, leert die Warteschlange und wartet auf die Threads. |
| `MotorHilos(const MotorHilos &) = delete` | Gelöschter Kopierkonstruktor: `MotorHilos` kann nicht kopiert werden. |
| `MotorHilos & operator =(const MotorHilos &) = delete` | Gelöschter Kopierzuweisungsoperator: `MotorHilos` kann nicht kopiert werden. |
| `bool encolar(Tarea tarea)` | Fügt die Aufgabe unter dem mutex der Warteschlange hinzu und weckt einen Thread auf. Gibt `false` zurück, wenn die Aufgabe leer ist oder der Pool bereits schließt. |
| `void esperar()` | Blockiert, bis die Warteschlange leer ist und keine Aufgaben mehr ausgeführt werden. |
| `void cerrar()` | Markiert den Pool als schließend, weckt alle Threads auf, damit sie die Warteschlange abarbeiten, und wartet mit `join` auf jeden einzelnen; wird die Funktion aus einem Thread des Pools selbst aufgerufen, wird dieser Thread abgekoppelt. Ist idempotent. |
| `std::size_t numHilos() const` | Gibt die Anzahl der lebenden Worker-Threads zurück. |
| `std::size_t pendientes() const` | Gibt die Aufgaben in der Warteschlange plus die laufenden zurück. |
| `std::size_t tareasEjecutadas() const` | Gibt zurück, wie viele Aufgaben ihre Ausführung beendet haben, mit oder ohne Ausnahme. |
| `std::size_t tareasFallidas() const` | Gibt zurück, wie viele Aufgaben eine Ausnahme geworfen haben. |
| `bool cerrado() const` | Gibt `true` zurück, wenn der Pool bereits mit dem Schließen begonnen hat. |
| `static MotorHilos & compartido()` | Gibt den gemeinsam genutzten Pool des Prozesses zurück und erstellt ihn mit der Standardanzahl von Threads, falls er nicht existiert oder bereits geschlossen wurde. Sperrt einen statischen mutex. |
| `static void apagarCompartido()` | Entfernt unter seinem mutex den gemeinsam genutzten Pool und schließt ihn, wobei gewartet wird, bis seine ausstehenden Aufgaben abgeschlossen sind. |
| `void bucleHilo()` | Schleife jedes Worker-Threads: wartet auf Aufgaben, entnimmt sie der Warteschlange, führt sie aus, aktualisiert die Zähler und benachrichtigt den Wartenden; endet, wenn der Pool schließt und die Warteschlange leer ist. |
| `void ejecutarTarea(const Tarea & tarea)` | Führt die Aufgabe aus und fängt jede Ausnahme ab; löst sie eine aus, wird der Fehlerzähler erhöht und dies mit dem Code `hilos-tarea` protokolliert. |
| `void registrarFallo(const std::string & codigo,const std::string & mensaje)` | Registriert einen Fehler der Kategorie `Hilos` im injizierten Diagnoseregister oder, falls keines vorhanden ist, im globalen. |

## [`Hilos/MotorHilos.cpp`](../../FunshiEngineGL/src/Hilos/MotorHilos.cpp)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `std::size_t numeroDeHilosPorDefecto()` | Gibt die Standardanzahl der Threads des Pools zurück: die Hardwarekerne minus eins, mindestens 1 und höchstens 4. |
| `std::mutex & mutexPoolCompartido()` | Gibt den statischen mutex zurück, der das Erstellen und Herunterfahren des gemeinsam genutzten Pools schützt. |
| `std::unique_ptr<MotorHilos> & instanciaPoolCompartido()` | Gibt die Referenz auf den statischen `std::unique_ptr` zurück, der den gemeinsam genutzten Pool des Prozesses hält. |

## [`Hilos/TareasScript.h`](../../FunshiEngineGL/src/Hilos/TareasScript.h)

### `class TareasScript`

Aufgabenverwaltung der Skripte auf einem eigenen `MotorHilos`. Führt Hintergrundarbeiten mit einem optionalen Callback im Hauptthread, Funktionen im Hauptthread und Wartezeiten in Spielsekunden aus; jede Aufgabe hat einen Besitzer (das Verhalten, das sie angefordert hat), und `detenerDe` bricht ab, was noch nicht begonnen hat, wartet auf Laufendes und gibt ihre Funktionen frei.

| Funktion | Beschreibung |
|---|---|
| `explicit TareasScript(std::size_t numHilos=0,RegistroDiagnosticos * registro=nullptr)` | Erzeugt den internen Pool mit `numHilos` Threads (2, wenn 0) und speichert das Diagnoseregister für Fehlschläge. |
| `~TareasScript()` | Markiert den Manager als schließend, stoppt alle Aufgaben unter Warten auf laufende Arbeiten und schließt den Pool. |
| `TareasScript(const TareasScript &) = delete` | Gelöschter Kopierkonstruktor: `TareasScript` kann nicht kopiert werden. |
| `TareasScript & operator =(const TareasScript &) = delete` | Gelöschter Kopierzuweisungsoperator: `TareasScript` kann nicht kopiert werden. |
| `int enSegundoPlano(Dueno dueno,Funcion trabajo,Funcion alTerminar={},Funcion liberar={})` | Registriert eine Aufgabe, deren `trabajo` im Pool eingereiht wird und deren `alTerminar` anschließend innerhalb von `procesar` im Hauptthread läuft. Gibt die ID (> 0) zurück oder 0, wenn `trabajo` leer ist oder der Manager schließt, wobei in diesem Fall `liberar` aufgerufen wird. Kann aus jedem Thread aufgerufen werden. |
| `int enHiloPrincipal(Dueno dueno,Funcion funcion,Funcion liberar={})` | Registriert eine Funktion, die beim nächsten `procesar` im Hauptthread ausgeführt wird. Gibt die ID zurück oder 0, wenn die Funktion leer ist oder der Manager schließt (wobei `liberar` aufgerufen wird). |
| `int despues(Dueno dueno,float segundos,Funcion funcion,Funcion liberar={})` | Registriert eine Funktion, die im Hauptthread ausgeführt wird, wenn `procesar` `segundos` Spielzeit abgezogen hat (0 = das nächste Bild). Gibt die ID zurück oder 0, wenn die Funktion leer ist oder der Manager schließt. |
| `bool cancelar(int id)` | Markiert die Aufgabe als abgebrochen, damit sie `alTerminar` nicht aufruft; eine bereits laufende Arbeit läuft bis zum Ende weiter. Gibt `true` zurück, wenn sie existierte und nicht abgebrochen war. |
| `static bool canceladaActual()` | Gibt innerhalb einer Hintergrundarbeit `true` zurück, wenn deren Aufgabe abgebrochen wurde; außerhalb einer Arbeit `false`. |
| `static Dueno duenoActual()` | Gibt den Besitzer des in diesem Thread laufenden Codes zurück (den der laufenden Aufgabe oder den durch `DuenoEnCurso` festgelegten) oder `nullptr`, wenn er nicht bekannt ist. |
| `void procesar(float segundos)` | Durchläuft im Hauptthread eine Kopie der Aufgaben in der Reihenfolge ihrer Anlage: führt die `alTerminar` abgeschlossener, nicht abgebrochener Arbeiten, die für den Hauptthread angeforderten Funktionen und die Wartevorgänge aus, deren Restzeit null erreicht hat, und entfernt erledigte oder abgebrochene Aufgaben. Was während des Durchlaufs angefordert wird, bleibt für den nächsten Frame. |
| `void detenerDe(Dueno dueno)` | Bricht alle Aufgaben des Besitzers ab, blockiert, bis ihre laufenden Hintergrundarbeiten beendet sind, und entfernt sie, indem ihre `liberar` aufgerufen werden. Muss aus dem Hauptthread aufgerufen werden. |
| `void detenerTodo()` | Bricht die Aufgaben aller Besitzer ab, wartet auf sie und entfernt sie. |
| `std::size_t activas(Dueno dueno=nullptr) const` | Gibt zurück, wie viele nicht entfernte Aufgaben der Besitzer hat, oder die Gesamtzahl, wenn `dueno` `nullptr` ist. |
| `void fijarAvisoEspera(float segundos)` | Legt die Wartesekunden fest, ab denen beim Anhalten eines Besitzers eine Warnung protokolliert wird, dass eine Hintergrundarbeit noch läuft. |
| `int alta(Ptr entrada)` | Weist dem Eintrag die nächste freie positive ID zu und fügt ihn unter dem mutex der Aufgabenzuordnung und der geordneten Liste hinzu. Gibt die ID zurück oder 0, wenn die Verwaltung gerade schließt. |
| `void correrTrabajo(const Ptr & entrada)` | Führt die Arbeit des Eintrags in einem Thread des Pools aus, sofern sie noch nicht begonnen hat und nicht abgebrochen ist, wobei das Abbruchflag und der Thread-Besitzer gesetzt werden; am Ende wird er als `Lista` markiert und der Wartende benachrichtigt. |
| `void ejecutarSeguro(const Funcion & funcion,const char * que)` | Führt die Funktion aus, fängt jede Ausnahme ab und meldet sie als Fehler `tarea-script` im Diagnoseprotokoll oder, ohne Protokoll, in `std::cerr`. |
| `void retirar(const std::vector<Ptr> & entradas)` | Markiert die Einträge als zurückgezogen und abgebrochen, entfernt sie aus der Map und der Liste und ruft anschließend außerhalb des Mutex ihr `liberar` auf und zerstört ihre Funktionen. |
| `void detenerSi(const std::function<bool (const Entrada &)> & condicion)` | Bricht die Aufgaben ab, die die Bedingung erfüllen, wartet auf das Ende der im Pool laufenden (und protokolliert eine Warnung, wenn sie den Schwellenwert überschreiten) und entfernt sie, wobei die gerade ausgeführte Hauptthread-Funktion für `procesar` bleibt. |

### `class TareasScript::DuenoEnCurso`

RAII-Guard, der für die Dauer seiner Lebenszeit den aktuellen Besitzer des Threads (`duenoActual`) setzt und bei seiner Zerstörung den vorherigen wiederherstellt. Die Engine verwendet ihn beim Aufruf der Methoden eines Verhaltens.

| Funktion | Beschreibung |
|---|---|
| `explicit DuenoEnCurso(Dueno dueno)` | Speichert den aktuellen Besitzer des Threads und setzt `dueno` als neuen aktuellen Besitzer. |
| `~DuenoEnCurso()` | Stellt den Besitzer wieder her, der vor der Konstruktion des Guards aktiv war. |
| `DuenoEnCurso(const DuenoEnCurso &) = delete` | Gelöschter Kopierkonstruktor: `DuenoEnCurso` kann nicht kopiert werden. |
| `DuenoEnCurso & operator =(const DuenoEnCurso &) = delete` | Gelöschter Kopierzuweisungsoperator: `DuenoEnCurso` kann nicht kopiert werden. |

### `enum TareasScript::Tipo`

Aufgabentyp: `SegundoPlano` (Arbeit im Pool mit nachfolgendem Callback), `HiloPrincipal` (Funktion für den nächsten Frame) oder `Despues` (Funktion nach einer Wartezeit in Spielsekunden).

### `enum TareasScript::Estado`

Zustand einer Aufgabe: nicht begonnen (Anfangswert), `Corriendo` oder `Lista` (abgeschlossen).

### `struct TareasScript::Entrada`

Interner Eintrag einer Aufgabe: ID, Besitzer, Typ, Zustand, atomares Abbruch-Flag, ob sie bereits entfernt wurde, verbleibende Wartezeit und die Funktionen `trabajo`, `alTerminar` und `liberar`.
