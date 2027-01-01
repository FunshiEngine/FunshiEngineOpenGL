# API-Referenz — Control

[Español](Control.md) · [English](Control.en.md) · [Português](Control.pt.md) · [Русский](Control.ru.md) · **Deutsch** · [日本語](Control.ja.md)

Lokaler Steuerkanal des Editors für externe Werkzeuge wie die CLI. Empfängt mit Token authentifizierte JSON-Anforderungen über einen UDP-Socket auf Loopback, interpretiert sie gemäß dem versionierten Protokoll und führt sie im Hauptthread auf dem Zustandsorchestrator und der Skripteingabe aus (Play, Debug, Pause, Frame-Vorlauf, Tasten, Maus, Konsole, Statistiken und Bildschirmaufnahmen).

Jede Datei von `FunshiEngineGL/src/` wird mit ihren Klassen, Structs, Unions und Enums aufgeführt; unter jedem Typ listet eine Tabelle alle seine Memberfunktionen. Funktionen, die zu keinem Typ gehören (frei, auf Namespace-Ebene oder dateiintern), stehen am Ende jeder Datei.

## [`Control/AccionesControlEditor.h`](../../FunshiEngineGL/src/Control/AccionesControlEditor.h)

### `class ControlEditor::AccionesControlEditor`

Ausführer der Befehle des Steuerkanals für den Editor: Zustand, Play, Debugging, Pause, Fortsetzen, Stoppen, Neustart, Vorrücken um N Frames, Einspeisen von Tasten und Maus in das `InputScripts` der Szene, Lesen der Diagnosekonsole und Statistiken. Verwendet den `OrquestadorEstadoGUI` mit denselben Übergängen wie die Tastenkürzel des Editors und läuft im Hauptthread; verwendet wird er von `PuenteControlEditor`.

