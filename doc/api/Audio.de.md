# API-Referenz — Audio

[Español](Audio.md) · [English](Audio.en.md) · [Português](Audio.pt.md) · [Русский](Audio.ru.md) · **Deutsch** · [日本語](Audio.ja.md)

Audio-Subsystem der Engine. `AudioEngine` reiht in einem eigenen Thread die Befehle für Effekte, Listener und Musik ein und führt sie auf einem `IAudioBackend` (miniaudio oder Null) aus; `GestorMusica` verwaltet die Titelliste, die Crossfades und den Musik-Bus auf einem `IMusicaBackend`.

Jede Datei von `FunshiEngineGL/src/` wird mit ihren Klassen, Structs, Unions und Enums aufgeführt; unter jedem Typ listet eine Tabelle alle seine Memberfunktionen. Funktionen, die zu keinem Typ gehören (frei, auf Namespace-Ebene oder dateiintern), stehen am Ende jeder Datei.

## [`Audio/AudioEngine.h`](../../FunshiEngineGL/src/Audio/AudioEngine.h)

### `class AudioEngine`

Fassade des Audio-Subsystems. Stellt die Befehle für Effekte (Wiedergabe, Lautstärke, Dämpfung und 3D-Position), für den Listener und für Musik nicht blockierend in einem eigenen Worker-Thread in die Warteschlange und führt sie auf einem `IAudioBackend` aus; ohne Backend wird `NullAudioBackend` verwendet. Dateien werden über ihren Pfad referenziert, und die Musik wird von einem `GestorMusica` abgespielt, der im Audio-Thread lebt.

