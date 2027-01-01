# API-Referenz — Terminal

[Español](Terminal.md) · [English](Terminal.en.md) · [Português](Terminal.pt.md) · [Русский](Terminal.ru.md) · **Deutsch** · [日本語](Terminal.ja.md)

Integriertes Terminal des Editors. `TerminalSession` führt eine Shell in einem Pseudoterminal aus (ConPTY unter Windows, `openpty` unter POSIX) und liest ihre Ausgabe in einem eigenen Thread; `TerminalEmulator` interpretiert die xterm/VT-Sequenzen dieser Ausgabe auf einem Zellenraster, und `TerminalUnicode` dekodiert UTF-8 und berechnet die Breite jedes Zeichens.

Jede Datei von `FunshiEngineGL/src/` wird mit ihren Klassen, Structs, Unions und Enums aufgeführt; unter jedem Typ listet eine Tabelle alle seine Memberfunktionen. Funktionen, die zu keinem Typ gehören (frei, auf Namespace-Ebene oder dateiintern), stehen am Ende jeder Datei.

## [`Terminal/BufferSalidaTerminal.h`](../../FunshiEngineGL/src/Terminal/BufferSalidaTerminal.h)

### `class BufferSalidaTerminal`

Noch nicht gelesene Terminalausgabe, begrenzt auf die letzten `maximo` Bytes (standardmäßig 1 MiB) in einem Ringpuffer: Ist der Puffer voll, überschreibt jeder neue Block die ältesten Bytes, ohne den Rest zu verschieben. Wird das Maximum überschritten, ist das erste behaltene Byte dasjenige `maximo` Bytes vor dem Ende; sind die ihm vorausgehenden Bytes UTF-8-Folgebytes (`0x80`-`0xBF`), weicht der Schnitt über sie zurück, höchstens `kRetrocesoMaximo` (3), und sie werden ebenfalls behalten.

| Funktion | Beschreibung |
|---|---|
| `explicit BufferSalidaTerminal(std::size_t maximo=kMaximoPorDefecto)` | Erzeugt den leeren Puffer mit dem angegebenen Maximum (mindestens 1); die Kapazität des vollen Rings ist `maximo` plus `kRetrocesoMaximo`. Bis zum ersten `agregar` wird kein Speicher reserviert. |
| `void agregar(const char * datos,std::size_t cantidad)` | Hängt `cantidad` Bytes am Ende an. Überschreitet der gespeicherte Inhalt das Maximum, verwirft sie den Anfang nach der Schnittregel; bei vollem Ring kopiert sie nur die neuen Bytes. |
| `std::string extraer()` | Gibt den gespeicherten Inhalt in Reihenfolge zurück und leert den Puffer; ist der Ring über 64 KiB gewachsen, gibt sie ihn frei. |
| `std::size_t tamano() const` | Gibt die Anzahl der gespeicherten Bytes zurück. |
| `bool vacio() const` | Gibt an, ob keine Bytes gespeichert sind. |
| `std::size_t maximo() const` | Gibt die Anzahl der Bytes zurück, die beim Kürzen behalten werden. |
| `std::uint64_t bytesMovidos() const` | Gibt die beim Wachsen innerhalb des Puffers kopierten Bytes zurück, ohne die mit `agregar` eingehenden und die mit `extraer` ausgehenden. |
| `void asegurarCapacidad(std::size_t necesaria)` | Vergrößert den Ring (durch Verdoppeln, ab 4 KiB bis zur Kapazität), damit `necesaria` Bytes passen, und legt den gespeicherten Inhalt an den Anfang des neuen Rings. |
| `char byteEn(std::uint64_t posicion) const` | Gibt das Byte an der absoluten Stromposition `posicion` zurück. |
| `void copiarDesde(std::uint64_t posicion,const char * datos,std::size_t cantidad)` | Kopiert `cantidad` Bytes ab der absoluten Position `posicion` in einem oder zwei Abschnitten in den Ring. |