| Funktion | Beschreibung |
|---|---|
| `explicit AccionesControlEditor(Destinos destinos)` | Speichert die empfangenen Abhängigkeiten und registriert die aktuelle Zeit als Sitzungsbeginn, die zum Filtern der Konsole verwendet wird. |
| `Resultado ejecutar(const Pedido & pedido,nlohmann::json & resultado,std::string & codigo,std::string & mensaje)` | Leitet den Befehl der Anfrage an die entsprechende Aktion weiter und füllt `resultado` bzw. im Fehlerfall `codigo` und `mensaje`. Gibt `Error` mit `unavailable` zurück, wenn kein Orchestrator vorhanden ist, `busy`, wenn ein Fortschrittsschritt läuft (außer bei `console`), `unknown_command`, wenn der Befehl nicht existiert, und `Diferido` für `step`. |
| `void alComenzarCuadro()` | Lässt zu Beginn eines Frames, der auf einen Frame folgt, in dem die Simulation lief, die aktive Kurzdruck-Taste los oder drückt die nächste der Warteschlange und gibt die noch loszulassenden Tasten und Maustasten frei, die nicht gehalten werden. |
| `bool alTerminarCuadro(bool & ok,nlohmann::json & resultado,std::string & codigo,std::string & mensaje)` | Erhöht den Frame-Zähler, aktualisiert die Zeitstempel des Simulationsbeginns und verwirft die eingespeiste Eingabe, wenn nicht simuliert wird. Läuft ein Vorrücken, zieht sie einen Frame ab, wenn die Simulation lief, und pausiert bei Abschluss oder Stopp der Simulation erneut, falls zutreffend, füllt die Antwort und gibt `true` zurück; andernfalls gibt sie `false` zurück. |
| `bool avanceEnCurso() const` | Gibt an, ob noch Frames eines `step`-Befehls vorzurücken sind. |
| `std::uint64_t cuadro() const` | Gibt die Anzahl der seit der Erstellung vergangenen Bilder zurück. |
| `std::string estado() const` | Gibt den Zustand des Editors als Text zurück: `"menu"` ohne Orchestrator oder bei sichtbarem Menü, `"playing"` im Spielmodus, `"debugging"` im Debug-Modus und in allen übrigen Fällen `"editing"`. |
| `nlohmann::json resumenEstado() const` | Gibt ein JSON-Objekt mit dem Zustand zurück: ob die Simulation pausiert ist, das Projekt, die Szene, die Framenummer, ob ein Vorlauf läuft, und die Namen der gehaltenen Tasten. |
| `bool enSimulacion() const` | Gibt an, ob der Orchestrator existiert und eine Simulation läuft. |
| `std::string ahora() const` | Gibt die aktuelle UTC-Zeit im Format ISO 8601 mit Millisekunden (`AAAA-MM-DDTHH:MM:SS.mmmZ`) zurück oder die von `Destinos::ahoraUtc` gelieferte, falls definiert. Gibt eine leere Zeichenkette zurück, wenn die Umwandlung in UTC fehlschlägt. |
| `bool pausada() const` | Gibt an, ob der Orchestrator existiert und die Simulation pausiert ist. |
| `InputScripts * input() const` | Gibt das `InputScripts` der aktuellen Szene zurück oder `nullptr`, wenn keine Zugriffsfunktion vorhanden ist oder die Szene es nicht besitzt. |
| `void olvidarInput()` | Leert den gesamten Zustand der injizierten Eingabe: gehaltene Tasten, loszulassende Tasten und Maustasten, Warteschlange kurzer Tastendrücke und aktive kurze Taste. |
| `Resultado iniciar(bool juego,nlohmann::json & resultado,std::string & codigo,std::string & mensaje)` | Startet über den Orchestrator den Spielmodus (`juego` wahr) oder den Debug-Modus, sofern keine Simulation läuft, und verwirft die injizierte Eingabe. Gibt `Error` mit `not_in_editor` zurück, wenn das Menü sichtbar ist; andernfalls die Statuszusammenfassung mit `changed`. |
| `Resultado fijarPausa(bool pausar,nlohmann::json & resultado,std::string & codigo,std::string & mensaje)` | Pausiert die Simulation oder setzt sie fort, je nach `pausar`, wobei die Pause des Orchestrators nur umgeschaltet wird, wenn der aktuelle Zustand abweicht. Gibt `Error` mit `not_simulating` zurück, wenn keine Simulation läuft; andernfalls die Statuszusammenfassung mit `changed`. |
| `Resultado detener(nlohmann::json & resultado)` | Hält die Simulation an, falls sie läuft, verwirft die injizierte Eingabe und gibt die Statuszusammenfassung mit `changed` zurück. |
| `Resultado reiniciar(nlohmann::json & resultado,std::string & codigo,std::string & mensaje)` | Setzt die laufende Simulation über den Orchestrator zurück und verwirft die injizierte Eingabe. Gibt `Error` mit `not_simulating` zurück, wenn keine Simulation läuft. |
| `Resultado avanzar(const nlohmann::json & args,std::string & codigo,std::string & mensaje)` | Plant das Vorrücken um `frames` Frames (standardmäßig 1, maximal 10000); war die Simulation pausiert, setzt sie sie fort und markiert, dass sie am Ende erneut pausiert werden muss. Gibt `Diferido` zurück oder `Error` mit `not_simulating` oder `invalid_args`. |
| `Resultado teclas(const nlohmann::json & args,nlohmann::json & resultado,std::string & codigo,std::string & mensaje)` | Injiziert Tasten in die `InputScripts` der Szene: Lässt alle los (`releaseAll`), lässt die aus `release` los, drückt und hält die aus `hold` und reiht die aus `tap` ein, um sie in aufeinanderfolgenden Frames zu drücken und loszulassen. Validiert alle Namen vor dem Anwenden der Änderungen und gibt die Zustandszusammenfassung mit `queuedTaps` zurück oder `Error` (`not_simulating`, `unavailable`, `invalid_args`, `invalid_key`). |
| `Resultado mouse(const nlohmann::json & args,nlohmann::json & resultado,std::string & codigo,std::string & mensaje)` | Injiziert Mausbewegungen und Maustasten in das `InputScripts`: absolute Position (`x`, `y`) oder die Mitte eines Canvas-Widgets (`widget`), relative Verschiebung (`dx`, `dy`) und Taste mit der Aktion `press`, `release`, `click` oder `hover`. Klicks werden im folgenden Frame losgelassen; gibt die Statuszusammenfassung oder `Error` (`not_simulating`, `unavailable`, `invalid_args`, `widget_not_found`) zurück. |
| `Resultado consola(const nlohmann::json & args,nlohmann::json & resultado,std::string & codigo,std::string & mensaje)` | Gibt bis zu `limit` Zeilen (standardmäßig 50, maximal 500) des Diagnoseprotokolls in chronologischer Reihenfolge zurück, gefiltert nach Startzeitpunkt (`since`: `play`, `session` oder `all`), Modul (standardmäßig `Script`, leer für alle) und enthaltenem Text. Gibt `Error` mit `invalid_args` zurück, wenn `limit` oder `since` ungültig sind. |