| Funktion | Beschreibung |
|---|---|
| `explicit AudioEngine(std::unique_ptr<IAudioBackend> backend)` | Erzeugt den internen Zustand mit dem empfangenen Backend (oder einem `NullAudioBackend`, wenn es `nullptr` ist), stellt den Befehl `Iniciar` in die Warteschlange und startet den Audio-Thread. |
| `AudioEngine()` | Standardkonstruktor: delegiert an den Konstruktor mit Backend und übergibt `nullptr`, sodass `NullAudioBackend` verwendet wird. |
| `~AudioEngine()` | Markiert die Engine als geschlossen, reiht den Befehl `Cierre` ein (der den Musikplayer zerstört und das Backend schließt) und wartet mit `join`, bis der Audio-Thread die Warteschlange geleert hat. |
| `AudioEngine(const AudioEngine &) = delete` | Gelöschter Kopierkonstruktor: `AudioEngine` kann nicht kopiert werden. |
| `AudioEngine & operator =(const AudioEngine &) = delete` | Gelöschter Kopierzuweisungsoperator: `AudioEngine` kann nicht kopiert werden. |
| `int reproducir(const std::string & ruta,float volumen=1.0f,bool bucle=false,const float * posicion=nullptr)` | Reiht die Wiedergabe der Datei von `ruta` mit der angegebenen Lautstärke und Schleife ohne eigene Abschwächung ein; wird `posicion` übergeben, ist der Sound räumlich (3D). Delegiert an `reproducirConAtenuacion` und gibt ein Handle größer oder gleich 0 zurück oder -1, wenn der Pfad leer ist oder die Datei nicht existiert. |
| `int reproducirConAtenuacion(const std::string & ruta,float volumen,bool bucle,const float * posicion,float distMin,float rolloff,float distMax=150.0f)` | Löst den relativen Pfad gegen die Asset-Wurzel auf, prüft, ob die Datei existiert (wobei bereits validierte Pfade gecacht werden), und reiht die Wiedergabe mit einem neuen Handle ein; wenn `distMin > 0` und `rolloff >= 0`, wird diese 3D-Abschwächung angewendet. Gibt das Handle zurück oder -1, wenn der Pfad leer ist oder die Datei nicht existiert (wird im Log gemeldet). |
| `void detener(int handle)` | Reiht das Anhalten des durch `handle` identifizierten Sounds ein; der Audio-Thread hält ihn im Backend an und vergisst das Handle. |
| `void detenerTodo()` | Reiht das Anhalten aller aktiven Effekte ein; der Audio-Thread verwirft zusätzlich alle registrierten Handles. |
| `void limpiarCacheEfectos()` | Leert den Cache der validierten Pfade und stellt einen Befehl in die Warteschlange, der die aktiven Effekte anhält, die dekodierten Buffer des Backends freigibt und die registrierten Handles verwirft. |
| `void setVolumenMaestro(float volumen)` | Reiht die Änderung der Master-Lautstärke des Backends ein. |
| `void setVolumenEfectos(float volumen)` | Begrenzt die Lautstärke auf ein Minimum von 0, speichert sie als aktuelle Effektlautstärke und reiht ihre Anwendung auf den Effektbus ein, was alle laufenden Effekte beeinflusst, ohne die Musik zu berühren. |
| `float volumenEfectos() const` | Gibt unter dem Mutex die zuletzt angeforderte Lautstärke des Effektbusses zurück. |
| `void setVolumenSonido(int handle,float volumen)` | Reiht die Lautstärkeänderung (auf ein Minimum von 0 begrenzt) eines laufenden Sounds ein; tut nichts, wenn `handle` negativ ist. |
| `void setAtenuacionSonido(int handle,float distMin,float rolloff,float distMax=150.0f)` | Reiht die Konfiguration der 3D-Abschwächung eines laufenden Sounds ein, wobei die Mindestdistanz auf 0.01, der `rolloff` auf 0 oder mehr und die Maximaldistanz auf einen Wert größer als die Mindestdistanz begrenzt werden; tut nichts, wenn `handle` negativ ist. |
| `void setPosicionSonido(int handle,float x,float y,float z)` | Reiht die Neupositionierung eines aktiven Sounds in der Welt ein, damit er seinem Objekt folgt. |
| `void setListenerPosition(float x,float y,float z)` | Reiht die neue Position des Listeners für die 3D-Verräumlichung ein; weicht sie pro Achse um weniger als 1e-4 von der zuletzt gesendeten ab, wird nichts eingereiht. |
| `void setListenerOrientacion(const float frente[3],const float arriba[3])` | Normalisiert die Vorwärts- und Aufwärtsvektoren des Listeners und reiht die Ausrichtung ein; tut nichts, wenn einer null ist oder eine nahezu verschwindende Länge hat oder wenn sie (mit Toleranz 1e-4) mit der zuletzt gesendeten übereinstimmt. |
| `void establecerMusicas(const std::vector<std::string> & rutas,bool repetir=true)` | Speichert die geordnete Liste der Spuren und ob sie wiederholt wird, und reiht ihre Übergabe an den `GestorMusica` des Audio-Threads ein. |
| `std::vector<std::string> musicas() const` | Gibt eine Kopie der aktuellen Musiktitelliste zurück, gelesen unter dem mutex. |
| `bool reproducirMusica(const std::string & ruta,float volumen=1.0f,float duracionFundido=-1.0f,bool bucle=false)` | Löst den Pfad auf, prüft, ob die Datei existiert, und reiht die Wiedergabe des Titels mit Lautstärke, Überblendung und Schleife ein, wobei die Musik sofort als mit diesem Pfad spielend markiert wird. Ein negativer Wert für `duracionFundido` verwendet die Dauer des Players, 0 wechselt sofort. Gibt `false` zurück, wenn der Pfad leer ist oder die Datei nicht existiert. |
| `void detenerMusica(float duracionFundido=0.0f)` | Reiht das Anhalten der Musik mit der angegebenen Ausblendung ein; ist die Dauer 0 oder kleiner, wird sofort markiert, dass keine Musik spielt und keine aktuelle Spur vorhanden ist. |
| `bool musicaSonando() const` | Gibt `true` zurück, wenn laut dem letzten beobachtbaren Zustand (oder der zuletzt angeforderten Wiedergabe) ein Titel läuft; `false`, wenn kein interner Zustand vorhanden ist. |
| `std::string musicaActual() const` | Gibt den Pfad des aktiven Titels oder während einer Überblendung den des eingehenden zurück; leere Zeichenkette, wenn keiner vorhanden ist. |
| `void setVolumenMusica(float volumen)` | Reiht die Lautstärkeänderung des Musik-Busses ein. |
| `void silenciarMusica(bool silenciado)` | Reiht die Stummschaltung oder Wiedereinschaltung des Musik-Busses ein, ohne die angeforderte Lautstärke zu verlieren. |
| `void actualizarMusica(float deltaTime)` | Stellt mit `deltaTime` ein Fortschreiten des Musikplayers (laufende Überblendung und automatischer Wechsel zum nächsten Titel) in die Warteschlange; stellt nichts ein, wenn das Delta negativ ist oder weder Musik spielt noch wartet. |
| `void esperarPilaVacia()` | Blockiert den aufrufenden Thread, bis die Warteschlange leer ist und kein Befehl mehr ausgeführt wird oder bis die Engine geschlossen ist. |
| `std::size_t pendientes() const` | Gibt die Anzahl der in der Warteschlange befindlichen Befehle zurück, plus eins, wenn ein Befehl ausgeführt wird. |

## [`Audio/AudioEngine.cpp`](../../FunshiEngineGL/src/Audio/AudioEngine.cpp)

