# API-Referenz — Behaviour

[Español](Behaviour.md) · [English](Behaviour.en.md) · [Português](Behaviour.pt.md) · [Русский](Behaviour.ru.md) · **Deutsch** · [日本語](Behaviour.ja.md)

Skriptsystem der Engine: Definiert die Schnittstelle `IScriptBehaviour` und die C-Funktionstabellen (`ApiScriptGameObject` und `ScriptServices`), die C++-, Rust-, Java- und Kotlin-Skripte verwenden, um auf Objekte und Dienste zuzugreifen, ohne gegen die Engine zu linken. `ScriptRuntime` wählt das Backend jeder Sprache, kompiliert, lädt und steuert den Lebenszyklus der Verhaltensweisen, und der Ordner enthält außerdem die Busse für Ereignisse und Szenenhinweise, die persistenten Spielstanddaten, die Wrapper für Netzwerk, Szenen und Spielstand sowie das Manifest der vorkompilierten Skripte.

Jede Datei von `FunshiEngineGL/src/` wird mit ihren Klassen, Structs, Unions und Enums aufgeführt; unter jedem Typ listet eine Tabelle alle seine Memberfunktionen. Funktionen, die zu keinem Typ gehören (frei, auf Namespace-Ebene oder dateiintern), stehen am Ende jeder Datei.

## Dateien im Stammverzeichnis von `Behaviour/`

### [`Behaviour/AvisosEscenaScript.h`](../../FunshiEngineGL/src/Behaviour/AvisosEscenaScript.h)

#### `class AvisosEscenaScript`

Register der Listener für Szenenwechsel-Benachrichtigungen für Skripte: `CargarEscena` wird ausgegeben, wenn die neue Szene geöffnet ist und ihre Skripte `onStart` durchlaufen haben, und `DescargarEscena` an die Skripte der verlassenen Szene vor deren `onStop`. Jeder Listener gehört dem Skript, das ihn registriert hat, und wird nur vom Hauptthread aus verwendet; es gibt eine globale Instanz, die über `global()` erreichbar ist.

| Funktion | Beschreibung |
|---|---|
| `int suscribir(Dueno dueno,Aviso aviso,Oyente oyente,Funcion liberar={})` | Registriert einen Listener für den angegebenen `aviso`, der `dueno` zugeordnet ist, mit einer optionalen Funktion `liberar`, die einmal aufgerufen wird, wenn der Listener entfernt wird. Gibt eine ID größer als 0 zurück oder 0, wenn der Listener leer ist (in diesem Fall wird `liberar` sofort aufgerufen). |
| `bool desuscribir(int id)` | Entfernt das Abonnement mit der angegebenen ID und gibt es frei (ruft sein `liberar` auf oder verschiebt dies, wenn der Listener gerade ausgeführt wird). Gibt `false` zurück, wenn die ID nicht existiert. |
| `void quitarDe(Dueno dueno)` | Entfernt alle Abonnements des angegebenen `dueno` und gibt sie frei; mit `nullptr` werden alle entfernt. |
| `std::size_t oyentes(Dueno dueno=nullptr) const` | Gibt die Anzahl der Abonnements des angegebenen `dueno` zurück oder die Gesamtzahl, wenn `dueno` `nullptr` ist. |
| `void emitir(const Datos & datos)` | Ruft auf einer Kopie der Liste jeden aktiven Listener auf, der die Meldung von `datos` abonniert hat, wobei sein Besitzer als laufender Besitzer von `TareasScript` markiert wird. Fängt die Ausnahmen der Listener ab, protokolliert sie in `std::cerr` und gibt am Ende diejenigen frei, die während ihres eigenen Aufrufs entfernt wurden. |
| `static AvisosEscenaScript & global()` | Gibt die einzige Instanz von `AvisosEscenaScript` des Prozesses zurück, die beim ersten Aufruf erstellt wird. |
| `void soltar(const std::shared_ptr<Suscripcion> & s)` | Markiert das Abonnement als inaktiv und löscht, wenn kein Aufruf läuft, den Listener und ruft sein `liberar` auf; wird der Listener gerade ausgeführt, erfolgt die Freigabe, sobald er endet. Tut nichts, wenn es bereits inaktiv war. |

#### `enum AvisosEscenaScript::Aviso`

Typ der Szenenbenachrichtigung, die ein Listener abonniert: `CargarEscena` (1) oder `DescargarEscena` (2).

#### `struct AvisosEscenaScript::Datos`

Daten, die ein Szenen-Listener erhält: die ausgegebene Benachrichtigung `aviso`, die Szene `escena`, die geöffnet oder verlassen wurde, und `otra`, die bei `CargarEscena` die vorherige und bei `DescargarEscena` die nächste Szene ist.

#### `struct AvisosEscenaScript::Suscripcion`

Interner Zustand eines Abonnements: ID, Besitzer, Benachrichtigung, Listener, Freigabefunktion, Kennzeichen `activa` und Zähler `enUso` der laufenden Aufrufe, der dazu dient, die Freigabe aufzuschieben, während der Listener ausgeführt wird.

### [`Behaviour/ComportamientoCargado.h`](../../FunshiEngineGL/src/Behaviour/ComportamientoCargado.h)

#### `struct ComportamientoCargado`

Von einem Backend kompiliertes oder geladenes Skriptverhalten: speichert den Pfad des Quelltexts, die Sprache (`cpp` oder `java`), das Artefakt, die opaken Zeiger `manejador`, `instancia` und `datos`, deren Bedeutung jedes Backend festlegt, die Reflexion seiner Felder, den Zeitstempel des Quelltexts für das Hot-Reloading und den Fehlerzustand zur Laufzeit.

| Funktion | Beschreibung |
|---|---|
| `bool valido() const` | Gibt `true` zurück, wenn das Verhalten geladen ist und eine nicht-null Instanz hat. |

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `inline void inyectarCampos(const ComportamientoCargado & c,const std::vector<ReflejoScripts::ValorCampo> & valores)` | Schreibt die Werte der serialisierten Felder in die Instanz des Verhaltens, wobei jedes reflektierte Feld dem gleichnamigen Wert zugeordnet wird; Felder ohne Wert erhalten ihren Standardwert. Bewirkt nichts, wenn das Verhalten ungültig ist. |
| `inline std::vector<ReflejoScripts::ValorCampo> extraerCampos(const ComportamientoCargado & c)` | Liest aus der Instanz den aktuellen Wert jedes reflektierten Felds und gibt sie in der Reihenfolge der Reflexion zurück; gibt einen leeren Vektor zurück, wenn das Verhalten ungültig ist. |

### [`Behaviour/DatosPartida.h`](../../FunshiEngineGL/src/Behaviour/DatosPartida.h)

#### `class DatosPartida`

Speicher für Spielstanddaten für Skripte: Schlüssel/Wert-Paare vom Typ Zahl, Text, Wahrheitswert oder JSON, die Szenenwechsel und Skript-Neuladungen überdauern, mit Größenbegrenzungen, atomarem Speichern und Laden in eine JSON-Datei sowie Abonnements für Änderungen nach exaktem Schlüssel oder Präfix. Wird vom Hauptthread aus über die Instanz `global()` verwendet.

| Funktion | Beschreibung |
|---|---|
| `bool fijarNumero(const std::string & clave,double valor)` | Speichert eine Zahl unter dem Schlüssel und benachrichtigt die Listener über die Änderung. Gibt `false` zurück, wenn der Schlüssel ungültig ist oder die maximale Anzahl an Schlüsseln erreicht wurde. |
| `bool fijarTexto(const std::string & clave,const std::string & valor)` | Speichert einen Text unter dem Schlüssel und benachrichtigt über die Änderung. Gibt `false` zurück, wenn der Text `kMaxTexto` überschreitet, der Schlüssel ungültig ist oder die maximale Anzahl an Schlüsseln erreicht wurde. |
| `bool fijarLogico(const std::string & clave,bool valor)` | Speichert einen booleschen Wert unter dem Schlüssel und benachrichtigt über die Änderung. Gibt `false` zurück, wenn der Schlüssel ungültig ist oder die maximale Anzahl an Schlüsseln erreicht wurde. |
| `bool fijarJson(const std::string & clave,const std::string & valorJson)` | Interpretiert `valorJson` und speichert den resultierenden Wert unter dem Schlüssel. Gibt `false` zurück, wenn der Text `kMaxTexto` überschreitet, kein gültiges JSON ist, der Schlüssel ungültig ist oder die maximale Anzahl an Schlüsseln erreicht wurde. |
| `Tipo tipo(const std::string & clave) const` | Gibt den Typ des im Schlüssel gespeicherten Wertes zurück oder `Tipo::Ninguno`, wenn der Schlüssel nicht existiert. |
| `bool existe(const std::string & clave) const` | Gibt `true` zurück, wenn der Schlüssel gespeichert ist. |
| `double numero(const std::string & clave,double porDefecto=0.0) const` | Gibt die im Schlüssel gespeicherte Zahl zurück oder `porDefecto`, wenn der Schlüssel nicht existiert oder sein Wert nicht numerisch ist. |
| `std::string texto(const std::string & clave,const std::string & porDefecto={}) const` | Gibt den im Schlüssel gespeicherten Text zurück oder `porDefecto`, wenn der Schlüssel nicht existiert oder sein Wert kein Text ist. |
| `bool logico(const std::string & clave,bool porDefecto=false) const` | Gibt den im Schlüssel gespeicherten booleschen Wert zurück oder `porDefecto`, wenn der Schlüssel nicht existiert oder sein Wert nicht boolesch ist. |
| `std::string json(const std::string & clave) const` | Gibt den Wert des Schlüssels als kompaktes JSON serialisiert zurück, unabhängig von seinem Typ, oder eine leere Zeichenkette, wenn der Schlüssel nicht existiert. |
| `bool borrar(const std::string & clave)` | Löscht den Schlüssel und meldet die Änderung. Gibt `false` zurück, wenn der Schlüssel nicht existierte. |
| `void limpiar()` | Entfernt alle Schlüssel, ohne die Listener zu benachrichtigen. |
| `std::size_t cantidad() const` | Gibt die Anzahl der gespeicherten Schlüssel zurück. |
| `std::vector<std::string> claves() const` | Gibt alle gespeicherten Schlüssel in alphabetischer Reihenfolge zurück. |
| `std::string serializarJson() const` | Gibt alle Daten als eingerücktes JSON-Objekt zurück. |
| `std::string serializarJsonPorPrefijo(const std::string & prefijo) const` | Gibt als eingerücktes JSON-Objekt nur die Schlüssel zurück, die mit `prefijo` beginnen, oder alle, wenn das Präfix leer ist. |
| `static bool escribirTextoAtomico(const std::string & ruta,const std::string & texto,std::string * error=nullptr)` | Schreibt `texto` in eine `.tmp`-Datei neben `ruta`, erstellt die nötigen Verzeichnisse und benennt sie auf das Ziel um (wobei dieses zuerst gelöscht wird, wenn das Umbenennen fehlschlägt). Gibt `false` zurück und füllt `error`, wenn der Pfad leer ist oder Schreiben bzw. Ersetzen fehlschlagen. |
| `bool guardar(const std::string & ruta,std::string * error=nullptr) const` | Schreibt alle Daten atomar als JSON-Objekt nach `ruta`. Gibt `false` zurück und füllt `error`, wenn der Pfad leer ist oder das Schreiben fehlschlägt. |
| `bool cargar(const std::string & ruta,std::string * error=nullptr)` | Ersetzt alle Daten durch die der JSON-Datei unter `ruta`; entspricht `cargar(ruta, false, error)`. Schlägt dies fehl, ändert sie nichts und gibt `false` zurück. |
| `bool cargar(const std::string & ruta,bool mezclar,std::string * error=nullptr)` | Liest ein JSON-Objekt aus der Datei unter `ruta` und ersetzt die Daten oder kombiniert sie mit `mezclar`, wobei die Schlüssel erhalten bleiben, die die Datei nicht enthält; meldet anschließend jeden geänderten Schlüssel. Gibt `false` zurück, ohne etwas zu ändern, wenn die Datei nicht existiert, `kMaxArchivo` überschreitet, kein gültiges Objekt ist, ungültige Schlüssel hat oder `kMaxClaves` überschreitet. |
| `std::uint64_t suscribirCambio(const void * dueno,const std::string & patron,bool esPrefijo,CallbackCambio cb,std::function<void ()> liberar={})` | Registriert einen `dueno` zugeordneten Callback, der aufgerufen wird, wenn sich der Schlüssel `patron` oder, mit `esPrefijo`, ein beliebiger mit ihm beginnender Schlüssel ändert; `liberar` wird beim Entfernen einmal aufgerufen. Gibt die ID des Abonnements zurück oder 0, wenn der Callback leer oder das Muster ungültig ist (in diesem Fall wird `liberar` aufgerufen). |
| `bool desuscribirCambio(std::uint64_t id)` | Deaktiviert das Abonnement mit dieser ID und gibt es frei oder verschiebt die Freigabe, wenn sein Callback gerade ausgeführt wird. Gibt `false` zurück, wenn die ID 0 ist oder keinem aktiven Abonnement entspricht. |
| `void quitarOyentesDe(const void * dueno)` | Deaktiviert die Abonnements von `dueno` (alle, wenn `nullptr`) und gibt sie frei; gerade ausgeführte werden nach Abschluss ihres Aufrufs freigegeben. |
| `static DatosPartida & global()` | Gibt die einzige Instanz von `DatosPartida` des Prozesses zurück, die beim ersten Aufruf erstellt wird. |
| `bool fijar(const std::string & clave,nlohmann::json valor)` | Speichert den JSON-Wert unter dem Schlüssel und benachrichtigt nur dann über die Änderung, wenn sich der Wert vom vorhandenen unterscheidet. Gibt `false` zurück, wenn der Schlüssel leer ist oder `kMaxClave` überschreitet oder wenn er neu ist und bereits `kMaxClaves` Schlüssel vorhanden sind. |
| `void notificarCambio(const std::string & clave)` | Ruft auf einer Kopie der Liste die aktiven Callbacks auf, deren Muster mit dem Schlüssel übereinstimmt (exakt oder per Präfix), wobei ihre Ausnahmen abgefangen und protokolliert werden. Begrenzt den Wiedereintritt auf 16 Ebenen und entfernt bei der Rückkehr zur äußeren Ebene die inaktiven Abonnements. |
| `static bool claveValida(const std::string & clave)` | Gibt `true` zurück, wenn der Schlüssel nicht leer ist und höchstens `kMaxClave` Zeichen hat. |
| `static Tipo tipoDe(const nlohmann::json & valor)` | Gibt den einem JSON-Wert entsprechenden `Tipo` zurück: `Numero`, `Texto`, `Logico` oder `Json` für alle anderen. |

#### `enum DatosPartida::Tipo`

Typ des unter einem Schlüssel gespeicherten Werts: `Ninguno` (existiert nicht), `Numero`, `Texto`, `Logico` oder `Json`.

#### `struct DatosPartida::SuscripcionCambio`

Interner Zustand eines Änderungsabonnements: ID, Besitzer, Muster, ob es ein Präfix ist, Callback, Freigabefunktion und die Kennzeichen `activa`, `enUso` und `liberada`, die die aufgeschobene Freigabe steuern.

| Funktion | Beschreibung |
|---|---|
| `void liberarSeguro()` | Gibt das Abonnement genau einmal frei: löscht den Callback und ruft die Funktion `liberar` auf, falls vorhanden. |

### [`Behaviour/DatosPartida.cpp`](../../FunshiEngineGL/src/Behaviour/DatosPartida.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `void fallo(std::string * error,const std::string & motivo)` | Kopiert den Fehlergrund in `error`, sofern nicht null, und schreibt ihn mit dem Präfix `[partida]` in `std::cerr`. |

### [`Behaviour/EscenaScript.h`](../../FunshiEngineGL/src/Behaviour/EscenaScript.h)

#### `class MotorScript::Escenas`

C++-Wrapper für Skripte über die Szenendienste von `ScriptServices` (erfordert Version 18 oder höher; einige Operationen verlangen 22, 23, 26 oder 27). Ermöglicht das Anfordern von Szenenwechseln und -neuladungen, das Mitnehmen oder Beibehalten von Objekten zwischen Szenen, das Abfragen der aktuellen Szene und das Abonnieren der Lade- und Entladebenachrichtigungen; wird über `IScriptBehaviour::escenas()` bezogen.

| Funktion | Beschreibung |
|---|---|
| `explicit Escenas(const ScriptServices * s)` | Konstruiert den Wrapper über der Diensttabelle; ist sie null oder hat sie eine Version kleiner als 18, speichert er `nullptr`, und alle Operationen bleiben wirkungslos. |
| `bool cargar(const std::string & nombre) const` | Fordert an, am Ende des Frames in die nach Name (ohne Unterscheidung von Groß- und Kleinschreibung) oder ID angegebene Szene zu wechseln. Gibt `false` zurück, wenn sie nicht existiert, in diesem Frame bereits ein anderer Wechsel angefordert wurde oder keine Dienste vorhanden sind. |
| `bool cargar(const std::string & nombre,void * objeto) const` | Markiert die Instanz `objeto` (und ihre Kinder) zum Mitnehmen und fordert den Wechsel in die angegebene Szene an. Gibt `false` zurück, wenn das Objekt null ist, nicht markiert werden konnte oder der Wechsel nicht akzeptiert wurde. |
| `bool cargarIndice(int indice) const` | Fordert den Wechsel zur Szene mit dem angegebenen Index am Ende des Frames an (erfordert Dienste v22). Gibt `false` zurück, wenn er nicht angenommen wurde. |
| `bool cargarIndice(int indice,void * objeto) const` | Markiert die Instanz `objeto` zur Mitnahme und fordert den Wechsel zur Szene mit dem angegebenen Index an. Gibt `false` zurück, wenn das Objekt null ist, nicht markiert werden konnte oder der Wechsel nicht angenommen wurde. |
| `bool llevar(void * objeto) const` | Markiert eine Instanz und ihre Kinder, damit sie beim nächsten Szenenwechsel übertragen werden (erfordert Dienste v23). Gibt `false` zurück, wenn das Objekt null ist oder die Operation nicht verfügbar ist. |
| `bool mantenerEntreEscenas(void * objeto,bool mantener=true) const` | Markiert eine Instanz oder hebt die Markierung auf, damit sie über alle Szenenwechsel hinweg bestehen bleibt (erfordert Dienste v23). Gibt `false` zurück, wenn das Objekt null ist oder die Operation nicht verfügbar ist. |
| `bool mantenerUnico(void * objeto,const std::string & clave,bool reemplazarCopiasPorNombre=false) const` | Markiert eine Instanz als persistent mit einem eindeutigen Schlüssel; ist bereits eine andere lebende Instanz mit demselben Schlüssel vorhanden, wird das Duplikat deaktiviert und zerstört und `false` zurückgegeben. Mit `reemplazarCopiasPorNombre` (erfordert v27) werden auch gleichnamige Kopien in der Zielszene verworfen; ohne v27 führt diese Option dazu, dass `false` zurückgegeben wird. |
| `bool esPersistente(const void * objeto) const` | Gibt `true` zurück, wenn die Instanz zur szenenübergreifenden Persistenz markiert ist (erfordert Dienste v23). |
| `bool recargar() const` | Fordert den Neustart der geöffneten Szene an (erfordert Dienste v22). Gibt `false` zurück, wenn dies nicht angenommen wurde. |
| `std::string actual() const` | Gibt den Namen der geöffneten Szene zurück oder eine leere Zeichenkette, wenn keine Dienste vorhanden sind. |
| `std::string actualId() const` | Gibt die ID der geöffneten Szene zurück oder eine leere Zeichenkette, wenn keine v22-Dienste vorhanden sind. |
| `int actualIndice() const` | Gibt den Index der geöffneten Szene zurück oder -1, wenn keine v22-Dienste vorhanden sind. |
| `int cantidad() const` | Gibt die Anzahl der Szenen des Projekts zurück oder 0, wenn keine Dienste vorhanden sind. |
| `std::string nombre(int indice) const` | Gibt den Namen der Szene mit dem angegebenen Index zurück oder eine leere Zeichenkette, wenn sie nicht existiert oder keine Dienste vorhanden sind. |
| `bool existe(const std::string & nombre) const` | Gibt `true` zurück, wenn eine Szene mit diesem Namen oder dieser ID existiert (erfordert Dienste v22). |
| `int alCargarEscena(std::function<void (const std::string & escena,const std::string & anterior)> f) const` | Registriert eine Funktion, die die geöffnete und die vorherige Szene erhält, wenn die neue Szene bereits geöffnet ist und ihre Skripte `onStart` durchlaufen haben (beim Wechsel in den Play-Modus kommt `anterior` leer an). Gibt eine ID für `quitarOyente` zurück oder 0, wenn sie nicht registriert werden konnte. |
| `int alDescargarEscena(std::function<void (const std::string & escena,const std::string & siguiente)> f) const` | Registriert eine Funktion, die die verlassene und die nächste Szene erhält und beim Szenenwechsel vor `onStop` aufgerufen wird. Gibt eine ID für `quitarOyente` zurück oder 0, wenn sie nicht registriert werden konnte. |
| `bool quitarOyente(int id) const` | Entfernt den Szenen-Listener mit dieser id (erfordert Dienste v22). Gibt `false` zurück, wenn er nicht existierte. |
| `bool v22() const` | Gibt `true` zurück, wenn Dienste der Version 22 oder höher vorhanden sind. |
| `bool v23() const` | Gibt `true` zurück, wenn Dienste der Version 23 oder höher vorhanden sind. |
| `bool v26() const` | Gibt `true` zurück, wenn Dienste der Version 26 oder höher vorhanden sind. |
| `bool v27() const` | Gibt `true` zurück, wenn Dienste der Version 27 oder höher vorhanden sind. |
| `static std::string texto(const char * t)` | Wandelt eine C-Zeichenkette in `std::string` um und gibt eine leere Zeichenkette zurück, wenn der Zeiger null ist. |
| `int suscribir(int aviso,std::function<void (const std::string &,const std::string &)> f) const` | Erstellt einen `Oyente` auf dem Heap und registriert ihn für den angegebenen Hinweis (1 Laden, 2 Entladen) mittels `escenaSuscribir`, das seine Freigabe übernimmt. Gibt die ID zurück oder 0, wenn die Funktion leer ist oder keine v22-Dienste vorhanden sind. |

#### `struct MotorScript::Escenas::Oyente`

Adapter, der die `std::function` eines Szenen-Listeners auf dem Heap ablegt und die statischen Funktionen `llamar` und `liberar` bereitstellt, die die Engine über die C-Schnittstelle der Dienste aufruft.

| Funktion | Beschreibung |
|---|---|
| `static void llamar(void * d,const AvisoEscenaScript * a)` | Ruft die Funktion des Listeners, auf den `d` zeigt, mit den in `std::string` umgewandelten Szenennamen der Benachrichtigung auf. |
| `static void liberar(void * d)` | Zerstört den `Oyente`, auf den `d` zeigt. |

#### `class MotorScript::Partida`

C++-Wrapper für Skripte über die von `ScriptServices` bereitgestellten Spielstanddaten (erfordert Version 22; Speichern im Benutzerordner ab v26 sowie Abonnements und Präfixe ab v27). Liest und schreibt Schlüssel/Wert-Paare, die Szenenwechsel überdauern, speichert und lädt sie in Dateien und meldet Änderungen; wird über `IScriptBehaviour::partida()` bezogen.

| Funktion | Beschreibung |
|---|---|
| `explicit Partida(const ScriptServices * s)` | Konstruiert den Wrapper über der Diensttabelle; ist sie null oder hat sie eine Version kleiner als 22, speichert er `nullptr`, und die Operationen geben Standardwerte zurück. |
| `bool disponible() const` | Gibt `true` zurück, wenn Spielstanddienste verfügbar sind. |
| `bool fijar(const std::string & clave,double valor) const` | Speichert eine Zahl unter dem Schlüssel. Gibt `false` zurück, wenn keine Dienste vorhanden sind oder die Engine den Schlüssel ablehnt. |
| `bool fijar(const std::string & clave,int valor) const` | Speichert eine Ganzzahl als `double`-Zahl unter dem Schlüssel. Gibt `false` zurück, wenn sie nicht gespeichert werden konnte. |
| `bool fijar(const std::string & clave,bool valor) const` | Speichert einen booleschen Wert unter dem Schlüssel. Gibt `false` zurück, wenn er nicht gespeichert werden konnte. |
| `bool fijar(const std::string & clave,const std::string & valor) const` | Speichert einen Text unter dem Schlüssel. Gibt `false` zurück, wenn er nicht gespeichert werden konnte. |
| `bool fijar(const std::string & clave,const char * valor) const` | Speichert eine C-Zeichenkette als Text unter dem Schlüssel (ein Nullzeiger wird als leerer Text gespeichert). Gibt `false` zurück, wenn nicht gespeichert werden konnte. |
| `bool fijarJson(const std::string & clave,const std::string & valorJson) const` | Speichert unter dem Schlüssel den durch `valorJson` beschriebenen JSON-Wert. Gibt `false` zurück, wenn das JSON ungültig ist oder keine Dienste vorhanden sind. |
| `Tipo tipo(const std::string & clave) const` | Gibt den Typ des Wertes des Schlüssels zurück oder `Tipo::Ninguno`, wenn er nicht existiert oder keine Dienste vorhanden sind. |
| `bool existe(const std::string & clave) const` | Gibt `true` zurück, wenn für den Schlüssel ein Wert gespeichert ist. |
| `double numero(const std::string & clave,double porDefecto=0.0) const` | Gibt die Zahl des Schlüssels zurück oder `porDefecto`, wenn er nicht existiert, einen anderen Typ hat oder keine Dienste vorhanden sind. |
| `std::string texto(const std::string & clave,const std::string & porDefecto="") const` | Gibt den Text des Schlüssels zurück oder `porDefecto`, wenn er nicht existiert, einen anderen Typ hat oder keine Dienste vorhanden sind. |
| `bool logico(const std::string & clave,bool porDefecto=false) const` | Gibt den booleschen Wert des Schlüssels zurück oder `porDefecto`, wenn er nicht existiert, einen anderen Typ hat oder keine Dienste vorhanden sind. |
| `std::string json(const std::string & clave) const` | Gibt den Wert des Schlüssels als JSON serialisiert zurück oder eine leere Zeichenkette, wenn er nicht existiert. |
| `bool borrar(const std::string & clave) const` | Löscht den Schlüssel. Gibt `false` zurück, wenn er nicht existierte oder keine Dienste vorhanden sind. |
| `void limpiar() const` | Entfernt alle Partiedaten. |
| `std::vector<std::string> claves() const` | Gibt alle Schlüssel in alphabetischer Reihenfolge zurück, indem sie einzeln per Index abgefragt werden; leer, wenn keine Dienste vorhanden sind. |
| `bool guardar(const std::string & ruta) const` | Speichert alle Daten in einer JSON-Datei mit einem Pfad relativ zum Spielordner. Gibt `false` zurück, wenn dies fehlschlägt. |
| `bool cargar(const std::string & ruta) const` | Ersetzt alle Daten durch die der angegebenen JSON-Datei; schlägt dies fehl, ändert sie nichts und gibt `false` zurück. |
| `std::string directorioGuardado() const` | Gibt das portable Speicherverzeichnis des Spiels zurück oder eine leere Zeichenkette, wenn die Dienste es nicht anbieten (erfordert v26). |
| `bool guardarEnUsuario(const std::string & nombreArchivoRelativo) const` | Speichert alle Daten in einer Datei mit relativem Pfad (ohne `..`) innerhalb des Speicherordners des Benutzers (erfordert v26). Gibt `false` zurück, wenn dies fehlschlägt oder nicht verfügbar ist. |
| `bool guardarEnUsuarioPorPrefijo(const std::string & nombreArchivoRelativo,const std::string & prefijo) const` | Speichert im Benutzerordner nur die Schlüssel, die mit `prefijo` beginnen (erfordert v27). Gibt `false` zurück, wenn dies fehlschlägt oder nicht verfügbar ist. |
| `bool cargarDeUsuario(const std::string & nombreArchivoRelativo,bool mezclar=false) const` | Lädt die Daten aus einer Datei im Benutzerordner; mit `mezclar` bleiben die Schlüssel erhalten, die die Datei nicht enthält (erfordert v27, ohne `mezclar` genügt v26). Gibt `false` zurück, wenn dies fehlschlägt oder die angeforderte Variante nicht verfügbar ist. |
| `int guardarEnUsuarioAsincrono(const std::string & nombreArchivoRelativo,std::function<void (bool)> alTerminar={}) const` | Serialisiert die Daten im Hauptthread, schreibt sie im Hintergrund in den Benutzerordner und übergibt das Ergebnis im Hauptthread an `alTerminar` (erfordert v26). Gibt die id des Speichervorgangs zurück oder 0, wenn dies nicht verfügbar oder der Pfad ungültig ist. |
| `int guardarEnUsuarioPorPrefijoAsincrono(const std::string & nombreArchivoRelativo,const std::string & prefijo,std::function<void (bool)> alTerminar={}) const` | Wie `guardarEnUsuarioAsincrono`, jedoch nur mit den Schlüsseln, die mit `prefijo` beginnen (erfordert v27). Gibt die id des Speichervorgangs zurück oder 0, wenn dies nicht verfügbar oder der Pfad ungültig ist. |
| `std::uint64_t alCambiar(const std::string & clave,std::function<void (const std::string &)> cb) const` | Registriert eine Funktion, die den Schlüssel erhält, wenn sich genau dieser Schlüssel ändert (erfordert v27). Gibt die ID des Abonnements zurück oder 0, wenn es nicht registriert werden konnte. |
| `std::uint64_t alCambiarPrefijo(const std::string & prefijo,std::function<void (const std::string &)> cb) const` | Registriert eine Funktion, die den Schlüssel erhält, wenn sich ein beliebiger Schlüssel ändert, der mit `prefijo` beginnt (erfordert v27). Gibt die ID des Abonnements zurück oder 0, wenn es nicht registriert werden konnte. |
| `bool desuscribirCambio(std::uint64_t id) const` | Entfernt das Änderungsabonnement mit dieser ID (erfordert v27). Gibt `false` zurück, wenn es nicht existierte oder nicht verfügbar ist. |
| `std::uint64_t suscribirCambio(const std::string & patron,bool esPrefijo,std::function<void (const std::string &)> cb) const` | Erstellt einen `CallbackCambio` auf dem Heap und registriert ihn mit `partidaSuscribirCambio` für den exakten Schlüssel oder das Präfix. Gibt die ID zurück oder 0, wenn die Funktion leer ist oder keine v27-Dienste vorhanden sind. |

#### `enum MotorScript::Partida::Tipo`

Typ des Werts eines Spielstandschlüssels: `Ninguno`, `Numero`, `Texto`, `Logico` oder `Json`; stimmt mit `DatosPartida::Tipo` überein.

#### `struct MotorScript::Partida::CallbackGuardado`

Adapter, der die Abschlussfunktion eines asynchronen Speichervorgangs auf dem Heap ablegt und `llamar` und `liberar` für die C-Schnittstelle der Dienste bereitstellt.

| Funktion | Beschreibung |
|---|---|
| `static void llamar(void * d,bool ok)` | Ruft die in `d` gespeicherte Funktion mit dem Ergebnis `ok` des Speichervorgangs auf. |
| `static void liberar(void * d)` | Zerstört das `CallbackGuardado`, auf das `d` zeigt. |

#### `struct MotorScript::Partida::CallbackCambio`

Adapter, der die Funktion eines Abonnements für Spielstandänderungen auf dem Heap ablegt und `llamar` und `liberar` für die C-Schnittstelle der Dienste bereitstellt.

| Funktion | Beschreibung |
|---|---|
| `static void llamar(void * d,const char * clave)` | Ruft die in `d` gespeicherte Funktion mit dem in `std::string` umgewandelten geänderten Schlüssel auf (leer, wenn er null ist). |
| `static void liberar(void * d)` | Zerstört das `CallbackCambio`, auf das `d` zeigt. |

### [`Behaviour/EventosScript.h`](../../FunshiEngineGL/src/Behaviour/EventosScript.h)

#### `class EventosScript`

Globaler Ereignisbus für C++-, Java- und Kotlin-Skripte: verteilt interne Engine-Ereignisse (Kollisionen, Szenenzyklus und fester Physikschritt) und von Skripten veröffentlichte benutzerdefinierte Ereignisse, filterbar nach Name, Objekt und Tags. Jedes Abonnement gehört der Skriptinstanz, die es erstellt hat, die Zustellung folgt der Reihenfolge der IDs, und die rekursive Ausgabe ist auf 16 Ebenen begrenzt; der Zugriff erfolgt über `global()`.

| Funktion | Beschreibung |
|---|---|
| `static bool esEventoDelMotor(const std::string & nombre)` | Gibt `true` zurück, wenn der Name einem reservierten Engine-Ereignis entspricht: `ColisionInicio`, `ColisionPersistencia`, `ColisionFin`, `EscenaCargada`, `EscenaDescargada` oder `PasoFijo`. |
| `static const char * nombreColision(int tipoContacto)` | Gibt den Namen des Kollisionsereignisses für den Kontakttyp zurück (1 `ColisionInicio`, 2 `ColisionPersistencia`, 3 `ColisionFin`) oder eine leere Zeichenkette für andere Werte. |
| `std::int64_t suscribir(Dueno dueno,const Filtro & filtro,Oyente oyente,Funcion liberar={})` | Registriert einen Listener mit dem gegebenen Filter, der `dueno` zugeordnet ist; enthält der Filter `claveUnica` und hat der Besitzer bereits ein aktives Abonnement mit demselben Ereignis und Schlüssel, wird dieses vor dem Erstellen des neuen freigegeben. Gibt eine ID größer als 0 zurück oder 0, wenn der Listener leer ist oder der Ereignisname fehlt (in diesem Fall wird `liberar` aufgerufen). |
| `bool desuscribir(std::int64_t id)` | Entfernt das Abonnement mit dieser ID und gibt es frei, wobei die Freigabe verschoben wird, wenn sein Listener gerade ausgeführt wird. Gibt `false` zurück, wenn die ID nicht positiv ist oder nicht existiert. |
| `void quitarDe(Dueno dueno)` | Entfernt alle Abonnements von `dueno` und gibt sie frei; mit `nullptr` werden alle entfernt. |
| `std::size_t oyentes(Dueno dueno=nullptr) const` | Gibt die Anzahl der Abonnements von `dueno` zurück oder die Gesamtzahl, wenn es `nullptr` ist. |
| `std::size_t oyentesDeEvento(const std::string & nombreEvento) const` | Gibt die Anzahl der Abonnements des angegebenen Ereignisses zurück oder die Gesamtzahl, wenn der Name leer ist. Der Wert stammt aus dem Zähler pro Ereignisname, ohne die Abonnements zu durchlaufen. |
| `bool hayOyentesDeColision() const` | Gibt `true` zurück, wenn ein Abonnement `ColisionInicio`, `ColisionPersistencia` oder `ColisionFin` abhört. Die Szene fragt dies ab, bevor sie die Daten jeder Kollision zusammenstellt. |
| `bool publicarPersonalizado(const std::string & nombre,const std::string & datos,void * emisor=nullptr)` | Sendet synchron ein benutzerdefiniertes Ereignis mit der Nutzlast `datos` und dem optionalen Sender. Gibt `false` zurück, wenn der Name leer ist oder es sich um ein reserviertes Ereignis der Engine handelt. |
| `void emitirMotor(const Datos & datos)` | Gibt eine Kopie des Ereignisses mit Ursprung `Motor` aus; tut nichts, wenn der Name leer ist. Nur für Engine-Subsysteme vorgesehen. |
| `void emitirColision(int tipoContacto,const DatosColision & colision)` | Erstellt das dem Kontakttyp (1 bis 3) entsprechende Kollisionsereignis mit den angegebenen Daten und gibt es aus; ignoriert unbekannte Typen. |
| `void emitirPasoFijo(float segundos)` | Gibt das Ereignis `PasoFijo` mit der Dauer des Physik-Teilschritts in Sekunden als Text aus, nur wenn mindestens ein Listener dieses Ereignis abonniert hat. |
| `static EventosScript & global()` | Gibt die einzige Instanz des Ereignisbusses des Prozesses zurück, die beim ersten Aufruf erstellt wird. |
| `static bool coincide(const Filtro & filtro,const Datos & datos)` | Gibt `true` zurück, wenn das Ereignis den Filter erfüllt: gleicher Name, das gefilterte Objekt (falls vorhanden) ist der Sender oder eines der Objekte der Kollision, und die gefilterten Tags stimmen in beliebiger Reihenfolge mit denen der Kollision überein. Mit Tags im Filter stimmt ein Ereignis, das keine Kollision ist, nicht überein. |
| `void emitirInterno(const Datos & datos)` | Nimmt in ID-Reihenfolge die aktiven Abonnements, die zum Ereignis passen, und ruft jeden Listener mit festgelegtem laufendem Besitzer von `TareasScript` auf, wobei seine Ausnahmen abgefangen und protokolliert und die während ihres Aufrufs entfernten freigegeben werden. Verwirft die Ausgabe mit einer Meldung in `std::cerr`, wenn die maximale Tiefe von 16 erreicht wurde. |
| `void soltar(const std::shared_ptr<Suscripcion> & s)` | Markiert das Abonnement als inaktiv und löscht, wenn sein Listener nicht gerade ausgeführt wird, diesen und ruft sein `liberar` auf; andernfalls erfolgt die Freigabe am Ende des laufenden Aufrufs. |
| `void sumarAlConteo(const std::string & nombreEvento)` | Zählt ein Abonnement zum Zähler pro Ereignisname hinzu, den `oyentesDeEvento` und `hayOyentesDeColision` verwenden. |
| `void restarDelConteo(const std::string & nombreEvento)` | Zieht ein Abonnement vom Zähler des Ereignisses ab und entfernt den Eintrag, wenn er null erreicht. |

#### `enum EventosScript::Origen`

Ursprung eines Ereignisses: `Motor` (1) für die von internen Subsystemen ausgegebenen oder `Personalizado` (2) für die von Skripten veröffentlichten.

#### `struct EventosScript::DatosColision`

Daten eines Kollisionsereignisses: Kontakttyp (1 Beginn, 2 Andauern, 3 Ende), beteiligte Objekte und Collider mit ihren IDs, Namen und Tags, Kontaktpunkt und -normale, Impuls und ob es sich um einen Sensor handelt.

#### `struct EventosScript::Datos`

Ereignis, das ein Listener erhält: Name, Ursprung, Textnutzlast `datos`, optionales auslösendes Objekt und, falls `esColision` wahr ist, die Kollisionsdaten.

#### `struct EventosScript::Filtro`

Kriterium eines Abonnements: Name des Ereignisses (erforderlich), optionales Objekt, das der Auslöser sein oder an der Kollision beteiligt sein muss, optionale Tags der Kollisionsobjekte und ein `claveUnica`, der doppelte Abonnements desselben Besitzers verhindert.

#### `struct EventosScript::Suscripcion`

Interner Zustand eines Abonnements: ID, Besitzer, Filter, Listener, Freigabefunktion, Kennzeichen `activa` und Zähler `enUso` der laufenden Aufrufe.

### [`Behaviour/IScriptBehaviour.h`](../../FunshiEngineGL/src/Behaviour/IScriptBehaviour.h)

#### `class IScriptBehaviour`

Basisschnittstelle der C++-Skriptverhalten, die die Engine über die Fabrik `FUNSHI_CREAR_COMPORTAMIENTO` aus dynamischen Bibliotheken lädt. Definiert den Lebenszyklus (`onStart`, `onUpdate`, Kollisionen, `onEnable`, `onDisable`, `onStop`), erhält die Tabelle `api` für den Zugriff auf `GameObject` und die Tabelle `servicios` injiziert und bietet Hilfsfunktionen, die die Version dieser Tabellen prüfen, bevor Aufgaben, Bildschirmeffekte, Ebenen, Netzwerk, Szenen, Spielstand, Zeit und Materialien verwendet werden.

| Funktion | Beschreibung |
|---|---|
| `virtual ~IScriptBehaviour()` | Leerer virtueller Destruktor, der das Zerstören abgeleiteter Verhaltensweisen über einen Zeiger auf die Schnittstelle ermöglicht. |
| `virtual void onStart(GameObject * owner) = 0` | Rein virtuelle Methode, die die Engine einmal beim Start des Verhaltens auf seinem besitzenden `GameObject` aufruft. |
| `virtual void onUpdate(GameObject * owner,float deltaTime) = 0` | Rein virtuelle Methode, die die Engine in jedem Frame mit dem Besitzer und der vergangenen Zeit `deltaTime` in Sekunden aufruft. |
| `virtual void onCollisionEnter(GameObject * owner,Collider * propio,Collider * otro)` | Virtueller Hook, der aufgerufen wird, wenn der eigene Collider beginnt, einen anderen zu berühren; die Basisimplementierung bewirkt nichts. |
| `virtual void onCollisionStay(GameObject * owner,Collider * propio,Collider * otro)` | Virtueller Hook, der aufgerufen wird, solange der eigene Collider mit einem anderen in Kontakt bleibt; die Basisimplementierung bewirkt nichts. |
| `virtual void onCollisionExit(GameObject * owner,Collider * propio,Collider * otro)` | Virtueller Hook, der aufgerufen wird, wenn der eigene Collider aufhört, einen anderen zu berühren; die Basisimplementierung bewirkt nichts. |
| `virtual void conectarApi(const MotorScript::ApiScriptGameObject * tabla)` | Empfängt die in der ausführbaren Engine-Datei implementierte Tabelle der Zugriffsfunktionen auf `GameObject` und speichert sie in `api`, sodass die Skriptbibliothek keine Engine-Symbole bindet. |
| `virtual void onEnable(GameObject * owner)` | Virtueller Hook, der im Play-Modus aufgerufen wird, wenn das `GameObject` aktiv wird, auch durch Änderungen an seinen Vorfahren; die Basisimplementierung bewirkt nichts. |
| `virtual void onDisable(GameObject * owner)` | Virtueller Hook, der im Play-Modus aufgerufen wird, wenn das `GameObject` inaktiv wird, auch durch Änderungen an seinen Vorfahren; die Basisimplementierung bewirkt nichts. |
| `virtual void onStop(GameObject * owner)` | Virtueller Hook, der beim Verlassen des Play-Modus aufgerufen wird, damit das Skript seine Ressourcen freigibt; die Basisimplementierung bewirkt nichts. |
| `int enSegundoPlano(std::function<void ()> trabajo,std::function<void ()> alTerminar={})` | Reiht `trabajo` in einem Worker-Thread ein und führt nach Abschluss `alTerminar` im Hauptthread aus; die Aufgabe gehört zum Skript und wird beim Anhalten, Neuladen oder Szenenwechsel abgebrochen (erfordert Dienste v20). Gibt die ID der Aufgabe zurück oder 0, wenn sie nicht eingereiht werden konnte. |
| `int enHiloPrincipal(std::function<void ()> funcion)` | Reiht die Funktion zur Ausführung im Hauptthread vor dem nächsten `onUpdate` ein; kann aus einer Hintergrundarbeit aufgerufen werden (erfordert Dienste v20). Gibt die ID der Aufgabe zurück oder 0, wenn dies nicht möglich war. |
| `int despues(float segundos,std::function<void ()> funcion)` | Plant die Funktion zur Ausführung im Hauptthread nach `segundos` Spielzeit ein, ohne die Pause mitzuzählen (erfordert Dienste v20). Gibt die ID der Aufgabe zurück oder 0, wenn dies nicht möglich war. |
| `bool cancelarTarea(int id)` | Bricht die Aufgabe mit dieser ID ab. Gibt `false` zurück, wenn sie nicht existiert oder keine v20-Dienste vorhanden sind. |
| `bool tareaCancelada() const` | Gibt innerhalb einer Hintergrundarbeit `true` zurück, wenn die laufende Aufgabe abgebrochen wurde, damit sie vorzeitig beendet werden kann. |
| `bool esHiloPrincipal() const` | Gibt `true` zurück, wenn im Hauptthread ausgeführt wird; ohne Dienste v20 wird immer `true` zurückgegeben. |
| `bool fijarEfectoPantalla(const char * nombre,float intensidad,float segundos=0.0f)` | Aktiviert oder passt den durch den Fragment-Shader `nombre` des Projekts definierten Bildschirmeffekt an, wobei seine Intensität (0 bis 1) in `segundos` auf den angegebenen Wert gebracht wird (0 wendet sofort an); ist nur im Spiel sichtbar (erfordert Dienste v28). Gibt `false` zurück, wenn er nicht angewendet wurde. |
| `float efectoPantalla(const char * nombre) const` | Gibt die aktuelle Intensität des angegebenen Bildschirmeffekts zurück oder 0, wenn er nicht existiert oder keine Dienste v28 vorhanden sind. |
| `bool fijarParametroEfectoPantalla(const char * nombre,int indice,float valor)` | Legt den numerischen Parameter mit Index `indice` des angegebenen Bildschirmeffekts fest (erfordert Dienste v28). Gibt `false` zurück, wenn er nicht angewendet wurde. |
| `void quitarEfectosPantalla()` | Entfernt alle aktiven Bildschirmeffekte (erfordert Dienste v28). |
| `bool raycastCapas(float ox,float oy,float oz,float dx,float dy,float dz,float alcance,unsigned int mascaraCapas,float * distancia=nullptr,void ** collider=nullptr)` | Wirft einen Strahl vom Ursprung in der angegebenen Richtung bis `alcance`, der nur Collider der in `mascaraCapas` enthaltenen Ebenen trifft; bei einem Treffer werden Entfernung und Collider in die optionalen Zeiger geschrieben (erfordert Dienste v29). Gibt `true` zurück, wenn es einen Treffer gab. |
| `bool raycastIgnorando(float ox,float oy,float oz,float dx,float dy,float dz,float alcance,const GameObject * ignorarObjeto,unsigned int mascaraCapas=0xFFFFFFFFu,float * distancia=nullptr,void ** collider=nullptr)` | Wirft einen nach Ebenen gefilterten Strahl, der die Collider von `ignorarObjeto` ignoriert, und schreibt die Entfernung und den getroffenen Collider in die optionalen Zeiger (erfordert Dienste v30). Gibt `true` zurück, wenn es einen Treffer gab. |
| `unsigned int mascaraDeCapa(const char * nombre) const` | Gibt das Maskenbit der Ebene mit diesem Namen zurück, kombinierbar mit `\|`, oder 0, wenn sie nicht existiert oder keine Dienste v29 vorhanden sind. |
| `bool cuerpoDormido(const GameObject * objeto) const` | Gibt `true` zurück, wenn der Physikkörper des Objekts schläft (erfordert Dienste v29). |
| `bool despertarCuerpo(GameObject * objeto)` | Weckt den Physikkörper des Objekts auf. Gibt `false` zurück, wenn es keinen Körper hat oder keine Dienste v29 vorhanden sind. |
| `const char * calidadPerfil() const` | Gibt das aktuelle Grafikqualitätsprofil zurück (`bajo`, `medio`, `alto` oder `personalizado`); ohne v29-Dienste gibt sie `personalizado` zurück. |
| `bool calidadFijarPerfil(const char * perfil)` | Wendet das angegebene Grafikqualitätsprofil an. Gibt `false` zurück, wenn das Profil ungültig ist oder keine v29-Dienste vorhanden sind. |
| `template<class T,void (T::* Metodo)(float)> std::int64_t alPasoFijo(T * propio)` | Abonniert für die Methode `Metodo` von `propio` das Ereignis `PasoFijo`, sodass sie zu Beginn jedes festen Teilschritts der Physik mit dessen Dauer in Sekunden aufgerufen wird; das Abonnement wird beim Stoppen oder Entladen des Skripts freigegeben (erfordert v29-Dienste). Gibt die ID des Abonnements zurück oder 0, wenn dies nicht möglich war. |
| `MotorScript::Red red() const` | Gibt eine Hülle `MotorScript::Red` über den Netzwerkdiensten dieses Skripts zurück. |
| `MotorScript::Escenas escenas() const` | Gibt einen Wrapper `MotorScript::Escenas` über die Szenendienste dieses Skripts zurück. |
| `MotorScript::Partida partida() const` | Gibt eine Hülle `MotorScript::Partida` über den Partiedaten dieses Skripts zurück. |
| `void cerrarJuego() const` | Fordert das Beenden des Spiels an, wenn die Dienste v32 diese Operation anbieten. |
| `void fijarEscalaTiempo(float escala) const` | Legt die globale Zeitskalierung des Spiels fest, sofern die Dienste v32 diese Operation anbieten. |
| `float escalaTiempo() const` | Gibt die globale Zeitskalierung des Spiels zurück oder 1, wenn die Dienste v32 sie nicht anbieten. |
| `float deltaTimeSinEscala() const` | Gibt die Dauer des letzten Frames in Sekunden ohne Anwendung der Zeitskalierung zurück oder 0, wenn die Dienste v32 sie nicht anbieten. |
| `std::vector<GameObject * > objetosConEtiqueta(const char * etiqueta) const` | Gibt alle `GameObject` mit dem angegebenen Tag zurück, indem zuerst die Gesamtzahl abgefragt und dann ein Vektor genau passender Größe gefüllt wird; leer, wenn keine Dienste v15 vorhanden sind oder das Tag null ist. |
| `std::vector<GameObject * > objetosConNombre(const char * nombre) const` | Gibt alle `GameObject` mit dem angegebenen Namen zurück, indem zuerst die Gesamtzahl abgefragt und dann ein Vektor genau passender Größe gefüllt wird; leer, wenn keine Dienste v15 vorhanden sind oder der Name null ist. |
| `bool materialFijarOpacidad(GameObject * objeto,float opacidad) const` | Setzt über die `api` v19 die Deckkraft des Materials des Objekts. Gibt `false` zurück, wenn dies nicht angewendet wurde oder die Operation nicht verfügbar ist. |
| `bool materialFijarModoTransparencia(GameObject * objeto,int modo,float umbralRecorte=0.5f) const` | Setzt über die `api` v19 den Transparenzmodus des Materials des Objekts und den im Cutout-Modus verwendeten Schwellenwert. Gibt `false` zurück, wenn dies nicht angewendet wurde. |
| `bool materialFijarUvOffset(GameObject * objeto,float u,float v) const` | Setzt über die `api` v19 den UV-Koordinatenversatz des Materials des Objekts. Gibt `false` zurück, wenn dies nicht angewendet wurde. |
| `bool materialFijarUvScale(GameObject * objeto,float u,float v) const` | Setzt über die `api` v19 die UV-Koordinatenskalierung des Materials des Objekts. Gibt `false` zurück, wenn dies nicht angewendet wurde. |
| `bool materialFijarShader(GameObject * objeto,const char * rutaFragment,const char * rutaVertex=nullptr) const` | Weist dem Material des Objekts über die `api` v19 den Fragment-Shader `rutaFragment` und optional den Vertex-Shader `rutaVertex` zu; ein null- oder leerer Pfad stellt den Standard-Shader wieder her. Gibt `false` zurück, wenn dies nicht angewendet wurde. |
| `int modeloCantidadVertices(const GameObject * objeto) const` | Gibt die Anzahl der Vertices des Modells des Objekts zurück oder 0, wenn es kein Modell hat oder die `api` v19 nicht verfügbar ist. |
| `int modeloLeerVertices(const GameObject * objeto,float * outXyz,int maxVertices) const` | Kopiert bis zu `maxVertices` XYZ-Positionen des Modells des Objekts nach `outXyz` und gibt die kopierte Anzahl zurück oder 0, wenn dies nicht möglich war. |
| `bool modeloActualizarVertices(GameObject * objeto,const float * xyz,int cantidadVertices,bool recalcularNormales=true) const` | Ersetzt die lokalen Positionen der Vertices des Modells des Objekts durch die aus `xyz` (wobei das gemeinsam genutzte Mesh bei Bedarf geklont wird) und berechnet die Normalen neu, wenn `recalcularNormales` wahr ist. Gibt `false` zurück, wenn dies nicht angewendet wurde. |
| `virtual std::vector<ReflejoScripts::DefCampo> camposReflejados() const` | Gibt die Definitionen der bearbeitbaren Felder des Skripts zurück; Skripte, die die Makros `REFLECT_*` verwenden, implementieren sie, und die Basisversion gibt einen leeren Vektor zurück. |

#### `struct IScriptBehaviour::ParTareas`

Funktionspaar (`primera` und `segunda`), das auf dem Heap abgelegt wird, um Lambdas mit Capture an die C-Schnittstelle für Aufgaben zu übergeben, mit statischen Funktionen zu deren Ausführung und Freigabe.

| Funktion | Beschreibung |
|---|---|
| `static void correrPrimera(void * d)` | Führt die Funktion `primera` des `ParTareas` aus, auf das `d` zeigt. |
| `static void correrSegunda(void * d)` | Führt die Funktion `segunda` des `ParTareas` aus, auf das `d` zeigt. |
| `static void liberar(void * d)` | Zerstört das `ParTareas`, auf das `d` zeigt. |

### [`Behaviour/ManifiestoScriptsPrecompilados.h`](../../FunshiEngineGL/src/Behaviour/ManifiestoScriptsPrecompilados.h)

#### `struct EntradaScriptPrecompilado`

Eintrag eines Manifests vorkompilierter Skripte: relativer Pfad des Quelltexts, Klasse, Sprache und relativer Pfad des kompilierten Artefakts.

#### `struct ManifiestoScriptsPrecompilados`

Manifest, das die Skriptquellen eines exportierten Projekts ihren kompilierten Artefakten in `scripts_bin` zuordnet, zusammen mit der Formatversion, der Runtime- und Skript-API-Version und der Plattform. Bietet statische Funktionen, um es als JSON zu schreiben und zu lesen und um das Artefakt eines Skripts mit einem durch einen mutex geschützten Cache zu finden.

| Funktion | Beschreibung |
|---|---|
| `static std::string normalizarRutaRelativa(const std::string & ruta)` | Wandelt `\` in `/` um, entfernt die Präfixe `./` und führende Schrägstriche und fasst wiederholte Schrägstriche zusammen; gibt den resultierenden Pfad zurück. |
| `static std::string extraerClaveRelativa(const std::string & dirBase,const std::string & fuente)` | Berechnet den relativen Schlüssel eines Quelltexts: seinen kanonischen Pfad relativ zu `dirBase`, wenn er darin liegt; andernfalls den Teil ab dem letzten Ordner `scripts/` mit dem Präfix `Scripts/`; und als letzte Möglichkeit den normalisierten Pfad. Gibt eine leere Zeichenkette zurück, wenn `fuente` leer ist. |
| `static std::string rutaPorDefecto(const std::string & dirBase)` | Gibt den Pfad `scripts_bin/manifiesto.json` innerhalb von `dirBase` zurück oder eine leere Zeichenkette, wenn `dirBase` leer ist. |
| `static std::string directorioBaseRuntime()` | Gibt das Basisverzeichnis der vorkompilierten Skripte zurück: den Wert der Umgebungsvariable `FUNSHI_PRECOMPILED_DIR`, wenn sie definiert und nicht leer ist, oder das Verzeichnis der ausführbaren Datei. |
| `static bool escribir(const std::string & rutaArchivo,const ManifiestoScriptsPrecompilados & manifiesto)` | Schreibt das Manifest als eingerücktes JSON nach `rutaArchivo`, erstellt die nötigen Verzeichnisse, normalisiert die Pfade der Einträge und leitet `apiVersion` aus `runtimeVersion` ab, wenn es leer ist; macht den Cache dieser Datei ungültig. Gibt `false` zurück, wenn der Pfad leer ist oder das Schreiben fehlschlägt. |
| `static bool leer(const std::string & rutaArchivo,ManifiestoScriptsPrecompilados & salida)` | Liest das JSON-Manifest aus `rutaArchivo` in `salida`, normalisiert Pfade, leitet `apiVersion` ab, falls es fehlt, und verwirft Einträge ohne Artefakt oder ohne Sprache. Gibt `false` zurück, wenn die Datei nicht geöffnet oder interpretiert werden kann, kein Objekt ist oder ihre `version` kleiner als 1 ist. |
| `static bool buscarArtefacto(const std::string & dirBase,const std::string & fuente,const std::string & clase,const std::string & lenguaje,int runtimeEsperado,std::string & rutaArtefactoOut,std::string & errorOut)` | Sucht im Manifest von `dirBase` (unter mutex zwischengespeichert und bei Änderung neu geladen) das Artefakt des Quelltexts nach Sprache, Pfad und Klasse, dann nach Sprache und Pfad und zuletzt nach Dateiname, falls dieser eindeutig ist. Gibt `true` und seinen Pfad in `rutaArtefactoOut` zurück, wenn es auf der Festplatte existiert; gibt `false` mit einer Meldung in `errorOut` zurück, wenn die Runtime-Version nicht mit `runtimeEsperado` übereinstimmt. |

### [`Behaviour/ManifiestoScriptsPrecompilados.cpp`](../../FunshiEngineGL/src/Behaviour/ManifiestoScriptsPrecompilados.cpp)

#### `struct (anonym)::CacheManifiesto`

Speicher-Cache eines von der Festplatte gelesenen Manifests vorkompilierter Skripte, invalidiert anhand von Änderungsdatum und Größe der Datei, mit Indizes nach Sprache und Pfad plus Klasse, nach Sprache und Pfad sowie nach Sprache und Dateiname (mit Zählung der Treffer).

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `std::string aMinusculas(std::string s)` | Gibt eine Kopie der Zeichenkette zurück, in der ihre ASCII-Zeichen in Kleinbuchstaben umgewandelt sind. |
| `bool mismaRutaRelativa(const std::string & a,const std::string & b)` | Vergleicht zwei relative Pfade: unter Windows ohne Berücksichtigung der Groß-/Kleinschreibung; auf anderen Systemen ist exakte Gleichheit erforderlich, es sei denn, beide beginnen mit `scripts/` in beliebiger Groß-/Kleinschreibung und der Rest stimmt überein. |
| `std::string nombreArchivo(const std::string & ruta)` | Gibt die letzte Komponente eines Pfads zurück, getrennt durch `/` oder `\`. |
| `std::string claveRutaNorm(const std::string & rutaRel)` | Normalisiert einen relativen Pfad zur Verwendung als Suchschlüssel: unter Windows wird er in Kleinbuchstaben umgewandelt; auf anderen Systemen wird nur ein Präfix `scripts/` in Kleinbuchstaben umgeschrieben. |
| `std::mutex & mutexCacheManifiesto()` | Gibt den statischen mutex zurück, der die Zuordnung der Manifest-Caches schützt. |
| `std::unordered_map<std::string,CacheManifiesto> & mapaCacheManifiesto()` | Gibt die statische Zuordnung der Manifest-Caches zurück, indiziert nach dem Pfad der Manifestdatei. |

### [`Behaviour/RedScript.h`](../../FunshiEngineGL/src/Behaviour/RedScript.h)

#### `enum MotorScript::CanalRed`

Sendekanal einer Netzwerknachricht: `NoConfiable` (kann verloren gehen), `Confiable` (kommt immer an, in beliebiger Reihenfolge) oder `EnOrden` (kommt immer an, und zwar in der Sendereihenfolge).

#### `enum MotorScript::MotivoRed`

Grund, aus dem eine Verbindung abgebrochen oder fehlgeschlagen ist, zum Beispiel `CerradaPorOtro`, `SinRespuesta`, `ServidorLleno`, `VersionDistinta`, `JuegoDistinto`, `ClaveIncorrecta`, `EnvioPerdido`, `CerradaLocal`, `RechazadoPorServidor`, `Expulsado`, `NombreNoResuelto` oder `SinEntrada`; `Ninguno` bedeutet, dass kein Grund vorliegt.

#### `class MotorScript::EscritorMensaje`

Builder für binäre Netzwerknachrichten für Skripte: fügt 32-Bit-Ganzzahlen und -Gleitkommazahlen im Little-Endian-Format, Wahrheitswerte als ein Byte, Texte mit vorangestellter 16-Bit-Länge und Rohbytes hinzu, mit einer verkettbaren Schnittstelle.

| Funktion | Beschreibung |
|---|---|
| `EscritorMensaje & entero(std::int32_t v)` | Hängt eine 32-Bit-Ganzzahl in Little-Endian an und gibt den Writer selbst zurück. |
| `EscritorMensaje & real(float v)` | Fügt einen 32-Bit-`float` in Little-Endian hinzu und gibt den Writer selbst zurück. |
| `EscritorMensaje & logico(bool v)` | Fügt je nach booleschem Wert ein Byte 1 oder 0 hinzu und gibt den Writer selbst zurück. |
| `EscritorMensaje & texto(const std::string & v)` | Fügt die Länge des Textes als 16-Bit-Ganzzahl in Little-Endian hinzu, gefolgt von seinen Bytes, wobei auf 65535 Bytes gekürzt wird, und gibt den Writer selbst zurück. |
| `EscritorMensaje & bytes(const void * datos,int tam)` | Fügt `tam` Rohbytes ab `datos` hinzu (nichts, wenn der Zeiger null ist oder `tam` nicht positiv ist) und gibt den Schreiber selbst zurück. |
| `const void * datos() const` | Gibt einen Zeiger auf den zusammengesetzten Inhalt der Nachricht zurück. |
| `int tam() const` | Gibt die Größe der zusammengestellten Nachricht in Bytes zurück. |
| `void vaciar()` | Löscht den Inhalt der Nachricht, um den Writer wiederzuverwenden. |
| `EscritorMensaje & poner(const void * v,int n)` | Kopiert einen 4-Byte-Wert, kehrt seine Reihenfolge um, wenn die Maschine nicht Little-Endian ist, und fügt die ersten `n` Bytes der Nachricht hinzu; gibt den Writer selbst zurück. |
| `static bool esLittleEndian()` | Gibt `true` zurück, wenn die Maschine Ganzzahlen in Little-Endian speichert. |

#### `class MotorScript::LectorMensaje`

Sequenzieller Leser einer mit `EscritorMensaje` erstellten Netzwerknachricht, der die Werte in derselben Reihenfolge liest; fehlen Daten, gibt er 0, `false` oder eine leere Zeichenkette zurück, und `ok()` wechselt auf `false`. Kopiert den Puffer nicht.

| Funktion | Beschreibung |
|---|---|
| `LectorMensaje(const void * datos,int tam)` | Konstruiert einen Leser auf dem gegebenen Puffer, ohne ihn zu kopieren; bei einem Nullzeiger bleibt die Größe auf 0. |
| `std::int32_t entero()` | Liest eine 32-Bit-Ganzzahl in Little-Endian oder gibt 0 zurück und markiert den Fehler, wenn keine 4 Bytes mehr übrig sind. |
| `float real()` | Liest einen 32-Bit-`float` in Little-Endian oder gibt 0 zurück und markiert den Fehler, wenn keine 4 Bytes mehr übrig sind. |
| `bool logico()` | Liest ein Byte und gibt `true` zurück, wenn es ungleich 0 ist, oder `false` und markiert den Fehler, wenn keine Daten mehr vorhanden sind. |
| `std::string texto()` | Liest einen Text, dem seine 16-Bit-Länge vorangestellt ist, oder gibt eine leere Zeichenkette zurück und markiert den Fehler, wenn die Nachricht die Länge oder die Bytes nicht vollständig enthält. |
| `const void * datos() const` | Gibt den Zeiger auf den vollständigen Puffer der Nachricht zurück. |
| `int tam() const` | Gibt die Gesamtgröße der Nachricht in Bytes zurück. |
| `int quedan() const` | Gibt die Anzahl der noch zu lesenden Bytes zurück. |
| `bool ok() const` | Gibt `false` zurück, wenn bei einem Lesevorgang Daten fehlten. |
| `bool falta()` | Markiert das Lesen als fehlgeschlagen, setzt die Position an das Ende des Puffers und gibt `false` zurück. |
| `void sacar(void * v)` | Kopiert 4 Bytes ab der aktuellen Position in `v`, wobei die Reihenfolge umgekehrt wird, wenn die Maschine nicht Little-Endian ist, und rückt vor; sind keine 4 Bytes mehr übrig, wird der Fehler markiert, ohne zu schreiben. |

#### `class MotorScript::Red`

C++-Wrapper für Skripte über die Netzwerkdienste von `ScriptServices` (erfordert Version 21; der gemeinsame Szenenwechsel verlangt 22). Ermöglicht das Starten eines Servers oder das Verbinden als Client, das Abfragen des Zustands und der Spieler, das Senden und Empfangen von Nachrichten nach Typ und Kanal sowie das Abonnieren von Benachrichtigungen zu Verbindung, Trennung, Beitritt und bereiter Szene; wird über `IScriptBehaviour::red()` bezogen und vom Hauptthread aus verwendet.

| Funktion | Beschreibung |
|---|---|
| `explicit Red(const ScriptServices * s)` | Konstruiert den Wrapper über der Diensttabelle; ist sie null oder hat sie eine Version kleiner als 21, speichert er `nullptr`, und alle Operationen bleiben wirkungslos. |
| `bool disponible() const` | Gibt `true` zurück, wenn die Engine die Netzwerkdienste anbietet. |
| `bool iniciarServidor(int puerto,int maxJugadores=8,const std::string & clave="",unsigned idJuego=0,bool dedicado=false,const std::string & ipEscucha="") const` | Eröffnet eine Partie als Server auf dem angegebenen Port, mit einer maximalen Spielerzahl, einem optionalen Passwort (leer lässt jeden zu), einer `idJuego`, die andere Spiele abweist, wenn sie nicht 0 ist, der optionalen Lausch-IP und, mit `dedicado`, ohne lokalen Spieler 0. Gibt `false` zurück, wenn nicht gestartet werden konnte. |
| `bool conectar(const std::string & direccion,int puerto,const std::string & clave="",const std::string & datosEntrada="",unsigned idJuego=0) const` | Startet die Verbindung als Client zur angegebenen Adresse (IP oder Name) und zum angegebenen Port mit dem Schlüssel, dem Text `datosEntrada`, den der Server in `alPedirEntrada` erhält, und der `idJuego`. Gibt `false` zurück, wenn sie nicht gestartet werden konnte. |
| `void desconectar() const` | Beendet die aktuelle Partie oder Verbindung. |
| `bool expulsar(int jugador) const` | Wirft vom Server aus den Spieler mit dieser ID hinaus. Gibt `false` zurück, wenn dies nicht möglich war. |
| `bool esServidor() const` | Gibt `true` zurück, wenn diese Engine eine Partie als Server ausführt. |
| `bool conectando() const` | Gibt `true` zurück, wenn eine laufende Verbindung als Client besteht, die den Beitritt noch nicht abgeschlossen hat. |
| `bool estaConectado() const` | Gibt `true` zurück, wenn es innerhalb einer Partie als Client verbunden ist. |
| `bool enPartida() const` | Gibt `true` zurück, wenn es Server oder verbundener Client ist. |
| `int miId() const` | Gibt die eigene Spieler-id zurück: 0 für den Server, 1 oder mehr für die Clients oder -1 ohne Partie. |
| `std::vector<int> jugadores() const` | Gibt die ids der Spieler der Partie zurück, indem zuerst die Gesamtzahl abgefragt und dann der Vektor gefüllt wird. |
| `float ping(int jugador=0) const` | Gibt die Round-Trip-Zeit in Millisekunden zum angegebenen Spieler (auf dem Client zum Server) zurück oder -1, wenn sie nicht bekannt ist oder keine Dienste vorhanden sind. |
| `float perdida(int jugador=0) const` | Gibt den Anteil der verlorenen Pakete (0 bis 1) mit dem angegebenen Spieler zurück oder 0, wenn keine Dienste vorhanden sind. |
| `MotivoRed ultimoMotivo() const` | Gibt den Grund der letzten Unterbrechung oder des letzten Verbindungsfehlers zurück oder `MotivoRed::Ninguno`. |
| `bool enviar(int jugador,const std::string & tipo,const EscritorMensaje & m,CanalRed canal=CanalRed::EnOrden) const` | Sendet dem angegebenen Spieler die mit dem angegebenen Typ und Kanal zusammengesetzte Nachricht. Gibt `false` zurück, wenn sie nicht gesendet werden konnte. |
| `bool enviar(int jugador,const std::string & tipo,const void * datos,int tam,CanalRed canal=CanalRed::EnOrden) const` | Sendet dem angegebenen Spieler `tam` Bytes aus `datos` mit dem angegebenen Typ und Kanal; der Spieler -1 sendet vom Server an alle oder von einem Client an den Server. Gibt `false` zurück, wenn nicht gesendet werden konnte. |
| `bool enviarATodos(const std::string & tipo,const EscritorMensaje & m,CanalRed canal=CanalRed::EnOrden) const` | Sendet die Nachricht an alle Spieler, wenn es Server ist, oder an den Server, wenn es Client ist. Gibt `false` zurück, wenn nicht gesendet werden konnte. |
| `bool recibir(int & jugador,std::string & tipo,std::vector<std::uint8_t> & datos) const` | Entnimmt die nächste Nachricht, die kein Listener übernommen hat, und schreibt Spieler, Typ und Bytes in die Ausgabeparameter, wobei zuerst ihre Größe abgefragt wird. Gibt `false` zurück, wenn keine Nachrichten vorhanden sind. |
| `int alRecibir(const std::string & tipo,std::function<void (int jugador,LectorMensaje & mensaje)> f) const` | Registriert eine Funktion, die für jede Nachricht des angegebenen Typs den sendenden Spieler und einen `LectorMensaje` erhält. Gibt eine ID für `quitarOyente` zurück oder 0, wenn dies nicht möglich war. |
| `int alConectarJugador(std::function<void (int jugador)> f) const` | Registriert auf dem Server eine Funktion, die mit der ID jedes beitretenden Spielers aufgerufen wird. Gibt die ID des Listeners zurück oder 0, wenn dies nicht möglich war. |
| `int alDesconectarJugador(std::function<void (int jugador,MotivoRed motivo)> f) const` | Registriert auf dem Server eine Funktion, die mit der ID und dem Grund aufgerufen wird, wenn ein Spieler geht. Gibt die ID des Listeners zurück oder 0, wenn dies nicht möglich war. |
| `int alConectarse(std::function<void ()> f) const` | Registriert beim Client eine Funktion, die beim Abschluss des Beitritts zum Spiel aufgerufen wird. Gibt die ID des Listeners zurück oder 0, wenn dies nicht möglich war. |
| `int alFallarConexion(std::function<void (MotivoRed motivo)> f) const` | Registriert beim Client eine Funktion, die mit dem Grund aufgerufen wird, wenn der Beitritt zum Spiel nicht möglich war. Gibt die ID des Listeners zurück oder 0, wenn dies nicht möglich war. |
| `int alPerderConexion(std::function<void (MotivoRed motivo)> f) const` | Registriert beim Client eine Funktion, die mit dem Grund aufgerufen wird, wenn eine bereits bestehende Verbindung abbricht. Gibt die ID des Listeners zurück oder 0, wenn dies nicht möglich war. |
| `int alPedirEntrada(std::function<bool (int jugador,const std::string & texto)> f) const` | Registriert auf dem Server eine Funktion, die den Spieler und den Beitrittstext dessen erhält, der beitreten möchte; gibt sie `false` zurück, wird der Beitritt abgelehnt. Gibt die ID des Listeners zurück oder 0, wenn dies nicht möglich war. |
| `bool quitarOyente(int id) const` | Entfernt den Netzwerk-Listener mit dieser id. Gibt `false` zurück, wenn er nicht existierte. |
| `bool cambiarEscenaParaTodos(const std::string & escena) const` | Wechselt vom Server aus zusammen mit allen Spielern in die angegebene Szene; später beitretende gelangen direkt dorthin, und die Nachrichten warten während des Ladens auf die Skripte der neuen Szene (erfordert v22). Gibt `false` zurück, wenn dies nicht akzeptiert wurde. |
| `int alEscenaListaEnTodos(std::function<void (const std::string & escena)> f) const` | Registriert auf dem Server eine Funktion, die mit dem Namen der Szene aufgerufen wird, wenn alle Spieler sie fertig geladen haben (erfordert v22). Gibt die ID des Listeners zurück oder 0, wenn dies nicht möglich war. |
| `int suscribir(int aviso,const std::string & tipo,std::function<void (AvisoRedScript &)> f) const` | Erstellt einen `Oyente` auf dem Heap und registriert ihn mit `redSuscribir` für den gegebenen Hinweis und Nachrichtentyp; die Engine übernimmt seine Freigabe. Gibt die ID zurück oder 0, wenn die Funktion leer ist oder keine Dienste vorhanden sind. |

#### `struct MotorScript::Red::Oyente`

Adapter, der die `std::function` eines Netzwerk-Listeners auf dem Heap ablegt und `llamar` und `liberar` für die C-Schnittstelle der Dienste bereitstellt.

| Funktion | Beschreibung |
|---|---|
| `static void llamar(void * d,AvisoRedScript * a)` | Ruft die Funktion des Listeners, auf den `d` zeigt, mit der empfangenen Netzwerkbenachrichtigung auf. |
| `static void liberar(void * d)` | Zerstört den `Oyente`, auf den `d` zeigt. |

### [`Behaviour/ScriptAudioHandles.h`](../../FunshiEngineGL/src/Behaviour/ScriptAudioHandles.h)

#### `class ScriptAudioHandles`

Liste der von Skripten gestarteten Sound-Handles, die es ermöglicht, sie einzeln zu entfernen und alle auf einmal mit einer vom Aufrufer bereitgestellten Stoppfunktion anzuhalten.

| Funktion | Beschreibung |
|---|---|
| `void registrar(int handle)` | Fügt das Handle der Liste hinzu, wenn es größer oder gleich 0 ist. |
| `void retirar(int handle)` | Entfernt alle Vorkommen des Handles aus der Liste. |
| `template<typename Detener> void detenerTodos(Detener && detener)` | Ruft `detener` für jedes registrierte Handle auf und leert die Liste. |

### [`Behaviour/ScriptGameObject.h`](../../FunshiEngineGL/src/Behaviour/ScriptGameObject.h)

#### `struct MotorScript::ApiScriptGameObject`

Tabelle von Funktionszeigern, die die Engine jedem Skript übergibt, um auf einem `GameObject` zu arbeiten (Name, lokale und globale Transformation, Physik des `RigidBody`, Tags, Partikel, Animatoren, Sprites, Kameras, Materialien, Terrain, Knochen und Mesh-Vertices), ohne dass die Skriptbibliothek gegen die Engine gelinkt wird. Ihre Felder werden nur am Ende hinzugefügt, und das letzte Feld `version` ermöglicht es Skripten zu prüfen, welche Funktionen vorhanden sind.

#### `struct MotorScript::AvisoRedScript`

Daten, die ein Netzwerk-Listener erhält: Benachrichtigungscode (1 bis 8), beteiligter Spieler, Abbruchgrund und je nach Benachrichtigung Typ, Bytes, Größe und Kanal der Nachricht, der Beitrittstext oder die Szene sowie das Kennzeichen `aceptar`, das der Listener von `PedirEntrada` auf `false` setzt, um abzulehnen. Die Zeiger sind nur während des Aufrufs gültig.

#### `struct MotorScript::AvisoEscenaScript`

Daten, die ein Szenen-Listener über die C-Schnittstelle erhält: Benachrichtigung (1 `CargarEscena`, 2 `DescargarEscena`), die Szene, die geöffnet oder verlassen wurde, und die andere beteiligte Szene. Die Texte sind nur während des Aufrufs gültig.

#### `struct MotorScript::FiltroEventoScriptC`

Abonnementfilter für den globalen Ereignisbus in der C-Schnittstelle: Name des Ereignisses (erforderlich), optionales Objekt, optionale Tags der Kollisionsbeteiligten und optionaler Schlüssel, der Duplikate pro Skriptinstanz verhindert.

#### `struct MotorScript::EventoScriptC`

An einen Listener des globalen Busses in der C-Schnittstelle übergebenes Ereignis: Name, Ursprung (1 Engine, 2 benutzerdefiniert), Textnutzlast, Auslöser und bei Kollisionen Kontakttyp, Objekte, Collider, IDs, Namen, Tags, Punkt, Normale, Impuls und ob es sich um einen Sensor handelt. Die Texte sind nur während des Aufrufs gültig.

#### `struct MotorScript::ScriptServices`

Tabelle von Funktionszeigern mit den Szenendiensten für Skripte: Audio und Musik, Suchen und Erzeugen von Objekten, Tastatur-, Maus- und Aktionseingabe, Physik und Raycast, Prefabs, Web- und native Oberflächen, Netzwerk, Szenen, Spielstanddaten, Hintergrundaufgaben, Ereignisse, Bildschirmeffekte, Navigation, Fenster und Ladebildschirm. Wächst nur durch Anhängen von Feldern am Ende, und ihr Feld `version` ermöglicht es Skripten, die Verfügbarkeit jeder Gruppe zu prüfen.

#### `struct MotorScript::ServiciosEscenasScript`

Satz von Callbacks mit einem opaken `contexto`, den `GameScene` beim Wechsel in den Play-Modus bereitstellt, damit die Skriptdienste Szenenwechsel anfordern, die aktuelle Szene und die Szenenliste abfragen sowie Objekte zwischen Szenen mitnehmen oder beibehalten können. Die zurückgegebenen Texte sind bis zum nächsten Szenenwechsel gültig.

#### `struct MotorScript::EstadoPantallaCarga`

Gemeinsamer Zustand des Ladebildschirms zwischen Skripten, `GameScene` und der Hauptschleife: ob er aktiviert und sichtbar ist, der Bildpfad, der Text (standardmäßig `Cargando...`) und die RGBA-Hintergrundfarbe.

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `const ApiScriptGameObject * tablaApi()` | Gibt die statische Tabelle `ApiScriptGameObject` (Version 19) zurück, die die Engine in die Skripte injiziert, wobei jede Funktion von `GuardiaHiloScript` umhüllt ist, damit sie nur aus dem Hauptthread wirkt, mit Ausnahme von `imprimirConsola`, das von jedem Thread aus aufgerufen werden kann. |
| `const ScriptServices * tablaServicios()` | Gibt die statische Tabelle `ScriptServices` (Version 32) zurück, die die Engine in die Skripte injiziert; fast alle ihre Funktionen sind von `GuardiaHiloScript` umhüllt und wirken nur aus dem Hauptthread, während die Aufgabenfunktionen von jedem Thread aus aufgerufen werden können. |
| `void inyectarServiciosScript(AudioEngine * audio,SceneRegistry * escena,InputScripts * input,PhysicsEngine * fisica=nullptr,EditorController * editor=nullptr,EstadoInterfaces * interfaces=nullptr,SistemaParticulas * particulas=nullptr,bool (* fijarCamara)(void * contexto,GameObject * camara)=nullptr,void * contextoCamara=nullptr)` | Verbindet die Skriptdienste mit den Subsystemen der Szene (Audio, Register, Eingabe, Physik, Editor, Oberflächen, Partikel und Kamera-Callback). Beim Trennen mit null Audio, Szene und Eingabe werden die Skriptsounds angehalten und die Bildschirmeffekte entfernt; ohne Szene werden die Objektanforderungen und das Navigationsraster verworfen. |
| `void inyectarEscenasScript(const ServiciosEscenasScript * servicios)` | Kopiert die Szenen-Callbacks, die die Skriptdienste verwenden werden; mit `nullptr` werden sie getrennt. |
| `void procesarPeticionesObjetos()` | Wendet am Ende des Frames die von den Skripten gesammelten Anforderungen an: fügt die neuen Objekte ein (und registriert ihren `RigidBody` in der Physik), fügt die ausstehenden Komponenten hinzu, wobei gilt, dass es nur einen Collider geben darf und der Körper einen Collider erfordert, und zerstört die markierten Objekte. Ohne Editor oder Szene werden alle Anforderungen verworfen. Neue Objekte werden im Stapelmodus eingefügt: Die flache Ansicht der Szene wird nur einmal neu aufgebaut, bevor Komponenten und Löschungen angewendet werden. Eltern, Zielobjekte und zu zerstörende Objekte werden über ihr `ObjetoHandle` aufgelöst: Eine Anforderung, deren Objekt vorher gelöscht wurde, wird nicht angewendet, auch wenn ein anderes Objekt seine Adresse belegt. |
| `void esperarGuardadosUsuarioPendientes()` | Blockiert den aufrufenden Thread, bis der Zähler laufender asynchroner Speichervorgänge 0 erreicht; wird beim Anhalten von Play und vor dem Herunterfahren des gemeinsamen Pools verwendet. |
| `bool cierreJuegoSolicitado()` | Gibt zurück, ob ein Skript das Beenden des Spiels angefordert hat, ohne die Anforderung zu verbrauchen. |
| `bool consumirSolicitudCierreJuego()` | Gibt zurück, ob eine Anforderung zum Beenden des Spiels vorlag, und löscht sie in derselben atomaren Operation. |
| `void fijarDeltaTimeSinEscala(float dt)` | Speichert atomar die unskalierte Dauer des letzten Frames, damit die Skripte sie lesen können. |
| `float obtenerEscalaTiempo()` | Gibt die globale Zeitskala zurück, atomar gelesen. |
| `void fijarEscalaTiempoMotor(float escala)` | Speichert die globale Zeitskalierung, begrenzt auf 0 bis 10; ein nicht endlicher Wert setzt sie auf 1. |
| `const EstadoPantallaCarga & estadoPantallaCarga()` | Gibt eine Referenz auf den gemeinsamen Zustand des Ladebildschirms zurück. |
| `void fijarPantallaCargaVisibleMotor(bool visible)` | Markiert den Ladebildschirm als sichtbar oder ausgeblendet; wird von der Engine beim Laden einer Szene verwendet. |
| `void reiniciarEstadoRuntimeV32()` | Setzt den gemeinsamen Ausführungszustand der Skripte zurück: Löscht die Schließanforderung, setzt die Zeitskala auf 1 und das unskalierte Delta auf 0 zurück, stellt den Standard-Ladebildschirm wieder her und löscht die Markierung für ein geändertes Fenster. |
| `void capturarEstadoVentanaEditor()` | Speichert beim Wechsel in den Play-Modus eine Kopie von Größe, Vollbild und vertikaler Synchronisation des Fensters (und der Speicherwerte ohne Fenster) und löscht die Markierung „Fenster geändert“. |
| `void restaurarEstadoVentanaEditorSiModificada()` | Hat ein Skript das Fenster während Play geändert, werden der beim Eintritt erfasste Fensterzustand und die Werte im Speicher wiederhergestellt; gab es keine Änderungen, geschieht nichts. |

### [`Behaviour/ScriptGameObject.cpp`](../../FunshiEngineGL/src/Behaviour/ScriptGameObject.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `float posicionEje(const void * objeto,int eje)` | Gibt die Komponente `eje` (0 X, 1 Y, 2 Z) der lokalen Position des `Transform` des Objekts zurück oder 0, wenn das Objekt null ist oder keinen `Transform` hat. |
| `Transform * transformDe(void * objeto)` | Gibt die Komponente `Transform` des referenzierten `GameObject` zurück oder `nullptr`, wenn der Zeiger null ist oder es keine hat. |
| `void sincronizarFisicaSubarbol(Entity * raiz)` | Durchläuft die Entität und ihre Kinder rekursiv und kopiert für jeden `RigidBody` die Transformation des Objekts mit `syncGameObjectToPhysics` in den physischen Körper. |
| `void fijarPosicion(void * objeto,float x,float y,float z)` | Legt die lokale Position des Objekts fest, wenn sie um mehr als 1e-6 von der aktuellen abweicht, und synchronisiert die Körper des Objekts und seiner Nachkommen mit der Physik. |
| `void fijarEscala(void * objeto,float x,float y,float z)` | Legt die lokale Skalierung des Objekts fest, wenn sie um mehr als 1e-6 von der aktuellen abweicht, und synchronisiert die Körper des Objekts und seiner Nachkommen mit der Physik. |
| `void fijarRotacionEjes(void * objeto,float angulo,float x,float y,float z)` | Legt die lokale Rotation des Objekts als Winkel in Bogenmaß (in Grad umgewandelt) um die Achse (x, y, z) fest, wenn sie sich ändert, und synchronisiert den Teilbaum des Objekts mit der Physik. |
| `void fijarRotacionCuaternionObjeto(void * objeto,float x,float y,float z,float w)` | Normalisiert die Quaternion (x, y, z, w), wandelt sie in Winkel und Achse um und wendet sie mit `fijarRotacionEjes` an; ignoriert nicht endliche Komponenten und verwendet die Einheitsrotation, wenn Norm oder Winkel nahezu null sind. |
| `void fijarRotacionEulerObjeto(void * objeto,float pitchRad,float yawRad,float rollRad)` | Wandelt die Euler-Winkel in Bogenmaß (Pitch, Yaw, Roll) in intrinsischer Y-X-Z-Reihenfolge in eine Quaternion um und wendet sie auf das Objekt an; ignoriert nicht endliche Werte. |
| `bool fijarVelocidadHorizontal(void * objeto,float x,float z)` | Legt die Weltgeschwindigkeit des `RigidBody` des Objekts auf der X- und Z-Achse fest. Gibt `false` zurück, wenn das Objekt keinen Körper hat oder der Körper die Operation ablehnt. |
| `bool saltar(void * objeto,float velocidad)` | Führt mit der gegebenen vertikalen Geschwindigkeit einen Sprung des `RigidBody` des Objekts aus, nur wenn der Körper aufsteht. Gibt `false` zurück, wenn es keinen Körper hat oder nicht springen kann. |
| `RigidBody * cuerpoDe(const void * objeto)` | Gibt den `RigidBody` des referenzierten Objekts zurück oder `nullptr`, wenn der Zeiger null ist oder kein Physikkörper vorhanden ist. |
| `float masaObjeto(const void * objeto)` | Gibt die Masse des `RigidBody` des Objekts zurück oder 0, wenn es keinen Körper hat. |
| `bool fijarMasaObjeto(void * objeto,float masa)` | Legt die Masse des `RigidBody` des Objekts fest. Gibt `false` zurück, wenn es keinen Körper hat oder der Wert abgelehnt wird. |
| `bool usaGravedadObjeto(const void * objeto)` | Gibt `true` zurück, wenn der `RigidBody` des Objekts Schwerkraft verwendet; `false`, wenn es keinen Körper hat. |
| `bool fijarUsoGravedadObjeto(void * objeto,bool usar)` | Aktiviert oder deaktiviert die Schwerkraft des `RigidBody` des Objekts. Gibt `false` zurück, wenn es keinen Körper hat. |
| `float escalaGravedadObjeto(const void * objeto)` | Gibt den Schwerkraft-Skalierungsfaktor des `RigidBody` des Objekts zurück oder 0, wenn es keinen Körper hat. |
| `bool fijarEscalaGravedadObjeto(void * objeto,float escala)` | Legt den Schwerkraft-Skalierungsfaktor des `RigidBody` des Objekts fest. Gibt `false` zurück, wenn es keinen Körper hat oder der Wert abgelehnt wird. |
| `float friccionObjeto(const void * objeto)` | Gibt die Reibung des `RigidBody` des Objekts zurück oder 0, wenn es keinen Körper hat. |
| `bool fijarFriccionObjeto(void * objeto,float friccion)` | Legt die Reibung des `RigidBody` des Objekts fest. Gibt `false` zurück, wenn es keinen Körper hat oder der Wert abgelehnt wird. |
| `bool freezeEje(const void * objeto,int eje,bool rotacion)` | Gibt zurück, ob auf der angegebenen Achse des `RigidBody` die Rotation (bei wahrem `rotacion`) oder die Position eingefroren ist; `false`, wenn kein Körper vorhanden ist. |
| `bool fijarFreeze(void * objeto,bool x,bool y,bool z,bool rotacion)` | Friert pro Achse die Rotation (bei wahrem `rotacion`) oder die Position des `RigidBody` des Objekts ein oder gibt sie frei. Gibt `false` zurück, wenn es keinen Körper hat. |
| `const char * etiquetaObjeto(const void * objeto)` | Gibt das Tag des Objekts als C-Zeichenkette zurück, gültig solange das Objekt existiert, oder eine leere Zeichenkette, wenn der Zeiger null ist. |
| `bool tieneEtiqueta(const void * objeto,const char * etiqueta)` | Gibt `true` zurück, wenn das Objekt existiert und sein Tag gleich dem angegebenen ist; `false`, wenn das Tag null oder leer ist. |
| `void * objetoDeCollider(const void * collider)` | Gibt das `GameObject` zurück, dem der referenzierte `Collider` gehört, oder `nullptr`, wenn der Collider null ist. |
| `float rotacionEje(void * objeto,int indice)` | Gibt die Komponente `indice` der Winkel-Achsen-Rotation des `Transform` zurück: Index 0 ist der in Radiant umgerechnete Winkel, 1 bis 3 sind die Komponenten der Achse; 0, wenn kein `Transform` vorhanden ist. |
| `float escalaEje(void * objeto,int indice)` | Gibt die Komponente `indice` der lokalen Skalierung des `Transform` zurück oder 1, wenn das Objekt kein `Transform` besitzt. |
| `void imprimirConsola(const char * texto)` | Schreibt den Text mit dem Präfix `[script]` und einem Zeilenumbruch nach `std::cout`, ohne den Puffer zu leeren, und protokolliert ihn als Diagnoseereignis der Stufe Information des Moduls `Script`; Null-Texte werden ignoriert. |
| `EmisorParticulas * emisorDe(const void * objeto)` | Gibt die Komponente `EmisorParticulas` des Objekts zurück oder `nullptr`, wenn es sie nicht besitzt. |
| `bool emisorActivoObjeto(const void * objeto)` | Gibt `true` zurück, wenn der Partikelemitter des Objekts aktiv ist; `false`, wenn es keinen Emitter hat. |
| `bool emisorEstablecerActivoObjeto(void * objeto,bool activo)` | Aktiviert oder deaktiviert den Partikelemitter des Objekts. Gibt `false` zurück, wenn es keinen Emitter hat. |
| `bool emisorFijarTasaObjeto(void * objeto,int cantidadPorSegundo)` | Legt die Anzahl der pro Sekunde emittierten Partikel fest, wobei negative Werte auf 0 begrenzt werden. Gibt `false` zurück, wenn das Objekt keinen Emitter hat. |
| `bool emisorEmitirRafagaObjeto(void * objeto,int cantidad)` | Emittiert sofort `cantidad` Partikel im injizierten Partikelsystem, ausgehend von der globalen Position und Rotation des Objekts. Gibt `true` zurück, wenn mindestens eines emittiert wurde; `false`, wenn Emitter, System oder globale Transformation fehlen oder die Anzahl nicht positiv ist. |
| `Animador2D * animador2DDe(void * objeto)` | Gibt die Komponente `Animador2D` des Objekts zurück oder `nullptr`, wenn es sie nicht hat. |
| `bool animador2DFijarRangoObjeto(void * objeto,int primerFrame,int ultimoFrame,float fps,bool bucle)` | Konfiguriert den `Animador2D` des Objekts mit dem Frame-Bereich (erster Frame auf mindestens 0 begrenzt), den fps und der Schleife und wendet den aktuellen Frame auf das Objekt an. Gibt `false` zurück, wenn kein Animator vorhanden ist oder `fps` nicht endlich und positiv ist. |
| `bool animador2DReproducirObjeto(void * objeto,bool reproduciendo)` | Spielt den `Animador2D` des Objekts ab oder pausiert ihn und wendet den aktuellen Frame an. Gibt `false` zurück, wenn kein Animator vorhanden ist. |
| `bool animador2DReiniciarObjeto(void * objeto)` | Setzt den `Animador2D` des Objekts auf den ersten Frame zurück und wendet ihn an. Gibt `false` zurück, wenn kein Animator vorhanden ist. |
| `bool spriteFijarTinteObjeto(void * objeto,float r,float g,float b,float a)` | Setzt die RGBA-Tönung des `SpriteRenderer` des Objekts. Gibt `false` zurück, wenn es kein Sprite hat oder eine Komponente nicht endlich ist. |
| `bool spriteFijarFlipXObjeto(void * objeto,bool flip)` | Aktiviert oder deaktiviert die horizontale Spiegelung des `SpriteRenderer` des Objekts. Gibt `false` zurück, wenn es kein Sprite hat. |
| `bool spriteFijarTexturaObjeto(void * objeto,const char * ruta)` | Weist dem `SpriteRenderer` die Textur des gegebenen, relativ zum Projekt in einen absoluten Pfad umgewandelten Pfads zu oder entfernt die Textur, wenn der Pfad leer ist. Gibt `false` zurück, wenn kein Sprite vorhanden ist oder der Pfad null ist. |
| `bool estaActivoObjeto(const void * objeto)` | Gibt `true` zurück, wenn das Objekt in der Hierarchie aktiv ist (es selbst und alle seine Vorfahren); `false`, wenn es null ist. |
| `void propagarDuenoActivoRigidBodies(GameObject * nodo)` | Durchläuft rekursiv das Objekt und seine Kinder und teilt jedem `RigidBody` mit, ob sein Besitzer in der Hierarchie aktiv ist. |
| `void fijarActivoObjeto(void * objeto,bool activo)` | Aktiviert oder deaktiviert das Objekt und gibt den neuen Aktivitätszustand an die `RigidBody` seines Teilbaums weiter. |
| `bool materialFijarDifusoObjeto(void * objeto,float r,float g,float b)` | Setzt die diffuse RGB-Farbe des `Material` des Objekts. Gibt `false` zurück, wenn es kein Material hat oder eine Komponente nicht endlich ist. |
| `bool materialFijarEmisionObjeto(void * objeto,float r,float g,float b)` | Setzt die RGB-Emissionsfarbe des `Material` des Objekts. Gibt `false` zurück, wenn es kein Material hat oder eine Komponente nicht endlich ist. |
| `AnimadorTransform * animadorTransformDe(void * objeto)` | Gibt die Komponente `AnimadorTransform` des Objekts zurück oder `nullptr`, wenn es sie nicht hat. |
| `bool animadorClipObjeto(void * objeto,const char * rutaClip)` | Weist dem `AnimadorTransform` den Clip des gegebenen Pfads zu. Gibt `true` zurück, wenn der Clip geladen wurde oder der Pfad leer ist; `false`, wenn kein Animator vorhanden ist, der Pfad null ist oder der Clip nicht geladen werden konnte. |
| `bool animadorReproducirObjeto(void * objeto)` | Startet die Wiedergabe des `AnimadorTransform` des Objekts. Gibt `false` zurück, wenn kein Animator vorhanden ist. |
| `bool animadorPausarObjeto(void * objeto)` | Pausiert den `AnimadorTransform` des Objekts. Gibt `false` zurück, wenn kein Animator vorhanden ist. |
| `bool animadorReiniciarObjeto(void * objeto)` | Setzt den `AnimadorTransform` des Objekts zurück und wendet die aktuelle Pose an. Gibt `false` zurück, wenn kein Animator vorhanden ist. |
| `AnimadorEsqueletico * animadorEsqueleticoDe(void * objeto)` | Gibt die Komponente `AnimadorEsqueletico` des Objekts zurück oder `nullptr`, wenn es sie nicht hat. |
| `bool esqueletoReproducirClipObjeto(void * objeto,const char * nombreClip,float duracionBlend,bool bucle)` | Spielt im `AnimadorEsqueletico` den Clip mit diesem Namen ab, mit einer Überblendung von `duracionBlend` Sekunden und optionaler Schleife. Gibt `false` zurück, wenn kein Animator vorhanden ist oder der Name null ist. |
| `bool esqueletoFijarVelocidadObjeto(void * objeto,float velocidad)` | Legt die Wiedergabegeschwindigkeit des `AnimadorEsqueletico` fest. Gibt `false` zurück, wenn kein Animator vorhanden ist oder die Geschwindigkeit negativ oder nicht endlich ist. |
| `bool esqueletoPausarObjeto(void * objeto)` | Pausiert den `AnimadorEsqueletico` des Objekts. Gibt `false` zurück, wenn kein Animator vorhanden ist. |
| `bool esqueletoReanudarObjeto(void * objeto)` | Setzt den `AnimadorEsqueletico` des Objekts fort. Gibt `false` zurück, wenn kein Animator vorhanden ist. |
| `bool camaraFijarFovObjeto(void * objeto,float fovGrados)` | Setzt das Sichtfeld in Grad des `CameraComponent` des Objekts, begrenzt zwischen 5 und 140. Gibt `false` zurück, wenn keine Kamera vorhanden ist oder der Wert nicht endlich ist. |
| `float camaraObtenerFovObjeto(const void * objeto)` | Gibt das Sichtfeld in Grad der Kamera des Objekts zurück oder 45, wenn es keine Kamera hat. |
| `bool camaraFijarNearPlaneObjeto(void * objeto,float nearPlane)` | Setzt die nahe Ebene der Kamera des Objekts, begrenzt zwischen 0,001 und 50. Gibt `false` zurück, wenn keine Kamera vorhanden ist oder der Wert nicht endlich ist. |
| `float camaraObtenerNearPlaneObjeto(const void * objeto)` | Gibt die nahe Ebene der Kamera des Objekts zurück oder 0,1, wenn es keine Kamera hat. |
| `bool modeloFijarCapaDibujoObjeto(void * objeto,int capa)` | Setzt die Zeichenebene des `Model` des Objekts (0 Welt, 1 Vordergrund, 2 3D-Overlay), wobei der Wert auf 0 bis 2 begrenzt wird. Gibt `false` zurück, wenn es kein Modell hat. |
| `int modeloObtenerCapaDibujoObjeto(const void * objeto)` | Gibt die Zeichenebene des `Model` des Objekts zurück oder 0, wenn es kein Modell hat. |
| `bool camaraFijarNearPrimerPlanoObjeto(void * objeto,float nearPlane)` | Setzt die für die Vordergrundebene der Kamera des Objekts verwendete nahe Ebene. Gibt `false` zurück, wenn keine Kamera vorhanden ist oder der Wert nicht endlich ist. |
| `float camaraObtenerNearPrimerPlanoObjeto(const void * objeto)` | Gibt die nahe Vordergrundebene der Kamera des Objekts zurück oder 0,005, wenn es keine Kamera hat. |
| `bool camaraFijarFovPrimerPlanoObjeto(void * objeto,float fovGrados)` | Setzt das für die Vordergrundebene der Kamera des Objekts verwendete Sichtfeld in Grad. Gibt `false` zurück, wenn keine Kamera vorhanden ist oder der Wert nicht endlich ist. |
| `float camaraObtenerFovPrimerPlanoObjeto(const void * objeto)` | Gibt das Vordergrund-Sichtfeld der Kamera des Objekts zurück oder 60, wenn es keine Kamera hat. |
| `void fijarEtiquetaObjeto(void * objeto,const char * etiqueta)` | Weist dem Objekt das Tag zu; ein Nullzeiger weist ein leeres Tag zu. |
| `bool rigidBodyFijarActivoObjeto(void * objeto,bool activo)` | Aktiviert oder deaktiviert den `RigidBody` des Objekts. Gibt `false` zurück, wenn es keinen Körper hat. |
| `bool rigidBodyEstaActivoObjeto(const void * objeto)` | Gibt `true` zurück, wenn der `RigidBody` des Objekts aktiv ist; `false`, wenn es keinen Körper hat. |
| `bool materialRegionFijarDifusoObjeto(void * objeto,const char * region,float r,float g,float b)` | Setzt die diffuse Farbe des Materials des angegebenen Bereichs der Komponente `Materiales`. Gibt `false` zurück, wenn die Komponente fehlt oder der Bereich null ist oder nicht existiert. |
| `bool materialRegionFijarEmisionObjeto(void * objeto,const char * region,float r,float g,float b)` | Setzt die Emissionsfarbe des Materials des angegebenen Bereichs der Komponente `Materiales`. Gibt `false` zurück, wenn die Komponente fehlt oder der Bereich null ist oder nicht existiert. |
| `bool terrenoYMundoALocal(const void * objeto,float wx,float wz,const Terreno * & terrenoOut,glm::mat4 & modeloOut,glm::vec3 & localOut)` | Holt das `Terreno` des Objekts, seine globale Modellmatrix und den in lokale Koordinaten transformierten Weltpunkt (wx, 0, wz) und schreibt sie in die Ausgabeparameter. Gibt `false` zurück, wenn das Objekt kein Terrain mit Daten hat, die Koordinaten nicht endlich sind oder die Matrix nicht invertierbar ist. |
| `float terrenoObtenerAlturaObjeto(const void * objeto,float x,float z)` | Gibt die Höhe des Terrains des Objekts in Weltkoordinaten am Weltpunkt (x, z) zurück oder 0, wenn sie nicht berechnet werden kann. |
| `bool terrenoObtenerNormalObjeto(const void * objeto,float x,float z,float * outNx,float * outNy,float * outNz)` | Schreibt die normalisierte Weltnormale des Terrains des Objekts am Weltpunkt (x, z) in die Ausgabezeiger, wobei (0, 1, 0) verwendet wird, wenn sie entartet ist. Gibt `false` zurück, wenn sie nicht berechnet werden kann. |
| `bool terrenoEsHuecoObjeto(const void * objeto,float x,float z)` | Gibt `true` zurück, wenn das Terrain des Objekts am Weltpunkt (x, z) ein Loch hat; `false`, wenn es keines hat oder dies nicht berechnet werden kann. |
| `int terrenoObtenerCapaDominanteObjeto(const void * objeto,float x,float z)` | Gibt den Index der dominanten Texturebene des Terrains des Objekts am Weltpunkt (x, z) zurück oder -1, wenn er nicht berechnet werden kann. |
| `bool animSetBoolObjeto(void * objeto,const char * parametro,bool valor)` | Setzt den angegebenen logischen Parameter in jedem am Objekt vorhandenen Animator (`Animador2D`, `AnimadorTransform`, `AnimadorEsqueletico`). Gibt `true` zurück, wenn mindestens einer ihn erhalten hat. |
| `bool animSetIntObjeto(void * objeto,const char * parametro,int valor)` | Setzt den angegebenen ganzzahligen Parameter in jedem am Objekt vorhandenen Animator. Gibt `true` zurück, wenn mindestens einer ihn erhalten hat; `false`, wenn der Name leer ist oder keine Animatoren vorhanden sind. |
| `bool animSetFloatObjeto(void * objeto,const char * parametro,float valor)` | Setzt den angegebenen reellen Parameter in jedem am Objekt vorhandenen Animator. Gibt `true` zurück, wenn mindestens einer ihn erhalten hat; `false`, wenn der Name leer ist, der Wert nicht endlich ist oder keine Animatoren vorhanden sind. |
| `bool animTriggerObjeto(void * objeto,const char * parametro)` | Löst den angegebenen Trigger in jedem am Objekt vorhandenen Animator aus. Gibt `true` zurück, wenn mindestens einer ihn erhalten hat. |
| `const char * animEstadoActualObjeto(const void * objeto)` | Gibt den Namen des aktuellen Zustands des Animationsgraphen des ersten Animators mit Graph (`Animador2D`, `AnimadorTransform` oder `AnimadorEsqueletico`) zurück, gespeichert in einem threadlokalen Puffer; leere Zeichenkette, wenn keiner vorhanden ist. |
| `auto tablaApi_PosicionX(const void * o)` | Eintrag der API-Tabelle, der die X-Koordinate der lokalen Position des Objekts zurückgibt. |
| `auto tablaApi_PosicionY(const void * o)` | Eintrag der API-Tabelle, der die Y-Koordinate der lokalen Position des Objekts zurückgibt. |
| `auto tablaApi_PosicionZ(const void * o)` | Eintrag der API-Tabelle, der die Z-Koordinate der lokalen Position des Objekts zurückgibt. |
| `auto tablaApi_RotacionAngulo(const void * o)` | Eintrag der API-Tabelle, der den Winkel der lokalen Rotation des Objekts in Radiant zurückgibt. |
| `auto tablaApi_RotacionEjeX(const void * o)` | Eintrag der API-Tabelle, der die X-Komponente der lokalen Rotationsachse des Objekts zurückgibt. |
| `auto tablaApi_RotacionEjeY(const void * o)` | Eintrag der API-Tabelle, der die Y-Komponente der lokalen Rotationsachse des Objekts zurückgibt. |
| `auto tablaApi_RotacionEjeZ(const void * o)` | Eintrag der API-Tabelle, der die Z-Komponente der lokalen Rotationsachse des Objekts zurückgibt. |
| `float posicionGlobalEje(const void * objeto,int eje)` | Gibt die Komponente `eje` der globalen Position des Objekts zurück oder 0, wenn es null ist oder keine globale Transformation hat. |
| `float tablaApi_PosicionGlobalX(const void * o)` | Eintrag der API-Tabelle, der die X-Koordinate der globalen Position des Objekts zurückgibt. |
| `float tablaApi_PosicionGlobalY(const void * o)` | Eintrag der API-Tabelle, der die Y-Koordinate der globalen Position des Objekts zurückgibt. |
| `float tablaApi_PosicionGlobalZ(const void * o)` | Eintrag der API-Tabelle, der die Z-Koordinate der globalen Position des Objekts zurückgibt. |
| `void adelanteGlobalObjeto(const void * objeto,float * outX,float * outY,float * outZ)` | Schreibt in die Ausgabezeiger die normalisierte Vorwärtsrichtung (lokal -Z) des Objekts in Weltkoordinaten; gibt es kein Objekt oder keine Transformation, schreibt sie (0, 0, -1). |
| `bool emisorFijarDireccionObjeto(void * objeto,float x,float y,float z)` | Legt die Emissionsrichtung des Partikelemitters des Objekts fest. Gibt `false` zurück, wenn es keinen Emitter hat. |
| `bool socketFijarHuesoObjeto(void * objeto,const char * nombreHueso)` | Weist der Komponente `SocketHueso` des Objekts den Namen des Knochens zu, an dem es haftet (leer, wenn null). Gibt `false` zurück, wenn es die Komponente nicht hat. |
| `bool esqueletoPosicionHuesoObjeto(const void * objeto,const char * nombreHueso,float * outX,float * outY,float * outZ)` | Schreibt in die Ausgabezeiger die Weltposition des angegebenen Knochens des `AnimadorEsqueletico` des Objekts. Gibt `false` zurück, wenn der Name leer ist, kein Animator vorhanden ist oder der Knochen nicht existiert. |
| `bool esqueletoTransformHuesoObjeto(const void * objeto,const char * nombreHueso,float * outPos3,float * outQuat4)` | Schreibt die Weltposition (3 Werte) und die Rotation als normalisierte Quaternion x, y, z, w (4 Werte) des angegebenen Knochens, wobei die Skalierung aus der Matrix entfernt wird. Gibt `false` zurück, wenn der Name leer ist, kein Skelettanimator vorhanden ist oder der Knochen nicht existiert. |
| `bool animadorFijarIgnorarRootMotionObjeto(void * objeto,bool ignorar)` | Teilt dem `AnimadorEsqueletico` des Objekts mit, ob es die Root Motion der Animationen ignorieren soll. Gibt `false` zurück, wenn kein Animator vorhanden ist. |
| `bool animadorIgnoraRootMotionObjeto(const void * objeto)` | Gibt `true` zurück, wenn der `AnimadorEsqueletico` des Objekts die Root Motion ignoriert; `false`, wenn er sie nicht ignoriert oder kein Animator vorhanden ist. |
| `bool animadorFijarHuesosOcultosObjeto(void * objeto,const char * listaComas)` | Weist dem `AnimadorEsqueletico` die durch Kommas getrennte Liste ausgeblendeter Knochen zu (leer, wenn null). Gibt `false` zurück, wenn kein Animator vorhanden ist. |
| `bool animadorFijarOcultarHuesosEnSombrasObjeto(void * objeto,bool ocultar)` | Teilt dem `AnimadorEsqueletico` mit, ob die ausgeblendeten Knochen auch beim Zeichnen der Schatten ausgeblendet werden. Gibt `false` zurück, wenn kein Animator vorhanden ist. |
| `auto tablaApi_EscalaX(const void * o)` | Eintrag der API-Tabelle, der die lokale Skalierung des Objekts in X zurückgibt. |
| `auto tablaApi_EscalaY(const void * o)` | Eintrag der API-Tabelle, der die lokale Skalierung des Objekts in Y zurückgibt. |
| `auto tablaApi_EscalaZ(const void * o)` | Eintrag der API-Tabelle, der die lokale Skalierung des Objekts in Z zurückgibt. |
| `auto tablaApi_PosicionCongelada(const void * o,int eje)` | Eintrag der API-Tabelle, der zurückgibt, ob die Position des `RigidBody` auf der gegebenen Achse eingefroren ist. |
| `auto tablaApi_FijarFreezePosicion(void * o,bool x,bool y,bool z)` | Eintrag der API-Tabelle, der die Position des `RigidBody` des Objekts pro Achse einfriert oder freigibt. Gibt `false` zurück, wenn es keinen Körper hat. |
| `auto tablaApi_RotacionCongelada(const void * o,int eje)` | Eintrag der API-Tabelle, der zurückgibt, ob die Rotation des `RigidBody` auf der gegebenen Achse eingefroren ist. |
| `auto tablaApi_FijarFreezeRotacion(void * o,bool x,bool y,bool z)` | Eintrag der API-Tabelle, der die Rotation des `RigidBody` des Objekts pro Achse einfriert oder freigibt. Gibt `false` zurück, wenn es keinen Körper hat. |
| `bool modeloBoundsLocalObjeto(const void * objeto,float * minX,float * minY,float * minZ,float * maxX,float * maxY,float * maxZ)` | Schreibt in die Ausgabezeiger das Minimum und Maximum der lokalen Bounding Box des `Model` des Objekts. Gibt `false` zurück, wenn es kein Modell hat oder die Box nicht verfügbar ist. |
| `bool rigidBodyAplicarImpulsoObjeto(void * objeto,float x,float y,float z)` | Wendet einen linearen Impuls auf das Zentrum des `RigidBody` des Objekts an. Gibt `false` zurück, wenn es keinen Körper hat oder der Körper ihn ablehnt. |
| `bool rigidBodyAplicarImpulsoEnPuntoObjeto(void * objeto,float ix,float iy,float iz,float px,float py,float pz)` | Wendet den Impuls (ix, iy, iz) im Punkt (px, py, pz) in Weltkoordinaten auf den `RigidBody` des Objekts an. Gibt `false` zurück, wenn es keinen Körper hat oder der Körper ihn ablehnt. |
| `bool rigidBodyAplicarTorqueObjeto(void * objeto,float x,float y,float z)` | Wendet ein Drehmoment auf den `RigidBody` des Objekts an. Gibt `false` zurück, wenn es keinen Körper hat oder der Körper es ablehnt. |
| `bool rigidBodyFijarVelocidadLinealObjeto(void * objeto,float x,float y,float z)` | Setzt die lineare Geschwindigkeit des `RigidBody` des Objekts. Gibt `false` zurück, wenn es keinen Körper hat oder der Körper sie ablehnt. |
| `bool rigidBodyObtenerVelocidadLinealObjeto(const void * objeto,float * outX,float * outY,float * outZ)` | Schreibt die lineare Geschwindigkeit des `RigidBody` des Objekts in die Ausgabezeiger. Gibt `false` zurück, wenn es keinen Körper hat oder sie nicht gelesen werden konnte. |
| `bool rigidBodyFijarVelocidadAngularObjeto(void * objeto,float x,float y,float z)` | Setzt die Winkelgeschwindigkeit des `RigidBody` des Objekts. Gibt `false` zurück, wenn es keinen Körper hat oder der Körper sie ablehnt. |
| `bool rigidBodyObtenerVelocidadAngularObjeto(const void * objeto,float * outX,float * outY,float * outZ)` | Schreibt die Winkelgeschwindigkeit des `RigidBody` des Objekts in die Ausgabezeiger. Gibt `false` zurück, wenn es keinen Körper hat oder sie nicht gelesen werden konnte. |
| `bool materialFijarOpacidadObjeto(void * objeto,float opacidad)` | Setzt die Deckkraft des `Material` des Objekts. Gibt `false` zurück, wenn es kein Material hat oder der Wert nicht endlich ist. |
| `bool materialFijarModoTransparenciaObjeto(void * objeto,int modo,float umbralRecorte)` | Setzt den Transparenzmodus des `Material` (0 opak, 1 Alpha-Cutout, 2 transparent) und den Alpha-Cutout-Schwellenwert. Gibt `false` zurück, wenn kein Material vorhanden ist, der Modus außerhalb von 0 bis 2 liegt oder der Schwellenwert nicht endlich ist. |
| `bool materialFijarUvOffsetObjeto(void * objeto,float u,float v)` | Setzt den UV-Versatz des `Material` des Objekts. Gibt `false` zurück, wenn es kein Material hat oder ein Wert nicht endlich ist. |
| `bool materialFijarUvScaleObjeto(void * objeto,float u,float v)` | Setzt die UV-Skalierung des `Material` des Objekts. Gibt `false` zurück, wenn es kein Material hat oder ein Wert nicht endlich ist. |
| `bool materialFijarShaderObjeto(void * objeto,const char * rutaFragment,const char * rutaVertex)` | Weist dem `Material` die in projektbezogene absolute Pfade umgewandelten Pfade des Fragment- und des Vertex-Shaders zu; ein null- oder leerer Pfad stellt für diese Stufe den Standard-Shader der Engine wieder her. Gibt `false` zurück, wenn kein Material vorhanden ist. |
| `bool materialRegionFijarOpacidadObjeto(void * objeto,const char * region,float opacidad)` | Setzt die Deckkraft des Materials des angegebenen Bereichs der Komponente `Materiales`. Gibt `false` zurück, wenn der Bereich nicht existiert, null ist oder der Wert nicht endlich ist. |
| `bool materialRegionFijarUvOffsetObjeto(void * objeto,const char * region,float u,float v)` | Setzt den UV-Versatz des Materials des angegebenen Bereichs der Komponente `Materiales`. Gibt `false` zurück, wenn der Bereich nicht existiert, null ist oder ein Wert nicht endlich ist. |
| `bool materialRegionFijarUvScaleObjeto(void * objeto,const char * region,float u,float v)` | Setzt die UV-Skalierung des Materials des angegebenen Bereichs der Komponente `Materiales`. Gibt `false` zurück, wenn der Bereich nicht existiert, null ist oder ein Wert nicht endlich ist. |
| `int modeloCantidadVerticesObjeto(const void * objeto)` | Gibt die Anzahl der Vertices des `Model` des Objekts zurück oder 0, wenn es kein Modell hat. |
| `int modeloLeerVerticesObjeto(const void * objeto,float * outXyz,int maxVertices)` | Kopiert bis zu `maxVertices` XYZ-Positionen des `Model` des Objekts nach `outXyz` und gibt die kopierte Anzahl zurück; 0, wenn das Modell fehlt, der Puffer null ist oder `maxVertices` nicht positiv ist. |
| `bool modeloActualizarVerticesObjeto(void * objeto,const float * xyz,int cantidadVertices,bool recalcularNormales)` | Ersetzt die lokalen Positionen der Vertices des `Model` des Objekts durch die aus `xyz`, klont das gemeinsam genutzte Mesh bei Bedarf, berechnet auf Anforderung die Normalen neu und lädt es erneut auf die GPU hoch. Gibt `false` zurück, wenn das Modell fehlt, der Puffer null ist, die Anzahl nicht positiv ist oder das Modell die Aktualisierung ablehnt. |

### [`Behaviour/ScriptGameObjectDetalle.h`](../../FunshiEngineGL/src/Behaviour/ScriptGameObjectDetalle.h)

#### `struct MotorScript::ScriptGameObjectDetalle::AltaPendiente`

Von einem Skript erzeugtes Objekt, das am Ende des Frames in die Szene eingefügt wird: besitzt das neue `GameObject` und speichert das `ObjetoHandle` des Elternobjekts, unter dem es eingefügt wird, ein Szenenobjekt oder ein früherer Eintrag derselben Warteschlange; löst sich das Handle bei der Verarbeitung nicht auf, kommt es unter die Wurzel.

#### `struct MotorScript::ScriptGameObjectDetalle::ComponentePendiente`

Von einem Skript hinzugefügte Komponente, die am Ende des Frames angewendet wird: das Ziel-`GameObject`, sein `ObjetoHandle` und die Komponente, die es bis dahin besitzt. Bei der Verarbeitung wird sie nur angewendet, wenn sich das Handle noch zum selben Objekt auflöst.

#### `struct MotorScript::ScriptGameObjectDetalle::BajaPendiente`

Objekt, das ein Skript zur Zerstörung am Ende des Frames markiert hat: seine Adresse und sein `ObjetoHandle`. Bei der Verarbeitung wird das Objekt gelöscht, zu dem sich dieses Handle auflöst, sofern es noch in der Szene ist.

#### `struct MotorScript::GuardiaHiloScript`

Template-Wrapper für eine Funktion der Skripttabellen: sein `llamar` ruft sie nur vom Hauptthread aus auf und gibt in einem anderen Thread den neutralen Wert des Rückgabetyps zurück. Das Makro `SOLO_HILO_PRINCIPAL` liefert den Zeiger auf diesen Wrapper.

| Funktion | Beschreibung |
|---|---|
| `static R llamar(A...args)` | Ruft die umhüllte Funktion mit den angegebenen Argumenten auf, wenn sie im Hauptthread ausgeführt wird; in einem anderen Thread wird sie nicht aufgerufen und der neutrale Wert zurückgegeben (0, `false`, `nullptr` oder leere Zeichenkette). |

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `const char * nombreDelObjeto(const void * objeto)` | Gibt den Namen (`inputName`) des referenzierten `GameObject` zurück oder eine leere Zeichenkette, wenn der Zeiger null ist. |
| `inline ObjetoHandle handleDe(const GameObject * objeto)` | Gibt das `ObjetoHandle` des Objekts zurück oder ein ungültiges Handle, wenn es null ist. |
| `inline bool mismoObjeto(GameObject * guardado,ObjetoHandle handle,const GameObject * objeto)` | Gibt an, ob das lebende Objekt `objeto` dem entspricht, was eine Anforderung speichert: gleiche Adresse und gleiches Handle. |
| `int serviciosReproducirSonido(const char * ruta,float volumen,bool bucle)` | Spielt die Audiodatei von `ruta`, die gegen die Asset-Wurzel des Projekts aufgelöst wird, wenn sie relativ ist, mit der angegebenen Lautstärke und Schleife ab und registriert das Handle unter den Skript-Sounds. Gibt das Handle zurück oder -1, wenn keine Audio-Engine vorhanden ist, der Pfad null ist oder sie nicht abgespielt werden konnte. |
| `int serviciosReproducirSonidoEn(const char * ruta,float x,float y,float z,float volumen,bool bucle)` | Spielt die Audiodatei als räumlichen Sound an der Weltposition (x, y, z) ab und registriert ihr Handle. Gibt das Handle zurück oder -1, wenn keine Audio-Engine vorhanden ist, der Pfad null ist oder sie nicht abgespielt werden konnte. |
| `int serviciosReproducirSonidoEnConAtenuacion(const char * ruta,float x,float y,float z,float volumen,bool bucle,float distMin,float rolloff,float distMax)` | Spielt die Audiodatei als räumlichen Sound bei (x, y, z) mit einer über Mindestdistanz, Abfallfaktor und Maximaldistanz konfigurierten Abschwächung ab und registriert ihr Handle. Gibt das Handle zurück oder -1, wenn keine Audio-Engine vorhanden ist oder der Pfad null ist. |
| `void serviciosDetenerSonido(int handle)` | Stoppt den Sound des Handles in der Audio-Engine, falls vorhanden, und entfernt ihn aus der Liste der Skript-Sounds. |
| `void serviciosVolumenEfectos(float volumen)` | Setzt die Lautstärke des Soundeffekt-Busses, wenn eine Audio-Engine vorhanden ist. |
| `void serviciosFijarVolumenSonido(int handle,float volumen)` | Setzt die Lautstärke des Sounds des Handles, wenn eine Audio-Engine vorhanden ist und das Handle nicht negativ ist. |
| `void serviciosFijarPosicionSonido(int handle,float x,float y,float z)` | Verschiebt den räumlichen Sound des Handles an die Position (x, y, z), wenn eine Audio-Engine vorhanden ist und das Handle nicht negativ ist. |
| `void serviciosFijarAtenuacionSonido(int handle,float distMin,float rolloff,float distMax)` | Ändert die Mindestdistanz, den Abfallfaktor und die maximale Abschwächungsdistanz des Sounds des Handles, wenn eine Audio-Engine vorhanden ist und das Handle nicht negativ ist. |
| `void serviciosCerrarJuego()` | Markiert atomar die Anforderung zum Beenden des Spiels, die die Hauptschleife mit `cierreJuegoSolicitado` abfragt. |
| `int serviciosVentanaAncho()` | Gibt die Breite des Fensters zurück oder die im Speicher gespeicherte Breite, wenn kein Fenster vorhanden ist (standardmäßig 1280). |
| `int serviciosVentanaAlto()` | Gibt die Höhe des Fensters zurück oder die im Speicher gespeicherte Höhe, wenn kein Fenster vorhanden ist (standardmäßig 720). |
| `bool serviciosVentanaFijarResolucion(int ancho,int alto)` | Ändert die Auflösung des Fensters (oder den Wert im Speicher, wenn kein Fenster vorhanden ist) und markiert das Fenster als während Play geändert. Gibt `false` zurück, wenn die Größe kleiner als 320x240 ist oder das Fenster die Änderung ablehnt. |
| `bool serviciosVentanaPantallaCompleta()` | Gibt zurück, ob sich das Fenster im Vollbildmodus befindet, oder den Wert im Speicher, wenn kein Fenster vorhanden ist. |
| `bool serviciosVentanaFijarPantallaCompleta(bool activo)` | Aktiviert oder deaktiviert den Vollbildmodus (oder den Wert im Speicher, wenn kein Fenster vorhanden ist) und markiert das Fenster als während Play geändert. Gibt das Ergebnis des Fensters zurück oder `true`, wenn kein Fenster vorhanden ist. |
| `bool serviciosVentanaVsync()` | Gibt zurück, ob die vertikale Synchronisation aktiv ist, oder den Wert im Speicher, wenn kein Fenster vorhanden ist. |
| `bool serviciosVentanaFijarVsync(bool activo)` | Aktiviert oder deaktiviert die vertikale Synchronisation (oder den Wert im Speicher, wenn kein Fenster vorhanden ist) und markiert das Fenster als während Play geändert. Gibt das Ergebnis des Fensters zurück oder `true`, wenn kein Fenster vorhanden ist. |
| `void serviciosFijarEscalaTiempo(float escala)` | Setzt die globale Zeitskala mittels `fijarEscalaTiempoMotor`, das sie auf 0 bis 10 begrenzt. |
| `float serviciosEscalaTiempo()` | Gibt die aktuelle globale Zeitskala zurück. |
| `float serviciosDeltaTimeSinEscala()` | Gibt die Dauer des letzten Frames in Sekunden ohne Zeitskala zurück, atomar gelesen. |
| `int serviciosCantidadObjetosPorEtiqueta(const char * etiqueta)` | Gibt die Anzahl der Objekte mit diesem Tag zurück, die nicht zur Zerstörung markiert sind. |
| `int serviciosCantidadObjetosPorNombre(const char * nombre)` | Gibt die Anzahl der Objekte mit diesem Namen zurück, die nicht zur Zerstörung markiert sind. |
| `bool serviciosInterfazNativaEstablecerAlfaGrupo(void * interfaz,const char * idWidget,float alfa)` | Setzt die auf 0 bis 1 begrenzte Gruppentransparenz des angegebenen Elements oder, wenn die ID leer ist oder mit dem Namen des Canvas übereinstimmt, des Canvas selbst, wobei eine `GrupoUI` hinzugefügt wird, falls keine vorhanden ist. Gibt `false` zurück, wenn der Wert nicht endlich ist oder das Ziel nicht existiert. |
| `float serviciosInterfazNativaAlfaGrupo(const void * interfaz,const char * idWidget)` | Gibt die Gruppentransparenz des angegebenen Elements (oder des Canvas, wenn die ID leer ist) auf 0 bis 1 begrenzt zurück oder 1, wenn es nicht existiert oder keine `GrupoUI` hat. |
| `float serviciosInterfazNativaValor(const void * interfaz,const char * idWidget)` | Gibt den Wert des angegebenen Steuerelements zurück: den Wert des Schiebereglers, 1 oder 0 für ein markiertes oder nicht markiertes Kontrollkästchen oder den ausgewählten Index eines Dropdowns; 0, wenn es nicht existiert oder kein Steuerelement ist. |
| `bool serviciosInterfazNativaFijarValor(void * interfaz,const char * idWidget,float valor)` | Setzt den Wert des angegebenen Steuerelements: bei einem Schieberegler auf seinen Bereich begrenzt, bei einem Kontrollkästchen markiert, wenn er 0,5 oder mehr beträgt, und bei einem Dropdown als gerundeter und begrenzter Index. Gibt `false` zurück, wenn der Wert nicht endlich ist oder das Element kein Steuerelement ist. |
| `bool serviciosInterfazNativaMarcado(const void * interfaz,const char * idWidget)` | Gibt zurück, ob die `CasillaUI` des angegebenen Elements markiert ist; `false`, wenn es nicht existiert. |
| `bool serviciosInterfazNativaFijarMarcado(void * interfaz,const char * idWidget,bool marcado)` | Markiert die `CasillaUI` des angegebenen Elements oder hebt die Markierung auf. Gibt `false` zurück, wenn es nicht existiert. |
| `int serviciosInterfazNativaIndiceSeleccionado(const void * interfaz,const char * idWidget)` | Gibt den ausgewählten Index des `DesplegableUI` des angegebenen Elements zurück oder -1, wenn es nicht existiert. |
| `bool serviciosInterfazNativaFijarIndiceSeleccionado(void * interfaz,const char * idWidget,int indice)` | Setzt den ausgewählten Index des `DesplegableUI`, begrenzt auf den Bereich der Optionen. Gibt `false` zurück, wenn das Element kein Dropdown hat. |
| `bool serviciosInterfazNativaFijarOpciones(void * interfaz,const char * idWidget,const char * opcionesSaltoLinea)` | Ersetzt die Optionen des `DesplegableUI` durch die nicht leeren Zeilen des Textes (durch Zeilenumbrüche getrennt, wobei abschließende `\r` entfernt werden) und begrenzt den ausgewählten Index neu. Gibt `false` zurück, wenn kein Dropdown vorhanden ist oder der Text null ist. |
| `bool serviciosInterfazNativaValorCambio(const void * interfaz,const char * idWidget)` | Gibt zurück, ob sich der Wert des angegebenen Steuerelements des Canvas im aktuellen Frame geändert hat; `false`, wenn kein Canvas vorhanden ist oder die ID null ist. |
| `void serviciosPantallaCargaFijarActiva(bool activa)` | Aktiviert oder deaktiviert den Ladebildschirm im gemeinsamen Zustand. |
| `void serviciosPantallaCargaFijarImagen(const char * rutaImagen)` | Speichert im Zustand des Ladebildschirms den absoluten Pfad des Bildes, gekürzt auf 511 Zeichen; ein Null- oder leerer Pfad entfernt es. |
| `void serviciosPantallaCargaFijarTexto(const char * texto)` | Speichert den Text des Ladebildschirms, gekürzt auf 255 Zeichen; ein Nullzeiger hinterlässt einen leeren Text. |
| `void serviciosPantallaCargaFijarColorFondo(float r,float g,float b,float a)` | Setzt die RGBA-Hintergrundfarbe des Ladebildschirms, wobei jeder Kanal auf 0 bis 1 begrenzt wird; ignoriert den Aufruf, wenn ein Wert nicht endlich ist. |
| `bool serviciosPantallaCargaVisible()` | Gibt zurück, ob der Ladebildschirm gerade angezeigt wird. |
| `bool serviciosReproducirMusica(const char * ruta,float volumen,float fundido)` | Spielt den Musiktitel des Pfads (relativ zur Asset-Wurzel oder absolut) mit der angegebenen Lautstärke und Einblendung ab. Gibt `false` zurück, wenn keine Audio-Engine vorhanden ist, der Pfad null ist oder er nicht abgespielt werden konnte. |
| `bool serviciosReproducirMusicaBucle(const char * ruta,float volumen,float fundido,bool bucle)` | Spielt den angegebenen Musiktitel mit Lautstärke, Überblendung und optionaler Schleife ab. Gibt `false` zurück, wenn keine Audio-Engine vorhanden ist, der Pfad null ist oder er nicht abgespielt werden konnte. |
| `const char * serviciosMusicaActual()` | Gibt den Pfad des aktuellen Musiktitels kopiert in einen threadlokalen Puffer zurück oder eine leere Zeichenkette, wenn keine Audio-Engine vorhanden ist oder keine Musik spielt. |
| `bool serviciosMusicaSonando()` | Gibt `true` zurück, wenn Musik spielt; `false`, wenn keine Audio-Engine vorhanden ist. |
| `bool serviciosFijarEfectoPantalla(const char * nombre,float intensidad,float segundos)` | Aktiviert, blendet oder schaltet in `EfectosPantalla::global()` den durch das Fragment `nombre` definierten Effekt ab, der gegen die Asset-Wurzel aufgelöst wird, und führt ihn in `segundos` auf die angegebene Intensität. Gibt `false` zurück, wenn der Name null ist oder keine gültige Fragment-Datei bezeichnet. |
| `float serviciosEfectoPantalla(const char * nombre)` | Gibt die aktuelle Intensität des angegebenen Bildschirmeffekts zurück oder 0, wenn der Name null ist oder der Effekt ausgeschaltet ist. |
| `bool serviciosFijarParametroEfectoPantalla(const char * nombre,int indice,float valor)` | Setzt einen der vier Parameter (Index 0 bis 3, Komponenten von `uParametros` im Shader) des angegebenen Bildschirmeffekts. Gibt `false` zurück, wenn der Name null ist oder das Rendering die Änderung ablehnt. |
| `void serviciosQuitarEfectosPantalla()` | Schaltet alle Bildschirmeffekte von `EfectosPantalla::global()` ab. |
| `void serviciosDetenerMusica(float fundido)` | Stoppt die Musik mit der angegebenen Ausblendung, wenn eine Audio-Engine vorhanden ist. |
| `void serviciosVolumenMusica(float volumen)` | Setzt die Lautstärke des Musik-Busses (0 bis 1), wenn eine Audio-Engine vorhanden ist. |
| `void * serviciosObjetoPorNombre(const char * nombre)` | Durchläuft die Objektliste der Szenen-Registry in Preorder und gibt das erste Objekt mit diesem Namen zurück, das nicht zur Zerstörung markiert ist, oder `nullptr`, wenn keine Szene vorhanden ist, der Name null ist oder es nicht existiert. |
| `void * serviciosObjetoActivoPorNombre(const char * nombre)` | Gibt in Preorder das erste Objekt mit diesem Namen zurück, das in der Hierarchie aktiv und nicht zur Zerstörung markiert ist, oder `nullptr`, wenn es nicht existiert. |
| `void * serviciosObjetoPorId(int id)` | Gibt das erste Objekt der linearen Ansicht der Szene mit dieser ID zurück, das nicht zur Zerstörung markiert ist, oder `nullptr`, wenn es nicht existiert oder keine Szene vorhanden ist. Gilt `SceneRegistry::indicePorIdCoincideConVista()`, wird es über `getObjectByID` aufgelöst, ohne die Wurzel und markierte Objekte; sonst wird die lineare Ansicht durchlaufen. |
| `void * serviciosObjetoPorEtiqueta(const char * etiqueta)` | Gibt das erste Objekt mit diesem Tag gemäß dem Tag-Index der Registry zurück, wobei zur Zerstörung markierte übersprungen werden, oder `nullptr`, wenn keines vorhanden ist. |
| `bool serviciosTeclaSostiene(const char * tecla)` | Gibt zurück, ob die Taste (GLFW-Name) gehalten wird; `false`, wenn keine Eingabe injiziert ist. |
| `bool serviciosTeclaPresionada(const char * tecla)` | Gibt zurück, ob die Taste im aktuellen Frame gedrückt wurde; `false`, wenn keine Eingabe injiziert ist. |
| `bool serviciosTeclaSoltada(const char * tecla)` | Gibt zurück, ob die Taste im aktuellen Frame losgelassen wurde; `false`, wenn keine Eingabe injiziert ist. |
| `float serviciosDeltaMouseX()` | Gibt die während des Frames akkumulierte horizontale Mausverschiebung in Pixeln zurück oder 0 ohne injizierte Eingabe. |
| `float serviciosDeltaMouseY()` | Gibt die während des Frames akkumulierte vertikale Mausverschiebung in Pixeln zurück oder 0 ohne injizierte Eingabe. |
| `void serviciosFijarGravedadGlobal(float x,float y,float z)` | Setzt die Schwerkraft der Physikwelt und speichert sie außerdem in den Eigenschaften der geöffneten Szene, falls vorhanden. |
| `float serviciosGravedadGlobalEje(int eje)` | Gibt die Komponente der Schwerkraft der Physikwelt auf der angegebenen Achse zurück (0 X, 2 Z, jeder andere Wert Y); ohne Physik-Engine wird (0, -1, 0) zurückgegeben. |
| `void * serviciosCrearObjeto(const char * nombre,void * padre)` | Erstellt ein leeres `GameObject` mit dem angeforderten Namen, der eindeutig gemacht wird, wenn er nicht null oder leer ist, und reiht es ein, um es am Ende des Frames unter `padre` einzufügen (oder unter der Wurzel, wenn dieser null ist oder nicht in der Szene liegt). Gibt den Zeiger sofort zurück oder `nullptr`, wenn kein Editor oder keine Szene vorhanden ist. |
| `bool serviciosDestruirObjeto(void * objeto)` | Markiert das Objekt zur Zerstörung am Ende des Frames, ohne Markierungen zu duplizieren. Gibt `false` zurück, wenn kein Editor oder keine Szene vorhanden ist oder das Objekt nicht zur Szene gehört. |
| `void * serviciosClonarObjeto(const void * original,void * padre)` | Erstellt eine tiefe Kopie des Objekts mit seinen Komponenten und seinem Teilbaum unter eindeutigen Namen und reiht sie ein, um sie am Ende des Frames unter `padre` einzufügen. Gibt die Wurzel der Kopie zurück oder `nullptr`, wenn das Original nicht in der Szene ist, die Wurzel der Szene ist oder das Kopieren fehlschlägt. |
| `bool serviciosAgregarColliderEsfera(void * objeto,float radio)` | Reiht einen `EsfereCollider` mit dem gegebenen Radius ein, um ihn am Ende des Frames hinzuzufügen. Gibt `false` zurück, wenn der Radius nicht endlich und positiv ist, das Objekt nicht in der Szene ist, keinen `Transform` hat oder bereits einen Collider besitzt (oder eingereiht hat). |
| `bool serviciosAgregarColliderCubo(void * objeto,float radio)` | Reiht einen gleichmäßigen `CubeCollider` mit der gegebenen Größe ein, um ihn am Ende des Frames hinzuzufügen. Gibt `false` zurück, wenn die Größe nicht endlich und positiv ist, das Objekt nicht in der Szene ist, keinen `Transform` hat oder bereits einen Collider besitzt. |
| `bool serviciosAgregarColliderCaja(void * objeto,float hx,float hy,float hz)` | Reiht einen `CubeCollider` mit den Halbachsen (hx, hy, hz) ein, um ihn am Ende des Frames hinzuzufügen. Gibt `false` zurück, wenn eine Halbachse nicht endlich und positiv ist, das Objekt nicht in der Szene ist, keinen `Transform` hat oder bereits einen Collider besitzt. |
| `bool serviciosAgregarRigidBody(void * objeto,float masa)` | Reiht einen `RigidBody` auf dem vorhandenen Collider des Objekts mit der gegebenen Masse ein (negative Werte werden auf 0 gesetzt, statischer Körper). Gibt `false` zurück, wenn die Masse nicht endlich ist, das Objekt nicht in der Szene ist, keinen Collider hat oder bereits einen Körper besitzt. |
| `void * serviciosObjetoDeCollider(const void * collider)` | Gibt das `GameObject` zurück, dem der referenzierte Collider gehört, oder `nullptr`, wenn dieser null ist. |
| `bool serviciosRaycast(float ox,float oy,float oz,float dx,float dy,float dz,float alcance,float * distancia,float * px,float * py,float * pz,float * nx,float * ny,float * nz,void ** collider)` | Sendet in der Physik-Engine einen Strahl vom Ursprung in die gegebene Richtung bis `alcance`, speichert das Ergebnis als letzten Treffer und schreibt bei einem Treffer Distanz, Punkt, Normale und Collider in die nicht-null Zeiger. Gibt `true` zurück, wenn es einen Treffer gab. |
| `bool serviciosRaycastCapas(float ox,float oy,float oz,float dx,float dy,float dz,float alcance,unsigned int mascaraCapas,float * distancia,float * px,float * py,float * pz,float * nx,float * ny,float * nz,void ** collider)` | Wie `serviciosRaycast`, der Strahl trifft jedoch nur Körper der in `mascaraCapas` enthaltenen Ebenen. Gibt `true` zurück, wenn es einen Treffer gab. |
| `bool serviciosRaycastIgnorando(float ox,float oy,float oz,float dx,float dy,float dz,float alcance,unsigned int mascaraCapas,const void * ignorarObjeto,float * distancia,float * px,float * py,float * pz,float * nx,float * ny,float * nz,void ** collider)` | Sendet einen nach Ebenen gefilterten Strahl, der Treffer auf `ignorarObjeto` ignoriert, speichert das Ergebnis als letzten Treffer und schreibt seine Daten in die nicht-null Zeiger. Gibt `true` zurück, wenn es einen Treffer gab. |
| `bool serviciosNavHornear(float minX,float minZ,float maxX,float maxZ,float tamCelda)` | Erzeugt das 2.5D-Navigationsraster über dem gegebenen XZ-Rechteck mit der angegebenen Zellengröße, wobei die Physik-Engine abgefragt wird. Gibt `false` zurück, wenn keine Physik vorhanden ist oder das Backen fehlschlägt. |
| `int serviciosNavBuscarCamino(float ax,float ay,float az,float bx,float by,float bz,float * outPuntosXYZ,int maxPuntos)` | Sucht mit A* auf dem Navigationsraster einen Weg vom Punkt A zum Punkt B und schreibt bis zu `maxPuntos` aufeinanderfolgende XYZ-Punkte in `outPuntosXYZ`. Gibt die Anzahl der Punkte zurück oder 0, wenn kein gültiges Raster vorhanden ist, der Puffer null ist oder kein Weg existiert. |
| `void limpiarNavGridServicios()` | Leert das 2.5D-Navigationsraster, das die Skriptdienste verwenden. |
| `unsigned int serviciosMascaraDeCapa(const char * nombre)` | Sucht den Namen unter den in `ConfigRendimiento` konfigurierten Physikebenen und gibt sein Bit zurück (`1 << índice`) oder 0, wenn der Name null ist oder nicht existiert. |
| `bool serviciosCuerpoDormido(const void * objeto)` | Gibt `true` zurück, wenn sich der Bullet-Körper des `RigidBody` des Objekts im Zustand `ISLAND_SLEEPING` befindet; `false`, wenn es keinen Körper hat. |
| `bool serviciosDespertarCuerpo(void * objeto)` | Erzwingt die Aktivierung des Bullet-Körpers des `RigidBody` des Objekts. Gibt `false` zurück, wenn es keinen Körper hat. |
| `const char * serviciosCalidadPerfil()` | Gibt den Namen des in `ConfigRendimiento` geltenden Qualitätsprofils zurück (`bajo`, `medio`, `alto` oder `personalizado`). |
| `bool serviciosCalidadFijarPerfil(const char * perfil)` | Wendet das Qualitätsprofil mit diesem Namen auf die aktuelle Leistungskonfiguration an, ohne es im Projekt zu speichern. Gibt `false` zurück, wenn der Name null ist oder keinem Profil entspricht. |
| `float serviciosPuntoImpactoX()` | Gibt die X-Koordinate des Punktes des letzten Raycasts zurück. |
| `float serviciosPuntoImpactoY()` | Gibt die Y-Koordinate des Punktes des letzten Raycasts zurück. |
| `float serviciosPuntoImpactoZ()` | Gibt die Z-Koordinate des Punktes des letzten Raycasts zurück. |
| `float serviciosNormalImpactoX()` | Gibt die X-Komponente der Normalen des letzten Raycasts zurück. |
| `float serviciosNormalImpactoY()` | Gibt die Y-Komponente der Normalen des letzten Raycasts zurück. |
| `float serviciosNormalImpactoZ()` | Gibt die Z-Komponente der Normalen des letzten Raycasts zurück. |
| `float serviciosDistanciaImpacto()` | Gibt die Distanz des letzten Raycasts zurück. |
| `void * serviciosInstanciarPrefab(const char * nombre,void * padre)` | Deserialisiert das Prefab mit diesem Namen aus der Bibliothek des Editors im Speicher und reiht seine Knoten ein, um sie am Ende des Frames unter `padre` einzufügen. Gibt die Wurzel der Instanz zurück oder `nullptr`, wenn Editor, Szene, Bibliothek oder Prefab fehlen oder der Name leer ist. |
| `const char ** serviciosListarPrefabs()` | Gibt eine mit `nullptr` abgeschlossene Zeigerliste mit den Namen der Prefabs der Bibliothek zurück, gespeichert in statischem Speicher, der bis zum nächsten Aufruf gültig ist; `nullptr`, wenn kein Editor oder keine Bibliothek vorhanden ist. |
| `void * serviciosInterfazDeObjeto(const char * nombreObjeto)` | Gibt die `InterfaceComponent` (Weboberfläche) des Objekts mit diesem Namen zurück, wobei aktive Objekte bevorzugt werden, oder `nullptr`, wenn es nicht existiert. |
| `bool serviciosInterfazActiva(const void * interfaz)` | Gibt zurück, ob die Weboberfläche des Handles aktiv ist; `false` bei einem Null-Handle. |
| `void serviciosInterfazEstablecerActiva(void * interfaz,bool activa)` | Aktiviert oder deaktiviert die Weboberfläche des Handles; tut bei einem Null-Handle nichts. |
| `bool serviciosInterfazEstablecerEstado(void * interfaz,const char * jsonEstado)` | Ersetzt den JSON-Zustandsbaum, den die Engine an die Weboberfläche übergibt. Gibt `false` zurück, wenn kein Oberflächenzustand injiziert ist, der Text null ist oder kein gültiges JSON-Objekt darstellt. |
| `bool serviciosInterfazEstablecerValor(void * interfaz,const char * clave,const char * valorJson)` | Setzt im Pfad (JSON Pointer) des Zustands der Weboberfläche das gegebene JSON-Literal und erstellt dabei die Zwischenobjekte. Gibt `false` zurück, wenn Oberflächenzustand, Schlüssel oder Wert fehlen oder der Wert ungültig ist. |
| `const char * serviciosInterfazValor(void * interfaz,const char * rutaJson)` | Gibt als JSON-Text den Wert zurück, den die Weboberfläche im gegebenen Pfad an die Engine zurückgegeben hat, gültig bis zum nächsten Lesen dieser Oberfläche, oder `nullptr`, wenn er nicht existiert. |
| `void * serviciosInterfazNativaDeObjeto(const char * nombreObjeto)` | Gibt das Objekt mit `Canvas` zurück, das das Objekt mit diesem Namen enthält (oder dieses selbst), wobei aktive Objekte bevorzugt werden, oder `nullptr`, wenn es nicht existiert oder sich nicht in einem Canvas befindet. |
| `bool serviciosInterfazNativaVisible(const void * interfaz)` | Gibt zurück, ob das Objekt des Canvas in der Hierarchie aktiv ist; `false` bei einem Null-Handle. |
| `void serviciosInterfazNativaEstablecerVisible(void * interfaz,bool visible)` | Aktiviert oder deaktiviert das Objekt des Handles und überträgt den Zustand auf die `RigidBody` seines Teilbaums; hat das Objekt kein `Canvas`, wird eine einmalige Warnung in `std::cerr` ausgegeben. |
| `bool serviciosInterfazNativaEstablecerTexto(void * interfaz,const char * idWidget,const char * texto)` | Ändert den Text des angegebenen Elements (seinen eigenen oder den eines Nachfahren mit Text, wie bei einer Schaltfläche). Gibt `false` zurück, wenn das Element nicht existiert, keinen Text hat oder der Text null ist. |
| `bool serviciosInterfazNativaEstablecerVisibleWidget(void * interfaz,const char * idWidget,bool visible)` | Aktiviert oder deaktiviert das Objekt des angegebenen Elements des Canvas. Gibt `false` zurück, wenn es nicht existiert. |
| `bool serviciosInterfazNativaBotonPulsado(void * interfaz,const char * idWidget)` | Gibt zurück, ob die angegebene Schaltfläche des Canvas im aktuellen Frame gedrückt wurde; `false`, wenn kein Canvas vorhanden ist oder die ID null ist. |
| `bool serviciosBotonMouseSostiene(int boton)` | Gibt zurück, ob die Maustaste (GLFW-Code: 0 links, 1 rechts, 2 Mitte) gehalten wird; `false` ohne injizierte Eingabe. |
| `bool serviciosBotonMousePresionado(int boton)` | Gibt zurück, ob die Maustaste im aktuellen Frame gedrückt wurde; `false` ohne injizierte Eingabe. |
| `bool serviciosBotonMouseSoltado(int boton)` | Gibt zurück, ob die Maustaste im aktuellen Frame losgelassen wurde; `false` ohne injizierte Eingabe. |
| `void serviciosFijarCursorBloqueado(bool bloqueado)` | Erfasst den Mauszeiger im Spielmodus oder gibt ihn frei, wenn eine Eingabe injiziert ist. |
| `bool serviciosCursorBloqueado()` | Gibt zurück, ob der Cursor erfasst ist; `false` ohne injizierte Eingabe. |
| `bool serviciosInterfazNativaEstablecerTamanoWidget(void * interfaz,const char * idWidget,float w,float h)` | Setzt die Größe des `RectTransformUI` des angegebenen Elements. Gibt `false` zurück, wenn es nicht existiert, keinen `RectTransformUI` hat oder ein Wert nicht endlich ist. |
| `bool serviciosInterfazNativaEstablecerColorWidget(void * interfaz,const char * idWidget,float r,float g,float b,float a)` | Setzt die sichtbare RGBA-Farbe des Elements: die des Panels, des Bildes, die normale Farbe der Schaltfläche oder die des Textes, in dieser Prioritätsreihenfolge. Gibt `false` zurück, wenn es nicht existiert, keine dieser Komponenten hat oder ein Wert nicht endlich ist. |
| `bool serviciosInterfazNativaEstablecerPosicionWidget(void * interfaz,const char * idWidget,float x,float y)` | Setzt die Position des `RectTransformUI` des angegebenen Elements. Gibt `false` zurück, wenn es nicht existiert, keinen `RectTransformUI` hat oder ein Wert nicht endlich ist. |
| `bool serviciosInterfazNativaBotonSobre(const void * interfaz,const char * idWidget)` | Gibt zurück, ob sich der Zeiger über der angegebenen Schaltfläche des Canvas befindet; `false`, wenn kein Canvas vorhanden ist oder die ID null ist. |
| `bool serviciosInterfazNativaEstablecerTexturaWidget(void * interfaz,const char * idWidget,const char * ruta)` | Weist der `ImagenUI` des Elements die Textur des in einen absoluten Pfad umgewandelten Pfads zu oder entfernt sie, wenn der Pfad leer ist. Gibt `false` zurück, wenn das Element kein Bild hat oder der Pfad null ist. |
| `bool serviciosFijarCamaraActiva(void * objetoCamara)` | Fordert die Szene über den injizierten Callback auf, das angegebene Objekt mit `CameraComponent` zur aktiven Kamera zu machen. Gibt `false` zurück, wenn kein Callback vorhanden ist, das Objekt null ist oder die Szene es ablehnt. |
| `template<typename R> inline R valorNeutroScript()` | Gibt den neutralen Wert des Typs `R` zurück (seinen standardmäßig konstruierten Wert); die Spezialisierungen geben für `const char*` eine leere Zeichenkette und für `void` nichts zurück. Wird von `GuardiaHiloScript` außerhalb des Hauptthreads verwendet. |
| `int serviciosObjetosPorEtiqueta(const char * etiqueta,void ** salida,int maxCantidad)` | Schreibt in `salida` bis zu `maxCantidad` Objekte mit diesem Tag, die nicht zur Zerstörung markiert sind, und gibt die gefundene Gesamtzahl zurück, auch wenn sie das Maximum übersteigt; 0, wenn keine Szene vorhanden ist oder das Tag null ist. |
| `int serviciosObjetosPorNombre(const char * nombre,void ** salida,int maxCantidad)` | Schreibt in `salida` bis zu `maxCantidad` Objekte mit diesem Namen, die nicht zur Zerstörung markiert sind, wobei die Szene in Preorder durchlaufen wird, und gibt die gefundene Gesamtzahl zurück, auch wenn sie das Maximum übersteigt. |
| `float serviciosDistanciaEntreObjetos(const void * a,const void * b)` | Gibt den euklidischen 3D-Abstand zwischen den globalen Positionen zweier Objekte zurück oder 0, wenn eines null ist oder keine globale Transformation hat. |
| `const char * serviciosInterfazNativaListarWidgets(const void * interfaz)` | Gibt die Namen der Elemente des Canvas durch Zeilenumbrüche getrennt in einem threadlokalen Puffer zurück, der bis zum nächsten Aufruf gültig ist; leere Zeichenkette bei einem Null-Handle. |
| `bool serviciosAccionActiva(const char * nombre)` | Gibt zurück, ob die angegebene Eingabeaktion aktiv ist; `false` ohne injizierte Eingabe oder bei Nullname. |
| `bool serviciosAccionPresionada(const char * nombre)` | Gibt zurück, ob die Eingabeaktion im aktuellen Frame aktiviert wurde. |
| `bool serviciosAccionSoltada(const char * nombre)` | Gibt zurück, ob die Eingabeaktion im aktuellen Frame deaktiviert wurde. |
| `float serviciosAccionValor(const char * nombre)` | Gibt den analogen Wert der Eingabeaktion zurück oder 0 ohne injizierte Eingabe oder bei Nullname. |
| `void serviciosAccionEje2D(const char * nombre,float * outX,float * outY)` | Schreibt die X- und Y-Werte der angegebenen 2D-Achsenaktion in die Ausgabezeiger oder 0, wenn keine Eingabe injiziert ist. |
| `bool serviciosAccionDefinir(const char * nombre,int tipo)` | Definiert in der Aktionszuordnung eine Aktion mit dem gegebenen Namen und Typ (0 digital, 1 1D-Achse, 2 2D-Achse; jeder andere Wert gilt als digital). Gibt `false` zurück, wenn keine Eingabe vorhanden ist, der Name leer ist oder die Zuordnung sie ablehnt. |
| `bool serviciosAccionAgregarBinding(const char * nombre,const char * dispositivo,const char * codigo,float escala,int componente)` | Fügt der Aktion ein Binding mit dem namentlich angegebenen Gerät (Tastatur, wenn leer), dem Code, der Skalierung und der Achsenkomponente hinzu. Gibt `false` zurück, wenn Eingabe, Name oder Code fehlen, das Gerät nicht erkannt wird oder die Zuordnung es ablehnt. |
| `bool serviciosAccionReemplazarBindings(const char * nombre,const char * dispositivo,const char * codigo)` | Ersetzt die Bindings der Aktion durch ein einziges mit dem gegebenen Gerät (Tastatur, wenn leer) und Code. Gibt `false` zurück, wenn Eingabe, Name oder Code fehlen, das Gerät nicht erkannt wird oder die Zuordnung es ablehnt. |
| `const char * serviciosAccionUltimaTeclaPresionada()` | Gibt den Namen der zuletzt im Frame gedrückten Taste oder Schaltfläche zurück, kopiert in einen statischen Puffer, der bis zum nächsten Aufruf gültig ist; leere Zeichenkette, wenn keine gedrückt wurde oder keine Eingabe vorhanden ist. |
| `const char * serviciosAccionListarJson()` | Gibt die als JSON serialisierte Aktionszuordnung in einem statischen Puffer zurück, der bis zum nächsten Aufruf gültig ist; ohne injizierte Eingabe wird eine leere Zuordnung zurückgegeben. |
| `bool serviciosAccionGuardarPerfil(const char * rutaOpcional)` | Speichert die benutzerdefinierten Bindings des Spielers unter dem gegebenen Pfad oder, wenn dieser null oder leer ist, unter dem Standardprofilpfad auf der Festplatte. Gibt `false` zurück, wenn keine Eingabe vorhanden ist oder das Schreiben fehlschlägt. |
| `bool serviciosAccionRestablecer()` | Setzt die Bindings auf die Standardwerte des Projekts zurück. Gibt `false` zurück, wenn keine Eingabe vorhanden ist oder es nicht möglich war. |
| `void * serviciosInterfazGraficaDeObjeto(const char * nombreObjeto)` | Gibt die Komponente `InterfazGrafica` des Objekts mit diesem Namen zurück, wobei aktive Objekte bevorzugt werden, oder `nullptr`, wenn es nicht existiert. |
| `bool serviciosInterfazCapaActiva(const void * interfazGrafica,const char * idCapa)` | Gibt zurück, ob die Ebene mit dieser ID der `InterfazGrafica` aktiv ist; `false`, wenn Handle oder ID null sind oder die Ebene nicht existiert. |
| `bool serviciosInterfazCapaEstablecerActiva(void * interfazGrafica,const char * idCapa,bool activa)` | Aktiviert oder deaktiviert die Ebene mit dieser ID der `InterfazGrafica`. Gibt `false` zurück, wenn Handle oder ID null sind oder die Ebene nicht existiert. |
| `bool serviciosInterfazEstadoFijar(void * interfazGrafica,const char * clave,const char * valorJson)` | Setzt im gemeinsamen Zustand der `InterfazGrafica` den gegebenen Schlüssel auf das angegebene JSON-Literal. Gibt `false` zurück, wenn ein Parameter null ist oder der Zustand den Wert ablehnt. |
| `const char * serviciosInterfazEstadoLeer(const void * interfazGrafica,const char * clave)` | Gibt den Wert des Schlüssels im Zustand der `InterfazGrafica` zurück, kopiert in einen threadlokalen Puffer, der bis zum nächsten Aufruf gültig ist; leere Zeichenkette, wenn Handle oder Schlüssel null sind. |
| `bool serviciosInterfazCapaBotonPulsado(const void * interfazGrafica,const char * idCapa,const char * idWidget)` | Gibt zurück, ob die angegebene Schaltfläche der nativen Ebene der `InterfazGrafica` im aktuellen Frame gedrückt wurde; `false`, wenn ein Parameter fehlt oder die Ebene nicht existiert. |
| `bool serviciosInterfazNativaBotonSostiene(const void * interfaz,const char * idWidget)` | Gibt zurück, ob ein Zeiger (Maus oder Berührung) die angegebene Schaltfläche des Canvas gedrückt hält; `false`, wenn kein Canvas vorhanden ist oder die ID null ist. |
| `bool serviciosInterfazCapaBotonSostiene(const void * interfazGrafica,const char * idCapa,const char * idWidget)` | Gibt zurück, ob die angegebene Schaltfläche der nativen Ebene der `InterfazGrafica` gedrückt gehalten wird; `false`, wenn ein Parameter fehlt oder die Ebene nicht existiert. |
| `bool serviciosInterfazCapaBotonSobre(const void * interfazGrafica,const char * idCapa,const char * idWidget)` | Gibt zurück, ob sich der Zeiger über der angegebenen Schaltfläche der nativen Ebene der `InterfazGrafica` befindet; `false`, wenn ein Parameter fehlt oder die Ebene nicht existiert. |
| `bool serviciosInterfazNativaAlgunBotonSostenido(const void * interfaz)` | Gibt zurück, ob eine Schaltfläche des Canvas gedrückt gehalten wird; `false`, wenn kein Canvas vorhanden ist. |
| `bool serviciosInterfazCapaAlgunBotonSostenido(const void * interfazGrafica,const char * idCapa)` | Gibt zurück, ob eine Schaltfläche der angegebenen nativen Ebene der `InterfazGrafica` gedrückt gehalten wird; `false`, wenn Handle oder Ebene fehlen. |

### [`Behaviour/ScriptGameObjectServicios.cpp`](../../FunshiEngineGL/src/Behaviour/ScriptGameObjectServicios.cpp)

#### `struct MotorScript::procesarPeticionesObjetos::LoteAltas`

Lokaler Wächter von `MotorScript::procesarPeticionesObjetos`, der das Szenenregister im Stapelladen hält, während die hinzugefügten Objekte angewendet werden, sodass die flache Ansicht beim Schließen des Stapels nur einmal neu aufgebaut wird.

| Funktion | Beschreibung |
|---|---|
| `explicit LoteAltas(SceneRegistry * e)` | Speichert das Register und startet darin das Stapelladen (`iniciarCargaLote`). |
| `~LoteAltas()` | Beendet das Stapelladen des Registers (`finalizarCargaLote`). |
| `LoteAltas(const LoteAltas &) = delete` | Gelöschter Kopierkonstruktor: `LoteAltas` kann nicht kopiert werden. |
| `LoteAltas & operator =(const LoteAltas &) = delete` | Gelöschter Kopierzuweisungsoperator: `LoteAltas` kann nicht kopiert werden. |

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `void detenerSonidosScript()` | Hält in der Audio-Engine alle von Skripten gestarteten Sounds an und leert ihre Handle-Liste. |
| `PropiedadesEscena * propiedadesAbiertas()` | Gibt die Komponente `PropiedadesEscena` der geöffneten Szene zurück oder `nullptr`, wenn kein Szenenregister vorhanden ist. |
| `float canal(const float * color,int indice)` | Gibt den Kanal `indice` (0 Rot, 1 Grün, 2 Blau) der gegebenen RGB-Farbe zurück oder 0, wenn der Zeiger null ist oder der Index außerhalb von 0 bis 2 liegt. |
| `float serviciosLuzAmbiente(int indice)` | Gibt den angegebenen Kanal des Umgebungslichts der geöffneten Szene zurück oder 0, wenn keine Szene vorhanden ist. |
| `void serviciosFijarLuzAmbiente(float r,float g,float b)` | Setzt die Farbe des Umgebungslichts der geöffneten Szene; tut ohne Szene nichts. |
| `bool serviciosNieblaActiva()` | Gibt zurück, ob der Nebel der geöffneten Szene aktiv ist; `false` ohne Szene. |
| `void serviciosFijarNieblaActiva(bool activa)` | Aktiviert oder deaktiviert den Nebel der geöffneten Szene; tut ohne Szene nichts. |
| `float serviciosColorNiebla(int indice)` | Gibt den angegebenen Kanal der Nebelfarbe der geöffneten Szene zurück oder 0 ohne Szene. |
| `void serviciosFijarColorNiebla(float r,float g,float b)` | Setzt die Nebelfarbe der geöffneten Szene; tut ohne Szene nichts. |
| `float serviciosNieblaInicio()` | Gibt die Entfernung zur Kamera zurück, ab der der Nebel beginnt, oder 0 ohne Szene. |
| `float serviciosNieblaFin()` | Gibt die Entfernung zur Kamera zurück, ab der der Nebel vollständig deckt, oder 0 ohne Szene. |
| `void serviciosFijarDistanciaNiebla(float inicio,float fin)` | Setzt die Anfangs- und Enddistanz des Nebels der geöffneten Szene; tut ohne Szene nichts. |
| `bool serviciosCargarEscena(const char * nombre)` | Fordert bei den injizierten Szenendiensten den Wechsel zur Szene mit diesem Namen oder dieser ID an. Gibt `false` zurück, wenn der Name null ist, kein Dienst vorhanden ist oder die Anforderung abgelehnt wird. |
| `const char * serviciosEscenaActual()` | Gibt den Namen der geöffneten Szene gemäß den Szenendiensten zurück oder eine leere Zeichenkette, wenn keine vorhanden ist. |
| `int serviciosCantidadEscenas()` | Gibt die Anzahl der Szenen des Projekts zurück oder 0, wenn keine Szenendienste vorhanden sind. |
| `const char * serviciosNombreEscena(int indice)` | Gibt den Namen der Szene an dieser Position zurück oder eine leere Zeichenkette, wenn sie außerhalb des Bereichs liegt oder keine Dienste vorhanden sind. |
| `bool serviciosCargarEscenaIndice(int indice)` | Fordert den Wechsel zur Szene mit diesem Index an. Gibt `false` zurück, wenn kein Dienst vorhanden ist oder die Anforderung abgelehnt wird. |
| `bool serviciosRecargarEscena()` | Fordert an, die geöffnete Szene von Anfang an neu zu laden. Gibt `false` zurück, wenn kein Dienst vorhanden ist oder es abgelehnt wird. |
| `const char * serviciosEscenaActualId()` | Gibt die ID der geöffneten Szene zurück oder eine leere Zeichenkette, wenn keine vorhanden ist. |
| `int serviciosEscenaActualIndice()` | Gibt die Position der geöffneten Szene in der Projektliste zurück oder -1, wenn keine Dienste vorhanden sind. |
| `bool serviciosExisteEscena(const char * nombre)` | Gibt `true` zurück, wenn gemäß den Szenendiensten eine Szene mit diesem Namen oder dieser ID existiert. |
| `bool serviciosLlevarObjetoAEscena(void * objeto)` | Markiert das Objekt und seine Kinder zur Übernahme beim nächsten Szenenwechsel. Gibt `false` zurück, wenn das Objekt null ist, kein Dienst vorhanden ist oder es abgelehnt wird. |
| `bool serviciosMantenerObjetoEntreEscenas(void * objeto,bool mantener)` | Markiert das Objekt als szenenübergreifend persistent oder hebt die Markierung auf. Gibt `false` zurück, wenn das Objekt null ist, kein Dienst vorhanden ist oder es abgelehnt wird. |
| `bool serviciosEsObjetoPersistente(const void * objeto)` | Gibt `true` zurück, wenn das Objekt als szenenübergreifend persistent markiert ist. |
| `bool serviciosMantenerObjetoUnicoEntreEscenas(void * objeto,const char * clave)` | Markiert das Objekt mit einem eindeutigen Schlüssel als persistent und verwendet, falls verfügbar, die Variante mit Optionen (ohne Ersetzung nach Namen). Gibt `false` zurück, wenn Objekt oder Schlüssel null oder leer sind, kein Dienst vorhanden ist oder bereits eine andere Instanz mit diesem Schlüssel existierte. |
| `bool serviciosMantenerObjetoUnicoEntreEscenasOpciones(void * objeto,const char * clave,bool reemplazarCopiasPorNombre)` | Markiert das Objekt mit eindeutigem Schlüssel als persistent und verwirft mit `reemplazarCopiasPorNombre` Kopien mit demselben Namen in der Zielszene. Existiert nur die einfache Variante, wird sie verwendet, wenn keine Ersetzung angefordert wird; gibt in den übrigen nicht unterstützten Fällen `false` zurück. |
| `bool serviciosObjetoValido(const void * objeto)` | Gibt `true` zurück, wenn der Zeiger einem in der Registry der aktuellen Szene vorhandenen `GameObject` entspricht. |
| `void descartarPeticionesObjetos()` | Verwirft, ohne sie anzuwenden, alle ausstehenden Objekterstellungen, hinzugefügten Komponenten und Löschungen der Skripte. |
| `auto tablaServ_GravedadGlobalX()` | Eintrag der Diensttabelle, der die X-Komponente der Schwerkraft der Welt zurückgibt. |
| `auto tablaServ_GravedadGlobalY()` | Eintrag der Diensttabelle, der die Y-Komponente der Schwerkraft der Welt zurückgibt. |
| `auto tablaServ_GravedadGlobalZ()` | Eintrag der Diensttabelle, der die Z-Komponente der Schwerkraft der Welt zurückgibt. |

### [`Behaviour/ScriptGameObjectServiciosEntorno.cpp`](../../FunshiEngineGL/src/Behaviour/ScriptGameObjectServiciosEntorno.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `bool estaEnBajasPendientes(const GameObject * objeto)` | Gibt `true` zurück, wenn das Objekt in der Liste der Objekte steht, die am Ende des Frames zerstört werden sollen. Vergleicht Adresse und Handle. |

### [`Behaviour/ScriptGameObjectServiciosEscenas.cpp`](../../FunshiEngineGL/src/Behaviour/ScriptGameObjectServiciosEscenas.cpp)

#### `struct MotorScript::(anonym)::EstadoGuardadoUsuario`

Gemeinsamer Zustand eines asynchronen Speichervorgangs im Benutzerordner: besitzendes Skript, Abschluss-Callback, Freigabefunktion und ihre Daten, Ergebnis sowie die atomaren Kennzeichen für abgebrochenen Callback und freigegebene Daten.

| Funktion | Beschreibung |
|---|---|
| `void liberarDatosSeguro()` | Ruft genau einmal, geschützt durch ein atomares Flag, die Freigabefunktion mit ihren Daten auf und löscht beide. |
| `~EstadoGuardadoUsuario()` | Gibt die Daten des Callbacks frei, falls sie noch nicht freigegeben wurden. |

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `AvisosEscenaScript & avisos()` | Gibt das globale Register der Szenenbenachrichtigungen zurück und registriert beim ersten Aufruf in `ScriptRuntime::alSoltarScript` einen Hook, der die Listener jeder freigegebenen Skriptinstanz entfernt. |
| `std::string texto(const char * s)` | Wandelt eine C-Zeichenkette in `std::string` um und gibt eine leere Zeichenkette zurück, wenn sie null ist. |
| `const char * devolver(std::string valor)` | Speichert den Text in einem gemeinsam genutzten statischen Puffer und gibt dessen Zeiger zurück, gültig bis zum nächsten Aufruf, der Text zurückgibt. |
| `std::mutex & mutexGuardadoUsuario()` | Gibt den statischen mutex zurück, der die Lese- und Schreibzugriffe auf Dateien im Speicherordner des Benutzers serialisiert. |
| `bool resolverRutaGuardadoUsuario(const char * nombreArchivoRelativo,std::string & rutaOut)` | Validiert einen relativen Dateinamen (nicht leer, ohne `:`, ohne Wurzel, ohne `..`-Segmente und mit mindestens einem echten Segment) und schreibt in `rutaOut` seinen normalisierten Pfad im Speicherverzeichnis des Spiels. Gibt `false` zurück, wenn der Name ungültig ist oder kein Speicherverzeichnis vorhanden ist. |
| `std::mutex & mutexGuardadosEnVuelo()` | Gibt den statischen mutex zurück, der den Zähler der laufenden Speichervorgänge und die Liste der aktiven Callbacks schützt. |
| `std::condition_variable & cvGuardadosEnVuelo()` | Gibt die statische Bedingungsvariable zurück, die benachrichtigt wird, wenn ein asynchroner Speichervorgang endet. |
| `std::size_t & contadorGuardadosEnVuelo()` | Gibt eine Referenz auf den statischen Zähler der laufenden asynchronen Speichervorgänge zurück. |
| `std::vector<std::weak_ptr<EstadoGuardadoUsuario>> & callbacksGuardadoActivos()` | Gibt die statische Liste schwacher Referenzen auf die Speicherzustände mit ausstehendem Callback oder ausstehender Freigabe zurück. |
| `std::atomic<int> & proximoIdGuardadoUsuario()` | Gibt den statischen atomaren Zähler zurück, der den asynchronen Speichervorgängen ids ab 1 zuweist. |
| `void invalidarCallbacksGuardadoDe(const void * dueno)` | Markiert unter mutex die Speichervorgänge des angegebenen Besitzers (alle, wenn `nullptr`) als abgebrochen, entfernt sie aus der Liste und gibt anschließend ihre Daten frei, ohne den Callback aufzurufen; verwirft außerdem abgelaufene Referenzen. |
| `void asegurarHookSoltarGuardado()` | Registriert einmalig in `ScriptRuntime::alSoltarScript` einen Hook, der die Speicher-Callbacks jedes freigegebenen Skripts invalidiert. |
| `int despacharGuardadoUsuarioAsincrono(const char * nombreArchivoRelativo,std::string json,void (* alTerminar)(void * datos,bool ok),void (* liberar)(void * datos),void * datos)` | Reiht im Pool `MotorHilos::compartido()` das atomare Schreiben des JSON in den Benutzerordner ein (oder führt es sofort aus, wenn der Pool keine Arbeit annimmt) und plant nach Abschluss `alTerminar` im Hauptthread im Namen des Skripts ein, sofern nicht abgebrochen wurde. Gibt die ID des Speichervorgangs zurück oder 0, wenn der Pfad ungültig ist, nachdem `alTerminar` mit `false` aufgerufen wurde. |

### [`Behaviour/ScriptGameObjectServiciosEventos.cpp`](../../FunshiEngineGL/src/Behaviour/ScriptGameObjectServiciosEventos.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `EventosScript & busEventos()` | Gibt den globalen Bus `EventosScript` zurück und registriert beim ersten Aufruf in `ScriptRuntime::alSoltarScript` einen Hook, der die Abonnements jeder freigegebenen Skriptinstanz entfernt. |

### [`Behaviour/ScriptGameObjectServiciosInterfaz.cpp`](../../FunshiEngineGL/src/Behaviour/ScriptGameObjectServiciosInterfaz.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `InterfaceComponent * componenteInterfaz(const void * interfaz)` | Interpretiert das opake Handle der Weboberfläche als Zeiger auf `InterfaceComponent`. |
| `bool estaEnBajasPendientesInterfaz(const GameObject * objeto)` | Gibt `true` zurück, wenn das Objekt zur Zerstörung am Ende des Frames markiert ist. Vergleicht Adresse und Handle. |
| `template<typename Extractor> decltype(extraer (* static_cast<GameObject * > (nullptr))) buscarInterfazPriorizandoActivo(const char * nombreObjeto,Extractor && extraer)` | Durchläuft die Szene in Preorder auf der Suche nach nicht zur Zerstörung markierten Objekten mit diesem Namen und wendet `extraer` auf jedes an; gibt das erste nicht-null Ergebnis eines in der Hierarchie aktiven Objekts zurück oder, falls keines vorhanden ist, das erste eines inaktiven. Gibt `nullptr` zurück, wenn keine Szene oder keine Treffer vorhanden sind. |
| `void sincronizarRigidBodiesSubarbol(GameObject * nodo)` | Durchläuft das Objekt und seine Kinder rekursiv und teilt jedem `RigidBody` mit, ob sein Besitzer in der Hierarchie aktiv ist. |
| `GameObject * objetoCanvas(const void * interfaz)` | Interpretiert das opake Handle der nativen Oberfläche als das `GameObject`, das den `Canvas` besitzt. |
| `Canvas * canvasDe(const void * interfaz)` | Gibt die Komponente `Canvas` des Objekts des Handles zurück oder `nullptr`, wenn das Handle null ist oder es sie nicht hat. |
| `GameObject * elementoDe(const void * interfaz,const char * idWidget)` | Gibt das Canvas-Element zurück, dessen Objekt den Namen `idWidget` hat, oder `nullptr`, wenn Handle oder ID null sind oder es nicht existiert. |
| `TextoUI * textoDe(GameObject & elemento,int profundidad=0)` | Gibt das `TextoUI` des Elements zurück oder, falls es keines hat, das des ersten Nachfahren, der eines hat, wobei bis zu 8 Ebenen tief gesucht wird; `nullptr`, wenn keines vorhanden ist. |
| `bool finitos(std::initializer_list<float> valores)` | Gibt `true` zurück, wenn alle Werte der Liste endlich sind. |

### [`Behaviour/ScriptGameObjectServiciosObjetos.cpp`](../../FunshiEngineGL/src/Behaviour/ScriptGameObjectServiciosObjetos.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `std::string nombreLibrePara(const std::string & base)` | Gibt `base` zurück, wenn kein Objekt der Szene und keine ausstehende Erstellung der Skripte diesen Namen verwendet, sonst `base N` mit dem ersten freien N ≥ 1 (dasselbe Ergebnis wie `ClonadorObjetos::nombreLibre`); die belegten Suffixe werden erfasst, ohne die Namen zu kopieren. |
| `std::vector<std::string> nombresTomados()` | Gibt die in der Szene verwendeten Namen sowie die Namen der von Skripten erstellten Objekte zurück, die noch auf ihre Aufnahme in die Szene warten. |
| `bool encolarComponente(GameObject * o,std::unique_ptr<Component> componente)` | Reiht eine Komponente ein, um sie am Ende des Frames dem Objekt hinzuzufügen. Gibt `false` zurück, wenn kein Editor oder keine Szene vorhanden ist, das Objekt nicht zur Szene gehört oder die Komponente null ist. |
| `bool componentePendiente(GameObject * o,bool collider)` | Gibt `true` zurück, wenn für das Objekt bereits ein Collider (bei wahrem `collider`) oder ein `RigidBody` (bei falschem `collider`) in der Warteschlange steht. |

### [`Behaviour/ScriptGameObjectServiciosRed.cpp`](../../FunshiEngineGL/src/Behaviour/ScriptGameObjectServiciosRed.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `RedScripts & red()` | Gibt die globale Instanz `RedScripts` zurück und registriert beim ersten Aufruf in `ScriptRuntime::alSoltarScript` einen Hook, der die Netzwerk-Listener jeder freigegebenen Skriptinstanz entfernt. |
| `bool puertoValido(int puerto)` | Gibt `true` zurück, wenn der Port zwischen 0 und 65535 liegt. |

### [`Behaviour/ScriptGameObjectServiciosTareas.cpp`](../../FunshiEngineGL/src/Behaviour/ScriptGameObjectServiciosTareas.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `TareasScript::Funcion envolver(FuncionC funcion,void * datos)` | Wandelt einen C-Funktionszeiger und seine Daten in eine `TareasScript::Funcion` um, die ihn aufruft; gibt eine leere Funktion zurück, wenn der Zeiger null ist. |

### [`Behaviour/ScriptRuntime.h`](../../FunshiEngineGL/src/Behaviour/ScriptRuntime.h)

#### `class ScriptRuntime`

Statische, sprachunabhängige Fassade des Skriptsystems: wählt das Backend anhand der Dateiendung des Quelltexts (`.cpp`, `.rs`, `.java`, `.kt`), kompiliert und lädt Verhalten, verteilt deren Lebenszyklus und die serialisierten Felder, erkennt Änderungen am Quelltext für das Hot-Reloading und verwaltet die Aufgaben der Skripte sowie die Freigabe dessen, was sie registriert hinterlassen. Verwendet wird sie von `GameScene`, den Skriptkomponenten und der Editoroberfläche.

| Funktion | Beschreibung |
|---|---|
| `static const char * lenguajeDeFuente(const std::string & fuente)` | Gibt die Sprache gemäß der Erweiterung der Quelldatei zurück: `cpp`, `java`, `rust` oder `kotlin`, oder eine leere Zeichenkette, wenn die Erweiterung nicht erkannt wird. |
| `static BackendScript * backendPara(const std::string & lenguaje)` | Gibt das für die Sprache registrierte Backend zurück oder `nullptr`, wenn keines vorhanden ist. |
| `static bool compilarYCargar(const std::string & fuente,const std::string & nombreClase,ComportamientoCargado & salida,std::string & error)` | Kompiliert und lädt den Quelltext mit Standard-Kompilierungsoptionen. Gibt `false` zurück und füllt `error`, wenn dies fehlschlägt. |
| `static bool compilarYCargar(const std::string & fuente,const std::string & nombreClase,ComportamientoCargado & salida,std::string & error,const OpcionesCompilacionScript & opciones,std::string * warningsOut=nullptr)` | Ermittelt die Sprache des Quelltexts und delegiert Kompilierung und Laden der Klasse mit den angegebenen Optionen an deren Backend, wobei die Warnungen in `warningsOut` zurückgegeben werden, sofern es nicht null ist. Gibt `false` zurück und füllt `error`, wenn die Erweiterung nicht erkannt wird, es kein Backend für die Sprache gibt oder die Kompilierung fehlschlägt. |
| `static bool tieneArtefactoVigente(const std::string & fuente,const std::string & nombreClase)` | Gibt `true` zurück, wenn das Backend der Sprache der Quelle ein gültiges kompiliertes Artefakt für diese Klasse hat. |
| `static void descargar(ComportamientoCargado & c)` | Gibt die Aufgaben und Registrierungen der Instanz frei und entlädt sie anschließend mit ihrem Backend; ist kein Backend vorhanden, wird das Verhalten auf seinen leeren Zustand zurückgesetzt. |
| `static void descargar(ComportamientoCargado & c,GameObject * owner)` | Gibt die Aufgaben und Registrierungen der Instanz frei und entlädt sie mit ihrem Backend unter Angabe des besitzenden `GameObject`; ist kein Backend vorhanden, wird das Verhalten auf seinen leeren Zustand zurückgesetzt. |
| `static void llamarInicio(ComportamientoCargado & c,GameObject * owner)` | Ruft `onStart` des Verhaltens über dessen Backend auf, wobei die Instanz als aktueller Besitzer der Aufgaben festgelegt ist. |
| `static void llamarActivar(ComportamientoCargado & c,GameObject * owner)` | Ruft `onEnable` des Verhaltens über dessen Backend auf, wobei die Instanz als aktueller Besitzer festgelegt ist. |
| `static void llamarDesactivar(ComportamientoCargado & c,GameObject * owner)` | Ruft `onDisable` des Verhaltens über dessen Backend auf, wobei die Instanz als aktueller Besitzer festgelegt ist. |
| `static void llamarActualizar(ComportamientoCargado & c,GameObject * owner,float deltaTime)` | Ruft `onUpdate` des Verhaltens mit `deltaTime` über dessen Backend auf, wobei die Instanz als aktueller Besitzer festgelegt ist. |
| `static void llamarDetener(ComportamientoCargado & c,GameObject * owner)` | Ruft `onStop` des Verhaltens über dessen Backend auf, bricht danach seine Aufgaben ab und gibt frei, was es registriert hat (Listener, Abonnements und Speichervorgänge). |
| `static void llamarContacto(ComportamientoCargado & c,GameObject * owner,Collider * propio,Collider * otro,TipoContacto tipo)` | Ruft über das Backend den dem Kontakttyp entsprechenden Kollisions-Callback (Eintritt, Verbleib oder Austritt) auf, wobei die Instanz als aktueller Besitzer festgelegt ist. |
| `static void inyectar(ComportamientoCargado & c,const std::vector<ReflejoScripts::ValorCampo> & valores)` | Schreibt die Werte der serialisierten Felder über das Backend der Sprache in die Instanz. |
| `static std::vector<ReflejoScripts::ValorCampo> extraer(ComportamientoCargado & c)` | Liest über das Backend die Werte der serialisierten Felder aus der Instanz; leer, wenn kein Backend vorhanden ist. |
| `static bool cambioElFuente(const ComportamientoCargado & c)` | Gibt `true` zurück, wenn das Änderungsdatum des Quelltexts auf der Festplatte von dem bei der Kompilierung registrierten abweicht; stets `false` unter Android, bei deaktiviertem Hot-Reloading oder für nicht geladene, vorkompilierte oder quelltextlose Verhalten. |
| `static void setHotReloadHabilitado(bool habilitado)` | Aktiviert oder deaktiviert atomar die Erkennung von Quelltextänderungen für das Hot-Reload. |
| `static bool hotReloadHabilitado()` | Gibt zurück, ob das Hot-Reloading aktiviert ist. |
| `static void apagarScripts()` | Bricht alle Skriptaufgaben ab, gibt alle Registrierungen frei und fährt die JVM herunter, falls sie gestartet ist; muss nach dem Entladen aller Verhalten aufgerufen werden. |
| `static TareasScript & tareas()` | Gibt die einzige Instanz von `TareasScript` zurück, die die Aufgaben aller Skripte verwaltet. |
| `static void alSoltarScript(std::function<void (const void * instancia)> funcion)` | Registriert eine Funktion, die beim Stoppen oder Entladen einer Skriptinstanz mit dieser und beim Herunterfahren des Skriptsystems mit `nullptr` aufgerufen wird; ignoriert leere Funktionen. |
| `static EstadoHerramientas estadoHerramientas()` | Fragt die Backends ab und gibt einen `EstadoHerramientas` mit den Pfaden und der Verfügbarkeit des C++- und Rust-Compilers und, falls die Engine JVM-Unterstützung hat, von Java und Kotlin sowie dem Cache-Ordner zurück. |

#### `struct ScriptRuntime::ResultadoCarga`

Ergebnis der Kompilierung eines Skripts für die Statusleiste des Editors: Name, ob sie erfolgreich war, und Meldung.

#### `struct ScriptRuntime::EstadoHerramientas`

Zustand der externen Kompilierwerkzeuge für die Statusleiste des Editors: Pfade des C++-Compilers, von `javac`, `libjvm`, `rustc`, `cargo`, `kotlinc` und der Kotlin-Standardbibliothek, Kennzeichen für Unterstützung und Verfügbarkeit jeder Sprache, ob die JVM gestartet ist, und der Cache-Ordner. Ein leeres Feld bedeutet, dass es nicht erkannt wurde.

### [`Behaviour/ScriptRuntime.cpp`](../../FunshiEngineGL/src/Behaviour/ScriptRuntime.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `std::map<std::string,std::unique_ptr<BackendScript>> & backendRegistro()` | Gibt das statische, nach Sprache indizierte Register der Skript-Backends zurück; erzeugt beim ersten Aufruf die für `cpp` und `rust` und, falls die Engine mit `FUNSHI_JAVA` kompiliert wurde, auch die für `java` und `kotlin`. |
| `std::string mtimeDe(const std::string & ruta)` | Gibt das Datum der letzten Änderung von `ruta` als Text zurück (Zählerstand der Dateisystemuhr) oder eine leere Zeichenkette, wenn es nicht gelesen werden kann. |
| `std::vector<std::function<void (const void *)>> & funcionesAlSoltar()` | Gibt die statische Liste der mit `alSoltarScript` registrierten Funktionen zurück. |
| `void soltarScript(TareasScript & tareas,const void * instancia)` | Bricht die Aufgaben der angegebenen Skriptinstanz ab (alle, wenn `nullptr`) und wartet auf sie und ruft anschließend jede mit `alSoltarScript` registrierte Funktion auf, um freizugeben, was das Skript registriert hinterlassen hat. |

### [`Behaviour/ScriptServiciosEscenas.h`](../../FunshiEngineGL/src/Behaviour/ScriptServiciosEscenas.h)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `int serviciosEscenaSuscribir(int aviso,void (* oyente)(void * datos,const AvisoEscenaScript * aviso),void (* liberar)(void * datos),void * datos)` | Registriert im Namen des laufenden Skripts einen C-Listener für den Szenenhinweis 1 (Laden) oder 2 (Entladen), der eine mit den Szenennamen befüllte `AvisoEscenaScript` erhält. Gibt die ID zurück oder 0, wenn der Listener null oder der Hinweis ungültig ist; in diesem Fall wird `liberar` aufgerufen. |
| `bool serviciosEscenaDesuscribir(int id)` | Entfernt den Szenen-Listener mit dieser ID. Gibt `false` zurück, wenn er nicht existierte. |
| `bool serviciosRedCambiarEscenaParaTodos(const char * nombre)` | Fordert `RedScripts` auf, den Server zusammen mit allen Spielern zur angegebenen Szene wechseln zu lassen. Gibt `false` zurück, wenn es kein Server ist, die Szene nicht existiert oder ein vorheriger Wechsel läuft. |
| `bool serviciosPartidaFijarNumero(const char * clave,double valor)` | Speichert eine Zahl im Schlüssel der globalen Spielstanddaten. Gibt `false` zurück, wenn der Schlüssel ungültig ist. |
| `bool serviciosPartidaFijarTexto(const char * clave,const char * valor)` | Speichert einen Text im Schlüssel der globalen Spielstanddaten (ein Nullwert wird als leerer Text gespeichert). Gibt `false` zurück, wenn er abgelehnt wird. |
| `bool serviciosPartidaFijarLogico(const char * clave,bool valor)` | Speichert einen booleschen Wert im Schlüssel der globalen Spielstanddaten. Gibt `false` zurück, wenn er abgelehnt wird. |
| `bool serviciosPartidaFijarJson(const char * clave,const char * valorJson)` | Speichert im Schlüssel den durch den JSON-Text beschriebenen Wert. Gibt `false` zurück, wenn der Text null oder kein gültiges JSON ist oder der Schlüssel abgelehnt wird. |
| `int serviciosPartidaTipo(const char * clave)` | Gibt den Typ des Wertes des Schlüssels als Ganzzahl zurück: 0 existiert nicht, 1 Zahl, 2 Text, 3 boolesch, 4 JSON. |
| `double serviciosPartidaNumero(const char * clave,double porDefecto)` | Gibt die Zahl des Schlüssels zurück oder `porDefecto`, wenn er nicht existiert oder einen anderen Typ hat. |
| `const char * serviciosPartidaTexto(const char * clave)` | Gibt den Text des Schlüssels in einem Puffer zurück, der bis zum nächsten Aufruf gültig ist, der Text zurückgibt, oder `nullptr`, wenn der Schlüssel nicht existiert oder kein Text ist. |
| `bool serviciosPartidaLogico(const char * clave,bool porDefecto)` | Gibt den booleschen Wert des Schlüssels zurück oder `porDefecto`, wenn er nicht existiert oder einen anderen Typ hat. |
| `const char * serviciosPartidaJson(const char * clave)` | Gibt den Wert des Schlüssels als JSON serialisiert in einem temporären Puffer zurück oder `nullptr`, wenn der Schlüssel nicht existiert. |
| `bool serviciosPartidaBorrar(const char * clave)` | Löscht den Schlüssel aus den Spielstanddaten. Gibt `false` zurück, wenn er nicht existierte. |
| `void serviciosPartidaLimpiar()` | Löscht alle Spielstanddaten. |
| `int serviciosPartidaCantidad()` | Gibt die Anzahl der Schlüssel der Spielstanddaten zurück. |
| `const char * serviciosPartidaClave(int indice)` | Gibt den Schlüssel an der angegebenen Position der alphabetischen Reihenfolge in einem temporären Puffer zurück oder `nullptr`, wenn der Index außerhalb des Bereichs liegt; jeder Aufruf berechnet die Schlüsselliste neu. |
| `bool serviciosPartidaGuardar(const char * ruta)` | Speichert alle Spielstanddaten atomar als JSON unter dem gegebenen Pfad. Gibt `false` zurück, wenn dies fehlschlägt. |
| `bool serviciosPartidaCargar(const char * ruta)` | Ersetzt die Spielstanddaten durch die der angegebenen JSON-Datei; schlägt dies fehl, wird nichts geändert und `false` zurückgegeben. |
| `const char * serviciosDirectorioGuardado()` | Gibt das portable Speicherverzeichnis des Spiels in einem temporären Puffer zurück, der bis zum nächsten Aufruf gültig ist, der Text zurückgibt. |
| `bool serviciosPartidaGuardarEnUsuario(const char * nombreArchivoRelativo)` | Serialisiert alle Spielstanddaten und schreibt sie atomar in die angegebene relative Datei im Speicherordner, unter dem Speicher-Mutex. Gibt `false` zurück, wenn der Pfad ungültig ist oder das Schreiben fehlschlägt. |
| `bool serviciosPartidaCargarDeUsuario(const char * nombreArchivoRelativo)` | Ersetzt die Spielstanddaten durch die der angegebenen relativen Datei im Speicherordner, unter dem Speicher-Mutex. Gibt `false` zurück, wenn der Pfad ungültig ist oder das Laden fehlschlägt. |
| `int serviciosPartidaGuardarEnUsuarioAsincrono(const char * nombreArchivoRelativo,void (* alTerminar)(void * datos,bool ok),void (* liberar)(void * datos),void * datos)` | Serialisiert alle Spielstanddaten im aufrufenden Thread und veranlasst ihr asynchrones Schreiben in den Benutzerordner. Gibt die ID des Speichervorgangs zurück oder 0, wenn der Pfad ungültig ist. |
| `bool serviciosPartidaGuardarEnUsuarioPorPrefijo(const char * nombreArchivoRelativo,const char * prefijo)` | Schreibt atomar nur die Schlüssel, die mit `prefijo` beginnen (alle, wenn es null oder leer ist), in den Benutzerordner. Gibt `false` zurück, wenn der Pfad ungültig ist oder das Schreiben fehlschlägt. |
| `int serviciosPartidaGuardarEnUsuarioPorPrefijoAsincrono(const char * nombreArchivoRelativo,const char * prefijo,void (* alTerminar)(void * datos,bool ok),void (* liberar)(void * datos),void * datos)` | Serialisiert die Schlüssel, die mit `prefijo` beginnen, und veranlasst ihr asynchrones Schreiben in den Benutzerordner. Gibt die ID des Speichervorgangs zurück oder 0, wenn der Pfad ungültig ist. |
| `bool serviciosPartidaCargarDeUsuarioOpciones(const char * nombreArchivoRelativo,bool mezclar)` | Lädt die Spielstanddaten aus der relativen Datei im Benutzerordner und ersetzt sie oder führt sie mit `mezclar` zusammen. Gibt `false` zurück, wenn der Pfad ungültig ist oder das Laden fehlschlägt. |
| `std::uint64_t serviciosPartidaSuscribirCambio(const char * claveOPrefijo,bool esPrefijo,void (* cb)(void * datos,const char * clave),void (* liberar)(void * datos),void * datos)` | Registriert im Namen des laufenden Skripts einen C-Callback, der mit dem Schlüssel aufgerufen wird, wenn sich der exakte Schlüssel oder einer mit dem gegebenen Präfix ändert; der erste Aufruf installiert den Hook, der die Listener beim Entladen eines Skripts entfernt. Gibt die ID zurück oder 0, wenn Schlüssel oder Callback null sind (wobei `liberar` aufgerufen wird). |
| `bool serviciosPartidaDesuscribirCambio(std::uint64_t id)` | Entfernt das Abonnement für Spielstandänderungen mit dieser ID. Gibt `false` zurück, wenn es nicht existierte. |

### [`Behaviour/ScriptServiciosEventos.h`](../../FunshiEngineGL/src/Behaviour/ScriptServiciosEventos.h)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `std::int64_t serviciosEventoSuscribir(const FiltroEventoScriptC * filtro,void (* oyente)(void * datos,const EventoScriptC * evento),void (* liberar)(void * datos),void * datos)` | Wandelt den C-Filter in `EventosScript::Filtro` um und registriert im Namen des laufenden Skripts einen C-Listener, der jedes in `EventoScriptC` übersetzte Ereignis erhält. Gibt die ID des Abonnements zurück oder 0, wenn Listener oder Filter null sind oder der Ereignisname fehlt (wobei `liberar` aufgerufen wird). |
| `bool serviciosEventoDesuscribir(std::int64_t id)` | Entfernt das Ereignisabonnement mit dieser ID. Gibt `false` zurück, wenn es nicht existierte. |
| `bool serviciosEventoPublicar(const char * nombre,const char * datos,void * emisor)` | Veröffentlicht synchron ein benutzerdefiniertes Ereignis mit der gegebenen Textnutzlast und dem gegebenen Sender. Gibt `false` zurück, wenn der Name leer ist oder es sich um ein reserviertes Ereignis der Engine handelt. |
| `bool serviciosEventoEsDelMotor(const char * nombre)` | Gibt `true` zurück, wenn der Name einem reservierten Ereignis der Engine entspricht. |
| `int serviciosEventoCantidadSuscriptores(const char * nombre)` | Gibt die Anzahl der Abonnements für das angegebene Ereignis zurück oder die Gesamtzahl, wenn der Name null oder leer ist. |

### [`Behaviour/ScriptServiciosRed.h`](../../FunshiEngineGL/src/Behaviour/ScriptServiciosRed.h)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `bool serviciosRedIniciarHost(int puerto,int maxClientes)` | Startet einen Server ohne Passwort auf dem gegebenen Port mit der angegebenen maximalen Anzahl von Clients. Gibt `false` zurück, wenn der Port außerhalb von 0 bis 65535 liegt oder er nicht gestartet werden konnte. |
| `bool serviciosRedConectar(const char * ip,int puerto)` | Startet eine Verbindung als Client zur gegebenen IP und zum gegebenen Port ohne Passwort. Gibt `false` zurück, wenn die IP leer ist, der Port nicht zwischen 1 und 65535 liegt oder sie nicht gestartet werden konnte. |
| `void serviciosRedCerrar()` | Schließt die aktuelle Netzwerksitzung, ob Server oder Client. |
| `int serviciosRedEstado()` | Gibt den Netzwerkzustand zurück: 0 getrennt, 1 Server, 2 verbindend, 3 verbunden. |
| `int serviciosRedMiPeerId()` | Gibt die eigene Spieler-ID zurück: 0 der Server, 1 oder mehr ein Client, -1 ohne Verbindung. |
| `int serviciosRedCantidadPeers()` | Gibt die Anzahl der verbundenen Peers zurück. |
| `bool serviciosRedEnviar(int peerDestino,const void * datos,int tam,bool confiable)` | Sendet lose Bytes an den angegebenen Peer (-1: vom Server an alle oder vom Client an den Server), zuverlässig oder nicht. Gibt `false` zurück, wenn sie nicht gesendet werden konnten. |
| `int serviciosRedRecibir(int * outPeerId,void * buffer,int maxTam)` | Entnimmt die nächste Nachricht mit losen Bytes, schreibt den sendenden Peer und kopiert die Daten in `buffer`. Gibt die gelesenen Bytes zurück, 0, wenn keine Nachrichten vorhanden sind, oder die benötigte Größe als negativen Wert, wenn der Puffer null oder zu klein ist (die Nachricht bleibt in der Warteschlange). |
| `bool serviciosRedIniciarServidor(int puerto,int maxJugadores,const char * clave,unsigned idJuego,const char * ipEscucha,bool jugadorLocal)` | Startet einen Spielserver mit Port, maximaler Spielerzahl, Passwort, `idJuego`, Lausch-IP und der Angabe, ob ein lokaler Spieler vorhanden ist. Gibt `false` zurück, wenn der Port außerhalb von 0 bis 65535 liegt oder er nicht gestartet werden konnte. |
| `bool serviciosRedConectarA(const char * direccion,int puerto,const char * clave,const char * datosEntrada,unsigned idJuego)` | Startet eine Spielverbindung als Client zur Adresse (IP oder Name) mit Passwort, Eingabetext und `idJuego`; das Ergebnis kommt über die Verbindungshinweise. Gibt `false` zurück, wenn die Adresse leer ist oder sie nicht gestartet werden konnte. |
| `bool serviciosRedExpulsar(int jugador)` | Wirft vom Server aus den angegebenen Spieler hinaus. Gibt `false` zurück, wenn es nicht möglich war. |
| `int serviciosRedJugadores(int * salida,int maxCantidad)` | Kopiert in `salida` bis zu `maxCantidad` IDs der Spieler des Spiels und gibt die Gesamtzahl zurück, auch wenn sie diesen Wert übersteigt. |
| `float serviciosRedPing(int jugador)` | Gibt die Round-Trip-Zeit in Millisekunden mit dem angegebenen Spieler zurück oder -1, wenn sie nicht bekannt ist. |
| `float serviciosRedPerdida(int jugador)` | Gibt den Anteil verlorener Pakete (0 bis 1) mit dem angegebenen Spieler zurück. |
| `int serviciosRedUltimoMotivo()` | Gibt den Grund der letzten Trennung oder des letzten Fehlers als Ganzzahl zurück (0 keiner). |
| `bool serviciosRedEnviarMensaje(int destino,const char * tipo,const void * datos,int tam,int canal)` | Sendet eine typisierte Nachricht an das angegebene Ziel über Kanal 0 (unzuverlässig), 1 (zuverlässig) oder 2 (geordnet). Gibt `false` zurück, wenn der Typ null ist, Kanal oder Größe ungültig sind, die Daten fehlen oder das Senden fehlschlägt. |
| `int serviciosRedRecibirMensaje(int * outJugador,char * outTipo,int maxTipo,int * outCanal,void * buffer,int maxTam,int * outTam)` | Prüft die nächste Nachricht, die kein Listener übernommen hat, schreibt Spieler, Typ (auf `maxTipo` gekürzt), Kanal und Größe und kopiert die Daten in `buffer`. Gibt 1 zurück, wenn eine Nachricht entnommen wurde, 0, wenn keine vorhanden ist, oder -1, wenn der Puffer null oder zu klein ist; in diesem Fall bleibt die Nachricht in der Warteschlange. |
| `int serviciosRedSuscribir(int aviso,const char * tipo,void (* oyente)(void * datos,AvisoRedScript * aviso),void (* liberar)(void * datos),void * datos)` | Registriert im Namen des laufenden Skripts einen C-Listener für den Netzwerkhinweis 1 bis 8 (mit Typfilter für die Nachrichten), der eine `AvisoRedScript` erhält; der vom Listener hinterlassene Wert von `aceptar` wird an das Netzwerk zurückgegeben. Gibt die ID zurück oder 0, wenn der Listener null oder der Hinweis ungültig ist (wobei `liberar` aufgerufen wird). |
| `bool serviciosRedDesuscribir(int id)` | Entfernt den Netzwerk-Listener mit dieser ID. Gibt `false` zurück, wenn er nicht existierte. |

### [`Behaviour/ScriptServiciosTareas.h`](../../FunshiEngineGL/src/Behaviour/ScriptServiciosTareas.h)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `int serviciosTareaEnSegundoPlano(void (* trabajo)(void *),void (* alTerminar)(void *),void (* liberar)(void *),void * datos)` | Reiht in `ScriptRuntime::tareas()` im Namen des laufenden Skripts eine C-Arbeit für einen Worker-Thread ein, mit ihrem optionalen `alTerminar` im Hauptthread und ihrem `liberar`. Gibt die ID der Aufgabe zurück oder 0, wenn es nicht möglich war. |
| `int serviciosTareaEnHiloPrincipal(void (* funcion)(void *),void (* liberar)(void *),void * datos)` | Reiht im Namen des laufenden Skripts eine C-Funktion zur Ausführung im Hauptthread vor dem nächsten `onUpdate` ein; kann von jedem Thread aus aufgerufen werden. Gibt die ID der Aufgabe zurück oder 0, wenn es nicht möglich war. |
| `int serviciosTareaDespues(float segundos,void (* funcion)(void *),void (* liberar)(void *),void * datos)` | Plant im Namen des laufenden Skripts eine C-Funktion zur Ausführung im Hauptthread nach den angegebenen Spielsekunden. Gibt die ID der Aufgabe zurück oder 0, wenn es nicht möglich war. |
| `bool serviciosTareaCancelar(int id)` | Bricht die Aufgabe mit dieser ID ab. Gibt `true` zurück, wenn sie noch nicht abgeschlossen war; eine bereits laufende Arbeit wird beendet, und ihr `alTerminar` wird nicht aufgerufen. |
| `bool serviciosTareaCancelada()` | Gibt zurück, ob die im aktuellen Thread ausgeführte Aufgabe abgebrochen wurde. |
| `bool serviciosEsHiloPrincipal()` | Gibt `true` zurück, wenn die Ausführung im Hauptthread erfolgt oder dieser noch nicht festgelegt wurde. |
| `bool enHiloPrincipalScript(const char * servicio)` | Gibt `true` zurück, wenn im Hauptthread ausgeführt wird oder dieser noch nicht festgelegt wurde; in einem anderen Thread wird `false` zurückgegeben und pro Dienstname eine einzige, durch einen mutex geschützte Warnung in `std::cerr` geschrieben. |

## Behaviour/Backends

Skriptsprachen-Backends der Engine. Jedes Backend implementiert `BackendScript` für C++, Java, Kotlin oder Rust: Kompiliert die Quelle des Skripts mit dem entsprechenden Werkzeug, verwaltet einen Artefakt-Cache, lädt das Ergebnis (dynamische Bibliothek oder Klasse in einer eingebetteten JVM) und ruft die Callbacks des Verhaltens auf. Enthält außerdem die Erkennung von Toolchains (JDK, Kotlin, Rust, Visual Studio), die Zusammenstellung von Kompilierbefehlen und die nativen JNI-Funktionen, die die API der Engine für JVM-Skripte bereitstellen.

### [`Behaviour/Backends/BackendCpp.h`](../../FunshiEngineGL/src/Behaviour/Backends/BackendCpp.h)

#### `class BackendCpp`

Backend für C++-Skripte: kompiliert die `.cpp` mit dem Compiler der Engine zu einer gemeinsam genutzten Bibliothek, legt sie in einem Cache ab, der nach dem Hash des Quelltexts und seiner Header geordnet ist, lädt sie mit `dlopen`/`LoadLibrary` und instanziiert das `IScriptBehaviour` über die exportierte Fabrik. Verwendet außerdem vorkompilierte Artefakte aus dem Manifest und unter Android die im APK gepackten Bibliotheken.

| Funktion | Beschreibung |
|---|---|
| `const char * lenguaje() const override` | Gibt `cpp` zurück. |
| `bool compilarYCargar(const std::string & fuente,const std::string & nombreClase,ComportamientoCargado & salida,std::string & error) override` | Ruft `compilarYCargarConOpciones` mit Standardoptionen und ohne Warnungsausgabe auf. |
| `bool compilarYCargarConOpciones(const std::string & fuente,const std::string & nombreClase,ComportamientoCargado & salida,std::string & error,const OpcionesCompilacionScript & opciones,std::string * warningsOut=nullptr) override` | Beschafft die Bibliothek des Skripts (vorkompiliert, aus dem Cache oder durch Kompilieren in einem temporären Ordner unter einem mutex pro Artefakt), lädt sie, instanziiert das Verhalten mit der exportierten Factory, verbindet die API- und Diensttabelle damit und füllt `salida`. Gibt `false` mit der Meldung in `error` zurück, wenn der Quelltext oder die Header fehlen, die Kompilierung fehlschlägt oder die Bibliothek bzw. ihre Factory nicht geladen werden kann. |
| `bool tieneArtefactoVigente(const std::string & fuente,const std::string & nombreClase) const override` | Gibt `true` zurück, wenn im Manifest ein vorkompiliertes Artefakt oder im Cache eine nicht leere Bibliothek für die aktuelle Version der Quelle vorhanden ist; unter Android wird immer `true` zurückgegeben. |
| `void descargar(ComportamientoCargado & comportamiento) override` | Entlädt das Verhalten ohne besitzendes Objekt, also ohne `onStop` aufzurufen. |
| `void descargar(ComportamientoCargado & comportamiento,GameObject * owner) override` | Ist ein Besitzer vorhanden, wird `onStop` aufgerufen, die Instanz zerstört, `comportamiento` vor dem Schließen der Bibliothek zurückgesetzt und, wenn sie nicht vorkompiliert ist, die Bibliothek geschlossen und das Entladen im Artefakt-Cache registriert. |
| `void llamarInicio(ComportamientoCargado & comportamiento,GameObject * owner) override` | Ruft `onStart` der Instanz geschützt gegen Ausnahmen auf. |
| `void llamarActivar(ComportamientoCargado & comportamiento,GameObject * owner) override` | Ruft `onEnable` der Instanz geschützt gegen Ausnahmen auf. |
| `void llamarDesactivar(ComportamientoCargado & comportamiento,GameObject * owner) override` | Ruft `onDisable` der Instanz geschützt gegen Ausnahmen auf. |
| `void llamarActualizar(ComportamientoCargado & comportamiento,GameObject * owner,float deltaTime) override` | Ruft `onUpdate` der Instanz mit `deltaTime` geschützt gegen Ausnahmen auf. |
| `void llamarDetener(ComportamientoCargado & comportamiento,GameObject * owner) override` | Ruft `onStop` der Instanz geschützt gegen Ausnahmen auf. |
| `void llamarContacto(ComportamientoCargado & comportamiento,GameObject * owner,Collider * propio,Collider * otro,TipoContacto tipo) override` | Ruft je nach `tipo` `onCollisionEnter`, `onCollisionStay` oder `onCollisionExit` geschützt gegen Ausnahmen auf; bewirkt nichts, wenn das Verhalten ungültig ist oder bereits fehlgeschlagen ist. |
| `static std::string hashBaseArtefacto(const std::string & fuente)` | Gibt hexadezimal den 64-Bit-FNV-1a-Hash des kanonischen Pfads der Quelldatei, des Compilers, seiner Flags und der Version der Skript-Runtime zurück. |
| `static std::string artefacto(const std::string & fuente,const std::string & hashBase)` | Gibt den Pfad des Artefakts im Cache-Ordner zurück, gebildet aus `hashBase` und dem Versionsfingerabdruck des Quelltexts und seiner Engine-Includes (berechnet mit `huellaVersionFuenteMemo`), mit der Bibliotheksendung der Plattform. |
| `static std::string compiladorRuta()` | Gibt den für die Skripte verwendeten C++-Compiler zurück, um ihn in der Statusleiste des Editors anzuzeigen. |
| `static std::string cacheDir()` | Gibt den Cache-Ordner für Skriptartefakte zurück. |

### [`Behaviour/Backends/BackendCpp.cpp`](../../FunshiEngineGL/src/Behaviour/Backends/BackendCpp.cpp)

#### `struct BackendCpp::compilarYCargarConOpciones::ModuloPrecompilado`

Eintrag des statischen Caches bereits geladener vorkompilierter Bibliotheken innerhalb von `compilarYCargarConOpciones`: das Handle der Bibliothek und ihre Fabrikfunktion.

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `const char * nombreFabrica()` | Gibt den Namen des Factory-Symbols zurück, das die kompilierte Bibliothek eines C++-Skripts exportiert (`FUNSHI_SYM_CREAR`). |
| `void registrarFalloCallback(ComportamientoCargado & comportamiento,const char * callback,const std::string & detalle)` | Markiert das Verhalten als zur Laufzeit fehlgeschlagen, speichert den Namen des Callbacks und das Detail und registriert ein Diagnoseereignis der Stufe Fehler `SCRIPT_CALLBACK_FAILED`. Registriert nur den ersten Fehler und wirft keine Ausnahmen. |
| `template<typename Funcion> void invocarCallback(ComportamientoCargado & comportamiento,const char * callback,Funcion && funcion)` | Führt `funcion` aus, wenn das Verhalten gültig ist und keinen vorherigen Fehler hat; fängt jede Ausnahme ab und protokolliert sie mit `registrarFalloCallback`, sodass das Verhalten keine Callbacks mehr erhält. |
| `std::string compilador()` | Gibt den C++-Compiler für Skripte zurück: den aus der Umgebungsvariable `FUNSHI_CXX`, falls definiert (mit einer Warnung in `std::cerr`, wenn der Pfad nicht existiert), oder den von `CompilacionCpp::elegirCompilador` anhand des Engine-Compilers und des Vorhandenseins von Visual Studio gewählten. |
| `std::string directorioSrcMotor()` | Gibt den Header-Ordner der Engine zum Kompilieren von Skripten zurück, aufgelöst mit `RutaCabecerasScript::resolver` anhand von `FUNSHI_SRC_DIR` (Umgebung oder Kompilierzeitwert) und dem Verzeichnis der ausführbaren Datei; kann eine leere Zeichenkette zurückgeben, wenn er nicht gefunden wird. |
| `std::string directorioCache()` | Gibt den Cache-Ordner der Skriptartefakte zurück: `funshi_scripts` innerhalb von `TEMP` unter Windows bzw. von `TMPDIR` (oder `/tmp`) auf anderen Systemen. |
| `std::string mtimeDe(const std::string & ruta)` | Gibt das Datum der letzten Änderung der Datei als Text zurück oder eine leere Zeichenkette, wenn es nicht gelesen werden kann. |
| `bool artefactoDisponible(const std::string & artefactoPath)` | Gibt `true` zurück, wenn der Pfad eine reguläre Datei mit einer Größe größer null ist. |

### [`Behaviour/Backends/BackendJava.h`](../../FunshiEngineGL/src/Behaviour/Backends/BackendJava.h)

#### `class BackendJava`

Backend für Java-Skripte: kompiliert die `.java` mit `javac` zusammen mit dem eingebetteten SDK in einen zwischengespeicherten Klassenordner und führt das Verhalten per JNI auf einer dynamisch geladenen (`libjvm`/`jvm.dll`) oder übernommenen (ART unter Android) JVM aus. Jedes Verhalten wird mit einem eigenen Klassenlader geladen, und die serialisierbaren Felder werden per JNI-Reflexion gelesen und geschrieben.

| Funktion | Beschreibung |
|---|---|
| `const char * lenguaje() const override` | Gibt `java` zurück. |
| `bool compilarYCargar(const std::string & fuente,const std::string & nombreClase,ComportamientoCargado & salida,std::string & error) override` | Verwendet die vorkompilierte Klasse aus dem Manifest, falls vorhanden; andernfalls wird das kompilierte SDK sichergestellt, der Quelltext mit `javac` neu kompiliert, wenn die kompilierte Klasse fehlt oder älter als der Quelltext ist, und die Klasse in `salida` geladen. Gibt `false` mit der Meldung in `error` zurück, wenn der Quelltext oder `javac` fehlt, die Kompilierung fehlschlägt oder das Laden in die JVM fehlschlägt. |
| `void descargar(ComportamientoCargado & comportamiento) override` | Entlädt das Verhalten ohne besitzendes Objekt, also ohne `detener` aufzurufen. |
| `void descargar(ComportamientoCargado & comportamiento,GameObject * owner) override` | Ist ein Besitzer vorhanden, wird `detener` in der Java-Instanz aufgerufen, die globalen Referenzen auf Instanz, Klasse und Loader freigegeben, das `DatosJava` zerstört und `comportamiento` zurückgesetzt. |
| `void llamarInicio(ComportamientoCargado & comportamiento,GameObject * owner) override` | Ruft `iniciar(long)` der Java-Instanz mit dem Handle des Besitzers auf und protokolliert jede Java-Ausnahme als Runtime-Fehler. |
| `void llamarActivar(ComportamientoCargado & comportamiento,GameObject * owner) override` | Ruft `alActivar(long)` der Java-Instanz auf, sofern die Klasse es definiert; jede Ausnahme wird als Runtime-Fehler protokolliert. |
| `void llamarDesactivar(ComportamientoCargado & comportamiento,GameObject * owner) override` | Ruft `alDesactivar(long)` der Java-Instanz auf, sofern die Klasse es definiert; jede Ausnahme wird als Runtime-Fehler protokolliert. |
| `void llamarActualizar(ComportamientoCargado & comportamiento,GameObject * owner,float deltaTime) override` | Ruft `actualizar(long, double)` der Java-Instanz mit dem Handle des Besitzers und `deltaTime` auf; jede Ausnahme wird als Runtime-Fehler protokolliert. |
| `void llamarDetener(ComportamientoCargado & comportamiento,GameObject * owner) override` | Ruft `detener(long)` der Java-Instanz auf; jede Ausnahme wird als Runtime-Fehler protokolliert. |
| `void llamarContacto(ComportamientoCargado & comportamiento,GameObject * owner,Collider * propio,Collider * otro,TipoContacto tipo) override` | Ruft je nach `tipo` `colisionInicio`, `colisionPersistencia` oder `colisionFin` mit den Handles des Besitzers und beider Collider auf; jede Ausnahme wird als Runtime-Fehler protokolliert. |
| `void inyectar(ComportamientoCargado & comportamiento,const std::vector<ReflejoScripts::ValorCampo> & valores) override` | Schreibt per JNI die nach Namen zugeordneten Werte gemäß ihrem Typ in die Felder der Java-Instanz; Felder vom Objekttyp werden nach Namen in ein Handle von `GameObject` aufgelöst. Felder ohne Wert werden nicht verändert. |
| `std::vector<ReflejoScripts::ValorCampo> extraer(ComportamientoCargado & comportamiento) override` | Liest über JNI die serialisierbaren Felder der Java-Instanz und gibt ihre Werte zurück; Felder vom Objekttyp werden als Name des referenzierten `GameObject` zurückgegeben. |
| `static std::string javacRuta()` | Gibt den Pfad von `javac` zurück, den das Backend verwendet. |
| `static std::string libjvmRuta()` | Gibt den zur Laufzeit aufgelösten Pfad der JVM-Bibliothek zurück. |
| `static bool jvmArrancada()` | Gibt zurück, ob die JVM bereits gestartet oder übernommen ist. |
| `static std::string cacheDir()` | Gibt den Cache-Ordner der Java-Skripte zurück. |
| `static bool adoptarJvmExterna(void * javaVm)` | Übernimmt eine bereits initialisierte `JavaVM*` (zum Beispiel ART unter Android) und hängt bei Bedarf den aktuellen Thread an, ohne `libjvm` zu laden. Gibt `false` zurück, wenn der Zeiger null ist oder die JNI-Umgebung nicht ermittelt werden kann. |
| `static void apagarJvm()` | Gibt den Klassen-Cache frei und zerstört die JVM, falls sie eigen ist, mit `DestroyJavaVM`; ist sie extern, wird sie nur vergessen. Muss von dem Thread aufgerufen werden, der die JVM erzeugt hat, und nach dem Entladen aller Skripte. |

### [`Behaviour/Backends/BackendJavaCiclo.cpp`](../../FunshiEngineGL/src/Behaviour/Backends/BackendJavaCiclo.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `void informarExcepcion(ComportamientoCargado & comportamiento,JNIEnv * env,const char * operacion)` | Liegt eine unbehandelte Java-Ausnahme vor, wird sie gelöscht und, wenn es der erste Fehler des Verhaltens ist, dieses mit einem Runtime-Fehler markiert, die Operation und das Detail gespeichert und ein Diagnoseereignis `SCRIPT_CALLBACK_FAILED` protokolliert. |

### [`Behaviour/Backends/BackendJavaCompilacion.cpp`](../../FunshiEngineGL/src/Behaviour/Backends/BackendJavaCompilacion.cpp)

#### `struct (anonym)::CacheClaseJvm`

Eintrag des Caches geladener Java-Klassen: globale Referenzen auf den Klassenlader und die Klasse sowie die `jmethodID` des Konstruktors und der Lebenszyklus- und Kollisions-Callbacks.

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `std::vector<std::string> rutasSdkRed(const std::string & sdkDir)` | Gibt die Pfade innerhalb von `sdkDir` der Quelltexte des Java-SDK für Netzwerk, Szenen, Spielstanddaten und Ereignisse zurück (`Red.java`, `Escena.java`, `Partida.java`, `Eventos.java` und andere). |
| `std::string firmarCaracter(const std::string & tipo)` | Gibt den JNI-Typdeskriptor für einen unterstützten Java-Typnamen zurück (`int`, `long`, `float`, `double`, `boolean`, `java.lang.String`) oder eine leere Zeichenkette, wenn er nicht unterstützt wird. |
| `ReflejoScripts::TagTipo etiquetaDeTipo(const std::string & tipo)` | Gibt das Tag des serialisierbaren Feldtyps für einen Java-Typ zurück: `long` wird als Referenz auf `GameObject` (`Objeto`) interpretiert und jeder nicht numerische und nicht logische Typ als `Texto`. |
| `std::string leerArchivo(const std::string & ruta)` | Gibt den vollständigen Inhalt der Datei zurück oder eine leere Zeichenkette, wenn sie nicht geöffnet werden kann. |
| `void escribirSiCambia(const std::string & ruta,const std::string & contenido)` | Schreibt `contenido` nach `ruta` und erstellt die nötigen Ordner, jedoch nur, wenn die Datei nicht existiert oder ihr Inhalt abweicht. |
| `std::unordered_map<std::string,CacheClaseJvm> & mapaCacheClasesJvm()` | Gibt die statische Zuordnung der geladenen Java-Klassen zurück, indiziert nach Klassenordner, Klassenname und Datum der Quelldatei. |

### [`Behaviour/Backends/BackendJavaDetalle.h`](../../FunshiEngineGL/src/Behaviour/Backends/BackendJavaDetalle.h)

#### `struct BackendJavaDetalle::Jvm`

Globaler Zustand der von `BackendJava` verwendeten JVM: die geladene Bibliothek `libjvm`, die `JavaVM` und die `JNIEnv` des Threads, der sie erzeugt oder übernommen hat, ob die JVM extern ist (zum Beispiel ART unter Android) und die letzte Fehlermeldung.

#### `struct (anonym)::raicesRegistroWindows::Origen`

Paar aus Registrierungsschlüssel und Wertname, das `raicesRegistroWindows` abfragt, um das Stammverzeichnis jedes JDK zu ermitteln.

#### `class BackendJavaDetalle::MarcoLocalJNI`

RAII-Guard für einen Rahmen lokaler JNI-Referenzen: `abrir` legt ihn an, und der Destruktor gibt ihn frei, falls er geöffnet wurde.

| Funktion | Beschreibung |
|---|---|
| `explicit MarcoLocalJNI(JNIEnv * entorno)` | Speichert die JNI-Umgebung, ohne einen Rahmen zu öffnen. |
| `~MarcoLocalJNI()` | Gibt den lokalen Referenzrahmen frei, falls er geöffnet wurde. |
| `bool abrir(jint capacidad)` | Legt einen Rahmen lokaler Referenzen mit der angegebenen Kapazität an; gibt `true` zurück, wenn er geöffnet wurde. |

#### `struct BackendJavaDetalle::DatosJava`

Privater Zustand von `BackendJava` für ein geladenes Verhalten (gespeichert in `ComportamientoCargado::datos`): globale Referenzen auf die Klasse und ihren Klassenlader, die `jmethodID` der Lebenszyklus- und Kollisions-Callbacks und die `jfieldID` der serialisierbaren Felder nach Name.

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `Jvm & jvm()` | Gibt die einzige (statische) Instanz des Zustands `Jvm` zurück. |
| `std::string directorioCache()` | Gibt den Cache-Ordner der Java-Skripte zurück: `funshi_scripts/java` innerhalb von `TEMP` unter Windows bzw. von `TMPDIR` (oder `/tmp`) auf anderen Systemen. |
| `void limpiarCacheClasesJvm(JNIEnv * env)` | Gibt die im Java-Klassencache gespeicherten globalen JNI-Referenzen auf Klassen und Loader frei und leert den Cache; ohne `env` wird nur die Map geleert. |
| `fs::path libjvmEnRaiz(const fs::path & raiz)` | Gibt den Pfad der JVM-Bibliothek (`bin/server/jvm.dll` unter Windows, `lib/server/libjvm.so` oder `.dylib` auf den übrigen Systemen) innerhalb der angegebenen JDK-Wurzel zurück oder einen leeren Pfad, wenn sie nicht existiert. Unter Windows wird auch der Pfad einer `jvm.lib` als Wurzel akzeptiert. |
| `fs::path javacEnRaiz(const fs::path & raiz)` | Gibt den Pfad von `bin/javac` (oder `bin/javac.exe`) innerhalb der angegebenen JDK-Wurzel zurück oder einen leeren Pfad, wenn er nicht existiert. |
| `fs::path raizJreEmbebido()` | Gibt den Ordner `jre` neben der ausführbaren Datei zurück oder einen leeren Pfad, wenn das Verzeichnis der ausführbaren Datei nicht bekannt ist. |
| `std::vector<fs::path> raicesRegistroWindows()` | Nur unter Windows: gibt die in der Windows-Registry unter den Schlüsseln von JavaSoft und Eclipse Adoptium registrierten JDK-Wurzeln zurück. |
| `std::vector<fs::path> raicesComunesWindows()` | Nur unter Windows: gibt die Unterordner der üblichen JDK-Installationsorte in `Program Files` (Java, Eclipse Adoptium, Microsoft, Amazon Corretto, Zulu) und in `LOCALAPPDATA` zurück. |
| `std::vector<fs::path> raicesJdk()` | Gibt ohne Duplikate und in Prioritätsreihenfolge die JDK-Kandidatenwurzeln zurück: das eingebettete JRE, das JDK im Toolchain-Ordner der Engine, `JAVA_HOME` sowie die Registry-Einträge und üblichen Installationsorte der Plattform. |
| `const std::vector<fs::path> & raicesJdkCache()` | Gibt die Liste aus `raicesJdk` zurück, die beim ersten Aufruf einmalig berechnet wird. |
| `const ResolucionJdk::Herramientas & herramientasJdk()` | Gibt die einmalig ermittelten zu verwendenden JDK-Werkzeuge zurück: die JVM-Bibliothek (aus `FUNSHI_LIBJVM` oder aus der ersten Wurzel mit JVM), deren Wurzel und das `javac` derselben Wurzel; als letzter Ausweg wird der beim Kompilieren festgelegte JVM-Pfad verwendet, und die Variable `JAVAC` ersetzt den ermittelten Compiler. |
| `std::string rutaLibjvm()` | Gibt den von `herramientasJdk` aufgelösten Pfad der JVM-Bibliothek zurück. |
| `bool arrancarJvm(const std::string & classesDir,std::string & error)` | Lädt die JVM-Bibliothek und erzeugt die virtuelle Maschine mit dem Classpath `classesDir` plus der Kotlin-Standardbibliothek, falls verfügbar. Gibt `true` zurück, wenn die JVM bereits gestartet war oder erzeugt wurde; gibt `false` mit der Meldung in `error` zurück, wenn keine Bibliothek vorhanden ist, sie `JNI_CreateJavaVM` nicht exportiert oder die Erzeugung fehlschlägt. |
| `JNIEnv * entorno()` | Gibt das `JNIEnv` der JVM zurück oder `nullptr`, wenn sie nicht gestartet ist. |
| `std::string javacExe()` | Gibt den von `herramientasJdk` aufgelösten Pfad von `javac` zurück oder, wenn keiner vorhanden ist, den beim Kompilieren festgelegten Wert (standardmäßig `javac`). |
| `inline std::string nuevoNombreUTF8(const std::string & estrecho)` | Wandelt eine Zeichenkette in der nativen Kodierung des Systems in UTF-8 um, um sie an JNI zu übergeben; unter POSIX wird sie unverändert zurückgegeben. |
| `std::string detalleExcepcion(JNIEnv * env)` | Liegt eine unbehandelte Java-Ausnahme vor, wird ihre Meldung zurückgegeben oder, falls sie keine hat, der einfache Name ihrer Klasse, und sie wird gelöscht; gibt eine leere Zeichenkette zurück, wenn keine Ausnahme vorliegt. |
| `std::string leerCadena(JNIEnv * env,jstring valor)` | Gibt den UTF-8-Inhalt der Java-Zeichenkette zurück oder eine leere Zeichenkette, wenn `env` oder `valor` null sind oder sie nicht gelesen werden kann. |
| `std::string contextoHerramientas(const std::string & classesDir)` | Gibt einen mehrzeiligen Textblock mit dem Cache-Ordner, dem Klassenordner und den aufgelösten Pfaden von `javac`, der JVM und dem JDK zurück, der an Fehlermeldungen angehängt wird. |
| `void * comoObjeto(jlong objeto)` | Wandelt das von Java empfangene `long`-Handle in den opaken Zeiger auf das Engine-Objekt um. |
| `jstring nativoNombre(JNIEnv * env,jclass,jlong objeto)` | JNI-Implementierung von `Nativo.nombre`: gibt den Namen des Objekts als Java-Zeichenkette zurück (leer, wenn es keinen hat). |
| `jfloat nativoPosicionX(JNIEnv *,jclass,jlong o)` | JNI-Implementierung von `Nativo.posicionX`: gibt die X-Koordinate der Position des Objekts zurück. |
| `jfloat nativoPosicionY(JNIEnv *,jclass,jlong o)` | JNI-Implementierung von `Nativo.posicionY`: gibt die Y-Koordinate der Position des Objekts zurück. |
| `jfloat nativoPosicionZ(JNIEnv *,jclass,jlong o)` | JNI-Implementierung von `Nativo.posicionZ`: gibt die Z-Koordinate der Position des Objekts zurück. |
| `void nativoFijarPosicion(JNIEnv *,jclass,jlong o,jfloat x,jfloat y,jfloat z)` | JNI-Implementierung von `Nativo.fijarPosicion`: weist die Position des Objekts zu. |
| `jboolean nativoFijarVelocidadHorizontal(JNIEnv *,jclass,jlong o,jfloat x,jfloat z)` | JNI-Implementierung von `Nativo.fijarVelocidadHorizontal`: weist die horizontale Weltgeschwindigkeit (X, Z) des Rigid Body des Objekts zu; gibt `false` zurück, wenn es keinen `RigidBody` hat. |
| `jboolean nativoSaltar(JNIEnv *,jclass,jlong o,jfloat velocidad)` | JNI-Implementierung von `Nativo.saltar`: führt einen Sprung mit der angegebenen Geschwindigkeit aus, wenn der Körper aufliegt; gibt zurück, ob gesprungen wurde. |
| `jstring nativoEtiqueta(JNIEnv * env,jclass,jlong objeto)` | JNI-Implementierung von `Nativo.etiqueta`: gibt das Tag des Objekts als Java-Zeichenkette zurück (leer, wenn es keines hat). |
| `jboolean nativoTieneEtiqueta(JNIEnv * env,jclass,jlong objeto,jstring etiqueta)` | JNI-Implementierung von `Nativo.tieneEtiqueta`: gibt zurück, ob das Objekt das angegebene Tag hat; `false`, wenn das Tag null ist. |
| `jlong nativoObjetoDeCollider(JNIEnv *,jclass,jlong collider)` | JNI-Implementierung von `Nativo.objetoDeCollider`: gibt das Handle des Objekts zurück, dem der Collider gehört, oder 0. |
| `void nativoFijarEscala(JNIEnv *,jclass,jlong o,jfloat x,jfloat y,jfloat z)` | JNI-Implementierung von `Nativo.fijarEscala`: weist die Skalierung des Objekts zu. |
| `void nativoFijarRotacion(JNIEnv *,jclass,jlong o,jfloat a,jfloat x,jfloat y,jfloat z)` | JNI-Implementierung von `Nativo.fijarRotacion`: weist die Rotation des Objekts als Winkel und Achse zu. |
| `jfloat nativoRotacion(JNIEnv *,jclass,jlong objeto,int eje)` | Gibt eine Komponente der Rotation des Objekts gemäß `eje` zurück: 0 den Winkel im Bogenmaß, 1, 2 und 3 die X-, Y- und Z-Komponenten der Einheitsachse. |
| `jfloat nativoEscala(JNIEnv *,jclass,jlong objeto,int eje)` | Gibt die Komponente der Skalierung des Objekts gemäß `eje` zurück (0 = X, 1 = Y, sonst = Z). |
| `jfloat nativoRotacionAngulo(JNIEnv * e,jclass c,jlong o)` | JNI-Implementierung von `Nativo.rotacionAngulo`: gibt den Rotationswinkel des Objekts im Bogenmaß zurück. |
| `jfloat nativoRotacionEjeX(JNIEnv * e,jclass c,jlong o)` | JNI-Implementierung von `Nativo.rotacionEjeX`: gibt die X-Komponente der Rotationsachse zurück. |
| `jfloat nativoRotacionEjeY(JNIEnv * e,jclass c,jlong o)` | JNI-Implementierung von `Nativo.rotacionEjeY`: gibt die Y-Komponente der Rotationsachse zurück. |
| `jfloat nativoRotacionEjeZ(JNIEnv * e,jclass c,jlong o)` | JNI-Implementierung von `Nativo.rotacionEjeZ`: gibt die Z-Komponente der Rotationsachse zurück. |
| `jfloat nativoEscalaX(JNIEnv * e,jclass c,jlong o)` | JNI-Implementierung von `Nativo.escalaX`: gibt die X-Skalierung des Objekts zurück. |
| `jfloat nativoEscalaY(JNIEnv * e,jclass c,jlong o)` | JNI-Implementierung von `Nativo.escalaY`: gibt die Y-Skalierung des Objekts zurück. |
| `jfloat nativoEscalaZ(JNIEnv * e,jclass c,jlong o)` | JNI-Implementierung von `Nativo.escalaZ`: gibt die Z-Skalierung des Objekts zurück. |
| `void nativoImprimir(JNIEnv * env,jclass,jstring texto)` | JNI-Implementierung von `Nativo.imprimir`: schreibt den Text in die Konsole der Engine; null-Zeichenketten werden ignoriert. |
| `jint nativoReproducirSonido(JNIEnv * env,jclass,jstring ruta,jfloat volumen,jboolean bucle)` | JNI-Implementierung von `Nativo.reproducirSonido`: spielt die Sounddatei mit der angegebenen Lautstärke und Schleife ab; gibt ein Handle größer oder gleich 0 zurück oder -1, wenn der Pfad null ist oder nicht abgespielt werden konnte. |
| `void nativoDetenerSonido(JNIEnv *,jclass,jint handle)` | JNI-Implementierung von `Nativo.detenerSonido`: hält den Sound des angegebenen Handles an. |
| `jboolean nativoReproducirMusica(JNIEnv * env,jclass,jstring ruta,jfloat volumen,jfloat fundido)` | JNI-Implementierung von `Nativo.reproducirMusica`: spielt den Musiktitel mit der angegebenen Lautstärke und Überblendung ab; gibt `false` zurück, wenn der Pfad null ist oder nicht abgespielt werden konnte. |
| `void nativoDetenerMusica(JNIEnv *,jclass,jfloat fundido)` | JNI-Implementierung von `Nativo.detenerMusica`: hält die Musik mit einer Ausblendung der angegebenen Dauer an. |
| `void nativoVolumenMusica(JNIEnv *,jclass,jfloat volumen)` | JNI-Implementierung von `Nativo.volumenMusica`: weist die Lautstärke der Musik zu. |
| `jlong nativoObjetoPorNombre(JNIEnv * env,jclass,jstring nombre)` | JNI-Implementierung von `Nativo.objetoPorNombre`: gibt das Handle des Objekts mit diesem Namen zurück oder 0, wenn es nicht existiert oder der Name null ist. |
| `jlong nativoObjetoPorId(JNIEnv *,jclass,jint id)` | JNI-Implementierung von `Nativo.objetoPorId`: gibt das Handle des Objekts mit dieser persistenten ID zurück oder 0. |
| `jlong nativoObjetoPorEtiqueta(JNIEnv * env,jclass,jstring etiqueta)` | JNI-Implementierung von `Nativo.objetoPorEtiqueta`: gibt das Handle des ersten Objekts mit diesem Tag zurück oder 0, wenn keines vorhanden ist oder das Tag null ist. |
| `jboolean nativoTecla(JNIEnv * env,jstring tecla,int consulta)` | Fragt den Zustand der benannten Taste gemäß `consulta` ab: 0 gehalten, 1 in diesem Frame gedrückt, anderer Wert in diesem Frame losgelassen. Gibt `false` zurück, wenn der Name null ist. |
| `jboolean nativoTeclaSostiene(JNIEnv * env,jclass,jstring tecla)` | JNI-Implementierung von `Nativo.teclaSostiene`: gibt zurück, ob die benannte Taste gehalten wird. |
| `jboolean nativoTeclaPresionada(JNIEnv * env,jclass,jstring tecla)` | JNI-Implementierung von `Nativo.teclaPresionada`: gibt zurück, ob die benannte Taste in diesem Frame gedrückt wurde. |
| `jboolean nativoTeclaSoltada(JNIEnv * env,jclass,jstring tecla)` | JNI-Implementierung von `Nativo.teclaSoltada`: gibt zurück, ob die benannte Taste in diesem Frame losgelassen wurde. |
| `jfloat nativoDeltaMouseX(JNIEnv *,jclass)` | JNI-Implementierung von `Nativo.deltaMouseX`: gibt die horizontale Mausverschiebung im Frame zurück. |
| `jfloat nativoDeltaMouseY(JNIEnv *,jclass)` | JNI-Implementierung von `Nativo.deltaMouseY`: gibt die vertikale Mausverschiebung im Frame zurück. |
| `jfloat nativoMasa(JNIEnv *,jclass,jlong o)` | JNI-Implementierung von `Nativo.masa`: gibt die Masse des Rigid Body zurück (0 = statisch oder ohne Körper). |
| `jboolean nativoFijarMasa(JNIEnv *,jclass,jlong o,jfloat masa)` | JNI-Implementierung von `Nativo.fijarMasa`: weist die Masse des Rigid Body zu; gibt `false` zurück, wenn das Objekt die erforderliche Komponente nicht hat. |
| `jboolean nativoUsaGravedad(JNIEnv *,jclass,jlong o)` | JNI-Implementierung von `Nativo.usaGravedad`: gibt zurück, ob der Rigid Body Schwerkraft verwendet. |
| `jboolean nativoFijarUsoGravedad(JNIEnv *,jclass,jlong o,jboolean usar)` | JNI-Implementierung von `Nativo.fijarUsoGravedad`: aktiviert oder deaktiviert die Schwerkraft des Rigid Body; gibt `false` zurück, wenn das Objekt die erforderliche Komponente nicht hat. |
| `jfloat nativoEscalaGravedad(JNIEnv *,jclass,jlong o)` | JNI-Implementierung von `Nativo.escalaGravedad`: gibt den Schwerkraft-Skalierungsfaktor des Rigid Body zurück. |
| `jboolean nativoFijarEscalaGravedad(JNIEnv *,jclass,jlong o,jfloat escala)` | JNI-Implementierung von `Nativo.fijarEscalaGravedad`: weist den Schwerkraft-Skalierungsfaktor des Rigid Body zu; gibt `false` zurück, wenn das Objekt die erforderliche Komponente nicht hat. |
| `jfloat nativoFriccion(JNIEnv *,jclass,jlong o)` | JNI-Implementierung von `Nativo.friccion`: gibt die Reibung des Rigid Body zurück. |
| `jboolean nativoFijarFriccion(JNIEnv *,jclass,jlong o,jfloat friccion)` | JNI-Implementierung von `Nativo.fijarFriccion`: weist die Reibung des Rigid Body zu; gibt `false` zurück, wenn das Objekt die erforderliche Komponente nicht hat. |
| `jboolean nativoFreezeEje(JNIEnv *,jclass,jlong o,jint eje,bool rotacion)` | Gibt zurück, ob auf der angegebenen Achse (0 = X, 1 = Y, 2 = Z) des Rigid Body die Rotation (`rotacion` wahr) oder die Position eingefroren ist. |
| `jboolean nativoPosicionCongelada(JNIEnv * e,jclass c,jlong o,jint eje)` | JNI-Implementierung von `Nativo.posicionCongelada`: gibt zurück, ob die Position des Körpers auf der angegebenen Achse eingefroren ist. |
| `jboolean nativoRotacionCongelada(JNIEnv * e,jclass c,jlong o,jint eje)` | JNI-Implementierung von `Nativo.rotacionCongelada`: gibt zurück, ob die Rotation des Körpers auf der angegebenen Achse eingefroren ist. |
| `jboolean nativoFijarFreeze(JNIEnv *,jclass,jlong o,jboolean x,jboolean y,jboolean z,bool rotacion)` | Friert achsenweise die Rotation (`rotacion` wahr) oder die Position des Rigid Body ein oder gibt sie frei; gibt `false` zurück, wenn das Objekt keinen Körper hat. |
| `jboolean nativoFijarFreezePosicion(JNIEnv * e,jclass c,jlong o,jboolean x,jboolean y,jboolean z)` | JNI-Implementierung von `Nativo.fijarFreezePosicion`: friert die Position des Körpers in X, Y und Z ein oder gibt sie frei; gibt `false` zurück, wenn das Objekt die erforderliche Komponente nicht hat. |
| `jboolean nativoFijarFreezeRotacion(JNIEnv * e,jclass c,jlong o,jboolean x,jboolean y,jboolean z)` | JNI-Implementierung von `Nativo.fijarFreezeRotacion`: friert die Rotation des Körpers in X, Y und Z ein oder gibt sie frei; gibt `false` zurück, wenn das Objekt die erforderliche Komponente nicht hat. |
| `void nativoFijarGravedadGlobal(JNIEnv *,jclass,jfloat x,jfloat y,jfloat z)` | JNI-Implementierung von `Nativo.fijarGravedadGlobal`: weist den globalen Schwerkraftvektor der Physikwelt zu. |
| `jfloat nativoGravedadGlobalEje(JNIEnv *,jclass,int eje)` | Gibt die Komponente der globalen Schwerkraft gemäß `eje` zurück (0 = X, 2 = Z, sonst = Y). |
| `jfloat nativoGravedadGlobalX(JNIEnv * e,jclass c)` | JNI-Implementierung von `Nativo.gravedadGlobalX`: gibt die X-Komponente der globalen Schwerkraft zurück. |
| `jfloat nativoGravedadGlobalY(JNIEnv * e,jclass c)` | JNI-Implementierung von `Nativo.gravedadGlobalY`: gibt die Y-Komponente der globalen Schwerkraft zurück. |
| `jfloat nativoGravedadGlobalZ(JNIEnv * e,jclass c)` | JNI-Implementierung von `Nativo.gravedadGlobalZ`: gibt die Z-Komponente der globalen Schwerkraft zurück. |
| `jlong nativoCrearObjeto(JNIEnv * env,jclass,jstring nombre,jlong padre)` | JNI-Implementierung von `Nativo.crearObjeto`: erstellt ein Objekt mit dem angegebenen Namen (oder ohne Namen, wenn er null ist) als Kind von `padre`; gibt sein Handle zurück, das am Ende des Frames in die Szene aufgenommen wird. |
| `jboolean nativoDestruirObjeto(JNIEnv *,jclass,jlong o)` | JNI-Implementierung von `Nativo.destruirObjeto`: markiert das Objekt zum Löschen am Ende des Frames; gibt zurück, ob es markiert wurde. |
| `jlong nativoClonarObjeto(JNIEnv *,jclass,jlong original,jlong padre)` | JNI-Implementierung von `Nativo.clonarObjeto`: erstellt eine tiefe Kopie des Objekts mit seinen Komponenten als Kind von `padre` (Wurzel, wenn 0); gibt ihr Handle zurück. |
| `jboolean nativoAgregarColliderEsfera(JNIEnv *,jclass,jlong o,jfloat radio)` | JNI-Implementierung von `Nativo.agregarColliderEsfera`: fügt einen Kugel-Collider mit dem angegebenen Radius hinzu; gibt `false` zurück, wenn das Objekt bereits einen Collider hat. |
| `jboolean nativoAgregarColliderCubo(JNIEnv *,jclass,jlong o,jfloat radio)` | JNI-Implementierung von `Nativo.agregarColliderCubo`: fügt einen Würfel-Collider mit der angegebenen halben Seitenlänge hinzu; gibt `false` zurück, wenn das Objekt bereits einen Collider hat. |
| `jboolean nativoAgregarRigidBody(JNIEnv *,jclass,jlong o,jfloat masa)` | JNI-Implementierung von `Nativo.agregarRigidBody`: fügt einen Rigid Body mit der angegebenen Masse hinzu; gibt `false` zurück, wenn kein Collider vorhanden ist oder bereits ein Körper existiert. |
| `jlong nativoInstanciarPrefab(JNIEnv * env,jclass,jstring nombre,jlong padre)` | JNI-Implementierung von `Nativo.instanciarPrefab`: instanziiert das benannte Prefab als Kind von `padre`; gibt das Handle der Wurzel der Instanz zurück oder 0, wenn der Name null ist oder nicht existiert. |
| `jobjectArray nativoListarPrefabs(JNIEnv * env,jclass)` | JNI-Implementierung von `Nativo.listarPrefabs`: gibt ein Java-Array mit den Namen der verfügbaren Prefabs zurück oder `null`, wenn keine Liste vorhanden ist. |
| `jlong nativoInterfazDeObjeto(JNIEnv * env,jclass,jstring nombreObjeto)` | JNI-Implementierung von `Nativo.interfazDeObjeto`: gibt das Handle der Oberfläche (`InterfaceComponent`) des benannten Objekts zurück oder 0, wenn es nicht existiert. |
| `jboolean nativoInterfazActiva(JNIEnv *,jclass,jlong interfaz)` | JNI-Implementierung von `Nativo.interfazActiva`: gibt zurück, ob die Oberfläche aktiv ist. |
| `void nativoInterfazEstablecerActiva(JNIEnv *,jclass,jlong interfaz,jboolean activa)` | JNI-Implementierung von `Nativo.interfazEstablecerActiva`: aktiviert oder deaktiviert die Oberfläche. |
| `jboolean nativoInterfazEstablecerEstado(JNIEnv * env,jclass,jlong interfaz,jstring jsonEstado)` | JNI-Implementierung von `Nativo.interfazEstablecerEstado`: ersetzt den Zustandsbaum der Oberfläche durch das angegebene JSON-Objekt; gibt `false` zurück, wenn der Text null oder kein gültiges JSON ist. |
| `jboolean nativoInterfazEstablecerValor(JNIEnv * env,jclass,jlong interfaz,jstring clave,jstring valorJson)` | JNI-Implementierung von `Nativo.interfazEstablecerValor`: setzt das JSON-Literal `valorJson` unter dem JSON-Pointer-Pfad `clave` des Zustands der Oberfläche; gibt `false` zurück, wenn ein Argument null ist oder die Operation fehlschlägt. |
| `jstring nativoInterfazValor(JNIEnv * env,jclass,jlong interfaz,jstring rutaJson)` | JNI-Implementierung von `Nativo.interfazValor`: gibt den Wert, den die Oberfläche unter dem angegebenen Pfad bereitstellt, als JSON-Text zurück oder `null`, wenn er nicht existiert. |
| `jlong nativoInterfazNativaDeObjeto(JNIEnv * env,jclass,jstring nombreObjeto)` | JNI-Implementierung von `Nativo.interfazNativaDeObjeto`: gibt das Handle des `Canvas` des benannten Objekts oder desjenigen, das es enthält, zurück oder 0, wenn es nicht existiert. |
| `jboolean nativoInterfazNativaVisible(JNIEnv *,jclass,jlong interfaz)` | JNI-Implementierung von `Nativo.interfazNativaVisible`: gibt zurück, ob der `Canvas` sichtbar ist. |
| `void nativoInterfazNativaEstablecerVisible(JNIEnv *,jclass,jlong interfaz,jboolean visible)` | JNI-Implementierung von `Nativo.interfazNativaEstablecerVisible`: blendet den `Canvas` ein oder aus. |
| `jboolean nativoInterfazNativaEstablecerTexto(JNIEnv * env,jclass,jlong interfaz,jstring idWidget,jstring texto)` | JNI-Implementierung von `Nativo.interfazNativaEstablecerTexto`: ändert den Text des Elements `idWidget` des `Canvas`; gibt `false` zurück, wenn ein Argument null ist oder das Element nicht existiert. |
| `jboolean nativoInterfazNativaEstablecerVisibleWidget(JNIEnv * env,jclass,jlong interfaz,jstring idWidget,jboolean visible)` | JNI-Implementierung von `Nativo.interfazNativaEstablecerVisibleWidget`: blendet das Element `idWidget` des `Canvas` ein oder aus; gibt `false` zurück, wenn die id null ist oder das Element nicht existiert. |
| `jboolean nativoInterfazNativaBotonPulsado(JNIEnv * env,jclass,jlong interfaz,jstring idWidget)` | JNI-Implementierung von `Nativo.interfazNativaBotonPulsado`: gibt zurück, ob die Schaltfläche `idWidget` des `Canvas` in diesem Frame gedrückt wurde. |
| `jboolean nativoInterfazNativaBotonSostiene(JNIEnv * env,jclass,jlong interfaz,jstring idWidget)` | JNI-Implementierung von `Nativo.interfazNativaBotonSostiene`: gibt zurück, ob die Schaltfläche `idWidget` des `Canvas` gehalten wird. |
| `jboolean nativoInterfazNativaBotonSobre(JNIEnv * env,jclass,jlong interfaz,jstring idWidget)` | JNI-Implementierung von `Nativo.interfazNativaBotonSobre`: gibt zurück, ob sich der Zeiger über der Schaltfläche `idWidget` des `Canvas` befindet. |
| `jboolean nativoInterfazNativaEstablecerTamanoWidget(JNIEnv * env,jclass,jlong interfaz,jstring idWidget,jfloat w,jfloat h)` | JNI-Implementierung von `Nativo.interfazNativaEstablecerTamanoWidget`: ändert Breite und Höhe des Elements `idWidget`; gibt `false` zurück, wenn die id null ist oder das Element nicht existiert. |
| `jboolean nativoInterfazNativaEstablecerColorWidget(JNIEnv * env,jclass,jlong interfaz,jstring idWidget,jfloat r,jfloat g,jfloat b,jfloat a)` | JNI-Implementierung von `Nativo.interfazNativaEstablecerColorWidget`: ändert die RGBA-Farbe des Elements `idWidget`; gibt `false` zurück, wenn die id null ist oder das Element nicht existiert. |
| `jboolean nativoInterfazNativaEstablecerPosicionWidget(JNIEnv * env,jclass,jlong interfaz,jstring idWidget,jfloat x,jfloat y)` | Ändert die Position des Elements `idWidget`; gibt `false` zurück, wenn die id null ist oder das Element nicht existiert. |
| `jboolean nativoEmisorActivo(JNIEnv *,jclass,jlong o)` | JNI-Implementierung von `Nativo.emisorActivo`: gibt zurück, ob der Partikelemitter des Objekts aktiv ist. |
| `jboolean nativoEmisorEstablecerActivo(JNIEnv *,jclass,jlong o,jboolean activo)` | JNI-Implementierung von `Nativo.emisorEstablecerActivo`: aktiviert oder deaktiviert den Partikelemitter; gibt `false` zurück, wenn das Objekt keinen Emitter hat. |
| `jboolean nativoEmisorFijarTasa(JNIEnv *,jclass,jlong o,jint cantidadPorSegundo)` | JNI-Implementierung von `Nativo.emisorFijarTasa`: weist die Anzahl der pro Sekunde emittierten Partikel zu; gibt `false` zurück, wenn das Objekt keinen Emitter hat. |
| `jboolean nativoEmisorEmitirRafaga(JNIEnv *,jclass,jlong o,jint cantidad)` | JNI-Implementierung von `Nativo.emisorEmitirRafaga`: emittiert sofort `cantidad` Partikel an der globalen Position des Objekts; gibt `false` zurück, wenn es keinen Emitter hat. |
| `jboolean nativoAnimador2DFijarRango(JNIEnv *,jclass,jlong o,jint primerFrame,jint ultimoFrame,jfloat fps,jboolean bucle)` | JNI-Implementierung von `Nativo.animador2DFijarRango`: weist dem `Animador2D` den Frame-Bereich, die Bilder pro Sekunde und die Schleife zu; gibt `false` zurück, wenn das Objekt die erforderliche Komponente nicht hat. |
| `jboolean nativoAnimador2DReproducir(JNIEnv *,jclass,jlong o,jboolean reproduciendo)` | JNI-Implementierung von `Nativo.animador2DReproducir`: spielt den `Animador2D` ab oder pausiert ihn; gibt `false` zurück, wenn das Objekt die erforderliche Komponente nicht hat. |
| `jboolean nativoAnimador2DReiniciar(JNIEnv *,jclass,jlong o)` | JNI-Implementierung von `Nativo.animador2DReiniciar`: setzt den `Animador2D` auf den ersten Frame zurück; gibt `false` zurück, wenn das Objekt die erforderliche Komponente nicht hat. |
| `jboolean nativoSpriteFijarTinte(JNIEnv *,jclass,jlong o,jfloat r,jfloat g,jfloat b,jfloat a)` | JNI-Implementierung von `Nativo.spriteFijarTinte`: weist die RGBA-Tönung des `SpriteRenderer` zu; gibt `false` zurück, wenn das Objekt die erforderliche Komponente nicht hat. |
| `jboolean nativoSpriteFijarFlipX(JNIEnv *,jclass,jlong o,jboolean flip)` | JNI-Implementierung von `Nativo.spriteFijarFlipX`: spiegelt den `SpriteRenderer` horizontal; gibt `false` zurück, wenn das Objekt die erforderliche Komponente nicht hat. |
| `jboolean nativoEstaActivo(JNIEnv *,jclass,jlong o)` | JNI-Implementierung von `Nativo.estaActivo`: gibt zurück, ob das Objekt aktiv ist. |
| `void nativoFijarActivo(JNIEnv *,jclass,jlong o,jboolean activo)` | JNI-Implementierung von `Nativo.fijarActivo`: aktiviert oder deaktiviert das Objekt. |
| `jboolean nativoMaterialFijarDifuso(JNIEnv *,jclass,jlong o,jfloat r,jfloat g,jfloat b)` | JNI-Implementierung von `Nativo.materialFijarDifuso`: weist die diffuse Farbe des Materials des Objekts zu; gibt `false` zurück, wenn das Objekt die erforderliche Komponente nicht hat. |
| `jboolean nativoMaterialFijarEmision(JNIEnv *,jclass,jlong o,jfloat r,jfloat g,jfloat b)` | JNI-Implementierung von `Nativo.materialFijarEmision`: weist die Emissionsfarbe des Materials des Objekts zu; gibt `false` zurück, wenn das Objekt die erforderliche Komponente nicht hat. |
| `jboolean nativoAnimadorClip(JNIEnv * env,jclass,jlong o,jstring rutaClip)` | JNI-Implementierung von `Nativo.animadorClip`: weist den Clip von `AnimadorTransform` aus dem angegebenen Pfad zu; gibt `false` zurück, wenn der Pfad null ist oder die Komponente fehlt. |
| `jboolean nativoAnimadorReproducir(JNIEnv *,jclass,jlong o)` | JNI-Implementierung von `Nativo.animadorReproducir`: spielt den `AnimadorTransform` des Objekts ab; gibt `false` zurück, wenn das Objekt die erforderliche Komponente nicht hat. |
| `jboolean nativoAnimadorPausar(JNIEnv *,jclass,jlong o)` | JNI-Implementierung von `Nativo.animadorPausar`: pausiert den `AnimadorTransform` des Objekts; gibt `false` zurück, wenn das Objekt die erforderliche Komponente nicht hat. |
| `jboolean nativoAnimadorReiniciar(JNIEnv *,jclass,jlong o)` | JNI-Implementierung von `Nativo.animadorReiniciar`: setzt den `AnimadorTransform` des Objekts zurück; gibt `false` zurück, wenn das Objekt die erforderliche Komponente nicht hat. |
| `jboolean nativoEsqueletoReproducirClip(JNIEnv * env,jclass,jlong o,jstring nombreClip,jfloat duracionBlend,jboolean bucle)` | JNI-Implementierung von `Nativo.esqueletoReproducirClip`: spielt im `AnimadorEsqueletico` den benannten Clip mit der angegebenen Überblenddauer und Schleife ab; gibt `false` zurück, wenn der Name null ist oder die Komponente fehlt. |
| `jboolean nativoEsqueletoFijarVelocidad(JNIEnv *,jclass,jlong o,jfloat velocidad)` | JNI-Implementierung von `Nativo.esqueletoFijarVelocidad`: weist die Wiedergabegeschwindigkeit des `AnimadorEsqueletico` zu; gibt `false` zurück, wenn das Objekt die erforderliche Komponente nicht hat. |
| `jboolean nativoEsqueletoPausar(JNIEnv *,jclass,jlong o)` | JNI-Implementierung von `Nativo.esqueletoPausar`: pausiert den `AnimadorEsqueletico`; gibt `false` zurück, wenn das Objekt die erforderliche Komponente nicht hat. |
| `jboolean nativoEsqueletoReanudar(JNIEnv *,jclass,jlong o)` | JNI-Implementierung von `Nativo.esqueletoReanudar`: setzt den `AnimadorEsqueletico` fort; gibt `false` zurück, wenn das Objekt die erforderliche Komponente nicht hat. |
| `jfloat nativoTerrenoObtenerAltura(JNIEnv *,jclass,jlong o,jfloat x,jfloat z)` | JNI-Implementierung von `Nativo.terrenoObtenerAltura`: gibt die Höhe der Terrainoberfläche an der Weltposition (x, z) zurück oder 0, wenn das Objekt kein `Terreno` hat. |
| `jfloat nativoTerrenoNormalX(JNIEnv *,jclass,jlong o,jfloat x,jfloat z)` | JNI-Implementierung von `Nativo.terrenoNormalX`: gibt die X-Komponente der Terrain-Normalen bei (x, z) zurück oder 0, wenn keine Daten vorhanden sind. |
| `jfloat nativoTerrenoNormalY(JNIEnv *,jclass,jlong o,jfloat x,jfloat z)` | JNI-Implementierung von `Nativo.terrenoNormalY`: gibt die Y-Komponente der Terrain-Normalen bei (x, z) zurück oder 1, wenn keine Daten vorhanden sind. |
| `jfloat nativoTerrenoNormalZ(JNIEnv *,jclass,jlong o,jfloat x,jfloat z)` | JNI-Implementierung von `Nativo.terrenoNormalZ`: gibt die Z-Komponente der Terrain-Normalen bei (x, z) zurück oder 0, wenn keine Daten vorhanden sind. |
| `jboolean nativoTerrenoEsHueco(JNIEnv *,jclass,jlong o,jfloat x,jfloat z)` | JNI-Implementierung von `Nativo.terrenoEsHueco`: gibt zurück, ob die Weltposition (x, z) in eine Lochzelle des Terrains fällt. |
| `jint nativoTerrenoObtenerCapaDominante(JNIEnv *,jclass,jlong o,jfloat x,jfloat z)` | JNI-Implementierung von `Nativo.terrenoObtenerCapaDominante`: gibt den Index der dominanten Texturebene des Terrains bei (x, z) zurück oder -1, wenn keine Daten vorhanden sind. |
| `jboolean nativoSpriteFijarTextura(JNIEnv * env,jclass,jlong o,jstring ruta)` | JNI-Implementierung von `Nativo.spriteFijarTextura`: ändert die Textur des `SpriteRenderer` auf den angegebenen Pfad; gibt `false` zurück, wenn der Pfad null ist oder die Komponente fehlt. |
| `jlongArray nativoObjetosPorEtiqueta(JNIEnv * env,jclass,jstring etiqueta)` | JNI-Implementierung von `Nativo.objetosPorEtiqueta`: gibt ein Array `long[]` mit den Handles aller Objekte mit diesem Tag zurück (leer, wenn keine vorhanden sind oder das Tag null ist). |
| `jlongArray nativoObjetosPorNombre(JNIEnv * env,jclass,jstring nombre)` | JNI-Implementierung von `Nativo.objetosPorNombre`: gibt ein Array `long[]` mit den Handles aller Objekte mit diesem Namen zurück (leer, wenn keine vorhanden sind oder der Name null ist). |
| `jfloat nativoDistanciaEntreObjetos(JNIEnv *,jclass,jlong a,jlong b)` | JNI-Implementierung von `Nativo.distanciaEntreObjetos`: gibt den euklidischen 3D-Abstand zwischen den globalen Positionen zweier Objekte zurück. |
| `jstring nativoInterfazNativaListarWidgets(JNIEnv * env,jclass,jlong interfaz)` | JNI-Implementierung von `Nativo.interfazNativaListarWidgets`: gibt die Namen der Elemente des `Canvas` durch Zeilenumbrüche getrennt zurück (leer, wenn keine vorhanden sind). |
| `jboolean nativoBotonMouseSostiene(JNIEnv *,jclass,jint boton)` | JNI-Implementierung von `Nativo.botonMouseSostiene`: gibt zurück, ob die Maustaste (0 links, 1 rechts, 2 Mitte) gehalten wird. |
| `jboolean nativoBotonMousePresionado(JNIEnv *,jclass,jint boton)` | JNI-Implementierung von `Nativo.botonMousePresionado`: gibt zurück, ob die Maustaste in diesem Frame gedrückt wurde. |
| `jboolean nativoBotonMouseSoltado(JNIEnv *,jclass,jint boton)` | JNI-Implementierung von `Nativo.botonMouseSoltado`: gibt zurück, ob die Maustaste in diesem Frame losgelassen wurde. |
| `void nativoFijarCursorBloqueado(JNIEnv *,jclass,jboolean bloqueado)` | JNI-Implementierung von `Nativo.fijarCursorBloqueado`: sperrt oder verbirgt den Cursor für die Ego-Steuerung oder gibt ihn frei. |
| `jboolean nativoCursorBloqueado(JNIEnv *,jclass)` | JNI-Implementierung von `Nativo.cursorBloqueado`: gibt zurück, ob der Cursor gesperrt ist. |
| `jboolean nativoFijarCamaraActiva(JNIEnv *,jclass,jlong objetoCamara)` | JNI-Implementierung von `Nativo.fijarCamaraActiva`: wechselt die aktive Kamera der Szene zum angegebenen Objekt mit `CameraComponent`; gibt zurück, ob dies möglich war. |
| `jboolean nativoAccionActiva(JNIEnv * env,jclass,jstring nombre)` | JNI-Implementierung von `Nativo.accionActiva`: gibt zurück, ob die benannte Eingabeaktion aktiv ist; `false`, wenn der Name null ist. |
| `jboolean nativoAccionPresionada(JNIEnv * env,jclass,jstring nombre)` | JNI-Implementierung von `Nativo.accionPresionada`: gibt zurück, ob die benannte Eingabeaktion in diesem Frame ausgelöst wurde. |
| `jboolean nativoAccionSoltada(JNIEnv * env,jclass,jstring nombre)` | JNI-Implementierung von `Nativo.accionSoltada`: gibt zurück, ob die benannte Eingabeaktion in diesem Frame losgelassen wurde. |
| `jfloat nativoAccionValor(JNIEnv * env,jclass,jstring nombre)` | JNI-Implementierung von `Nativo.accionValor`: gibt den analogen Wert der benannten Eingabeaktion zurück oder 0, wenn der Name null ist. |
| `jfloatArray nativoAccionEje2D(JNIEnv * env,jclass,jstring nombre)` | JNI-Implementierung von `Nativo.accionEje2D`: gibt ein Array `float[2]` mit den X- und Y-Werten der 2D-Achse der benannten Aktion zurück (0, 0, wenn der Name null ist). |
| `jboolean nativoAccionDefinir(JNIEnv * env,jclass,jstring nombre,jint tipo)` | JNI-Implementierung von `Nativo.accionDefinir`: definiert die benannte Eingabeaktion mit dem angegebenen Typ (0 digital, 1 1D-Achse, 2 2D-Achse); gibt `false` zurück, wenn der Name null ist oder die Operation fehlschlägt. |
| `jboolean nativoAccionAgregarBinding(JNIEnv * env,jclass,jstring nombre,jstring dispositivo,jstring codigo,jfloat escala,jint componente)` | JNI-Implementierung von `Nativo.accionAgregarBinding`: fügt der Aktion ein Binding mit Gerät, Code, Skalierung und Komponente hinzu; gibt `false` zurück, wenn der Name oder der Code null ist oder die Operation fehlschlägt. |
| `jboolean nativoAccionReemplazarBindings(JNIEnv * env,jclass,jstring nombre,jstring dispositivo,jstring codigo)` | JNI-Implementierung von `Nativo.accionReemplazarBindings`: ersetzt die Bindings der Aktion durch eines mit dem angegebenen Gerät und Code; gibt `false` zurück, wenn der Name oder der Code null ist oder die Operation fehlschlägt. |
| `jstring nativoAccionUltimaTeclaPresionada(JNIEnv * env,jclass)` | JNI-Implementierung von `Nativo.accionUltimaTeclaPresionada`: gibt den Namen der zuletzt im Frame gedrückten Taste oder Schaltfläche zurück oder eine leere Zeichenkette. |
| `jstring nativoAccionListarJson(JNIEnv * env,jclass)` | JNI-Implementierung von `Nativo.accionListarJson`: gibt die aktuelle Zuordnung der Eingabeaktionen als JSON zurück (`{}`, wenn keine vorhanden ist). |
| `jboolean nativoAccionGuardarPerfil(JNIEnv * env,jclass,jstring rutaOpcional)` | JNI-Implementierung von `Nativo.accionGuardarPerfil`: speichert die benutzerdefinierten Bindings des Spielers im angegebenen Pfad oder, wenn dieser null oder leer ist, im Standard-Profilpfad auf der Festplatte; gibt zurück, ob gespeichert wurde. |
| `jboolean nativoAccionRestablecer(JNIEnv *,jclass)` | JNI-Implementierung von `Nativo.accionRestablecer`: setzt die Bindings auf die Standardwerte des Projekts zurück; gibt zurück, ob dies möglich war. |
| `jlong nativoInterfazGraficaDeObjeto(JNIEnv * env,jclass,jstring nombreObjeto)` | JNI-Implementierung von `Nativo.interfazGraficaDeObjeto`: gibt das Handle der Komponente `InterfazGrafica` des benannten Objekts zurück oder 0. |
| `jboolean nativoInterfazCapaActiva(JNIEnv * env,jclass,jlong ig,jstring idCapa)` | JNI-Implementierung von `Nativo.interfazCapaActiva`: gibt zurück, ob die Ebene `idCapa` der `InterfazGrafica` aktiv ist; `false`, wenn die id null ist. |
| `jboolean nativoInterfazCapaEstablecerActiva(JNIEnv * env,jclass,jlong ig,jstring idCapa,jboolean activa)` | JNI-Implementierung von `Nativo.interfazCapaEstablecerActiva`: aktiviert oder deaktiviert die Ebene `idCapa` der `InterfazGrafica`; gibt `false` zurück, wenn die id null ist oder die Ebene nicht existiert. |
| `jboolean nativoInterfazEstadoFijar(JNIEnv * env,jclass,jlong ig,jstring clave,jstring valorJson)` | JNI-Implementierung von `Nativo.interfazEstadoFijar`: setzt das JSON-Literal `valorJson` im Schlüssel `clave` des Zustands der `InterfazGrafica`; gibt `false` zurück, wenn ein Argument null ist oder die Operation fehlschlägt. |
| `jstring nativoInterfazEstadoLeer(JNIEnv * env,jclass,jlong ig,jstring clave)` | JNI-Implementierung von `Nativo.interfazEstadoLeer`: gibt den Wert des Schlüssels im Zustand der `InterfazGrafica` als JSON-Text zurück oder eine leere Zeichenkette. |
| `jboolean nativoInterfazCapaBotonPulsado(JNIEnv * env,jclass,jlong ig,jstring idCapa,jstring idWidget)` | JNI-Implementierung von `Nativo.interfazCapaBotonPulsado`: gibt zurück, ob die Schaltfläche `idWidget` der Ebene `idCapa` in diesem Frame gedrückt wurde. |
| `jboolean nativoInterfazCapaBotonSostiene(JNIEnv * env,jclass,jlong ig,jstring idCapa,jstring idWidget)` | JNI-Implementierung von `Nativo.interfazCapaBotonSostiene`: gibt zurück, ob die Schaltfläche `idWidget` der Ebene `idCapa` gehalten wird. |
| `jboolean nativoInterfazCapaBotonSobre(JNIEnv * env,jclass,jlong ig,jstring idCapa,jstring idWidget)` | JNI-Implementierung von `Nativo.interfazCapaBotonSobre`: gibt zurück, ob sich der Zeiger über der Schaltfläche `idWidget` der Ebene `idCapa` befindet. |
| `jboolean nativoCargarEscena(JNIEnv * env,jclass,jstring nombre)` | JNI-Implementierung von `Nativo.cargarEscena`: fordert den Wechsel zur Szene mit diesem Namen oder dieser id am Ende des Frames an; gibt `false` zurück, wenn er null ist oder nicht existiert. |
| `jstring nativoEscenaActual(JNIEnv * env,jclass)` | JNI-Implementierung von `Nativo.escenaActual`: gibt den Namen der geöffneten Szene zurück oder eine leere Zeichenkette. |
| `jint nativoCantidadEscenas(JNIEnv *,jclass)` | JNI-Implementierung von `Nativo.cantidadEscenas`: gibt die Anzahl der Szenen des Projekts zurück. |
| `jstring nativoNombreEscena(JNIEnv * env,jclass,jint indice)` | JNI-Implementierung von `Nativo.nombreEscena`: gibt den Namen der Szene an der angegebenen Position zurück oder eine leere Zeichenkette, wenn sie außerhalb des Bereichs liegt. |
| `jfloat nativoLuzAmbiente(JNIEnv *,jclass,jint canal)` | JNI-Implementierung von `Nativo.luzAmbiente`: gibt den Kanal (0 R, 1 G, 2 B) der Umgebungslichtfarbe zurück. |
| `void nativoFijarLuzAmbiente(JNIEnv *,jclass,jfloat r,jfloat g,jfloat b)` | JNI-Implementierung von `Nativo.fijarLuzAmbiente`: weist die Umgebungslichtfarbe der Szene zu. |
| `jboolean nativoNieblaActiva(JNIEnv *,jclass)` | JNI-Implementierung von `Nativo.nieblaActiva`: gibt zurück, ob der Nebel aktiv ist. |
| `void nativoFijarNieblaActiva(JNIEnv *,jclass,jboolean activa)` | JNI-Implementierung von `Nativo.fijarNieblaActiva`: aktiviert oder deaktiviert den Nebel. |
| `jfloat nativoColorNiebla(JNIEnv *,jclass,jint canal)` | JNI-Implementierung von `Nativo.colorNiebla`: gibt den Kanal (0 R, 1 G, 2 B) der Nebelfarbe zurück. |
| `void nativoFijarColorNiebla(JNIEnv *,jclass,jfloat r,jfloat g,jfloat b)` | JNI-Implementierung von `Nativo.fijarColorNiebla`: weist die Nebelfarbe zu. |
| `jfloat nativoNieblaInicio(JNIEnv *,jclass)` | JNI-Implementierung von `Nativo.nieblaInicio`: gibt die Entfernung zur Kamera zurück, ab der der Nebel beginnt. |
| `jfloat nativoNieblaFin(JNIEnv *,jclass)` | JNI-Implementierung von `Nativo.nieblaFin`: gibt die Entfernung zur Kamera zurück, ab der der Nebel die Szene vollständig bedeckt. |
| `void nativoFijarDistanciaNiebla(JNIEnv *,jclass,jfloat inicio,jfloat fin)` | JNI-Implementierung von `Nativo.fijarDistanciaNiebla`: weist die Start- und Endentfernungen des Nebels zu. |
| `jint nativoTareaEnSegundoPlano(JNIEnv *,jclass,jobject trabajo,jobject alTerminar)` | JNI-Implementierung von `Nativo.tareaEnSegundoPlano`: stellt das `Runnable` `trabajo` in einem Hintergrund-Thread in die Warteschlange und, sofern angegeben, `alTerminar` am Ende im Hauptthread; die Java-Referenzen werden gehalten, bis die Aufgabe beendet ist. Gibt die id der Aufgabe zurück oder 0, wenn `trabajo` null ist. |
| `jint nativoTareaEnHiloPrincipal(JNIEnv *,jclass,jobject funcion)` | JNI-Implementierung von `Nativo.tareaEnHiloPrincipal`: stellt das `Runnable` zur Ausführung im Hauptthread in die Warteschlange; gibt die id der Aufgabe zurück oder 0, wenn es null ist. |
| `jint nativoTareaDespues(JNIEnv *,jclass,jfloat segundos,jobject funcion)` | JNI-Implementierung von `Nativo.tareaDespues`: plant die Ausführung des `Runnable` im Hauptthread nach `segundos`; gibt die id der Aufgabe zurück oder 0, wenn es null ist. |
| `jboolean nativoTareaCancelar(JNIEnv *,jclass,jint id)` | JNI-Implementierung von `Nativo.tareaCancelar`: bricht die Aufgabe mit dieser id ab; gibt zurück, ob sie existierte. |
| `jboolean nativoTareaCancelada(JNIEnv *,jclass)` | JNI-Implementierung von `Nativo.tareaCancelada`: gibt zurück, ob die im aktuellen Thread laufende Aufgabe abgebrochen wurde. |
| `jboolean nativoEsHiloPrincipal(JNIEnv *,jclass)` | JNI-Implementierung von `Nativo.esHiloPrincipal`: gibt zurück, ob der aktuelle Thread der Hauptthread ist (oder `true`, wenn der Hauptthread noch nicht registriert wurde). |
| `jboolean nativoRedIniciarServidor(JNIEnv *,jclass,jint puerto,jint maxJugadores,jstring clave,jint idJuego,jstring ipEscucha,jboolean jugadorLocal)` | JNI-Implementierung von `Nativo.redIniciarServidor`: startet einen Netzwerkserver mit Port, maximaler Spielerzahl, Passwort, Spiel-id, Lausch-IP und optionalem lokalem Spieler; gibt `false` zurück, wenn keine Dienste vorhanden sind oder dies fehlschlägt. |
| `jboolean nativoRedConectar(JNIEnv *,jclass,jstring direccion,jint puerto,jstring clave,jstring datosEntrada,jint idJuego)` | JNI-Implementierung von `Nativo.redConectar`: startet die Verbindung zu einem Server mit Adresse, Port, Passwort, Beitrittsdaten und Spiel-id; das Ergebnis trifft über Benachrichtigungen ein. Gibt `false` zurück, wenn die Adresse null ist oder nicht gestartet werden konnte. |
| `void nativoRedDesconectar(JNIEnv *,jclass)` | JNI-Implementierung von `Nativo.redDesconectar`: schließt die Netzwerkverbindung oder den Netzwerkserver. |
| `jboolean nativoRedExpulsar(JNIEnv *,jclass,jint jugador)` | JNI-Implementierung von `Nativo.redExpulsar`: wirft den angegebenen Spieler hinaus (nur auf dem Server); gibt zurück, ob dies möglich war. |
| `jint nativoRedEstado(JNIEnv *,jclass)` | JNI-Implementierung von `Nativo.redEstado`: gibt den Netzwerkstatus zurück: 0 getrennt, 1 Server, 2 verbindend, 3 verbunden. |
| `jint nativoRedMiId(JNIEnv *,jclass)` | JNI-Implementierung von `Nativo.redMiId`: gibt die eigene Spieler-id zurück (0 Server, 1 bis 16 Client) oder -1, wenn getrennt. |
| `jintArray nativoRedJugadores(JNIEnv *,jclass)` | JNI-Implementierung von `Nativo.redJugadores`: gibt ein Array `int[]` mit den ids der verbundenen Spieler zurück. |
| `jfloat nativoRedPing(JNIEnv *,jclass,jint jugador)` | JNI-Implementierung von `Nativo.redPing`: gibt die Round-Trip-Zeit zum Spieler in Millisekunden zurück oder -1, wenn sie nicht bekannt ist. |
| `jfloat nativoRedPerdida(JNIEnv *,jclass,jint jugador)` | JNI-Implementierung von `Nativo.redPerdida`: gibt den Anteil der mit dem Spieler verlorenen Pakete zurück (0 bis 1). |
| `jint nativoRedUltimoMotivo(JNIEnv *,jclass)` | JNI-Implementierung von `Nativo.redUltimoMotivo`: gibt den Code des Grundes der letzten Trennung oder des letzten Fehlers zurück (0 keiner). |
| `jboolean nativoRedEnviar(JNIEnv *,jclass,jint destino,jstring tipo,jbyteArray datos,jint canal)` | JNI-Implementierung von `Nativo.redEnviar`: sendet an das Ziel eine Nachricht des angegebenen Typs mit den Bytes aus `datos` über den angegebenen Kanal (0 unzuverlässig, 1 zuverlässig, 2 geordnet); gibt `false` zurück, wenn der Typ null ist oder dies fehlschlägt. |
| `jint nativoRedSuscribir(JNIEnv *,jclass,jint aviso,jstring tipo,jobject oyente)` | JNI-Implementierung von `Nativo.redSuscribir`: registriert den Java-Listener für die angegebene Netzwerkbenachrichtigung und den angegebenen Nachrichtentyp und hält ihn mit einer globalen Referenz, bis er abgemeldet wird; gibt die Abonnement-id zurück oder 0 bei einem Fehlschlag. |
| `jboolean nativoRedDesuscribir(JNIEnv *,jclass,jint id)` | JNI-Implementierung von `Nativo.redDesuscribir`: kündigt das Netzwerkabonnement mit dieser id; gibt zurück, ob es existierte. |
| `jboolean nativoCargarEscenaIndice(JNIEnv *,jclass,jint indice)` | JNI-Implementierung von `Nativo.cargarEscenaIndice`: fordert den Wechsel zur Szene an der angegebenen Position der Projektliste an; gibt `false` zurück, wenn sie nicht existiert oder im Frame bereits eine Anforderung erfolgte. |
| `jboolean nativoRecargarEscena(JNIEnv *,jclass)` | JNI-Implementierung von `Nativo.recargarEscena`: lädt die geöffnete Szene von Anfang an neu; gibt zurück, ob dies angefordert werden konnte. |
| `jstring nativoEscenaActualId(JNIEnv *,jclass)` | JNI-Implementierung von `Nativo.escenaActualId`: gibt die id der geöffneten Szene zurück oder eine leere Zeichenkette. |
| `jint nativoEscenaActualIndice(JNIEnv *,jclass)` | JNI-Implementierung von `Nativo.escenaActualIndice`: gibt die Position der geöffneten Szene in der Projektliste zurück oder -1. |
| `jboolean nativoExisteEscena(JNIEnv *,jclass,jstring nombreOId)` | JNI-Implementierung von `Nativo.existeEscena`: gibt zurück, ob eine Szene mit diesem Namen oder dieser id existiert. |
| `jint nativoEscenaSuscribir(JNIEnv *,jclass,jint aviso,jobject oyente)` | JNI-Implementierung von `Nativo.escenaSuscribir`: registriert den Java-Listener für die angegebene Szenenwechsel-Benachrichtigung und hält ihn mit einer globalen Referenz; gibt die Abonnement-id zurück oder 0 bei einem Fehlschlag. |
| `jboolean nativoEscenaDesuscribir(JNIEnv *,jclass,jint id)` | JNI-Implementierung von `Nativo.escenaDesuscribir`: kündigt das Szenenabonnement mit dieser id; gibt zurück, ob es existierte. |
| `jboolean nativoRedCambiarEscenaParaTodos(JNIEnv *,jclass,jstring nombre)` | JNI-Implementierung von `Nativo.redCambiarEscenaParaTodos`: wechselt vom Server aus die Szene aller Spieler; gibt `false` zurück, wenn es kein Server ist, die Szene nicht existiert oder bereits ein Wechsel läuft. |
| `jboolean nativoPartidaFijarNumero(JNIEnv *,jclass,jstring clave,jdouble valor)` | JNI-Implementierung von `Nativo.partidaFijarNumero`: speichert eine Zahl unter dem Schlüssel in den Partiedaten; gibt `false` zurück, wenn der Schlüssel null ist oder dies fehlschlägt. |
| `jboolean nativoPartidaFijarTexto(JNIEnv *,jclass,jstring clave,jstring valor)` | JNI-Implementierung von `Nativo.partidaFijarTexto`: speichert einen Text unter dem Schlüssel in den Partiedaten; gibt `false` zurück, wenn ein Argument null ist oder dies fehlschlägt. |
| `jboolean nativoPartidaFijarLogico(JNIEnv *,jclass,jstring clave,jboolean valor)` | JNI-Implementierung von `Nativo.partidaFijarLogico`: speichert einen booleschen Wert unter dem Schlüssel in den Partiedaten; gibt `false` zurück, wenn der Schlüssel null ist oder dies fehlschlägt. |
| `jboolean nativoPartidaFijarJson(JNIEnv *,jclass,jstring clave,jstring json)` | JNI-Implementierung von `Nativo.partidaFijarJson`: speichert einen JSON-Wert (Liste oder Objekt) unter dem Schlüssel in den Partiedaten; gibt `false` zurück, wenn ein Argument null ist oder das JSON ungültig ist. |
| `jint nativoPartidaTipo(JNIEnv *,jclass,jstring clave)` | JNI-Implementierung von `Nativo.partidaTipo`: gibt den Typ des Partiedatums zurück: 0 nicht vorhanden, 1 Zahl, 2 Text, 3 boolesch, 4 JSON. |
| `jdouble nativoPartidaNumero(JNIEnv *,jclass,jstring clave,jdouble porDefecto)` | JNI-Implementierung von `Nativo.partidaNumero`: gibt die unter dem Schlüssel gespeicherte Zahl zurück oder `porDefecto`, wenn sie nicht existiert oder einen anderen Typ hat. |
| `jstring nativoPartidaTexto(JNIEnv *,jclass,jstring clave)` | JNI-Implementierung von `Nativo.partidaTexto`: gibt den unter dem Schlüssel gespeicherten Text zurück oder `null`, wenn er nicht existiert oder einen anderen Typ hat. |
| `jboolean nativoPartidaLogico(JNIEnv *,jclass,jstring clave,jboolean porDefecto)` | JNI-Implementierung von `Nativo.partidaLogico`: gibt den unter dem Schlüssel gespeicherten booleschen Wert zurück oder `porDefecto`, wenn er nicht existiert oder einen anderen Typ hat. |
| `jstring nativoPartidaJson(JNIEnv *,jclass,jstring clave)` | JNI-Implementierung von `Nativo.partidaJson`: gibt das unter dem Schlüssel gespeicherte JSON als Text zurück oder `null`, wenn es nicht existiert oder einen anderen Typ hat. |
| `jboolean nativoPartidaBorrar(JNIEnv *,jclass,jstring clave)` | JNI-Implementierung von `Nativo.partidaBorrar`: löscht den Schlüssel aus den Partiedaten; gibt zurück, ob er existierte. |
| `void nativoPartidaLimpiar(JNIEnv *,jclass)` | JNI-Implementierung von `Nativo.partidaLimpiar`: löscht alle Partiedaten. |
| `jint nativoPartidaCantidad(JNIEnv *,jclass)` | JNI-Implementierung von `Nativo.partidaCantidad`: gibt die Anzahl der Schlüssel der Partiedaten zurück. |
| `jstring nativoPartidaClave(JNIEnv *,jclass,jint indice)` | JNI-Implementierung von `Nativo.partidaClave`: gibt den Schlüssel an der angegebenen Position in alphabetischer Reihenfolge zurück oder `null`, wenn sie außerhalb des Bereichs liegt. |
| `jboolean nativoPartidaGuardar(JNIEnv *,jclass,jstring ruta)` | JNI-Implementierung von `Nativo.partidaGuardar`: schreibt alle Partiedaten in eine JSON-Datei relativ zum Arbeitsordner des Spiels; gibt zurück, ob gespeichert wurde. |
| `jboolean nativoPartidaCargar(JNIEnv *,jclass,jstring ruta)` | JNI-Implementierung von `Nativo.partidaCargar`: ersetzt die Partiedaten durch die der angegebenen JSON-Datei; bei einem Fehlschlag wird nichts geändert und `false` zurückgegeben. |
| `jboolean nativoLlevarObjetoAEscena(JNIEnv *,jclass,jlong objeto)` | JNI-Implementierung von `Nativo.llevarObjetoAEscena`: markiert das Objekt und seine Kinder, damit sie beim nächsten Szenenwechsel in die Zielszene übertragen werden; gibt `false` zurück, wenn das Handle 0 ist oder die Diensttabelle die Funktion nicht anbietet. |
| `jboolean nativoMantenerObjetoEntreEscenas(JNIEnv *,jclass,jlong objeto,jboolean mantener)` | JNI-Implementierung von `Nativo.mantenerObjetoEntreEscenas`: markiert das Objekt als über Szenenwechsel hinweg persistent oder hebt die Markierung auf; gibt `false` zurück, wenn das Handle 0 ist oder die Diensttabelle die Funktion nicht anbietet. |
| `jboolean nativoEsObjetoPersistente(JNIEnv *,jclass,jlong objeto)` | JNI-Implementierung von `Nativo.esObjetoPersistente`: gibt zurück, ob das Objekt als szenenübergreifend persistent markiert ist. |
| `jlong nativoEventoSuscribir(JNIEnv * env,jclass,jstring nombreEvento,jlong filtroObjeto,jstring etiquetaA,jstring etiquetaB,jstring claveUnica,jobject oyente)` | JNI-Implementierung von `Nativo.eventoSuscribir`: registriert den Java-Listener für das benannte Ereignis mit optionalen Filtern nach Objekt, zwei Tags und eindeutigem Schlüssel und hält ihn mit einer globalen Referenz; gibt die Abonnement-id zurück oder 0, wenn der Name oder der Listener null ist oder dies fehlschlägt. |
| `jboolean nativoEventoDesuscribir(JNIEnv *,jclass,jlong id)` | JNI-Implementierung von `Nativo.eventoDesuscribir`: kündigt das Ereignisabonnement mit dieser id; gibt zurück, ob es existierte. |
| `jboolean nativoEventoPublicar(JNIEnv * env,jclass,jstring nombre,jstring datos,jlong emisor)` | JNI-Implementierung von `Nativo.eventoPublicar`: veröffentlicht das benannte Ereignis mit seinem Datentext und dem sendenden Objekt; gibt `false` zurück, wenn der Name null ist oder dies fehlschlägt. |
| `jboolean nativoEventoEsDelMotor(JNIEnv * env,jclass,jstring nombre)` | JNI-Implementierung von `Nativo.eventoEsDelMotor`: gibt zurück, ob der Name einem engineeigenen Ereignis entspricht. |
| `jint nativoEventoCantidadSuscriptores(JNIEnv * env,jclass,jstring nombre)` | JNI-Implementierung von `Nativo.eventoCantidadSuscriptores`: gibt die Anzahl der Abonnenten des benannten Ereignisses zurück. |
| `jboolean nativoObjetoValido(JNIEnv *,jclass,jlong objeto)` | JNI-Implementierung von `Nativo.objetoValido`: gibt zurück, ob das Handle einem lebenden Objekt in der aktuellen Szene entspricht. |
| `jboolean nativoReproducirMusicaBucle(JNIEnv * env,jclass,jstring ruta,jfloat volumen,jfloat fundido,jboolean bucle)` | JNI-Implementierung von `Nativo.reproducirMusicaBucle`: spielt den Titel mit Lautstärke, Überblendung und Schleife ab; gibt `false` zurück, wenn ein erforderliches Argument null ist oder die Diensttabelle die Funktion nicht anbietet. |
| `jstring nativoMusicaActual(JNIEnv * env,jclass)` | JNI-Implementierung von `Nativo.musicaActual`: gibt den Pfad des aktuellen Musiktitels zurück oder eine leere Zeichenkette. |
| `jboolean nativoMusicaSonando(JNIEnv *,jclass)` | JNI-Implementierung von `Nativo.musicaSonando`: gibt zurück, ob Musik läuft. |
| `jboolean nativoFijarEfectoPantalla(JNIEnv *,jclass,jstring,jfloat,jfloat)` | JNI-Implementierung von `Nativo.fijarEfectoPantalla`: schaltet den Bildschirmeffekt (Pfad eines Fragment-Shaders des Projekts) innerhalb von `segundos` bis zur angegebenen Intensität ein, blendet ihn über oder schaltet ihn aus; gibt `false` zurück, wenn ein erforderliches Argument null ist oder die Diensttabelle die Funktion nicht anbietet. |
| `jfloat nativoEfectoPantalla(JNIEnv *,jclass,jstring)` | JNI-Implementierung von `Nativo.efectoPantalla`: gibt die aktuelle Intensität des Bildschirmeffekts zurück (0, wenn er ausgeschaltet oder nicht verfügbar ist). |
| `jfloat nativoRaycastCapas(JNIEnv *,jclass,jfloat,jfloat,jfloat,jfloat,jfloat,jfloat,jfloat,jint)` | JNI-Implementierung von `Nativo.raycastCapas`: wirft einen Strahl vom Ursprung in der angegebenen Richtung und Reichweite gegen die Körper der Ebenen aus `mascara`; gibt die Entfernung zum Treffer zurück oder -1, wenn nichts getroffen wird oder die Funktion nicht verfügbar ist. |
| `jint nativoMascaraDeCapa(JNIEnv *,jclass,jstring)` | JNI-Implementierung von `Nativo.mascaraDeCapa`: gibt das Maskenbit der benannten Physikebene zurück oder 0, wenn sie nicht existiert. |
| `jboolean nativoCuerpoDormido(JNIEnv *,jclass,jlong)` | JNI-Implementierung von `Nativo.cuerpoDormido`: gibt zurück, ob der Rigid Body des Objekts schläft. |
| `jboolean nativoDespertarCuerpo(JNIEnv *,jclass,jlong)` | JNI-Implementierung von `Nativo.despertarCuerpo`: weckt den Rigid Body des Objekts auf; gibt `false` zurück, wenn ein erforderliches Argument null ist oder die Diensttabelle die Funktion nicht anbietet. |
| `jstring nativoCalidadPerfil(JNIEnv *,jclass)` | JNI-Implementierung von `Nativo.calidadPerfil`: gibt das aktuelle Qualitätsprofil zurück (`bajo`, `medio`, `alto` oder `personalizado`). |
| `jboolean nativoCalidadFijarPerfil(JNIEnv *,jclass,jstring)` | JNI-Implementierung von `Nativo.calidadFijarPerfil`: wendet während der Partie ein Qualitätsprofil an, ohne es im Projekt zu speichern; gibt `false` zurück, wenn ein erforderliches Argument null ist oder die Diensttabelle die Funktion nicht anbietet. |
| `jboolean nativoFijarParametroEfectoPantalla(JNIEnv *,jclass,jstring,jint,jfloat)` | JNI-Implementierung von `Nativo.fijarParametroEfectoPantalla`: weist einen der vier Parameter (Index 0 bis 3) des Bildschirmeffekts zu; gibt `false` zurück, wenn ein erforderliches Argument null ist oder die Diensttabelle die Funktion nicht anbietet. |
| `void nativoQuitarEfectosPantalla(JNIEnv *,jclass)` | JNI-Implementierung von `Nativo.quitarEfectosPantalla`: schaltet alle Bildschirmeffekte aus. |
| `jlong nativoObjetoActivoPorNombre(JNIEnv * env,jclass,jstring nombre)` | JNI-Implementierung von `Nativo.objetoActivoPorNombre`: gibt das Handle des ersten aktiven Objekts mit diesem Namen zurück oder 0. |
| `jboolean nativoMantenerObjetoUnicoEntreEscenas(JNIEnv * env,jclass,jlong objeto,jstring clave)` | JNI-Implementierung von `Nativo.mantenerObjetoUnicoEntreEscenas`: behält das Objekt szenenübergreifend als durch `clave` identifizierte eindeutige Instanz bei; gibt `false` zurück, wenn ein erforderliches Argument null ist oder die Diensttabelle die Funktion nicht anbietet. |
| `jstring nativoDirectorioGuardado(JNIEnv * env,jclass)` | JNI-Implementierung von `Nativo.directorioGuardado`: gibt den Speicherordner des Benutzers zurück oder eine leere Zeichenkette. |
| `jboolean nativoPartidaGuardarEnUsuario(JNIEnv * env,jclass,jstring nombreArchivoRelativo)` | JNI-Implementierung von `Nativo.partidaGuardarEnUsuario`: speichert die Partiedaten in einer Datei relativ zum Speicherordner des Benutzers; gibt `false` zurück, wenn ein erforderliches Argument null ist oder die Diensttabelle die Funktion nicht anbietet. |
| `jboolean nativoPartidaCargarDeUsuario(JNIEnv * env,jclass,jstring nombreArchivoRelativo)` | JNI-Implementierung von `Nativo.partidaCargarDeUsuario`: lädt die Partiedaten aus einer Datei im Speicherordner des Benutzers; gibt `false` zurück, wenn ein erforderliches Argument null ist oder die Diensttabelle die Funktion nicht anbietet. |
| `jint nativoPartidaGuardarEnUsuarioAsincrono(JNIEnv * env,jclass,jstring nombreArchivoRelativo,jobject alTerminar)` | JNI-Implementierung von `Nativo.partidaGuardarEnUsuarioAsincrono`: speichert die Partiedaten im Hintergrund im Benutzerordner und ruft, sofern angegeben, am Ende den Java-Listener auf; gibt die id der Operation zurück oder 0, wenn sie nicht gestartet werden konnte. |
| `jboolean nativoInterfazNativaAlgunBotonSostenido(JNIEnv *,jclass,jlong interfaz)` | JNI-Implementierung von `Nativo.interfazNativaAlgunBotonSostenido`: gibt zurück, ob eine Schaltfläche des `Canvas` gehalten wird. |
| `jboolean nativoInterfazCapaAlgunBotonSostenido(JNIEnv * env,jclass,jlong ig,jstring idCapa)` | JNI-Implementierung von `Nativo.interfazCapaAlgunBotonSostenido`: gibt zurück, ob eine Schaltfläche der Ebene `idCapa` der `InterfazGrafica` gehalten wird. |
| `jboolean nativoMantenerObjetoUnicoEntreEscenasOpciones(JNIEnv * env,jclass,jlong objeto,jstring clave,jboolean reemplazarCopiasPorNombre)` | JNI-Implementierung von `Nativo.mantenerObjetoUnicoEntreEscenasOpciones`: wie `mantenerObjetoUnicoEntreEscenas`, mit der Option, gleichnamige Kopien zu ersetzen; ohne Unterstützung dieser Option in der Diensttabelle funktioniert es nur mit `false`. |
| `jboolean nativoPartidaGuardarEnUsuarioPorPrefijo(JNIEnv * env,jclass,jstring nombreArchivoRelativo,jstring prefijo)` | JNI-Implementierung von `Nativo.partidaGuardarEnUsuarioPorPrefijo`: speichert im Benutzerordner nur die Partiedaten, deren Schlüssel mit `prefijo` beginnen; gibt `false` zurück, wenn ein erforderliches Argument null ist oder die Diensttabelle die Funktion nicht anbietet. |
| `jint nativoPartidaGuardarEnUsuarioPorPrefijoAsincrono(JNIEnv * env,jclass,jstring nombreArchivoRelativo,jstring prefijo,jobject alTerminar)` | JNI-Implementierung von `Nativo.partidaGuardarEnUsuarioPorPrefijoAsincrono`: wie `partidaGuardarEnUsuarioPorPrefijo`, im Hintergrund und mit optionalem Java-Listener am Ende; gibt die id der Operation zurück oder 0, wenn sie nicht gestartet werden konnte. |
| `jboolean nativoPartidaCargarDeUsuarioOpciones(JNIEnv * env,jclass,jstring nombreArchivoRelativo,jboolean mezclar)` | JNI-Implementierung von `Nativo.partidaCargarDeUsuarioOpciones`: lädt die Partiedaten aus dem Benutzerordner und ersetzt sie oder kombiniert sie mit `mezclar` mit den aktuellen; gibt `false` zurück, wenn ein erforderliches Argument null ist oder die Diensttabelle die Funktion nicht anbietet. |
| `jlong nativoPartidaSuscribirCambio(JNIEnv * env,jclass,jstring claveOPrefijo,jboolean esPrefijo,jobject oyente)` | JNI-Implementierung von `Nativo.partidaSuscribirCambio`: registriert einen Java-Listener, der aufgerufen wird, wenn sich der angegebene Schlüssel oder ein beliebiger Schlüssel mit diesem Präfix ändert; gibt die Abonnement-id zurück oder 0 bei einem Fehlschlag. |
| `jboolean nativoPartidaDesuscribirCambio(JNIEnv *,jclass,jlong id)` | JNI-Implementierung von `Nativo.partidaDesuscribirCambio`: kündigt das Abonnement für Änderungen der Partiedaten; gibt `false` zurück, wenn die id nicht positiv ist oder nicht existierte. |
| `bool registrarNativos(const std::string & clasesDir,std::string & error)` | Registriert mit `RegisterNatives` alle nativen Funktionen der Java-Klasse `Nativo`. Gibt `false` mit der Meldung in `error` zurück, wenn die Klasse nicht im Classpath ist oder die Registrierung fehlschlägt. |
| `bool asegurarSdkJavaCompilado(std::string & clasesDirOut,std::string & sdkDirOut,std::string & error)` | Schreibt die Quelltexte des eingebetteten Java-SDK in den Cache der aktuellen Runtime-Version (wobei die Klassen geleert werden, wenn sich die Version geändert hat) und kompiliert sie mit `javac`, falls eine Klasse fehlt. Gibt die Klassen- und Quellordner zurück; gibt `false` mit der Meldung in `error` zurück, wenn kein `javac` vorhanden ist oder die Kompilierung fehlschlägt. |
| `bool cargarClaseJvmEnComportamiento(const std::string & clasesDir,const std::string & nombreClase,const std::string & fuente,const std::string & mtimeFuente,const char * lenguaje,bool incluirPrivadosKotlin,ComportamientoCargado & salida,std::string & error)` | Startet bei Bedarf die JVM, registriert die Natives, lädt die Klasse mit einem eigenen Klassenlader (zwischengespeichert nach Ordner, Klasse und Datum des Quelltexts), löst ihre Callbacks auf, instanziiert sie und reflektiert ihre serialisierbaren Felder in `salida`. Gibt `false` mit der Meldung in `error` zurück, wenn ein Schritt fehlschlägt oder die erforderlichen Methoden fehlen. |

### [`Behaviour/Backends/BackendJavaNativosEscenas.cpp`](../../FunshiEngineGL/src/Behaviour/Backends/BackendJavaNativosEscenas.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `const MotorScript::ScriptServices * srv()` | Gibt die Tabelle der Skriptdienste zurück, wenn sie mindestens Version 22 bietet, oder `nullptr`. |
| `JNIEnv * envPrincipal()` | Gibt das `JNIEnv` des aktuellen Threads zurück, wenn er bereits an die JVM angehängt ist, andernfalls `nullptr`. |
| `std::u16string aUtf16(const char * s)` | Wandelt eine UTF-8-Zeichenkette in UTF-16 um und ersetzt ungültige Sequenzen durch U+FFFD. |
| `jstring nuevaCadena(JNIEnv * env,const char * s)` | Erstellt eine Java-Zeichenkette aus nach UTF-16 umgewandeltem UTF-8-Text und unterstützt dabei Zeichen außerhalb der Basic Multilingual Plane. |
| `std::string leerTexto(JNIEnv * env,jstring s)` | Gibt den Inhalt der Java-Zeichenkette als UTF-8 zurück, wobei Surrogatpaare kombiniert und einzelne Surrogate durch U+FFFD ersetzt werden; gibt eine leere Zeichenkette zurück, wenn `env` oder `s` null sind. |
| `jstring textoONulo(JNIEnv * env,const char * s)` | Gibt eine Java-Zeichenkette mit `s` zurück oder `null`, wenn `s` null ist. |
| `void llamarOyenteEscena(void * datos,const MotorScript::AvisoEscenaScript * a)` | Ruft `aviso(String, String)` des Java-Listeners mit der Szene und der anderen Szene der Benachrichtigung auf; wirft der Listener eine Ausnahme, wird sie in `std::cerr` beschrieben und gelöscht. |
| `void soltarOyenteEscena(void * datos)` | Gibt die globale JNI-Referenz des Szenen-Listeners frei. |
| `jboolean jb(bool v)` | Wandelt einen `bool` in `JNI_TRUE` oder `JNI_FALSE` um. |
| `void llamarAlGuardarJava(void * datos,bool ok)` | Ruft `listo(boolean)` des Java-Callbacks mit dem Ergebnis des Speichervorgangs auf; wirft er eine Ausnahme, wird sie in `std::cerr` beschrieben und gelöscht. |
| `void soltarAlGuardarJava(void * datos)` | Gibt die globale JNI-Referenz des Java-Callbacks für Speichern oder Datenänderung frei. |
| `void llamarAlCambiarDatoJava(void * datos,const char * clave)` | Ruft `cambio(String)` des Java-Listeners mit dem geänderten Schlüssel der Partiedaten auf; wirft er eine Ausnahme, wird sie in `std::cerr` beschrieben und gelöscht. |

### [`Behaviour/Backends/BackendJavaNativosEventos.cpp`](../../FunshiEngineGL/src/Behaviour/Backends/BackendJavaNativosEventos.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `const MotorScript::ScriptServices * srv()` | Gibt die Tabelle `ScriptServices` der Engine zurück, wenn sie existiert und ihre Version 24 oder höher ist; andernfalls `nullptr`. |
| `JNIEnv * envPrincipal()` | Gibt das `JNIEnv` des aktuellen Threads zurück, wenn die JVM erstellt und der Thread an sie angehängt ist; andernfalls wird `nullptr` zurückgegeben. |
| `std::u16string aUtf16(const char * s)` | Wandelt eine nullterminierte UTF-8-Zeichenkette in UTF-16 um, mit Surrogatpaaren für Codepunkte außerhalb der Basisebene; ungültige Sequenzen werden durch U+FFFD ersetzt. Mit `nullptr` wird eine leere Zeichenkette zurückgegeben. |
| `jstring nuevaCadena(JNIEnv * env,const char * s)` | Erstellt einen Java-`jstring` aus einer UTF-8-Zeichenkette, die zuvor mit `aUtf16` in UTF-16 umgewandelt wird. |
| `std::string leerTexto(JNIEnv * env,jstring s)` | Wandelt einen Java-`jstring` (UTF-16) in einen `std::string` in UTF-8 um, wobei Surrogatpaare zusammengeführt und einzelne Surrogate durch U+FFFD ersetzt werden. Gibt eine leere Zeichenkette zurück, wenn `env` oder `s` null sind. |
| `jlong aHandle(const void * ptr)` | Wandelt einen Zeiger der Engine in das `long`-Handle um, das Java erhält. |
| `void llamarOyenteEvento(void * datos,const MotorScript::EventoScriptC * ev)` | Ruft `aviso` des Java-Listeners mit allen Daten des Ereignisses auf: Name, Ursprung, Daten, Sender und bei Kollisionen Objekte, Collider, IDs, Namen, Tags, Punkt, Normale, Impuls und ob es ein Sensor ist. Verwendet einen lokalen JNI-Frame und beschreibt und löscht jede Ausnahme. |
| `void soltarOyenteEvento(void * datos)` | Gibt die globale JNI-Referenz des Ereignis-Listeners frei. |
| `jboolean jb(bool v)` | Wandelt einen C++-`bool` in `jboolean` um (`JNI_TRUE` oder `JNI_FALSE`). |

### [`Behaviour/Backends/BackendJavaNativosRed.cpp`](../../FunshiEngineGL/src/Behaviour/Backends/BackendJavaNativosRed.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `const MotorScript::ScriptServices * srv()` | Gibt die Tabelle `ScriptServices` der Engine zurück, wenn sie existiert und ihre Version 21 oder höher ist; andernfalls `nullptr`. |
| `JNIEnv * envPrincipal()` | Gibt das `JNIEnv` des aktuellen Threads zurück, wenn die JVM erstellt und der Thread an sie angehängt ist; andernfalls wird `nullptr` zurückgegeben. |
| `std::string cadena(JNIEnv * env,jstring s)` | Gibt den UTF-8-Inhalt der Java-Zeichenkette zurück oder eine leere, wenn sie null ist. |
| `void llamarOyente(void * datos,MotorScript::AvisoRedScript * a)` | Ruft `aviso(int, int, byte[], String)` des Java-Listeners mit dem Spieler, dem Grund, den Bytes der Nachricht (nur bei Nachrichtenbenachrichtigungen) und dem Text auf; bei der Benachrichtigung über eine Beitrittsanfrage wird in der Benachrichtigung gespeichert, ob der Listener sie annimmt. Beschreibt und löscht jede Ausnahme. |
| `void soltarOyente(void * datos)` | Gibt die globale JNI-Referenz des Netzwerk-Listeners frei. |

### [`Behaviour/Backends/BackendJavaNativosTareas.cpp`](../../FunshiEngineGL/src/Behaviour/Backends/BackendJavaNativosTareas.cpp)

#### `struct (anonym)::RunnablesTarea`

Paar globaler JNI-Referenzen auf die `Runnable` einer Aufgabe: die Hauptarbeit und diejenige, die beim Abschluss ausgeführt wird.

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `JNIEnv * envDeEsteHilo()` | Gibt das `JNIEnv` des aktuellen Threads zurück und hängt ihn als Daemon-Thread an die JVM an, falls er nicht angehängt war; gibt `nullptr` zurück, wenn keine JVM vorhanden ist oder der Vorgang fehlschlägt. |
| `void correr(jobject runnable)` | Ruft `run()` des Java-`Runnable` im aktuellen Thread auf; löst es eine Ausnahme aus, wird diese in `std::cerr` beschrieben und gelöscht. |
| `std::shared_ptr<RunnablesTarea> guardar(JNIEnv * env,jobject a,jobject b)` | Erstellt ein gemeinsam genutztes `RunnablesTarea` mit globalen Referenzen auf die nicht-null `Runnable`. |
| `TareasScript::Funcion liberador(std::shared_ptr<RunnablesTarea> r)` | Gibt eine Funktion zurück, die die globalen Referenzen des `RunnablesTarea` aus dem Thread freigibt, in dem sie ausgeführt wird. |

### [`Behaviour/Backends/BackendKotlin.h`](../../FunshiEngineGL/src/Behaviour/Backends/BackendKotlin.h)

#### `class BackendKotlin`

Backend für Kotlin-Skripte: kompiliert die `.kt` mit `kotlinc` gegen das eingebettete Java-SDK und Kotlin-SDK und delegiert das Laden in die JVM, die Callbacks und die Feldreflexion (einschließlich privater Kotlin-Felder) an ein internes `BackendJava`.

| Funktion | Beschreibung |
|---|---|
| `const char * lenguaje() const override` | Gibt `kotlin` zurück. |
| `bool compilarYCargar(const std::string & fuente,const std::string & nombreClase,ComportamientoCargado & salida,std::string & error) override` | Verwendet die vorkompilierte Klasse aus dem Manifest, falls vorhanden; andernfalls werden die kompilierten SDKs sichergestellt, der Quelltext mit `kotlinc` neu kompiliert, wenn die kompilierte Klasse fehlt oder älter als der Quelltext ist, und die Klasse in die JVM geladen. Gibt `false` mit der Meldung in `error` zurück, wenn der Quelltext oder `kotlinc` fehlt, die Kompilierung fehlschlägt oder das Laden fehlschlägt. |
| `void descargar(ComportamientoCargado & comportamiento) override` | Delegiert ohne besitzendes Objekt an `BackendJava::descargar`. |
| `void descargar(ComportamientoCargado & comportamiento,GameObject * owner) override` | Delegiert an `BackendJava::descargar`, das `detener` aufruft, wenn ein Besitzer vorhanden ist, und die Instanz freigibt. |
| `void llamarInicio(ComportamientoCargado & comportamiento,GameObject * owner) override` | Delegiert an `BackendJava::llamarInicio`. |
| `void llamarActivar(ComportamientoCargado & comportamiento,GameObject * owner) override` | Delegiert an `BackendJava::llamarActivar`. |
| `void llamarDesactivar(ComportamientoCargado & comportamiento,GameObject * owner) override` | Delegiert an `BackendJava::llamarDesactivar`. |
| `void llamarActualizar(ComportamientoCargado & comportamiento,GameObject * owner,float deltaTime) override` | Delegiert an `BackendJava::llamarActualizar`. |
| `void llamarDetener(ComportamientoCargado & comportamiento,GameObject * owner) override` | Delegiert an `BackendJava::llamarDetener`. |
| `void llamarContacto(ComportamientoCargado & comportamiento,GameObject * owner,Collider * propio,Collider * otro,TipoContacto tipo) override` | Delegiert an `BackendJava::llamarContacto`. |
| `void inyectar(ComportamientoCargado & comportamiento,const std::vector<ReflejoScripts::ValorCampo> & valores) override` | Delegiert an `BackendJava::inyectar`. |
| `std::vector<ReflejoScripts::ValorCampo> extraer(ComportamientoCargado & comportamiento) override` | Delegiert an `BackendJava::extraer`. |
| `static std::string kotlincRuta()` | Gibt den von `ResolucionKotlin` ausgehend vom Verzeichnis der ausführbaren Datei ermittelten Pfad von `kotlinc` zurück. |
| `static std::string kotlinStdlibRuta()` | Gibt den von `ResolucionKotlin` ermittelten Pfad von `kotlin-stdlib.jar` zurück. |
| `static bool disponible()` | Gibt zurück, ob der ermittelte Pfad von `kotlinc` einem ausführbaren Compiler entspricht. |
| `static bool asegurarSdkKotlinCompilado(std::string & clasesDirOut,std::string & error)` | Stellt das kompilierte Java-SDK sicher, schreibt `FunshiSdk.kt` in den SDK-Ordner und kompiliert sie mit `kotlinc`, falls ihre Klassen fehlen oder veraltet sind. Gibt den Klassenordner in `clasesDirOut` zurück oder `false` mit der Meldung in `error`. |

### [`Behaviour/Backends/BackendKotlin.cpp`](../../FunshiEngineGL/src/Behaviour/Backends/BackendKotlin.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `std::string leerTextoArchivo(const std::string & ruta)` | Gibt den vollständigen Inhalt der Datei zurück oder eine leere Zeichenkette, wenn sie nicht geöffnet werden kann. |
| `void escribirArchivoSiCambia(const std::string & ruta,const std::string & contenido)` | Schreibt `contenido` nach `ruta` und erstellt die nötigen Ordner, jedoch nur, wenn die Datei nicht existiert oder ihr Inhalt abweicht. |
| `std::string mtimeArchivo(const std::string & ruta)` | Gibt das Datum der letzten Änderung der Datei als Text zurück oder eine leere Zeichenkette, wenn es nicht gelesen werden kann. |

### [`Behaviour/Backends/BackendRust.h`](../../FunshiEngineGL/src/Behaviour/Backends/BackendRust.h)

#### `class BackendRust`

Backend für Rust-Skripte: kompiliert die `.rs` mit `rustc` zu einer dynamischen Bibliothek `cdylib`, die gegen das eingebettete SDK `funshi_sdk` gelinkt ist, lädt sie und verwendet die exportierten Funktionen `funshi_rs_*`, um die Instanz zu erzeugen, ihre Callbacks aufzurufen und serialisierbare Felder per JSON zu lesen und einzuspeisen.

| Funktion | Beschreibung |
|---|---|
| `const char * lenguaje() const override` | Gibt `rust` zurück. |
| `bool compilarYCargar(const std::string & fuente,const std::string & nombreClase,ComportamientoCargado & salida,std::string & error) override` | Verwendet die vorkompilierte Bibliothek aus dem Manifest oder kompiliert SDK und Skript mit `rustc` in den Cache pro Runtime-Version, lädt sie, prüft die Pflichtsymbole und die ABI-Version, erstellt die Instanz mit den API- und Diensttabellen und spiegelt ihre Felder aus JSON. Gibt `false` mit der Meldung in `error` zurück, wenn ein Schritt fehlschlägt. |
| `void descargar(ComportamientoCargado & comportamiento) override` | Entlädt das Verhalten ohne besitzendes Objekt, also ohne `detener` aufzurufen. |
| `void descargar(ComportamientoCargado & comportamiento,GameObject * owner) override` | Ist ein Besitzer vorhanden, wird `funshi_rs_detener` aufgerufen, die Instanz mit `funshi_rs_destruir` zerstört, die Bibliothek geschlossen und `comportamiento` zurückgesetzt. |
| `void llamarInicio(ComportamientoCargado & comportamiento,GameObject * owner) override` | Ruft `funshi_rs_iniciar` der Instanz auf, wenn das Verhalten gültig ist und nicht fehlgeschlagen ist. |
| `void llamarActivar(ComportamientoCargado & comportamiento,GameObject * owner) override` | Ruft `funshi_rs_activar` auf, sofern die Bibliothek es exportiert. |
| `void llamarDesactivar(ComportamientoCargado & comportamiento,GameObject * owner) override` | Ruft `funshi_rs_desactivar` auf, sofern die Bibliothek es exportiert. |
| `void llamarActualizar(ComportamientoCargado & comportamiento,GameObject * owner,float deltaTime) override` | Ruft `funshi_rs_actualizar` mit `deltaTime` auf. |
| `void llamarDetener(ComportamientoCargado & comportamiento,GameObject * owner) override` | Ruft `funshi_rs_detener` auf, sofern die Bibliothek es exportiert. |
| `void llamarContacto(ComportamientoCargado & comportamiento,GameObject * owner,Collider * propio,Collider * otro,TipoContacto tipo) override` | Ruft `funshi_rs_contacto` mit beiden Collidern und dem Kontakttyp als Ganzzahl auf, sofern die Bibliothek es exportiert. |
| `void inyectar(ComportamientoCargado & comportamiento,const std::vector<ReflejoScripts::ValorCampo> & valores) override` | Serialisiert die Werte als Zeilen `nombre=valor` und übergibt sie an `funshi_rs_inyectar_json` der Instanz; bewirkt nichts, wenn die Bibliothek diese Funktion nicht exportiert. |
| `std::vector<ReflejoScripts::ValorCampo> extraer(ComportamientoCargado & comportamiento) override` | Holt aus `funshi_rs_campos_json` das JSON-Array der Felder (Name, Typ und Wert) und gibt ihre Werte zurück; gibt eine leere Liste zurück, wenn keine Funktion vorhanden ist oder das JSON ungültig ist. |
| `static std::string rustcRuta()` | Gibt den von `ResolucionRust` erkannten Pfad von `rustc` zurück. |
| `static std::string cargoRuta()` | Gibt den von `ResolucionRust` ermittelten Pfad von `cargo` zurück. |
| `static std::string cacheDir()` | Gibt den Cache-Ordner der Rust-Skripte zurück: `funshi_scripts/rust` innerhalb von `TEMP` unter Windows oder von `TMPDIR` (bzw. `/tmp`) auf den übrigen Systemen. |
| `static bool disponible()` | Gibt zurück, ob der ermittelte Pfad von `rustc` einem ausführbaren Compiler entspricht. |

### [`Behaviour/Backends/BackendRust.cpp`](../../FunshiEngineGL/src/Behaviour/Backends/BackendRust.cpp)

#### `struct (anonym)::DatosRust`

Privater Zustand von `BackendRust` für ein geladenes Verhalten: Zeiger auf die Funktionen `funshi_rs_*` der Bibliothek für Zerstörung, Lebenszyklus, Kontakt und JSON-Felder.

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `std::string leerTexto(const std::string & ruta)` | Gibt den vollständigen Inhalt der Datei zurück oder eine leere Zeichenkette, wenn sie nicht geöffnet werden kann. |
| `void escribirSiCambia(const std::string & ruta,const std::string & contenido)` | Schreibt `contenido` nach `ruta` und erstellt dabei die nötigen Ordner, sofern die Datei nicht bereits mit genau diesem Inhalt existiert; so ändert sich ihr Änderungsdatum nicht unnötig. |
| `std::string mtimeDe(const std::string & ruta)` | Gibt das Datum der letzten Änderung von `ruta` als Text zurück (Zählerstand der Dateisystemuhr) oder eine leere Zeichenkette, wenn es nicht gelesen werden kann. |
| `std::string extensionBiblioteca()` | Gibt die Erweiterung dynamischer Bibliotheken der Plattform zurück: `.dll`, `.dylib` oder `.so`. |
| `std::string sanitizarNombreCrate(const std::string & nombre)` | Gibt einen gültigen Crate-Namen zurück, indem nicht alphanumerische Zeichen durch `_` ersetzt werden und `script_` vorangestellt wird, wenn er leer bleibt oder mit einer Ziffer beginnt. |
| `ReflejoScripts::TagTipo tagDesdeTexto(const std::string & tipo)` | Gibt die Feldtyp-Kennzeichnung für den Typnamen aus dem JSON zurück (`int`, `float`, `double`, `bool`); jeder andere wird als `Texto` behandelt. |

### [`Behaviour/Backends/BackendScript.h`](../../FunshiEngineGL/src/Behaviour/Backends/BackendScript.h)

#### `struct OpcionesCompilacionScript`

Optionen einer Skriptkompilierung: `estricto` (Warnungen als Fehler), `capturarWarnings` (die Warnungen des Compilers zurückgeben), `forzar` (das zwischengespeicherte Artefakt ignorieren) und `reusadoCacheOut`, ein optionaler Zeiger, über den das Backend angibt, ob es ein vorhandenes Artefakt wiederverwendet hat.

#### `class BackendScript`

Schnittstelle eines Skriptsprachen-Backends: kompiliert einen Quelltext zu einem Artefakt, lädt es, instanziiert das Verhalten in einem `ComportamientoCargado`, führt seine Lebenszyklus- und Kontakt-Callbacks aus und speist die serialisierbaren Felder ein oder liest sie aus. Implementiert wird sie von `BackendCpp` (gemeinsam genutzte Bibliothek), `BackendJava` (eingebettete JVM über JNI), `BackendKotlin` und `BackendRust`.

| Funktion | Beschreibung |
|---|---|
| `virtual ~BackendScript() = default` | Virtueller Standarddestruktor. |
| `virtual const char * lenguaje() const = 0` | Rein virtuelle Methode: gibt die Sprachkennung des Backends zurück (zum Beispiel `cpp` oder `java`). |
| `virtual bool compilarYCargar(const std::string & fuente,const std::string & nombreClase,ComportamientoCargado & salida,std::string & error) = 0` | Rein virtuelle Methode: kompiliert `fuente`, lädt das Artefakt und instanziiert die Klasse `nombreClase` in `salida`. Gibt `false` zurück und hinterlegt die Meldung in `error`, wenn ein Schritt fehlschlägt. |
| `virtual bool compilarYCargarConOpciones(const std::string & fuente,const std::string & nombreClase,ComportamientoCargado & salida,std::string & error,const OpcionesCompilacionScript & opciones,std::string * warningsOut=nullptr)` | Variante mit `OpcionesCompilacionScript` und optionaler Warnungsausgabe; die Standardimplementierung ignoriert die Optionen, leert `warningsOut` und delegiert an `compilarYCargar`. |
| `virtual bool tieneArtefactoVigente(const std::string & fuente,const std::string & nombreClase) const` | Gibt an, ohne den Compiler aufzurufen, ob für die Quelle ein vorkompiliertes oder gültiges gecachtes Artefakt existiert; die Standardimplementierung gibt `false` zurück. |
| `virtual void descargar(ComportamientoCargado & comportamiento) = 0` | Rein virtuelle Methode: gibt die Instanz und das Artefakt des Verhaltens frei und macht es ungültig. |
| `virtual void descargar(ComportamientoCargado & comportamiento,GameObject * owner) = 0` | Rein virtuelle Methode: wie `descargar`, aber mit dem besitzenden Objekt, damit die Implementierung vorher den Stopp-Callback aufrufen kann. |
| `virtual void llamarInicio(ComportamientoCargado & comportamiento,GameObject * owner) = 0` | Rein virtuelle Methode: ruft den Start-Callback des Verhaltens für `owner` auf. |
| `virtual void llamarActivar(ComportamientoCargado & comportamiento,GameObject * owner)` | Ruft den Aktivierungs-Callback des Verhaltens auf; die Standardimplementierung bewirkt nichts. |
| `virtual void llamarDesactivar(ComportamientoCargado & comportamiento,GameObject * owner)` | Ruft den Deaktivierungs-Callback des Verhaltens auf; die Standardimplementierung bewirkt nichts. |
| `virtual void llamarActualizar(ComportamientoCargado & comportamiento,GameObject * owner,float deltaTime) = 0` | Rein virtuelle Methode: ruft den Update-Callback pro Frame mit `deltaTime` in Sekunden auf. |
| `virtual void llamarDetener(ComportamientoCargado & comportamiento,GameObject * owner) = 0` | Rein virtuelle Methode: ruft den Stopp-Callback des Verhaltens auf. |
| `virtual void llamarContacto(ComportamientoCargado &,GameObject *,Collider *,Collider *,TipoContacto)` | Ruft den Callback für physischen Kontakt (Beginn, Fortbestehen oder Ende) zwischen dem eigenen und dem anderen Collider auf; die Standardimplementierung bewirkt nichts. |
| `virtual void inyectar(ComportamientoCargado & comportamiento,const std::vector<ReflejoScripts::ValorCampo> & valores)` | Schreibt die Werte der serialisierbaren Felder in die Instanz, indem sie nach Namen zugeordnet werden; die Standardimplementierung verwendet `inyectarCampos`, die für Instanzen mit zusammenhängendem C++-Speicher gilt. |
| `virtual std::vector<ReflejoScripts::ValorCampo> extraer(ComportamientoCargado & comportamiento)` | Gibt die aktuellen Werte der serialisierbaren Felder der Instanz zurück; die Standardimplementierung verwendet `extraerCampos`. |

### [`Behaviour/Backends/CacheArtefactosCpp.h`](../../FunshiEngineGL/src/Behaviour/Backends/CacheArtefactosCpp.h)

#### `struct CacheArtefactosCpp::EstadoRegistro`

Globaler, durch einen mutex geschützter Zustand des C++-Artefakt-Caches: ein Kompilierungs-mutex pro Artefaktpfad, die Anzahl aktiver Ladevorgänge pro Artefakt, das letzte Artefakt jedes Basis-Hashs und der Basis-Hash jedes Artefakts.

#### `struct CacheArtefactosCpp::MemoHuellas`

Memo der Versionsfingerabdrücke pro Ladesitzung, durch einen Mutex geschützt: die Anzahl offener Sitzungen, eine Generation, die sich beim Öffnen der ersten und beim Schließen der letzten Sitzung ändert, und die bereits berechneten Fingerabdrücke je Quelldatei und Include-Verzeichnissen.

#### `class CacheArtefactosCpp::SesionHuellas`

RAII-Guard, der bei seiner Konstruktion eine Sitzung des Fingerabdruck-Memos öffnet und sie bei seiner Zerstörung schließt; Sitzungen können verschachtelt werden.

| Funktion | Beschreibung |
|---|---|
| `SesionHuellas()` | Konstruktor: öffnet eine Sitzung mit `abrirSesionHuellas`. |
| `~SesionHuellas()` | Destruktor: schließt die Sitzung mit `cerrarSesionHuellas`. |
| `SesionHuellas(const SesionHuellas &) = delete` | Gelöschter Kopierkonstruktor: `SesionHuellas` kann nicht kopiert werden. |
| `SesionHuellas & operator =(const SesionHuellas &) = delete` | Gelöschter Kopierzuweisungsoperator: `SesionHuellas` kann nicht kopiert werden. |

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `inline std::uint64_t fnv1a64(const void * datos,std::size_t bytes,std::uint64_t semilla=14695981039346656037ULL)` | Gibt den 64-Bit-FNV-1a-Hash von `bytes` Bytes aus `datos` zurück, ausgehend von `semilla`, um Hashes zu verketten. |
| `inline std::uint64_t fnv1a64Texto(const std::string & texto,std::uint64_t semilla=14695981039346656037ULL)` | Gibt den 64-Bit-FNV-1a-Hash des Inhalts von `texto` zurück, ausgehend von `semilla`. |
| `inline std::string hex64(std::uint64_t valor)` | Gibt `valor` als 16 Hexadezimalziffern mit führenden Nullen zurück. |
| `inline bool extraerIncludeDeLinea(const std::string & linea,std::string & rutaOut,bool & esComillasOut)` | Ist die Zeile eine `#include`-Direktive mit Anführungszeichen oder spitzen Klammern, wird der eingebundene Pfad in `rutaOut` geschrieben, in `esComillasOut` angegeben, ob Anführungszeichen verwendet werden, und `true` zurückgegeben; andernfalls wird `false` zurückgegeben. |
| `inline void acumularHuellaArchivoRec(const std::filesystem::path & archivo,const std::vector<std::string> & dirsInclude,std::unordered_set<std::string> & visitados,std::uint64_t & h,int profundidad)` | Akkumuliert in `h` die Größe und den Inhalt der Datei und rekursiv die jedes Includes, das in ihrem Ordner (nur Anführungszeichen) oder in `dirsInclude` aufgelöst wird. Besucht jede Datei einmal und ist auf 32 Ebenen und 256 Dateien begrenzt. |
| `inline std::string huellaVersionFuente(const std::string & fuente,const std::vector<std::string> & dirsInclude={})` | Gibt hexadezimal einen Fingerabdruck der Quelldatei und aller von ihr aus auflösbaren Includes zurück, sodass er sich ändert, wenn sich eine dieser Dateien ändert. |
| `inline MemoHuellas & memoHuellas()` | Gibt die einzige (statische) Instanz von `MemoHuellas` zurück. |
| `inline void abrirSesionHuellas()` | Öffnet eine Memo-Sitzung; beim Öffnen der ersten wird das Memo geleert und die Generation geändert. |
| `inline void cerrarSesionHuellas()` | Schließt eine Memo-Sitzung; beim Schließen der letzten wird das Memo geleert und die Generation geändert, sodass der nächste Ladevorgang die Dateien erneut liest. |
| `inline std::string huellaVersionFuenteMemo(const std::string & fuente,const std::vector<std::string> & dirsInclude={})` | Wie `huellaVersionFuente`, berechnet aber bei offener Sitzung den Fingerabdruck jeder Quelldatei und Include-Verzeichnisse nur einmal und verwendet ihn wieder, bis die letzte Sitzung geschlossen wird; ohne Sitzung wird er immer berechnet. Die Berechnung erfolgt ohne gehaltenen Mutex. |
| `inline EstadoRegistro & registro()` | Gibt die einzige (statische) Instanz von `EstadoRegistro` zurück. |
| `inline std::shared_ptr<std::mutex> lockCompilacion(const std::string & artefactoPath)` | Gibt den mit dem Pfad des Artefakts verknüpften gemeinsamen mutex zurück und erstellt ihn, falls er nicht existiert, um das Kompilieren desselben Artefakts zwischen Threads zu serialisieren. |
| `inline void registrarCarga(const std::string & hashBase,const std::string & artefactoPath,const std::string & dirCache)` | Zählt eine aktive Ladung des Artefakts, registriert es als das letzte seines Basis-Hashs und löscht aus dem Cache-Ordner die übrigen Artefakte dieses Basis-Hashs, die nicht geladen sind. |
| `inline void registrarDescarga(const std::string & artefactoPath)` | Zieht eine aktive Ladung des Artefakts ab und löscht, wenn keine mehr übrig sind und ein neueres Artefakt für denselben Basis-Hash existiert, das Artefakt und seine Dateien `.strict_ok` und `.warnings` von der Festplatte. |
| `inline std::uint64_t siguienteIdTemporal()` | Gibt eine steigende, threadsichere Kennung zur Benennung temporärer Kompilierordner zurück. |

### [`Behaviour/Backends/ComandoCompilacionCpp.h`](../../FunshiEngineGL/src/Behaviour/Backends/ComandoCompilacionCpp.h)

#### `enum CompilacionCpp::Familia`

C++-Compilerfamilie, die die Syntax der Flags bestimmt: `Msvc` (`cl`, `clang-cl`) oder `Gcc` (`g++`, `gcc`, `clang++`, `clang` und Varianten mit Versionsangabe).

#### `struct CompilacionCpp::DatosComando`

Daten zum Zusammenstellen der Kompilierzeile eines C++-Skripts: Compiler, Klassenname, Quelltext, Header-Ordner der Engine, Objektordner (nur MSVC), Ausgabeartefakt und ob Warnungen aktiviert oder als Fehler behandelt werden.

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `inline std::string sinComillas(const std::string & valor)` | Gibt `valor` ohne die umgebenden doppelten Anführungszeichen zurück, falls vorhanden. |
| `inline std::string runtimeFlag()` | Gibt das beim Kompilieren festgelegte MSVC-Runtime-Flag (`FUNSHI_CXX_RUNTIME_FLAG`) ohne Anführungszeichen zurück. |
| `inline std::string nombreEjecutable(const std::string & ruta)` | Gibt den Namen der ausführbaren Datei des Pfads ohne Ordner und Erweiterung und in Kleinbuchstaben zurück. |
| `inline Familia familiaDe(const std::string & compiladorRuta)` | Gibt die Compilerfamilie anhand des Namens der ausführbaren Datei zurück; wird er nicht erkannt, wird unter Windows `Msvc` und auf anderen Systemen `Gcc` verwendet. |
| `inline Familia familiaCompilador()` | Gibt die Familie des zur Kompilierzeit festgelegten Compilers (`FUNSHI_CXX_COMPILER`) zurück. |
| `inline std::string flagsFamilia(Familia familia,const std::string & nombreClase)` | Gibt die Flags zurück, um ein Skript als gemeinsam genutzte Bibliothek in C++17 mit Optimierung und dem Makro `FUNSHI_NOMBRE_CLASE` zu kompilieren: unter MSVC wird die Runtime eingebunden und `FUNSHI_CREAR_COMPORTAMIENTO` exportiert; unter GCC wird `-shared -fPIC` und unter Linux `-fno-gnu-unique` verwendet. |
| `inline std::string flagsCompilador(const std::string & nombreClase)` | Gibt die Flags von `flagsFamilia` für die Familie des zur Kompilierzeit festgelegten Compilers zurück. |
| `inline std::vector<std::string> argumentosCompilacion(const DatosComando & datos)` | Gibt die Argumente des Kompilierprozesses ohne Shell und ohne Anführungszeichen zurück: Compiler, Flags der Familie, Include der Engine-Header, Warnungsflags (`/W4`/`/WX` oder `-Wall -Wextra`/`-Werror`), den Quelltext und die Ausgabe (`/Fo` und `/Fe` bei MSVC, `-o` bei GCC). |

### [`Behaviour/Backends/ComandoCompilacionVcvars.h`](../../FunshiEngineGL/src/Behaviour/Backends/ComandoCompilacionVcvars.h)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `inline std::string vcvars64Ruta(const std::string & compiladorRuta)` | Gehört der Compiler zur MSVC-Familie, wird `Auxiliary/Build/vcvars64.bat` ausgehend vom Ordner des Compilers aufwärts gesucht und sein Pfad zurückgegeben; gibt eine leere Zeichenkette zurück, wenn sie nicht gefunden wird oder der Compiler nicht MSVC ist. |
| `inline std::string elegirCompilador(const std::string & overrideEntorno,const std::string & horneado,bool hayToolsetEnMaquina)` | Wählt den Skript-Compiler: den aus der Umgebungsvariable, falls definiert, den zur Kompilierzeit festgelegten, falls er auf dem Rechner existiert, `cl`, wenn ein Visual-Studio-Toolset vorhanden ist, oder als letzte Möglichkeit `g++`. |
| `inline std::vector<std::string> raicesVisualStudio()` | Gibt die Ordner zurück, in denen nach Visual Studio gesucht wird: `VSINSTALLDIR` und `VCToolsInstallDir`, sofern definiert, und unter Windows die üblichen Installationsordner in `Program Files`. |
| `inline std::string vcvars64EnRaices(const std::vector<std::string> & raices)` | Sucht `VC/Auxiliary/Build/vcvars64.bat` in den Jahres- und Editions-Unterordnern jeder Wurzel und gibt den ersten gefundenen Pfad zurück oder eine leere Zeichenkette. |
| `inline std::string comandoEntornoVcvars(const std::string & vcvarsRuta)` | Gibt die Argumente von `cmd` zurück, die `vcvarsRuta` und danach `set` mit Unicode-Ausgabe ausführen, um die resultierende Umgebung zu erfassen. |
| `inline std::wstring bloqueDesdeSet(const std::wstring & salida)` | Wandelt die Ausgabe von `set` in einen Windows-Umgebungsblock um (`NOMBRE=valor`, getrennt durch `\0` und abgeschlossen mit doppeltem `\0`), wobei Zeilen ohne gültigen Namen ignoriert werden; gibt leer zurück, wenn weniger als drei Variablen vorliegen. |
| `inline std::wstring entornoVcvars(const std::string & vcvarsRuta)` | Führt `vcvarsRuta` in `cmd` aus, liest die UTF-16-Ausgabe von `set` aus einer temporären Datei und gibt den resultierenden Umgebungsblock zurück. Speichert das Ergebnis des letzten Pfads, geschützt durch einen mutex, im Cache; gibt einen leeren Wert zurück, wenn der Pfad leer ist oder der Vorgang fehlschlägt. |
| `inline bool tieneFlag(const std::string & flags,const std::string & flag)` | Gibt zurück, ob `flag` in `flags` als ganzes, durch Leerzeichen getrenntes Wort vorkommt. |

### [`Behaviour/Backends/ResolucionJdk.h`](../../FunshiEngineGL/src/Behaviour/Backends/ResolucionJdk.h)

#### `struct ResolucionJdk::Herramientas`

Aufgelöste JDK-Werkzeuge: Pfad der JVM-Bibliothek, Pfad von `javac` und JDK-Stammverzeichnis, aus dem sie stammen; jedes Feld bleibt leer, wenn es nicht gefunden wurde.

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `template<typename ResLibjvm,typename ResJavac> inline Herramientas desdeRaices(const std::vector<std::string> & raices,ResLibjvm libjvmEn,ResJavac javacEn)` | Gibt die Werkzeuge des ersten Stammverzeichnisses zurück, in dem `libjvmEn` eine JVM findet, mit dem `javac` desselben Stammverzeichnisses; hat keines eine JVM, werden leere Werkzeuge zurückgegeben. |
| `inline std::string raizDesdeLibjvm(const std::string & libjvm)` | Ermittelt die JDK-Wurzel, indem vom Pfad der JVM-Bibliothek über die Ordner `server` und `lib` oder `bin` aufgestiegen wird; enthält der Name nicht `jvm`, wird der Pfad unverändert zurückgegeben. |
| `template<typename ResJavac> inline Herramientas conBibliotecaHorneada(Herramientas actual,const std::string & biblioteca,bool existe,ResJavac javacEn)` | Hat `actual` keine JVM und existiert die zur Kompilierzeit festgelegte Bibliothek, wird diese mit dem daraus abgeleiteten Stammverzeichnis und dem `javac` dieses Stammverzeichnisses verwendet; andernfalls wird `actual` unverändert zurückgegeben. |
| `inline bool compiladorEjecutable(const std::string & javac)` | Gibt `true` zurück, wenn `javac` ein Name ohne Ordner ist (wird im `PATH` gesucht) oder ein Pfad zu einer vorhandenen regulären Datei. |

### [`Behaviour/Backends/ResolucionKotlin.h`](../../FunshiEngineGL/src/Behaviour/Backends/ResolucionKotlin.h)

#### `struct ResolucionKotlin::Herramientas`

Aufgelöste Kotlin-Werkzeuge: Pfad von `kotlinc`, Pfad von `kotlin-stdlib.jar` und Stammverzeichnis der Installation.

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `inline std::filesystem::path kotlincEnRaiz(const std::filesystem::path & raiz)` | Gibt den Pfad von `bin/kotlinc` (unter Windows `kotlinc.bat`, `.exe` oder `.cmd`) innerhalb der Wurzel zurück oder einen leeren Pfad, wenn er nicht existiert. |
| `inline std::filesystem::path stdlibEnRaiz(const std::filesystem::path & raiz)` | Gibt den Pfad von `kotlin-stdlib.jar` in `lib` oder `libexec/lib` der Wurzel zurück oder einen leeren Pfad, wenn sie nicht existiert. |
| `inline std::filesystem::path raizDesdeKotlinc(const std::filesystem::path & exe)` | Gibt die Wurzel der Installation ausgehend von der ausführbaren Datei `kotlinc` zurück, wobei symbolische Links aufgelöst werden und von `bin` aus aufgestiegen wird. |
| `inline std::vector<std::filesystem::path> raicesCandidatas(const std::string & exeDir=std::string ())` | Gibt ohne Duplikate die Wurzeln zurück, in denen nach Kotlin gesucht wird: neben der ausführbaren Datei, der Toolchain-Ordner der Engine, `FUNSHI_DATA_DIR`, `KOTLIN_HOME` und die üblichen Installationsorte jeder Plattform. |
| `inline Herramientas detectar(const std::string & exeDir=std::string ())` | Ermittelt `kotlinc` und die Standardbibliothek: zuerst `FUNSHI_KOTLINC`, danach die Kandidaten-Stammverzeichnisse und zuletzt den `PATH`; `FUNSHI_KOTLIN_STDLIB` ersetzt die gefundene `.jar`, falls sie existiert. Die Felder bleiben leer, wenn nichts gefunden wird. |
| `inline bool compiladorEjecutable(const std::string & kotlinc)` | Gibt `true` zurück, wenn `kotlinc` ein Name ohne Ordner ist (wird im `PATH` gesucht) oder ein Pfad zu einer vorhandenen regulären Datei. |

### [`Behaviour/Backends/ResolucionRust.h`](../../FunshiEngineGL/src/Behaviour/Backends/ResolucionRust.h)

#### `struct ResolucionRust::Herramientas`

Aufgelöste Rust-Werkzeuge: Pfade von `rustc` und `cargo`, leer, wenn sie nicht gefunden wurden.

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `inline std::string nombreExe(const char * base)` | Gibt den Namen der ausführbaren Datei unter Windows mit der Erweiterung `.exe` und auf den übrigen Systemen unverändert zurück. |
| `inline std::vector<std::filesystem::path> directoriosCandidatos()` | Gibt ohne Duplikate die Ordner zurück, in denen `rustc` und `cargo` gesucht werden: `CARGO_HOME/bin`, `.cargo/bin` des Benutzers, außerhalb von Windows `/usr/bin` und `/usr/local/bin` sowie die Einträge des `PATH`. |
| `inline Herramientas detectar()` | Ermittelt `rustc` und `cargo`: ist `FUNSHI_RUSTC` definiert, werden dieser Compiler und das `cargo` seines Ordners verwendet; andernfalls werden beide in den Kandidatenordnern gesucht. |
| `inline bool compiladorEjecutable(const std::string & rustc)` | Gibt `true` zurück, wenn `rustc` ein Name ohne Ordner ist (wird im `PATH` gesucht) oder ein Pfad zu einer vorhandenen regulären Datei. |

### [`Behaviour/Backends/RutaCabecerasScript.h`](../../FunshiEngineGL/src/Behaviour/Backends/RutaCabecerasScript.h)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `inline std::string resolver(const std::string & configurado,const std::string & directorioEjecutable,const std::function<bool (const std::string &)> & existe)` | Löst den Header-Ordner der Engine auf: Ein absoluter Pfad wird zurückgegeben, wenn er existiert; ein relativer wird unverändert und anschließend neben dem Verzeichnis der ausführbaren Datei geprüft. Gibt eine leere Zeichenkette zurück, wenn er nicht existiert oder `configurado` leer ist. |

### [`Behaviour/Backends/SondeoToolchain.h`](../../FunshiEngineGL/src/Behaviour/Backends/SondeoToolchain.h)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `inline const char * dispositivoNulo()` | Gibt das Nullgerät der Plattform zurück: `NUL` unter Windows und `/dev/null` auf anderen Systemen. |
| `inline bool sondear(const std::string & herramienta,const std::string & flagVersion)` | Führt das Werkzeug mit `flagVersion` aus, verwirft die Ausgabe und gibt `true` zurück, wenn es mit Code 0 endet; gibt `false` zurück, wenn das Werkzeug leer ist. Blockiert, bis der Prozess endet. |

## Behaviour/Reflection

Feldreflexionssystem der Skriptverhaltensweisen (`IScriptBehaviour`). Die Makros `REFLECT_*` erzeugen `DefCampo`-Deskriptoren mit Lambdas für den Zugriff auf jedes Mitglied, und der generische Code verwendet sie, um Felder auf der Instanz zu lesen und zu schreiben, Referenzen auf Objekte und Komponenten nach Namen aufzulösen und den Wertebaum `ValorCampo` in einem selbstbeschreibenden Binärformat innerhalb der `.escena`-Dateien zu serialisieren.

### [`Behaviour/Reflection/BehaviourReflection.h`](../../FunshiEngineGL/src/Behaviour/Reflection/BehaviourReflection.h)

#### `enum ReflejoScripts::TagTipo`

Zählt die von der Reflexion unterstützten Feldtypen auf: Primitive (`Entero`, `Flotante`, `Doble`, `Booleano`, `Texto`, `Vec3`), deren Vektoren (`Enteros`, `Flotantes`, `Dobles`, `Booleanos`, `Textos`, `Vec3s`), verschachtelte Structs (`Grupo`, `Grupos`), Referenzen auf `GameObject` (`Objeto`, `Objetos`) und Referenzen auf eine Komponente eines anderen Objekts (`Componente`). Ihr numerischer Wert wird bei der Serialisierung als ein Byte geschrieben.

#### `struct ReflejoScripts::ValorCampo`

Reflektierter Wert eines Felds: speichert den Feldnamen, seinen `TagTipo` und eine `std::variant` mit dem Inhalt (Primitiv, Vektor von Primitiven, Vektor von `ValorCampo` für eine `Grupo` oder Vektor von Vektoren für `Grupos`). Referenzen auf Objekte und Komponenten werden als Namen gespeichert; dies ist die Darstellung, die serialisiert, im Inspektor bearbeitet und in die Instanz eingespeist wird.

| Funktion | Beschreibung |
|---|---|
| `template<class T> const T & como() const` | Gibt über `std::get` eine konstante Referenz auf den Inhalt als Typ `T` zurück; löst `std::bad_variant_access` aus, wenn die aktive Alternative nicht `T` ist. |
| `template<class T> T & como()` | Gibt über `std::get` eine veränderbare Referenz auf den Inhalt als Typ `T` zurück; löst `std::bad_variant_access` aus, wenn die aktive Alternative nicht `T` ist. |

#### `struct ReflejoScripts::DefCampo`

Deskriptor eines reflektierten Felds: Name, `TagTipo`, Typ der referenzierten Komponente (nur für `Componente`), Lambda `acceder`, das einen Zeiger auf die Daten innerhalb der Instanz zurückgibt, Unterfelder einer Gruppe, Lambdas `contar`/`elemento`/`redimensionar` für Vektoren von Structs und ein optionaler Bereich zur Anzeige eines Schiebereglers. Erzeugt wird er von den `crear*`-Funktionen, die die Makros `REFLECT_*` aufrufen.

#### `struct ReflejoScripts::ResolverComponentes`

Funktionspaar zum Auflösen von Komponentenreferenzen: `resolver` ermittelt den Zeiger auf die Komponente aus dem Namen des besitzenden Objekts und dem Komponententyp, und `dueno` ermittelt den Namen des besitzenden Objekts aus dem Zeiger und dem Typ. Die Szene registriert es mit `fijarResolverComponentes`.

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `const char * nombreDeTag(TagTipo tag)` | Gibt den lesbaren Namen des Tags `tag` zurück (zum Beispiel `"Entero"` oder `"Grupos"`) oder `"Desconocido"`, wenn er keinem Wert des Enums entspricht. |
| `ValorCampo leerCampo(const DefCampo & def,void * instancia)` | Liest den aktuellen Wert des Feldes `def` innerhalb von `instancia` und gibt dessen `ValorCampo` zurück, wobei Gruppen und Vektoren von Gruppen rekursiv durchlaufen werden. `GameObject*` werden in ihren `inputName` umgewandelt und Komponenten über den registrierten Komponenten-Resolver in den Namen des besitzenden Objekts (leere Zeichenkette, wenn kein Resolver vorhanden oder der Zeiger null ist). |
| `void escribirCampo(const DefCampo & def,void * instancia,const ValorCampo & valor)` | Schreibt den Inhalt von `valor` in das Feld `def` von `instancia`: Gruppen werden nach Unterfeldnamen zugeordnet, Vektoren von Structs auf die gespeicherte Größe angepasst und Objekt- oder Komponentennamen mit den registrierten Resolvern in Zeiger aufgelöst (`nullptr`, wenn der Name leer ist oder kein Resolver vorhanden ist). Löst `std::bad_variant_access` aus, wenn der Inhalt nicht zum Tag des Felds passt. |
| `ValorCampo valorPorDefecto(const DefCampo & def)` | Gibt den Nullwert des Feldes `def` mit seinem Namen zurück; bei einer `Grupo` wird rekursiv der Standardwert jedes Unterfelds aufgenommen. |
| `std::vector<ValorCampo> valoresPorDefecto(const std::vector<DefCampo> & defs)` | Gibt einen Vektor mit dem Standardwert jedes Deskriptors aus `defs` in derselben Reihenfolge zurück. |
| `std::vector<ValorCampo> alinearValores(std::vector<ValorCampo> leidos,const std::vector<DefCampo> & defs)` | Ordnet `leidos` anhand des Namens `defs` zu, ohne Anfangswerte: entspricht der Variante mit drei Parametern mit leerer Liste, sodass fehlende oder inkompatible Felder den Nullwert des Typs übernehmen. |
| `std::vector<ValorCampo> alinearValores(std::vector<ValorCampo> leidos,const std::vector<DefCampo> & defs,const std::vector<ValorCampo> & valoresIniciales)` | Ordnet die Werte `leidos` anhand ihres Namens den aktuellen Deskriptoren `defs` zu und gibt genau einen Wert pro Deskriptor in deren Reihenfolge zurück. Wandelt zwischen skalaren numerischen Typen und von `Texto` nach `Objeto` um; fehlende Felder oder Felder inkompatiblen Typs übernehmen den Wert aus `valoresIniciales` mit gleichem Namen und gleichem Tag oder, falls keiner vorhanden ist, den Nullwert des Typs. |
| `void guardarValoresCampos(std::ostream & out,const std::vector<ValorCampo> & valores)` | Schreibt den Wertebaum binär in `out`: die Anzahl der Werte und für jeden seinen Namen, sein Ein-Byte-Tag und seinen Inhalt. |
| `std::vector<ValorCampo> cargarValoresCampos(std::istream & in,const std::vector<DefCampo> & defs)` | Liest den binären Wertebaum aus `in` und ordnet ihn mittels `alinearValores` den `defs` zu, sodass ein Wert pro Deskriptor in der aktuellen Reihenfolge zurückgegeben wird. |
| `std::vector<ValorCampo> cargarValoresCampos(std::istream & in)` | Liest den binären Wertebaum aus `in` so, wie er geschrieben wurde, ohne ihn Deskriptoren zuzuordnen. Gibt einen leeren Vektor zurück, wenn der Stream fehlschlägt oder die Daten die Serialisierungsgrenzen überschreiten. |
| `void fijarResolverObjetos(ResolverObjeto resolver)` | Registriert die globale Funktion, die den Namen eines `GameObject` in seinen aktiven Zeiger umwandelt; wird von `escribirCampo` und `resolverObjetoPorNombre` verwendet. |
| `GameObject * resolverObjetoPorNombre(const std::string & nombre)` | Löst den Namen eines `GameObject` mit dem registrierten Resolver auf. Gibt `nullptr` zurück, wenn der Name leer ist, kein Resolver vorhanden ist oder das Objekt nicht existiert. |
| `void fijarResolverComponentes(ResolverComponentes resolvers)` | Registriert global die Komponenten-Resolver, die `leerCampo` und `escribirCampo` für Felder vom Typ `TagTipo::Componente` verwenden. |
| `template<class T> TagTipo tagDeSingular()` | `constexpr`-Template, das den `TagTipo` eines unterstützten skalaren Typs zurückgibt; hat Spezialisierungen für `int`, `float`, `double`, `bool`, `std::string`, `vec3` und `GameObject*`. |
| `template<class T> TagTipo tagDeLista()` | `constexpr`-Template, das den `TagTipo` eines `std::vector` je nach Elementtyp zurückgibt; hat Spezialisierungen für `int`, `float`, `double`, `bool`, `std::string`, `vec3` und `GameObject*`. |
| `template<class C,class T,std::enable_if_t<!EsVector<T>,int>=0> DefCampo crearCampo(const char * nombre,T C::* miembro)` | Erstellt das `DefCampo` eines skalaren Members (Primitiv oder `GameObject*`) mit seinem durch `tagDeSingular` abgeleiteten Tag und einem Lambda, das die Adresse des Members innerhalb der Instanz zurückgibt. |
| `template<class C,class T> DefCampo crearCampo(const char * nombre,std::vector<T> C::* miembro)` | Erstellt das `DefCampo` eines Members `std::vector<T>` aus Primitiven oder `GameObject*`, mit dem durch `tagDeLista` abgeleiteten Tag und einem Zugriffs-Lambda auf den Vektor. |
| `template<class C,class T> DefCampo crearCampoRango(const char * nombre,T C::* miembro,double minV,double maxV)` | Erstellt das `DefCampo` eines skalaren Members mit Bereich für den Schieberegler des Inspektors; überschreitet `maxV` nicht `minV`, wird das Maximum zu `minV + 1`. |
| `template<class C,class T> DefCampo crearComponente(const char * nombre,T * C::* miembro,const char * tipoComponente)` | Erstellt das `DefCampo` eines Members vom Typ Zeiger auf Komponente mit dem Tag `Componente` und dem Namen des Komponententyps `tipoComponente` (leere Zeichenkette, wenn null). |
| `template<class C,class S,std::enable_if_t<!EsVector<S>,int>=0> DefCampo crearGrupo(const char * nombre,S C::* miembro,std::vector<DefCampo> subcampos)` | Erstellt das `DefCampo` eines verschachtelten reflektierten Structs (`Grupo`) mit seinen Unterfeldern und einem Lambda, das die Adresse des Structs innerhalb der Instanz zurückgibt. |
| `template<class C,class V,std::enable_if_t<EsVector<V>,int>=0> DefCampo crearGrupos(const char * nombre,V C::* miembro,std::vector<DefCampo> subcampos)` | Erstellt das `DefCampo` eines Vektors reflektierter Structs (`Grupos`) mit seinen Unterfeldern und Lambdas für den Zugriff auf den Vektor, das Zählen der Elemente, das Abrufen des Elements `i` und das Ändern der Größe. |

### [`Behaviour/Reflection/BehaviourReflection.cpp`](../../FunshiEngineGL/src/Behaviour/Reflection/BehaviourReflection.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `const ValorCampo * valorDeSubcampo(const std::vector<ValorCampo> & valores,const DefCampo & sub,size_t indice)` | Sucht in `valores` den `ValorCampo`, dessen Name mit dem des Unterfelds `sub` übereinstimmt; wird er nicht gefunden, wird der an der Position `indice` verwendet. Gibt `nullptr` zurück, wenn auch diese Position nicht existiert. |
| `ValorCampo valorPorDefecto(TagTipo tag)` | Erstellt einen namenlosen `ValorCampo` mit der Kennzeichnung `tag` und dem Nullinhalt des entsprechenden Typs (0, `false`, leere Zeichenkette, `vec3` null oder leerer Vektor). |

### [`Behaviour/Reflection/BehaviourReflectionDetalle.h`](../../FunshiEngineGL/src/Behaviour/Reflection/BehaviourReflectionDetalle.h)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `void escribirTag(std::ostream & out,TagTipo tag)` | Schreibt das Tag `tag` als einzelnes Byte in `out`. |

### [`Behaviour/Reflection/BehaviourReflectionValores.cpp`](../../FunshiEngineGL/src/Behaviour/Reflection/BehaviourReflectionValores.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `void escribirCadena(std::ostream & out,const std::string & texto)` | Schreibt in `out` die Länge von `texto` als `uint32_t`, gefolgt von seinen Bytes. |
| `std::string leerCadena(std::istream & in)` | Liest eine Zeichenkette mit `uint32_t`-Längenpräfix. Überschreitet die Länge das Limit für die Textserialisierung, wird `failbit` im Stream gesetzt und eine leere Zeichenkette zurückgegeben. |
| `TagTipo leerTag(std::istream & in)` | Liest ein Ein-Byte-Tag. Schlägt das Lesen fehl oder überschreitet der Wert `TagTipo::Componente`, wird `failbit` gesetzt und `TagTipo::Entero` zurückgegeben. |
| `template<class T> void escribirContenedor(std::ostream & out,std::function<void (std::ostream &,const T &)> escribirUno,const std::vector<T> & lista)` | Schreibt die Anzahl der Elemente von `lista` als `uint32_t` und danach jedes Element mit der Funktion `escribirUno`. |
| `void escribirValor(std::ostream & out,const ValorCampo & valor)` | Schreibt den Inhalt von `valor` entsprechend seinem Tag in `out`, ohne eigenen Namen oder eigenes Tag; in Gruppen und Vektoren von Gruppen wird jeder Unterwert rekursiv mit Name, Tag und Inhalt geschrieben. |
| `void leerValor(std::istream & in,ValorCampo & valor,unsigned profundidad=0)` | Liest aus `in` den Inhalt von `valor` gemäß seinem bereits zugewiesenen Tag und rekonstruiert dabei rekursiv Gruppen und Vektoren von Gruppen. Setzt `failbit`, wenn `profundidad` das Verschachtelungslimit überschreitet oder eine Länge die Serialisierungslimits übersteigt. |
| `std::vector<ValorCampo> leerValoresCrudos(std::istream & in)` | Liest die Anzahl der Werte und jeden Wert (Name, Tag und Inhalt) aus `in`. Gibt einen leeren Vektor zurück, wenn die Anzahl das Limit überschreitet oder der Stream bei irgendeinem Wert fehlschlägt. |