## [`Terminal/BufferSalidaTerminal.cpp`](../../FunshiEngineGL/src/Terminal/BufferSalidaTerminal.cpp)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `bool esContinuacionUtf8(char c)` | Gibt an, ob das Byte ein UTF-8-Folgebyte ist (`0x80`-`0xBF`). |

## [`Terminal/TerminalEmulator.h`](../../FunshiEngineGL/src/Terminal/TerminalEmulator.h)

### `class TerminalEmulator`

Mit xterm/VT-Sequenzen kompatibler Terminalemulator: interpretiert die Ausgabebytes einer Shell und hält das Zellraster mit seinen Attributen, den Cursor, Scrollränder, den alternativen Bildschirm, einen Verlauf von bis zu 2000 Zeilen, synchronisierte Ausgabe (DEC 2026) und die Cursor-, Einfüge- und Mausmodi. Sammelt die Antworten, die an die Shell zurückgesendet werden müssen.

| Funktion | Beschreibung |
|---|---|
| `TerminalEmulator()` | Konstruktor: erzeugt das Raster mit der Anfangsgröße, gefüllt mit leeren Zellen. |
| `void redimensionar(unsigned columnas,unsigned filas)` | Ändert die Größe des Rasters (begrenzt auf 1–500 Spalten und 1–300 Zeilen) unter Beibehaltung des Inhalts der oberen linken Ecke, auch im gespeicherten Hauptbildschirm; setzt die Ränder zurück, verwirft den synchronisierten Frame und begrenzt die Cursor. Bewirkt nichts, wenn sich die Größe nicht ändert. |
| `void procesar(const std::string & bytes)` | Verarbeitet einen Byteblock mit einer Zustandsmaschine: schreibt Text, führt ESC-Sequenzen (Cursor speichern und wiederherstellen, Indizes, Reset `ESC c`, Zeichensätze), CSI und OSC (beendet durch BEL oder ST) aus und ignoriert den Inhalt von DCS, APC, PM und SOS. |
| `std::string tomarRespuestas()` | Gibt die ausstehenden Antworten an die Shell zurück (Cursorberichte, Geräteattribute, abgefragte Farben) und leert sie. |
| `const std::vector<Celda> & celdas() const` | Gibt das aktuelle, stets aktualisierte interne Raster zurück. |
| `const std::vector<Celda> & celdasVisibles() const` | Gibt das Raster zurück, das gezeichnet werden sollte: das letzte vollständige, eingefrorene Bild, solange die synchronisierte Ausgabe (DEC 2026) aktiv ist, andernfalls das aktuelle Raster. |
| `const std::deque<std::vector<Celda>> & historial() const` | Gibt den Verlauf der aus dem Hauptbildschirm herausgescrollten Zeilen zurück. |
| `void limpiarHistorial()` | Löscht den Zeilenverlauf. |
| `unsigned columnas() const` | Gibt die Anzahl der Spalten des Rasters zurück. |
| `unsigned filas() const` | Gibt die Anzahl der Zeilen des Rasters zurück. |
| `unsigned cursorX() const` | Gibt die Spalte des Cursors zurück. |
| `unsigned cursorY() const` | Gibt die Zeile des Cursors zurück. |
| `bool cursorVisible() const` | Gibt `true` zurück, wenn die Anwendung den Cursor sichtbar gelassen hat (DEC-Modus 25). |
| `FormaCursor formaCursor() const` | Gibt die von der Anwendung angeforderte Cursorform zurück. |
| `bool enPantallaAlternativa() const` | Gibt `true` zurück, wenn der alternative Bildschirm aktiv ist (Modi 47, 1047 oder 1049). |
| `bool cursorAplicacion() const` | Gibt `true` zurück, wenn der Anwendungs-Cursormodus (DECCKM) aktiv ist, der die von den Pfeiltasten gesendeten Sequenzen ändert. |
| `bool pegadoCorchetes() const` | Gibt `true` zurück, wenn Bracketed Paste aktiv ist (Modus 2004). |
| `int modoRaton() const` | Gibt den aktiven Mausverfolgungsmodus zurück (1000, 1002 oder 1003) oder 0, wenn er deaktiviert ist. |
| `bool ratonSgr() const` | Gibt `true` zurück, wenn die Maus mit SGR-Kodierung gemeldet werden soll (Modus 1006). |
| `bool salidaSincronizada() const` | Gibt `true` zurück, wenn die synchronisierte Ausgabe (DEC 2026) aktiv ist. |
| `static void resolverColor256(int indice,std::uint8_t & r,std::uint8_t & g,std::uint8_t & b)` | Wandelt einen Index der 256-Farben-Palette in RGB um: die 16 Grundfarben, den 6 × 6 × 6-Würfel und die Rampe aus 24 Grautönen. |
| `Celda celdaConFondoActual() const` | Gibt eine leere Zelle zurück, die die aktuell gültige Hintergrundfarbe beibehält; wird beim Löschen oder Verschieben verwendet. |
| `void reiniciarAtributos()` | Setzt die Zeichenattribute auf ihre Standardwerte zurück. |
| `void guardarCursor()` | Speichert die Cursorposition und die aktuellen Attribute. |
| `void restaurarCursor()` | Stellt die Cursorposition (auf das Raster begrenzt) und die gespeicherten Attribute wieder her; tut nichts, wenn nichts gespeichert ist. |
| `void poner(unsigned char byte)` | Verarbeitet ein Textbyte: vervollständigt mehrbytige UTF-8-Sequenzen, interpretiert Wagenrücklauf, Zeilenvorschübe, Rückschritt und Tabulator alle 8 Spalten, verwirft andere Steuerzeichen und schreibt die druckbaren Zeichen, wobei der DEC-Grafikzeichensatz übersetzt wird, sofern aktiv. |
| `void escribirGrafico(const std::string & utf8)` | Schreibt eine UTF-8-Glyphe an der Cursorposition mit den aktuellen Attributen: Markierungen mit Nullbreite werden an die vorherige Zelle angehängt und Glyphen doppelter Breite belegen zwei Zellen. Passt den automatischen Zeilenumbruch an und rückt den Cursor vor. |
| `void limpiarMitadAncha(unsigned x,unsigned y)` | Ist die Zelle (`x`, `y`) Teil einer Glyphe doppelter Breite, werden beide Hälften gelöscht, um keine halbe Glyphe im Raster zu hinterlassen. |
| `void ajustarCursorEscritura(int anchoNecesario)` | Bereitet den Cursor zum Schreiben eines Glyphen von `anchoNecesario` Spalten vor: passt er nicht hinein, springt er in die nächste Zeile (und scrollt, wenn er sich am unteren Rand befindet) oder bleibt ohne automatischen Umbruch am rechten Rand. |
| `void ejecutarCsi(char final)` | Führt eine CSI-Sequenz entsprechend ihrem Abschlusszeichen aus: Cursorbewegung, Löschen von Bildschirm und Zeile, Einfügen und Löschen von Zeichen und Zeilen, Scrollen, SGR-Attribute, Status- und Geräteberichte, Cursorform, Fenstergröße, Ränder, private Modi (Cursor, Umbruch, Sichtbarkeit, Einfügen, Maus, synchronisierte Ausgabe, alternativer Bildschirm) und Speichern oder Wiederherstellen des Cursors. |
| `void ejecutarSgr(const std::string & cuerpo)` | Interpretiert die durch `;` und `:` getrennten Parameter einer SGR-Sequenz: Zurücksetzen, Textstile und deren Aufhebung, 16 normale und helle Farben, 256 Farben und RGB-Farbe in den Varianten mit `;` und mit `:` sowie Standardfarben. |
| `void ejecutarOsc()` | Beantwortet die OSC-10- und OSC-11-Abfragen nach Vordergrund- und Hintergrundfarbe mit den Standardfarben des Terminals; andere OSC-Sequenzen werden ignoriert. |
| `void limpiarLinea(unsigned modo)` | Löscht einen Teil der Cursorzeile mit dem aktuellen Hintergrund: vom Cursor bis zum Ende (Modus 0), vom Anfang bis zum Cursor (1) oder die gesamte Zeile (2). |
| `void limpiarPantalla(unsigned modo)` | Löscht einen Teil des Bildschirms mit dem aktuellen Hintergrund: vom Cursor bis zum Ende (Modus 0), vom Anfang bis zum Cursor (1), den gesamten Bildschirm (2) oder Bildschirm und Verlauf (3). |
| `void borrarCaracteres(unsigned n)` | Löscht `n` Zellen ab dem Cursor, ohne den Rest zu verschieben, und bereinigt betroffene Glyphen doppelter Breite. |
| `void insertarCaracteres(unsigned n)` | Fügt am Cursor `n` leere Zellen ein und verschiebt den Rest der Zeile nach rechts; was über den Rand hinausgeht, geht verloren. |
| `void eliminarCaracteres(unsigned n)` | Löscht `n` Zellen am Cursor, verschiebt den Rest der Zeile nach links und füllt das Ende mit leeren Zellen. |
| `void insertarLineas(unsigned n)` | Fügt in der Zeile des Cursors innerhalb des Scrollbereichs `n` leere Zeilen ein und schiebt die folgenden nach unten; bewirkt nichts, wenn sich der Cursor außerhalb der Ränder befindet. |
| `void eliminarLineas(unsigned n)` | Löscht `n` Zeilen in der Cursorzeile innerhalb des Scrollbereichs, schiebt die folgenden nach oben und füllt unten mit leeren Zeilen auf; tut nichts, wenn der Cursor außerhalb der Ränder liegt. |
| `void desplazarArriba(unsigned lineas)` | Scrollt den Scrollbereich `lineas`-mal nach oben und füllt unten mit leeren Zeilen auf; ist der Bereich der gesamte Hauptbildschirm, werden die herausgeschobenen Zeilen im Verlauf gespeichert (maximal 2000). |
| `void desplazarAbajo(unsigned lineas)` | Scrollt den Scrollbereich `lineas`-mal nach unten und füllt oben mit leeren Zeilen auf. |
| `void indiceReverso()` | Führt den umgekehrten Index (`ESC M`) aus: bewegt den Cursor eine Zeile nach oben oder scrollt, wenn er sich am oberen Rand befindet, den Bereich nach unten. |
| `unsigned indice(unsigned x,unsigned y) const` | Gibt den linearen Index der Zelle (`x`, `y`) im Raster zurück, wobei die Koordinaten auf die aktuelle Größe begrenzt werden. |
| `unsigned parametro(std::size_t indice,unsigned defecto) const` | Gibt den numerischen Parameter `idx` der aktuellen CSI-Sequenz zurück oder `defecto`, wenn er nicht existiert oder 0 ist. |
| `std::vector<unsigned> parametros() const` | Gibt die durch `;` getrennten numerischen Parameter der aktuellen CSI-Sequenz zurück, wobei das private Präfix (`?`, `>`, `<`, `=`) und die abschließenden Zwischenbytes ignoriert werden. |