### `enum (anonym)::TipoComando`

Interne Aufzählung, die den Typ jedes Befehls der Audio-Warteschlange kennzeichnet: Start und Beenden des Backends (`Iniciar`, `Cierre`), Effekte (`Reproducir`, `Detener`, `DetenerTodo`, `LimpiarCacheEfectos`), Lautstärken (`Volumen`, `VolumenEfectos`, `VolumenSonido`), Räumlichkeit (`AtenuacionSonido`, `PosicionSonido`, `PosicionListener`, `OrientacionListener`) und Musik (`EstablecerMusicas`, `ReproducirMusica`, `DetenerMusica`, `VolumenMusica`, `SilenciarMusica`, `TickMusica`).

### `struct (anonym)::Comando`

Nachricht, die der Spiel-Thread für den Audio-Thread in die Warteschlange stellt. Fasst den `TipoComando` mit allen möglichen Argumenten zusammen: Handle, Pfad oder Pfadliste, Lautstärke, Überblenddauer, Zeitdelta, Schleife, Position und Up-Vektor, Dämpfungsparameter, Stummschaltung, Listenwiederholung und Sequenznummer der Musik.

### `struct AudioEngine::Impl`

Interner Zustand (pimpl) von `AudioEngine`: mutex und Bedingungsvariable, Befehlswarteschlange, Worker-Thread, Backend und `GestorMusica`, Zuordnung der Handles der Engine zu Backend-IDs, beobachtbarer Musikzustand mit Sequenzzählern, zuletzt gesendete Listener-Werte und Cache der bereits auf der Festplatte geprüften Pfade. Das Backend wird vor dem Musikmanager deklariert, damit dieser zuerst zerstört wird.

| Funktion | Beschreibung |
|---|---|
| `explicit Impl(std::unique_ptr<IAudioBackend> b)` | Konstruiert den internen Zustand und übernimmt den Besitz des empfangenen Backends; die übrigen Member behalten ihre Standardwerte. |

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `void ejecutarComando(struct AudioEngine::Impl * imp,const Comando & c)` | Führt im Audio-Thread einen `Comando` auf dem Backend aus: übersetzt Engine-Handles in Backend-IDs, erstellt beim Start den `GestorMusica` und zerstört ihn vor dem Schließen. Nach einem Musikbefehl wird unter dem mutex der beobachtbare Zustand (spielend, mit Aktivität, aktuelle Spur) nur aktualisiert, wenn keine neueren unverarbeiteten Musikbefehle mehr vorliegen. |
| `void bucleAudio(AudioEngine::Impl * imp)` | Rumpf des Audio-Threads: wartet bis zu 200 ms auf einen neuen Befehl oder das Beenden, führt den entnommenen Befehl mit `ejecutarComando` aus, ruft in jedem Durchlauf `despachar(0.2f)` des Backends auf, um beendete Sounds einzusammeln, und benachrichtigt diejenigen, die auf die Warteschlange warten. Endet, wenn die Engine geschlossen und die Warteschlange leer ist. |

## [`Audio/ExtensionesAudio.h`](../../FunshiEngineGL/src/Audio/ExtensionesAudio.h)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `inline bool esArchivoAudio(const std::filesystem::path & archivo)` | Gibt `true` zurück, wenn die in Kleinbuchstaben umgewandelte Dateierweiterung `.wav`, `.ogg`, `.mp3` oder `.flac` ist. |

## [`Audio/GestorMusica.h`](../../FunshiEngineGL/src/Audio/GestorMusica.h)

### `class GestorMusica`

Musikplayer: verwaltet die geordnete Liste der Titel (nach Pfad), den aktuellen und den eingehenden Titel, die Überblendungen zwischen Titeln, den automatischen Wechsel zum nächsten sowie Lautstärke und Stummschaltung des Busses. Kennt keine Threads: arbeitet auf einem `IMusicaBackend` und schreitet mit dem Zeitdelta der Szene voran; in der Engine wird er vom Audio-Thread von `AudioEngine` erzeugt und verwendet.