### `struct ControlEditor::AccionesControlEditor::Destinos`

Satz von Abhängigkeiten, die `AccionesControlEditor` erhält: Zeiger auf den Zustandsorchestrator und Funktionen, um die Skripteingabe, das aktuelle Projekt und die aktuelle Szene, die letzten Diagnoseereignisse und die UTC-Zeit zu ermitteln, den Fenstercursor zu bewegen, Maustasten im Fenster auszugeben und den Mittelpunkt eines Canvas-Widgets anhand seines Namens aufzulösen.

### `enum ControlEditor::AccionesControlEditor::Resultado`

Ergebnis der Ausführung einer Anfrage: `Listo` (sofortige Antwort), `Error` (mit Code und Meldung) oder `Diferido` (die Antwort trifft ein, wenn ein Vorrücken um Frames abgeschlossen ist).

## [`Control/AccionesControlEditor.cpp`](../../FunshiEngineGL/src/Control/AccionesControlEditor.cpp)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `std::string enMayusculas(std::string texto)` | Gibt eine Kopie von `texto` zurück, in der alle Zeichen in Großbuchstaben umgewandelt sind. |
| `std::string nombreNivel(NivelDiagnostico nivel)` | Gibt den englischen Namen der Diagnosestufe zurück (`"debug"`, `"info"`, `"warning"`, `"error"` oder `"critical"`) oder `"info"`, wenn der Wert nicht erkannt wird. |
| `bool leerNombres(const nlohmann::json & args,const char * campo,std::vector<std::string> & salida)` | Füllt `salida` mit den Tastennamen aus dem Argument `campo` von `args`, das ein Text oder ein Array von Texten sein kann. Gibt `true` zurück, wenn das Feld fehlt oder null ist, und `false`, wenn ein Element kein Text ist. |
| `int botonDe(const nlohmann::json & valor)` | Wandelt einen JSON-Wert in den Index einer Maustaste um: eine Ganzzahl von 0 bis 7 oder ein Name (`left`/`izquierdo` = 0, `right`/`derecho` = 1, `middle`/`medio` = 2, ohne Unterscheidung von Groß- und Kleinschreibung). Gibt -1 zurück, wenn der Wert ungültig ist. |

## [`Control/EstadisticasControl.h`](../../FunshiEngineGL/src/Control/EstadisticasControl.h)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `nlohmann::json cuadroJson(const Rendering::EstadisticasCuadro & c)` | Wandelt die Statistiken eines Bildes in ein JSON-Objekt mit englischen Schlüsseln um: Draw-Calls, Dreiecke, gezeichnete Objekte, Verwerfungen nach Grund, Instanzen, statische Batches, Impostoren, Cluster, Schattendurchläufe, Zeiten in Millisekunden und Physikzähler. |
| `nlohmann::json estadisticasJson(const Rendering::Estadisticas & e)` | Erstellt das Ergebnis des Befehls `stats`: Grafikfähigkeiten (GL-Version, GLES, Compute, Draw Indirect, Multi-Draw, asynchrones Auslesen), das letzte Bild, den Durchschnitt, die Anzahl der gemittelten Bilder und die Gesamtzahl der Bilder. |