### `enum TerminalEmulator::FormaCursor`

Von der Anwendung mit DECSCUSR angeforderte Cursorform: `Bloque`, `Subrayado` oder `Barra`.

### `struct TerminalEmulator::Celda`

Zelle des Terminalrasters: UTF-8-Text des Glyphen, Vorder- und Hintergrundfarbe (Index aus 256 Farben oder RGB), Attribute fett, gedimmt, kursiv, unterstrichen, invertiert und durchgestrichen und ob es die zweite Hälfte eines Glyphen doppelter Breite ist.

### `enum TerminalEmulator::Estado`

Zustand der Maschine, die die Bytes interpretiert: Text, Escape, Escape mit Zwischenzeichen, CSI, OSC, DCS und APC sowie die Escape-Zustände innerhalb von OSC, DCS und APC zur Erkennung des Terminators ST.

### `struct TerminalEmulator::Atributos`

Aktuelle Zeichenattribute, die auf jedes geschriebene Zeichen angewendet werden: Vorder- und Hintergrundfarbe (Index oder RGB) und Textstile.

### `struct TerminalEmulator::CursorGuardado`

Von DECSC oder `CSI s` gespeicherte Cursorposition und Attribute mit Gültigkeitskennzeichen.

## [`Terminal/TerminalEmulator.cpp`](../../FunshiEngineGL/src/Terminal/TerminalEmulator.cpp)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `TerminalEmulator::Celda celdaVacia()` | Gibt eine leere Zelle mit den Standardattributen zurück (Leerzeichen, Vordergrund 7, kein definierter Hintergrund). |
| `std::string mapearGraficoDec(char c)` | Wandelt ein Zeichen des Grafikzeichensatzes DEC Special Graphics in seine UTF-8-Glyphe um (Ecken und Linien von Boxen, `▒`, `◆`, `·`); die übrigen Zeichen werden unverändert zurückgegeben. |
| `std::vector<unsigned> dividirSubparametros(const std::string & token)` | Teilt einen SGR-Parameter an `:` in numerische Unterparameter auf; leere ergeben 0. |