| Funktion | Beschreibung |
|---|---|
| `explicit GestorMusica(IMusicaBackend & backend)` | Konstruiert den Player auf dem angegebenen Musik-Backend, ohne Titel, ohne Wiedergabe, mit Bus auf Lautstärke 1, einer standardmäßigen Überblendung von 2 Sekunden und aktivierter Listenwiederholung. |
| `~GestorMusica()` | Stoppt und schließt im Backend alle Titel, die der Player geöffnet hat (aktueller, nächster und die der laufenden Überblendung). |
| `GestorMusica(const GestorMusica &) = delete` | Gelöschter Kopierkonstruktor: `GestorMusica` kann nicht kopiert werden. |
| `GestorMusica & operator =(const GestorMusica &) = delete` | Gelöschter Kopierzuweisungsoperator: `GestorMusica` kann nicht kopiert werden. |
| `void establecerPistas(const std::vector<std::string> & rutas)` | Ersetzt die Spurliste durch die empfangenen Pfade in derselben Reihenfolge, wobei leere verworfen werden. |
| `void anadirPista(const std::string & ruta)` | Hängt den Pfad am Ende der Titelliste an; ignoriert leere Pfade. |
| `void limpiarPistas()` | Leert die Titelliste. |
| `std::vector<std::string> pistas() const` | Gibt eine Kopie der Titelliste in Wiedergabereihenfolge zurück. |
| `bool tienePista(const std::string & ruta) const` | Gibt `true` zurück, wenn der Pfad in der Titelliste enthalten ist. |
| `int indiceDe(const std::string & ruta) const` | Gibt die Position des Pfads in der Titelliste zurück oder -1, wenn er nicht enthalten ist. |
| `void establecerRepetirLista(bool repetir)` | Legt fest, ob nach dem Ende der letzten Spur zur ersten zurückgekehrt wird (`true`) oder die Musik anhält (`false`). |
| `bool repetirLista() const` | Gibt zurück, ob die Titelliste nach dem Ende wiederholt wird. |
| `bool reproducir(const std::string & ruta,float volumen=1.0f,float duracionFundido=-1.0f,bool bucle=false)` | Spielt den Titel von `ruta` mit auf [0, 1] begrenzter Lautstärke ab. Wird dieser Titel bereits eingeblendet oder abgespielt, werden nur Lautstärke und Schleife angepasst, ohne ihn neu zu starten; andernfalls wird ein Wechsel mit Überblendung gestartet (Standarddauer bei negativem Wert, sofort bei 0). Gibt `false` zurück, wenn der Pfad leer ist oder das Backend ihn nicht öffnen konnte. |
| `bool reproducirSiguiente(float volumen=1.0f,float duracionFundido=-1.0f)` | Startet einen Wechsel mit Überblendung zum nächsten Titel der Liste. Gibt `false` zurück, wenn es keinen nächsten gibt (leere Liste, aktueller Titel außerhalb der Liste oder Ende ohne Wiederholung) oder wenn er nicht geöffnet werden konnte. |
| `void detener(float duracionFundido=0.0f)` | Bricht die gerade eingehende Spur ab und hält, falls eine aktuelle Spur vorhanden ist, diese an: mit `duracionFundido > 0` wird eine Ausblendung bis Lautstärke 0 gestartet; andernfalls wird sie sofort angehalten und geschlossen und der aktuelle Zustand geleert. |
| `void volumenBus(float volumen)` | Setzt die Lautstärke des Musik-Busses, begrenzt auf [0, 1], und wendet sie im Backend an. |
| `float volumenBusActual() const` | Gibt die Lautstärke des Musik-Busses zurück. |
| `void silenciarBus(bool silenciado)` | Speichert die Stummschaltung des Musik-Busses und wendet sie im Backend an. |
| `bool busSilenciado() const` | Gibt zurück, ob der Musikbus stummgeschaltet ist. |
| `void duracionFundido(float segundos)` | Legt die Standarddauer der Überblendungen in Sekunden fest (mindestens 0). |
| `float duracionFundidoActual() const` | Gibt die Standarddauer der Überblendungen in Sekunden zurück. |
| `void actualizar(float deltaTime)` | Lässt den Player voranschreiten: führt die laufende Überblendung fort oder startet, wenn der aktuelle Titel beendet ist, diesen erneut, falls er eine Schleife hat, oder wechselt zum nächsten der Liste (oder stoppt, wenn keiner vorhanden ist). Ohne Schleife beginnt sie die Überblendung zum nächsten Titel, wenn dem aktuellen höchstens noch die Überblenddauer verbleibt. |
| `const std::string & pistaActual() const` | Gibt den Pfad des laufenden Titels zurück; leer, wenn keiner läuft. |
| `const std::string & pistaSiguiente() const` | Gibt den Pfad des Titels zurück, der in der laufenden Überblendung eingeblendet wird; leer, wenn keiner vorhanden ist. |
| `bool sonando() const` | Gibt `true` zurück, wenn ein aktueller Titel oder ein gerade eingeblendeter Titel vorhanden ist. |
| `bool enFundido() const` | Gibt `true` zurück, wenn eine Überblendung läuft. |
| `float progresoFundido() const` | Gibt den Fortschritt der laufenden Überblendung zwischen 0 und 1 zurück (0, wenn keine Überblendung läuft). |
| `bool iniciarCambio(const std::string & ruta,float volumen,float duracionFundido,bool bucle=false)` | Bricht jede laufende Einblendung ab, öffnet den neuen Titel, startet ihn mit Lautstärke 0 und konfiguriert eine Überblendung vom aktuellen Titel zu ihm; mit Dauer 0 wird der Wechsel sofort abgeschlossen. Gibt `false` zurück, wenn der Pfad leer ist oder das Backend ihn nicht öffnen oder abspielen konnte. |
| `void avanzarFundido(float deltaTime)` | Addiert `deltaTime` zur Überblendung, berechnet den Fortschritt in [0, 1], senkt linear die Lautstärke des ausgehenden Titels und erhöht die des eingehenden auf das Ziel; bei Erreichen von 1 schließt sie die Überblendung ab. |
| `void completarFundido()` | Beendet die Überblendung: hält die ausgehende Spur an und schließt sie, setzt die eingehende auf die Ziellautstärke und macht sie zur aktuellen Spur und setzt den Zustand der nächsten Spur und der Überblendung zurück. |
| `void cancelarEntrada()` | Ist eine Überblendung aktiv, stoppt und schließt sie den eingehenden Titel und setzt die Überblendung und den Zustand des nächsten Titels zurück, wobei der aktuelle Titel unverändert bleibt. |
| `std::string rutaSiguienteDeLista() const` | Gibt den Pfad zurück, der auf den aktuellen Titel folgt: den ersten, wenn nichts spielt, einen leeren, wenn der aktuelle nicht in der Liste ist oder das Ende ohne Wiederholung erreicht wurde, und den ersten am Ende mit Wiederholung. |