## [`Control/ProtocoloControl.h`](../../FunshiEngineGL/src/Control/ProtocoloControl.h)

### `struct ControlEditor::Pedido`

Bereits interpretierte Steueranfrage: Kennung, Name des Befehls und JSON-Objekt der Argumente.

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `bool interpretarPedido(const std::string & texto,const std::string & tokenEsperado,Pedido & pedido,std::string & codigo,std::string & mensaje)` | Interpretiert den empfangenen Text als JSON-Anfrage und füllt `pedido`. Gibt `false` mit dem Code `invalid_request` (Größe überschritten, `cmd` fehlt oder `args` ist kein Objekt), `invalid_json`, `unauthorized` (Token fehlt oder abweichend) oder `unsupported_version` zurück; die `id` bleibt auch bei einem Fehlschlag gesetzt. |
| `std::string respuestaOk(const std::string & id,const nlohmann::json & resultado)` | Serialisiert eine erfolgreiche Antwort mit `version`, `id`, `ok` als wahr und `result` (ein leeres Objekt, wenn `resultado` null ist). |
| `std::string respuestaError(const std::string & id,const std::string & codigo,const std::string & mensaje)` | Serialisiert eine Fehlerantwort mit `version`, `id`, `ok` als falsch und dem Objekt `error` mit `code` und `message`. |
| `std::string generarToken()` | Erzeugt mit `std::random_device` ein zufälliges 128-Bit-Token und gibt es als 32 Hexadezimalzeichen zurück. |
| `bool tokensIguales(const std::string & a,const std::string & b)` | Vergleicht zwei Tokens in inhaltsunabhängig konstanter Zeit, wobei alle Bytes durchlaufen werden; gibt `false` zurück, wenn die Längen unterschiedlich sind. |

## [`Control/ProtocoloControl.cpp`](../../FunshiEngineGL/src/Control/ProtocoloControl.cpp)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `std::string idDe(const nlohmann::json & j)` | Gibt das Feld `id` einer JSON-Anfrage als Text zurück, wobei Ganzzahlen in Zeichenketten umgewandelt werden; gibt eine leere Zeichenkette zurück, wenn es sich nicht um ein Objekt handelt oder das Feld fehlt bzw. einen anderen Typ hat. |
| `nlohmann::json base(const std::string & id)` | Erzeugt das Basis-JSON-Objekt einer Antwort mit `version` gleich `kVersionProtocolo` und der gegebenen `id`. |

## [`Control/PuenteControlEditor.h`](../../FunshiEngineGL/src/Control/PuenteControlEditor.h)

### `class ControlEditor::PuenteControlEditor`

Brücke des Steuerkanals: öffnet einen UDP-Socket auf 127.0.0.1 mit vom System zugewiesenem Port und zufälligem Token, veröffentlicht beides in einer Registerdatei und bearbeitet pro Frame die empfangenen Anfragen, indem sie sie an `AccionesControlEditor` delegiert. Löst außerdem den Befehl `screenshot` auf, der das Fenster am Ende des Frames als PNG speichert; läuft im Hauptthread.