## [`Terminal/TerminalSession.h`](../../FunshiEngineGL/src/Terminal/TerminalSession.h)

### `class TerminalSession`

Shell-Sitzung auf einem Pseudoterminal: startet die Shell im angegebenen Verzeichnis mit `TERM=xterm-256color` und `COLORTERM=truecolor` (ConPTY mit einem Job Object unter Windows, `openpty` und `fork` unter POSIX), liest ihre Ausgabe in einem eigenen Thread in einen durch einen mutex geschützten Puffer und ermöglicht das Schreiben von Eingaben, das Ändern der Größe und das Beenden. Die Plattformdetails befinden sich in `Impl`.

| Funktion | Beschreibung |
|---|---|
| `TerminalSession()` | Konstruktor: erzeugt den internen Zustand der Sitzung ohne laufenden Prozess. |
| `~TerminalSession()` | Destruktor: stoppt die Shell, wartet auf den Lese-Thread und gibt die Ressourcen des Pseudoterminals frei. |
| `TerminalSession(const TerminalSession &) = delete` | Gelöschter Kopierkonstruktor: `TerminalSession` kann nicht kopiert werden. |
| `TerminalSession & operator =(const TerminalSession &) = delete` | Gelöschter Kopierzuweisungsoperator: `TerminalSession` kann nicht zugewiesen werden. |
| `bool iniciar(const std::string & shell,const std::string & directorio,unsigned columnas,unsigned filas,std::string & error)` | Beendet jede vorherige Sitzung und startet `shell` in `directorio` innerhalb eines Pseudoterminals von `columnas` × `filas` mit konfigurierter Terminalumgebung und startet den Lese-Thread. Gibt `false` mit dem Grund in `error` zurück, wenn Shell oder Verzeichnis fehlen, das Verzeichnis nicht existiert oder das Erstellen des Pseudoterminals oder des Prozesses fehlschlägt. |
| `bool escribir(const std::string & texto)` | Schreibt den gesamten Text unter Sperrung des Steuer-mutex in die Eingabe des Pseudoterminals; unter POSIX wird bei `EAGAIN` bis zu 3-mal mit kurzen Wartezeiten wiederholt und `SIGPIPE` ignoriert. Gibt `false` zurück, wenn die Sitzung nicht aktiv ist oder das Schreiben fehlschlägt. |
| `void redimensionar(unsigned columnas,unsigned filas)` | Ändert die Größe des Pseudoterminals (mindestens 1 × 1) mit `ResizePseudoConsole` unter Windows oder `TIOCSWINSZ` unter POSIX, unter dem Steuer-mutex. |
| `std::string leerSalida()` | Gibt die vom Lese-Thread angesammelte Ausgabe (höchstens das letzte MiB) zurück und leert sie, wobei der Ausgabe-mutex gesperrt wird. |
| `bool estaActiva() const` | Gibt `true` zurück, solange die Shell läuft und ihre Ausgabe weiterhin gelesen wird. |
| `void detener()` | Hält die Sitzung an: unter Windows wird die Pseudokonsole geschlossen, auf den Leser-Thread gewartet und das Job Object beendet, wenn der Prozess nicht innerhalb von 2 Sekunden endet; unter POSIX wird `SIGHUP` an die Gruppe der Shell gesendet, mit Zeitlimits auf den Leser gewartet, `SIGKILL` gesendet, falls er nicht beendet wurde, das Pseudoterminal geschlossen und der Kindprozess eingesammelt. Kann einige Sekunden blockieren. |