### `struct GestorMusica::Fundido`

Zustand einer laufenden Überblendung: ob sie aktiv ist, IDs des ausgehenden und des eingehenden Titels (0, wenn keiner vorhanden ist), Dauer, verstrichene Zeit und Fortschritt, ausgehende, eingehende und Ziellautstärke, Listenindizes beider Titel und ob der eingehende Titel in einer Schleife abgespielt wird.

## [`Audio/GestorMusica.cpp`](../../FunshiEngineGL/src/Audio/GestorMusica.cpp)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `float limitar(float valor,float minimo,float maximo)` | Gibt `valor` begrenzt auf das Intervall [`minimo`, `maximo`] zurück. |

## [`Audio/IAudioBackend.h`](../../FunshiEngineGL/src/Audio/IAudioBackend.h)

### `class IAudioBackend`

Schnittstelle des Soundeffekt-Backends, an die `AudioEngine` die gesamte Wiedergabe delegiert: Öffnen und Schließen des Geräts, Wiedergabe von 2D- oder 3D-Dateien, Lautstärken, Dämpfung, Position von Sounds und Listener sowie Einsammeln beendeter Sounds. Kann zusätzlich ein `IMusicaBackend` anbieten; implementiert wird sie von `MiniAudioBackend` (miniaudio) und `NullAudioBackend` (ohne Gerät).

| Funktion | Beschreibung |
|---|---|
| `virtual ~IAudioBackend() = default` | Virtueller Standarddestruktor. |
| `virtual bool iniciar() = 0` | Öffnet das Audiogerät. Gibt `false` zurück, wenn keine Hardware verfügbar ist oder der Treiber nicht initialisiert werden konnte. |
| `virtual void cerrar() = 0` | Schließt das Audiogerät und gibt seine Ressourcen frei. |
| `virtual int reproducirArchivo(const std::string & ruta,float volumen,bool bucle,const float * posicion=nullptr) = 0` | Spielt eine Audiodatei mit Lautstärke und Schleife ab; wird `posicion` übergeben, ist der Sound räumlich (3D) und wird an dieser Koordinate platziert, ist sie `nullptr`, ist er global (2D). Gibt eine ID größer als 0 zurück, wenn die Wiedergabe gestartet wurde, oder 0, wenn sie nicht abgespielt werden konnte. |
| `virtual void detener(int id) = 0` | Hält den Sound mit der angegebenen ID an. |
| `virtual void detenerTodo() = 0` | Hält alle aktiven Effektsounds an. |
| `virtual void limpiarCacheEfectos()` | Gibt den Cache der dekodierten Effekte frei; die Standardimplementierung bewirkt nichts. |
| `virtual void setVolumenMaestro(float volumen) = 0` | Setzt die Master-Lautstärke des Geräts. |
| `virtual void setVolumenEfectos(float)` | Setzt die Lautstärke des Effektbusses, was alle aktiven Effekte live beeinflusst, ohne die Musik zu berühren; die Standardimplementierung tut nichts. |
| `virtual void setVolumenSonido(int,float)` | Ändert die Lautstärke eines laufenden Sounds; die Standardimplementierung tut nichts. |
| `virtual void setAtenuacionSonido(int,float,float,float)` | Konfiguriert die 3D-Abschwächung eines Sounds (Mindestdistanz, `rolloff`-Faktor und Maximaldistanz); die Standardimplementierung tut nichts. |
| `virtual void setPosicionSonido(int id,float x,float y,float z) = 0` | Positioniert einen aktiven Sound in der Welt neu. |
| `virtual void setListenerPosition(float x,float y,float z) = 0` | Positioniert den Listener (Kamera) für die 3D-Verräumlichung. |
| `virtual void setListenerOrientacion(float,float,float,float,float,float)` | Richtet den Listener mit den Weltvektoren vorwärts (`fx`, `fy`, `fz`) und aufwärts (`ux`, `uy`, `uz`) aus; die Standardimplementierung tut nichts. |
| `virtual void despachar(float deltaTime) = 0` | Sammelt die von selbst beendeten Sounds ein und gibt sie frei; `deltaTime` sind die Sekunden seit dem vorherigen Aufruf. |
| `virtual IMusicaBackend * backendMusica()` | Gibt den Musikvertrag dieses Backends zurück; die Standardimplementierung gibt `nullptr` zurück (ohne Musik). |