| Funktion | Beschreibung |
|---|---|
| `explicit PuenteControlEditor(AccionesControlEditor & acciones)` | Speichert die Referenz auf die Aktionen und reserviert den Empfangspuffer mit Kapazität für eine Nachricht maximaler Größe. |
| `~PuenteControlEditor()` | Schließt den Kanal mittels `cerrar`. |
| `PuenteControlEditor(const PuenteControlEditor &) = delete` | Gelöschter Kopierkonstruktor: `PuenteControlEditor` kann nicht kopiert werden. |
| `PuenteControlEditor & operator =(const PuenteControlEditor &) = delete` | Gelöschter Kopierzuweisungsoperator: `PuenteControlEditor` kann nicht kopiert werden. |
| `bool abrir(const std::string & archivoRegistro,const std::string & versionMotor,std::string & error)` | Schließt jeden vorherigen Kanal, öffnet den Socket auf Loopback, erzeugt das Token und veröffentlicht in `archivoRegistro` eine JSON mit Werkzeug, Protokoll, Host, Port, Token, PID und `versionMotor`. Gibt `false` mit dem Grund in `error` zurück, wenn der Pfad leer ist oder der Socket oder das Schreiben fehlschlägt. |
| `void cerrar()` | Beantwortet ausstehende Aufnahmen und Fortschrittsschritte mit `editor_closing`, löscht die Protokolldatei, falls sie noch zu diesem Prozess gehört, schließt den Socket und leert das Token. Tut nichts, wenn bereits geschlossen. |
| `bool abierto() const` | Gibt an, ob der Socket des Kanals geöffnet ist. |
| `std::uint16_t puerto() const` | Gibt den dem Socket zugewiesenen lokalen UDP-Port zurück. |
| `const std::string & token() const` | Gibt das Authentifizierungstoken des Kanals zurück. |
| `const std::string & archivoRegistro() const` | Gibt den Pfad der veröffentlichten Registerdatei zurück. |
| `void alComenzarCuadro()` | Meldet den Aktionen den Frame-Beginn und liest, falls der Socket geöffnet ist, nicht blockierend bis zu 64 Datagramme und bearbeitet jedes. |
| `void alTerminarCuadro(const LectorVentana & leerVentana)` | Liest das Fenster mit `leerVentana` und speichert die ausstehenden Aufnahmen als PNG, wobei jede Anfrage mit dem Ergebnis oder mit `capture_failed` beantwortet wird. Meldet anschließend den Aktionen das Frame-Ende und sendet, falls ein laufendes Vorrücken abgeschlossen ist, dessen Antwort. |
| `static bool guardarPng(const std::string & ruta,int ancho,int alto,const std::vector<unsigned char> & rgba,std::string & error)` | Kodiert die RGBA8-Pixel (Zeile 0 unten) mit miniz als vertikal gespiegeltes PNG, erstellt den Zielordner und schreibt die Datei nach `ruta`. Gibt `false` mit dem Grund in `error` zurück, wenn das Bild leer ist oder das Kodieren oder Schreiben fehlschlägt. |
| `void atender(const std::string & texto,const FunshiRed::DireccionUdp & origen)` | Interpretiert ein Datagramm und bearbeitet es: ignoriert nicht autorisierte Anfragen stillschweigend, beantwortet ungültige mit einem Fehler, stellt die `screenshot` mit absolutem Pfad in die Warteschlange und delegiert den Rest an `AccionesControlEditor`, wobei sie das Ziel speichert, wenn die Antwort aufgeschoben ist. |
| `void enviar(const FunshiRed::DireccionUdp & destino,const std::string & texto) const` | Sendet `texto` an das Ziel, wenn der Socket offen ist; überschreitet er die maximale Nachrichtengröße, wird stattdessen ein Fehler `response_too_large` gesendet. |
| `void borrarRegistro()` | Löscht die Registerdatei nur dann, wenn ihr Token mit dem dieses Prozesses übereinstimmt, und vergisst den Pfad. |

### `struct ControlEditor::PuenteControlEditor::Destino`

UDP-Adresse und Anfrage-`id`, an die eine ausstehende Antwort gesendet wird.

### `struct ControlEditor::PuenteControlEditor::Captura`

Ausstehende Bildschirmaufnahme-Anfrage: Ziel der Antwort und absoluter Pfad der PNG.

## [`Control/PuenteControlEditor.cpp`](../../FunshiEngineGL/src/Control/PuenteControlEditor.cpp)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `long idProceso()` | Gibt die Kennung des aktuellen Prozesses zurück (`_getpid` unter Windows, `getpid` auf den übrigen Systemen). |
| `bool escribirRegistro(const std::string & archivo,const nlohmann::json & j,std::string & error)` | Schreibt `j` atomar in `archivo`: erstellt den Ordner, schreibt eine temporäre `.tmp` mit Lese- und Schreibrechten nur für den Besitzer und benennt sie auf das Ziel um. Gibt `false` mit dem Grund in `error` zurück, wenn ein Schritt fehlschlägt. |