## [`Terminal/TerminalSessionDetalle.h`](../../FunshiEngineGL/src/Terminal/TerminalSessionDetalle.h)

### `struct TerminalSession::Impl`

Interner Zustand von `TerminalSession`: Ausgabepuffer und mutex, Aktivitätskennzeichen, Lese-Thread und die Plattform-Handles (Pseudokonsole, Pipes, Prozess und Job Object unter Windows; Master-Deskriptor, PID, Signale für Stopp und Leseende und Bedingungsvariable unter POSIX).

| Funktion | Beschreibung |
|---|---|
| `void leer(HANDLE pipeLectura)` | Schleife des Lese-Threads unter Windows: liest Blöcke von 4 KiB aus der Ausgabe-Pipe von ConPTY und fügt sie dem Puffer hinzu, bis sie geschlossen wird; am Ende wird die Sitzung als inaktiv markiert. |
| `void leer(int fdTerminal,pid_t pidHijo)` | Schleife des Lese-Threads unter POSIX: wartet alle 50 ms mit `poll` auf Daten, fügt das Gelesene dem Puffer hinzu und liest nach Anforderung des Anhaltens noch bis zu 350 ms weiter und leert den Rest. Beim Erreichen des Dateiendes wird versucht, den Kindprozess ohne Blockieren einzusammeln, und das Ende des Lesens gemeldet. |
| `void drenarResto(int fdTerminal,char * bloque,std::size_t tam)` | Liest, was im Pseudoterminal noch verfügbar ist, mit einer Grenze von 64 KiB und 20 ms, und hängt es an den Ausgabepuffer an. |

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `void agregarSalida(std::mutex & mutex,BufferSalidaTerminal & destino,const char * datos,std::size_t cantidad)` | Fügt dem Ausgabe-`BufferSalidaTerminal` unter dem mutex Bytes hinzu; der Puffer behält das letzte MiB. |
| `std::wstring convertirAncho(const std::string & texto)` | Wandelt UTF-8-Text mit `MultiByteToWideChar` in `std::wstring` um; gibt eine leere Zeichenkette zurück, wenn die Eingabe leer ist oder kein gültiges UTF-8 ist. Existiert nur unter Windows. |
| `inline void ignorarSigpipeUnaVez()` | Legt einmalig im Prozess fest, dass `SIGPIPE` ignoriert wird, damit das Schreiben in ein geschlossenes Pseudoterminal das Programm nicht beendet. |

## [`Terminal/TerminalUnicode.h`](../../FunshiEngineGL/src/Terminal/TerminalUnicode.h)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `inline char32_t decodificarUtf8(const std::string & s)` | Dekodiert das erste UTF-8-Zeichen der Zeichenkette und gibt seinen Codepunkt zurück; gibt 0 zurück, wenn sie leer ist, und `U+FFFD`, wenn die Sequenz ungültig oder unvollständig ist. |
| `inline int anchoColumnas(char32_t cp)` | Gibt die Breite eines Unicode-Codepunkts in Spalten zurück: 0 für Steuerzeichen, kombinierende Zeichen und Zeichen der Breite null, 2 für die breiten oder vollbreiten ostasiatischen Bereiche und die wichtigsten Emojis und 1 für den Rest. |