## [`Audio/IMusicaBackend.h`](../../FunshiEngineGL/src/Audio/IMusicaBackend.h)

### `enum EstadoPista`

Zustand eines Musiktitels: `Detenida` (spielt nicht), `Reproduciendo` (spielt) oder `Terminada` (hat das Ende erreicht und läuft nicht in einer Schleife).

### `class IMusicaBackend`

Minimale Schnittstelle, die `GestorMusica` zum Abspielen von Titeln benötigt: Titel öffnen und schließen, abspielen und stoppen, ihre Lautstärke und Schleife ändern, Lautstärke und Stummschaltung des Busses steuern sowie Zustand, Position und Dauer abfragen. Implementiert wird sie von `MiniAudioBackend` und `NullAudioBackend`.

| Funktion | Beschreibung |
|---|---|
| `virtual ~IMusicaBackend() = default` | Virtueller Standarddestruktor. |
| `virtual int abrirPista(const std::string & ruta) = 0` | Bereitet einen Titel vor, indem die Datei geöffnet wird. Gibt eine Kennung größer als 0 zurück oder 0, wenn sie nicht geöffnet werden konnte. |
| `virtual void cerrarPista(int id) = 0` | Gibt die Spur frei: sie hört auf zu spielen und gibt ihre Ressourcen ab. |
| `virtual bool reproducirPista(int id,float volumen) = 0` | Startet den Titel mit der angegebenen Lautstärke (0 bis 1). Gibt `false` zurück, wenn der Titel im Backend nicht existiert. |
| `virtual void detenerPista(int id) = 0` | Hält die Spur an. |
| `virtual void volumenPista(int id,float volumen) = 0` | Setzt die Lautstärke eines Titels (0 bis 1), auch während er abgespielt wird. |
| `virtual void fijarBuclePista(int id,bool bucle)` | Aktiviert oder deaktiviert die native Schleife einer Spur; die Standardimplementierung tut nichts. |
| `virtual void volumenBus(float volumen) = 0` | Setzt die gemeinsame Lautstärke aller Musiktitel (0 bis 1). |
| `virtual void silenciarBus(bool silenciado) = 0` | Schaltet den Musik-Bus stumm oder wieder ein, ohne die angeforderte Lautstärke zu verlieren. |
| `virtual EstadoPista estadoPista(int id) = 0` | Gibt den `EstadoPista` der Spur zurück. |
| `virtual float posicionPista(int id) = 0` | Gibt die Wiedergabeposition des Titels in Sekunden zurück (0, wenn sie nicht bekannt ist). |
| `virtual float duracionPista(int id) = 0` | Gibt die Gesamtdauer der Spur in Sekunden zurück (0, wenn sie noch nicht bekannt ist, wie bei einer gestreamten Spur). |

## [`Audio/MiniAudioBackend.h`](../../FunshiEngineGL/src/Audio/MiniAudioBackend.h)

### `class MiniAudioBackend`

Konkretes Audio-Backend auf Basis von miniaudio, das `IAudioBackend` und `IMusicaBackend` implementiert. Effekte werden einmal pro Pfad in den Speicher dekodiert und pro Wiedergabe auf einem Effektbus geklont, mit inverser Dämpfung für 3D-Sounds; Musiktitel werden per Streaming auf einem Musikbus mit eigener Lautstärke geöffnet.

| Funktion | Beschreibung |
|---|---|
| `MiniAudioBackend()` | Erzeugt den internen Zustand, ohne die miniaudio-Engine zu initialisieren. |
| `bool iniciar() override` | Initialisiert `ma_engine` in Stereo mit Perioden von 10 ms (unter Android mit einem eigenen AAudio-Gerät mit niedriger Latenz bei 48 kHz), erstellt den Musik- und den Effektbus und wendet deren Lautstärken an. Gibt `true` zurück, wenn es bereits gestartet war oder gestartet wurde, und `false`, wenn die Engine, das Gerät oder der Musikbus nicht erstellt werden konnte. |
| `void cerrar() override` | Falls initialisiert, wird der Effekt-Cache freigegeben, alle Spuren werden angehalten und geschlossen, die Effekt- und Musikbusse zerstört, das eigene Gerät angehalten und die Engine deinitialisiert. |
| `int reproducirArchivo(const std::string & ruta,float volumen,bool bucle,const float * posicion=nullptr) override` | Startet bei Bedarf das Backend, holt oder dekodiert und cacht den Prototyp der Datei und klont ihn in einen neuen Sound auf dem Effektbus mit Lautstärke und Schleife; mit `posicion` wird er in 3D mit standardmäßiger inverser Abschwächung platziert, ohne sie wird die Verräumlichung deaktiviert. Gibt die ID des Sounds zurück oder 0, wenn er nicht gestartet, dekodiert oder abgespielt werden konnte. |
| `void detener(int id) override` | Hält den aktiven Sound mit dieser ID an und gibt ihn frei; tut nichts, wenn er nicht existiert. |
| `void detenerTodo() override` | Hält alle aktiven Effektsounds an und gibt sie frei. |
| `void limpiarCacheEfectos() override` | Hält alle aktiven Effekte an und gibt die dekodierten Prototypen aus dem Cache frei; ist die Engine nicht gestartet, wird nur der Cache geleert. |
| `void setVolumenMaestro(float volumen) override` | Setzt die Lautstärke der `ma_engine`, wenn sie gestartet ist. |
| `void setVolumenEfectos(float volumen) override` | Speichert die auf ein Minimum von 0 begrenzte Effektlautstärke und wendet sie auf den Effektbus an, falls er existiert. |
| `void setVolumenSonido(int id,float volumen) override` | Setzt die Lautstärke (mindestens 0) des aktiven Sounds mit dieser ID; tut nichts, wenn er nicht existiert. |
| `void setAtenuacionSonido(int id,float distMin,float rolloff,float distMax) override` | Wendet auf den aktiven Sound das Modell der inversen Abschwächung mit Mindestdistanz (mindestens 0.01), `rolloff` (mindestens 0) und Maximaldistanz (größer als die Mindestdistanz) an; tut nichts, wenn die ID nicht existiert. |
| `void despachar(float deltaTime) override` | Durchläuft die aktiven Sounds und gibt diejenigen frei und entfernt sie, die das Ende erreicht haben. |
| `void setPosicionSonido(int id,float x,float y,float z) override` | Speichert die neue Position des aktiven Sounds mit dieser ID und wendet sie an; tut nichts, wenn er nicht existiert. |
| `void setListenerPosition(float x,float y,float z) override` | Positioniert den Listener 0 der Engine, wenn sie gestartet ist. |
| `void setListenerOrientacion(float fx,float fy,float fz,float ux,float uy,float uz) override` | Setzt Richtung und Aufwärtsvektor des Listeners 0 der Engine, wenn sie gestartet ist. |
| `IMusicaBackend * backendMusica() override` | Gibt dieses Objekt selbst als `IMusicaBackend` zurück. |
| `int abrirPista(const std::string & ruta) override` | Öffnet die Datei als gestreamten Titel, der am Musikbus hängt. Gibt die ID des Titels zurück oder 0, wenn Engine oder Bus nicht gestartet sind, der Pfad leer ist oder sie nicht geöffnet werden konnte. |
| `void cerrarPista(int id) override` | Hält die Spur mit dieser ID an, gibt sie frei und entfernt sie; tut nichts, wenn sie nicht existiert. |
| `bool reproducirPista(int id,float volumen) override` | Setzt die Lautstärke des Titels und startet ihn. Gibt `false` zurück, wenn der Titel nicht existiert oder nicht gestartet werden konnte. |
| `void detenerPista(int id) override` | Hält die Spur an, ohne sie freizugeben; tut nichts, wenn sie nicht existiert. |
| `void volumenPista(int id,float volumen) override` | Setzt die Lautstärke des Titels; tut nichts, wenn er nicht existiert. |
| `void fijarBuclePista(int id,bool bucle) override` | Aktiviert oder deaktiviert die Schleife der Spur; tut nichts, wenn sie nicht existiert. |
| `void volumenBus(float volumen) override` | Speichert die Lautstärke des Musik-Busses und wendet sie unter Berücksichtigung der Stummschaltung an. |
| `void silenciarBus(bool silenciado) override` | Speichert den Stummschaltungszustand des Musik-Busses und wendet seine effektive Lautstärke erneut an. |
| `EstadoPista estadoPista(int id) override` | Gibt `Terminada` zurück, wenn die Spur das Ende erreicht hat, `Reproduciendo`, wenn sie spielt, und andernfalls oder wenn sie nicht existiert `Detenida`. |
| `float posicionPista(int id) override` | Gibt die Position des Titels in Sekunden zurück (Cursor in Frames geteilt durch die Abtastrate der Engine) oder 0, wenn er nicht existiert oder sie nicht ermittelt werden kann. |
| `float duracionPista(int id) override` | Gibt die Dauer der Spur in Sekunden zurück oder 0, wenn sie nicht existiert oder ihre Länge noch nicht bekannt ist. |
| `~MiniAudioBackend()` | Schließt das Backend mit `cerrar()` und gibt den internen Zustand frei. |
| `void aplicarVolumenBus()` | Wendet auf die Gruppe des Musikbusses die effektive Lautstärke an: 0, wenn stummgeschaltet, andernfalls die gespeicherte Lautstärke; tut nichts, wenn der Bus nicht existiert. |

## [`Audio/MiniAudioBackend.cpp`](../../FunshiEngineGL/src/Audio/MiniAudioBackend.cpp)

### `struct MiniAudioBackend::Impl`

Interner Zustand von `MiniAudioBackend`: Engine `ma_engine` und unter Android ein eigenes Gerät; Cache der nach Pfad dekodierten Effekt-Prototypen; Zuordnung der aktiven Sounds nach ID; miniaudio-Gruppen für den Effektbus und den Musikbus mit ihren Lautstärken und ihrer Stummschaltung; und Zuordnung der gestreamten Musiktitel nach ID.

### `struct MiniAudioBackend::Impl::SonidoActivo`

Effekt in Wiedergabe: der aus dem Prototyp geklonte `ma_sound` und, falls er räumlich ist, seine letzte Position in der Welt.

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `void callbackAudioAndroid(ma_device * dev,void * salida,const void *,ma_uint32 frames)` | Daten-Callback des Geräts unter Android: liest die angeforderten PCM-Frames aus der zugehörigen `ma_engine` und schreibt sie in den Ausgabepuffer. Wird nur unter Android kompiliert. |

## [`Audio/NullAudioBackend.h`](../../FunshiEngineGL/src/Audio/NullAudioBackend.h)

### `class NullAudioBackend`

Audio- und Musik-Backend ohne Gerät mit leeren Operationen. Ermöglicht das Erstellen von `AudioEngine` ohne Audio-Hardware: Wiedergaben geben 0 zurück, Titel werden nicht geöffnet und der Titelzustand ist immer `Detenida`.

| Funktion | Beschreibung |
|---|---|
| `bool iniciar() override` | Öffnet kein Gerät und gibt `false` zurück. |
| `void cerrar() override` | Tut nichts. |
| `int reproducirArchivo(const std::string &,float,bool,const float * =nullptr) override` | Spielt nichts ab und gibt 0 zurück. |
| `void detener(int) override` | Tut nichts. |
| `void detenerTodo() override` | Tut nichts. |
| `void setVolumenMaestro(float) override` | Tut nichts. |
| `void despachar(float) override` | Tut nichts. |
| `void setPosicionSonido(int,float,float,float) override` | Tut nichts. |
| `void setListenerPosition(float,float,float) override` | Tut nichts. |
| `IMusicaBackend * backendMusica() override` | Gibt dieses Objekt selbst als `IMusicaBackend` zurück. |
| `int abrirPista(const std::string &) override` | Öffnet nichts und gibt 0 zurück. |
| `void cerrarPista(int) override` | Tut nichts. |
| `bool reproducirPista(int,float) override` | Spielt nichts ab und gibt `false` zurück. |
| `void detenerPista(int) override` | Tut nichts. |
| `void volumenPista(int,float) override` | Tut nichts. |
| `void volumenBus(float) override` | Tut nichts. |
| `void silenciarBus(bool) override` | Tut nichts. |
| `EstadoPista estadoPista(int) override` | Gibt immer `EstadoPista::Detenida` zurück. |
| `float posicionPista(int) override` | Gibt immer 0 zurück. |
| `float duracionPista(int) override` | Gibt immer 0 zurück. |
