# API-Referenz — Objetos

[Español](Objetos.md) · [English](Objetos.en.md) · [Português](Objetos.pt.md) · [Русский](Objetos.ru.md) · **Deutsch** · [日本語](Objetos.ja.md)

Szenenobjekte der Engine: `GameObject` und seine Varianten, seine Laufzeitkennung, eindeutige Namen und die Tag-Registry. Enthält das tiefe Kopieren von Objekten und Komponenten über ihre binäre Serialisierung, die Komponenten-Zwischenablage sowie die Prefabs mit ihrer Bibliothek, die Teilbäume von Objekten speichern und erneut instanziieren.

Jede Datei von `FunshiEngineGL/src/` wird mit ihren Klassen, Structs, Unions und Enums aufgeführt; unter jedem Typ listet eine Tabelle alle seine Memberfunktionen. Funktionen, die zu keinem Typ gehören (frei, auf Namespace-Ebene oder dateiintern), stehen am Ende jeder Datei.

## Dateien im Stammverzeichnis von `Objetos/`

### [`Objetos/ClonadorObjetos.h`](../../FunshiEngineGL/src/Objetos/ClonadorObjetos.h)

#### `class ClonadorObjetos`

Statisches Hilfsmittel zum tiefen Kopieren von Objekten und Komponenten über den binären Serialisierungs- und Deserialisierungszyklus jeder Komponente. Fügt nichts in die Szene ein: gibt die Kopien mit ihrem Ziel-Elternknoten zurück, damit der Aufrufer sie einfügt.

| Funktion | Beschreibung |
|---|---|
| `static std::vector<std::pair<std::unique_ptr<GameObject>,GameObject * >> clonar(GameObject * original,GameObject * padre,std::vector<std::string> tomados)` | Klont `original` mit seinem vollständigen Teilbaum und gibt in Preorder Paare (Kopie, Zielelternteil) zurück, wobei die Wurzel unter `padre` hängt. `tomados` sind die belegten Namen, denen die vergebenen hinzugefügt werden, damit jede Kopie einen eindeutigen Namen erhält; gibt einen leeren Vektor zurück, wenn `original` null ist. |
| `static std::unique_ptr<Component> clonarComponente(Component * origen,GameObject & destino)` | Klont eine einzelne Komponente für `destino`, ohne sie dem Objekt hinzuzufügen. Gibt `nullptr` zurück, wenn die Komponente ein `Transform` ist, ihr Typ keine Factory hat oder die Deserialisierung fehlschlägt. |
| `static std::string nombreLibre(const std::string & base,std::vector<std::string> & tomados)` | Gibt `base` zurück, wenn es nicht in `tomados` enthalten ist, andernfalls die erste freie Variante `base 1`, `base 2` usw., und fügt sie `tomados` hinzu. Gibt eine leere Zeichenkette zurück, wenn `base` leer ist. |

### [`Objetos/ClonadorObjetos.cpp`](../../FunshiEngineGL/src/Objetos/ClonadorObjetos.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `std::unique_ptr<Component> clonarComponenteInterno(Component * origen,GameObject & destino,bool permitirTransform)` | Klont eine Komponente, indem ihre binäre Serialisierung in den Speicher geschrieben und in eine neue, mit `ComponentFactory` für `destino` erstellte Komponente eingelesen wird. Ein `Transform` wird übersprungen, außer `permitirTransform` ist `true`; in diesem Fall werden die Daten in das vorhandene `Transform` geladen und `nullptr` zurückgegeben; ebenso wird `nullptr` zurückgegeben, wenn der Typ keine Factory hat oder das Lesen fehlschlägt. |
| `bool copiarComponente(GameObject * destino,Component * origen)` | Kopiert eine Komponente in das Zielobjekt: bei `Transform` wird das vorhandene überschrieben, bei allen anderen wird der Klon dem Objekt hinzugefügt. Gibt `false` zurück, wenn ein Zeiger null ist oder nicht geklont werden konnte. |
| `void clonarNodo(GameObject * original,GameObject * padre,std::vector<std::string> & tomados,std::vector<std::pair<std::unique_ptr<GameObject>,GameObject * >> & salida)` | Erstellt eine Kopie von `original` mit dessen Tag, Zustand, einem freien Namen und Kopien seiner Komponenten, fügt sie zusammen mit `padre` zu `salida` hinzu und wiederholt dies rekursiv für jedes Kind-`GameObject` mit der Kopie als Elternteil. |

### [`Objetos/GameObject.h`](../../FunshiEngineGL/src/Objetos/GameObject.h)

#### `class GameObject`

Spielobjekt der Szene: eine `Entity` mit Komponenten und einer Hierarchie von Kindern, der es Kennung, einen Namen von bis zu 255 Bytes, Aktivzustand, Größe, Tag, ein Kennzeichen für ungespeicherte Änderungen und ein eindeutiges Laufzeit-`ObjetoHandle` hinzufügt. Serialisiert seine eigenen Attribute in die binäre Szenendatei, aktualisiert pro Frame seine Skripte und Komponenten und vergleicht sich mit anderen Objekten anhand der Entfernung seiner Position.

| Funktion | Beschreibung |
|---|---|
| `explicit GameObject(Entity * origin)` | Erzeugt das Objekt als Kind der Entität `origin`, weist ihm ein neues Laufzeit-Handle zu und registriert sein Tag `Untagged`. |
| `GameObject()` | Erzeugt das Objekt ohne Elternknoten, weist ihm ein neues Laufzeit-Handle zu und registriert sein Tag `Untagged`. |
| `const char * getName() const` | Gibt den Namen des Objekts als nullterminierte Zeichenkette zurück. |
| `bool setName(std::string_view nuevoNombre)` | Kopiert `nuevoNombre` in den Namenspuffer; passt er nicht in 255 Bytes, wird er gekürzt, auf der Fehlerausgabe gemeldet und `false` zurückgegeben. |
| `int compareTo(GameObject * other) override` | Vergleicht die Objekte anhand des Abstands ihrer Positionen vom Ursprung: gibt -1 zurück, wenn dieses näher liegt, 1, wenn es weiter entfernt ist, und 0, wenn sie gleich sind oder eines kein `Transform` besitzt. |
| `float distanciaA(GameObject * other)` | Gibt den euklidischen Abstand zwischen den Positionen beider Objekte zurück oder `FLT_MAX`, wenn eines kein `Transform` besitzt. |
| `void setId(int id)` | Weist den Bezeichner des Objekts zu. |
| `void setState(bool state)` | Aktiviert oder deaktiviert das Objekt. |
| `void setTam(int tam)` | Weist den Größenwert des Objekts zu. |
| `void setColor(color cor)` | Weist die Farbe der Komponente `Color` des Objekts zu, falls vorhanden. |
| `const float * getColor(float * & arr,int tam)` | Gibt den Farbvektor der Komponente `Color` zurück; die Parameter werden nicht verwendet und das Objekt muss diese Komponente besitzen. |
| `~GameObject() = default` | Standarddestruktor. |
| `Color * getColor()` | Gibt die Komponente `Color` des Objekts zurück oder `nullptr`, wenn es sie nicht besitzt. |
| `int getId()` | Gibt die Kennung des Objekts zurück. |
| `bool getState()` | Gibt den eigenen Aktivzustand des Objekts zurück. |
| `bool estaActivoEnJerarquia() const` | Gibt `true` zurück, wenn das Objekt und alle seine `GameObject`-Vorfahren aktiv sind, wobei bis zu 256 Ebenen durchlaufen werden. |
| `int getTam()` | Gibt den Größenwert des Objekts zurück. |
| `const std::string & getTag() const` | Gibt das Tag des Objekts zurück. |
| `void setTag(std::string tag)` | Weist das Tag zu (`Untagged`, wenn leer), erhöht den globalen Revisionszähler, falls es sich geändert hat, und registriert es in `TagRegistry`. |
| `static std::uint64_t revisionEtiquetas()` | Gibt den globalen Zähler zurück, der jedes Mal steigt, wenn sich das Tag eines beliebigen `GameObject` ändert. |
| `ObjetoHandle getHandle() const` | Gibt das Laufzeit-Handle des Objekts zurück. |
| `bool isDirty() const` | Gibt `true` zurück, wenn das Objekt ungespeicherte Änderungen hat. |
| `void setDirty(bool sucio)` | Markiert das Objekt als seit dem letzten Speichern geändert oder hebt die Markierung auf. |
| `std::uint32_t serializeFlags() const override` | Gibt das Flag für einen erweiterten Namen zurück, wenn der Name 24 Bytes übersteigt, andernfalls 0. |
| `void serializeLocalAtributes() override` | Schreibt in die Binärdatei den Zustand, den Bezeichner, die Größe und den auf 24 Bytes gekürzten Namen, danach die Komponenten, den Tag-Block `TAG1` und, falls der Name länger ist, den Block `NAM1` mit dem vollständigen Namen. |
| `void deserializeLocalAtributes() override` | Liest aus den Binärdaten Zustand, Kennung, Größe, Kurznamen und Komponenten; danach wird das Tag `TAG1` gelesen, falls vorhanden (setzt einen Fehler im Stream, wenn es ungültig ist), und im Format 2 oder höher der vollständige Name aus dem Block `NAM1`. |
| `virtual void update(float deltaTime)` | Ist das Objekt in der Hierarchie aktiv, wird der `RigidBody` aus der Physik synchronisiert und die Komponenten werden durchlaufen, wobei `actualizar` in den Skripten und `onUpdate` in allen aufgerufen wird. |
| `bool saveEntity(std::string filename) override` | Serialisiert das Objekt in die Datei `ObjectN<id>.db` innerhalb des Ordners `filename`. Gibt `false` zurück, wenn sie nicht geöffnet oder geschrieben werden konnte. |
| `bool loadEntity(std::string filename) override` | Liest das Objekt aus der Datei `ObjectN<id>.db` des Ordners `filename`. Gibt `false` zurück, wenn die Datei nicht geöffnet werden konnte. |
| `bool saveEntity(std::ostream & salida)` | Schreibt in `salida` dieselben Bytes, die `saveEntity(filename)` in `ObjectN<id>.db` hinterlässt. Gibt `false` zurück, wenn der Strom zu Beginn nicht in gutem Zustand ist oder in einen Fehlerzustand gerät. |
| `bool loadEntity(std::istream & entrada)` | Liest das Objekt aus `entrada` genauso wie `loadEntity(filename)` aus seiner Datei. Gibt `false` zurück, wenn der Strom zu Beginn nicht in gutem Zustand ist. |

### [`Objetos/GameObject.cpp`](../../FunshiEngineGL/src/Objetos/GameObject.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `std::size_t longitudSeguraNombre(const char * buf,std::size_t capacidad)` | Gibt die Länge des in einem Puffer fester Größe gespeicherten Namens bis zum ersten Nullzeichen zurück oder `capacidad - 1`, wenn keines gefunden wird. |
| `ObjetoHandle asignarHandleRuntime()` | Gibt ein neues `ObjetoHandle` aus einem globalen atomaren Zähler zurück, der bei 1 beginnt. |
| `std::uint64_t & contadorRevisionEtiquetas()` | Gibt eine Referenz auf den statischen Revisionszähler der Tags zurück, der bei 1 beginnt. |

### [`Objetos/GameObjectFactory.h`](../../FunshiEngineGL/src/Objetos/GameObjectFactory.h)

#### `class GameObjectFactory`

Statische Fabrik für Szenenobjekte, die `SimpleObject` mit einem Namen erzeugt, der sich im angegebenen Szenenbaum nicht wiederholt.

| Funktion | Beschreibung |
|---|---|
| `static std::unique_ptr<GameObject> createSimpleObject(const GameObject * raiz=nullptr)` | Erstellt ein `SimpleObject` mit dem Standardnamen `Objeto N`, wobei die erste freie Nummer im Baum von `raiz` gewählt wird. |
| `static std::unique_ptr<GameObject> createSimpleObject(const GameObject * raiz,const std::string & nombre)` | Erstellt ein `SimpleObject` mit `nombre`; ist der Name im Baum von `raiz` bereits vergeben, wird ein numerisches Suffix ab 2 angehängt, und ist er leer, wird der Standardname `Objeto N` verwendet. |
| `static std::unique_ptr<GameObject> createSimpleObjectSinNombre(const GameObject * raiz)` | Erstellt ein unbenanntes `SimpleObject` für Aufrufer, die es sofort benennen, und erhöht den Zähler für `Objeto N` genauso wie `createSimpleObject(raiz)`, damit spätere Standardnamen gleich bleiben. |

### [`Objetos/NombreUnico.h`](../../FunshiEngineGL/src/Objetos/NombreUnico.h)

#### `struct NombresUnicos::SufijosEnUso`

Welche Namen der Form `base` und `base N` belegt sind: ob die bloße Basis verwendet wird und welche Zahlen N belegt sind.

| Funktion | Beschreibung |
|---|---|
| `void anotar(const char * nombre,const std::string & baseBuscada)` | Markiert die Basis als belegt, wenn `nombre` gleich `baseBuscada` ist, oder fügt seine Zahl hinzu, wenn `nombre` `baseBuscada N` lautet; leere Namen werden ignoriert. |
| `int primerLibreDesde(int desde)` | Sortiert die belegten Zahlen und gibt das erste N größer oder gleich `desde` zurück, dessen `base N` frei ist. |

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `inline void recolectar(const GameObject * nodo,std::vector<std::string> & nombres)` | Fügt `nombres` die nicht leeren Namen von `nodo` und seines gesamten Teilbaums hinzu. |
| `inline std::vector<std::string> enUso(const GameObject * raiz)` | Gibt alle nicht leeren Namen des Baums von `raiz` zurück, das null sein kann. |
| `inline std::string porDefecto(const std::string & base,int & contador,const GameObject * raiz)` | Gibt den ersten Namen `base N` zurück, der im Baum von `raiz` nicht verwendet wird, wobei ab `contador` probiert wird, und aktualisiert `contador` mit der gewählten Zahl. |
| `inline bool sufijoNumerico(const char * nombre,const std::string & base,int & sufijo)` | Gibt `true` zurück, wenn `nombre` genau `base`, ein Leerzeichen und eine Zahl größer oder gleich 1 ist, geschrieben wie `std::to_string` sie schreibt (ohne Vorzeichen und führende Nullen), und legt diese Zahl in `sufijo` ab. |
| `inline void anotarSubarbol(const GameObject * nodo,const std::string & base,SufijosEnUso & uso)` | Erfasst in `uso` die Namen von `nodo` und seinem gesamten Teilbaum, die `base` oder `base N` lauten, ohne sie zu kopieren. |
| `inline void avanzarContador(const std::string & base,int & contador,const GameObject * raiz)` | Setzt `contador` auf denselben Wert wie `porDefecto(base, contador, raiz)`, das erste freie `base N` ab `contador`, ohne den Namen zu bilden oder die Namen des Baums zu kopieren. |

### [`Objetos/ObjetoEscena.h`](../../FunshiEngineGL/src/Objetos/ObjetoEscena.h)

#### `class ObjetoEscena`

Strukturelles Wurzelobjekt jeder Szene: ein `SimpleObject` namens `Scene`, an dem alle Entitäten der Szene hängen und das mit einer Komponente `PropiedadesEscena` entsteht.

| Funktion | Beschreibung |
|---|---|
| `void init()` | Weist den Namen `Scene` zu und fügt eine Komponente `PropiedadesEscena` hinzu. |
| `explicit ObjetoEscena(Entity * origin)` | Erzeugt das Wurzelobjekt als Kind von `origin` und initialisiert es mit `init`. |
| `ObjetoEscena()` | Erzeugt das Wurzelobjekt ohne Elternknoten und initialisiert es mit `init`. |

### [`Objetos/ObjetoHandle.h`](../../FunshiEngineGL/src/Objetos/ObjetoHandle.h)

#### `struct ObjetoHandle`

Unveränderliche und aufsteigende Laufzeitkennung eines `GameObject`; wird weder serialisiert noch wiederverwendet. Der Wert 0 steht für ein ungültiges Handle.

| Funktion | Beschreibung |
|---|---|
| `bool valido() const` | Gibt `true` zurück, wenn der Wert des Handles von 0 verschieden ist. |
| `explicit operator bool() const` | Explizite Umwandlung in `bool`: `true`, wenn das Handle gültig ist. |
| `bool operator ==(const ObjetoHandle & otro) const` | Gibt `true` zurück, wenn beide Handles denselben Wert haben. |
| `bool operator !=(const ObjetoHandle & otro) const` | Gibt `true` zurück, wenn die Handles unterschiedliche Werte haben. |

### [`Objetos/PortapapelesComponente.h`](../../FunshiEngineGL/src/Objetos/PortapapelesComponente.h)

#### `class PortapapelesComponente`

Globale Zwischenablage im Speicher zum Kopieren und Einfügen von Komponenten zwischen Objekten oder Szenen: speichert den kanonischen Typ und eine serialisierte Binärkopie, ohne Zeiger auf die Ursprungskomponente zu behalten. Ermöglicht das Einfügen als neue Komponente unter Beachtung der Katalogregeln oder das Überschreiben der Werte einer vorhandenen Komponente desselben Typs.

| Funktion | Beschreibung |
|---|---|
| `static PortapapelesComponente & instancia()` | Gibt die einzige Instanz der Zwischenablage zurück. |
| `bool copiar(Component & componente)` | Speichert den kanonischen Typ und die binäre Serialisierung der Komponente. Gibt `false` zurück, wenn der Typ nur für die Wurzel ist oder die Serialisierung fehlschlägt bzw. leer ausfällt. |
| `bool tieneDatos() const` | Gibt `true` zurück, wenn ein Typ und kopierte Daten vorhanden sind. |
| `const std::string & tipo() const` | Gibt den kanonischen Typ der kopierten Komponente zurück. |
| `const std::vector<char> & bytes() const` | Gibt die Bytes der kopierten Serialisierung zurück. |
| `void limpiar()` | Leert den Typ und die Daten der Zwischenablage. |
| `static bool capturarBytes(Component & componente,std::vector<char> & salida)` | Serialisiert die Komponente in `salida`; gibt `false` zurück, wenn dies fehlschlägt oder das Ergebnis leer ist. |
| `static bool aplicarBytes(Component & componente,GameObject & destino,const std::vector<char> & datos)` | Lädt `datos` in die Komponente und ruft `onLoaded` mit `destino` auf; ist es ein Collider, bewahrt sie den `Transform` des Zielobjekts. Gibt `false` zurück, wenn die Daten leer sind oder das Lesen fehlschlägt. |
| `bool puedePegarComoNuevo(const GameObject & destino) const` | Gibt `true` zurück, wenn Daten vorhanden sind und der Katalog das Hinzufügen dieses Typs zu `destino` erlaubt (er ist nicht nur für die Wurzel bestimmt, hat eine Factory, respektiert die Eindeutigkeit und erfüllt die Voraussetzung). |
| `bool coincideTipo(const Component & destinoComp) const` | Gibt `true` zurück, wenn Daten vorhanden sind und `destinoComp` denselben kanonischen Typ wie die kopierte Komponente hat. |
| `std::unique_ptr<Component> crearCopiaPara(GameObject & destino) const` | Erstellt eine neue Komponente des kopierten Typs für `destino` und lädt die Daten hinein; gibt `nullptr` zurück, wenn sie nicht als neue eingefügt werden kann oder die Erstellung oder das Laden fehlschlägt. |
| `bool pegarValoresEn(Component & destinoComp,GameObject & destinoObj) const` | Überschreibt die Werte von `destinoComp` mit den kopierten Daten, wenn es vom selben Typ ist; gibt andernfalls oder bei einem Ladefehler `false` zurück. |

### [`Objetos/PortapapelesComponente.cpp`](../../FunshiEngineGL/src/Objetos/PortapapelesComponente.cpp)

#### `struct (anonym)::EstadoTransform`

Kopie von Position, Rotation, Skalierung und Flags eines `Transform`, die verwendet wird, um ihn beim Einfügen von Werten in einen Collider zu bewahren.

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `EstadoTransform guardarTransform(const Transform * t)` | Speichert Position, Rotation, Skalierung und Flags eines `Transform` in einem `EstadoTransform`; ist der Zeiger null, wird es als ungültig markiert zurückgegeben. |
| `void restaurarTransform(Transform * t,const EstadoTransform & s)` | Stellt im `Transform` die gespeicherten Werte wieder her, sofern beide gültig sind. |
| `std::string tipoCanonico(const std::string & tipoCrudo)` | Gibt den kanonischen Namen des Komponententyps gemäß `CatalogoComponentes` zurück oder den einfachen Namen des Typs, wenn er nicht katalogisiert ist. |

### [`Objetos/Prefab.h`](../../FunshiEngineGL/src/Objetos/Prefab.h)

#### `class Prefab`

Prefab: in einer binären `.prefab`-Datei (Header `PREB` und Version) gespeicherter Teilbaum von `GameObject`, der mehrfach instanziiert werden kann. Speichert Eigenschaften, Komponenten und Kinder jedes Objekts und erzeugt beim erneuten Instanziieren neue Objekte, die Namen und Tags beibehalten und von der Szene neu zugewiesene Kennungen erhalten.

| Funktion | Beschreibung |
|---|---|
| `explicit Prefab(const std::string & nombre)` | Erzeugt das Prefab mit diesem Namen und setzt seinen Pfad auf `Prefabs/<nombre>.prefab` des Asset-Stammverzeichnisses, wobei der Ordner erstellt wird, falls er nicht existiert. |
| `static std::unique_ptr<Prefab> desdeArchivo(const std::string & ruta)` | Erstellt ein einer konkreten Datei zugeordnetes Prefab; sein Name ist der Dateiname ohne Erweiterung. |
| `~Prefab() = default` | Standarddestruktor. |
| `bool guardarDesdeObjeto(GameObject * raiz,EditorController * editor)` | Schreibt den Header und den Teilbaum von `raiz` in die Prefab-Datei; `editor` wird nicht verwendet. Gibt `false` zurück, wenn sich die Datei nicht öffnen lässt oder das Schreiben fehlschlägt. |
| `GameObject * instanciar(EditorController * editor,GameObject * padre=nullptr)` | Deserialisiert den Teilbaum und fügt ihn mit `EditorController::createGameObject` unter `padre` in die Szene ein, wobei die Rigid Bodies aktualisiert werden; gibt die Wurzel der Instanz zurück oder `nullptr`, wenn kein Editor vorhanden ist oder die Datei nicht gelesen werden konnte. |
| `std::vector<std::pair<std::unique_ptr<GameObject>,GameObject * >> deserializarNodos(GameObject * padre=nullptr,AssetManager * assets=nullptr) const` | Liest die Prefab-Datei und gibt die Objekte des Teilbaums in Preorder als Paare (Objekt, Elternobjekt) zurück, ohne sie in die Szene einzufügen; gibt einen leeren Vektor zurück, wenn die Datei nicht existiert, der Header ungültig ist oder die Daten beschädigt sind. |
| `const std::string & getNombre() const` | Gibt den Namen des Prefabs zurück. |
| `const std::string & getRutaArchivo() const` | Gibt den Pfad der Prefab-Datei zurück. |
| `bool existeArchivo() const` | Gibt `true` zurück, wenn die Prefab-Datei auf der Festplatte existiert. |
| `static bool validarArchivo(const std::string & ruta)` | Prüft den Header einer Prefab-Datei (magische Zahl und Version zwischen 1 und der aktuellen) und liest die nächste 32-Bit-Ganzzahl, die nicht 0 sein darf. Gibt `false` zurück, wenn die Datei nicht geöffnet werden kann oder diese Bedingungen nicht erfüllt. |
| `std::string rutaParaNombre(const std::string & nombre) const` | Gibt den Pfad `Prefabs/<nombre>.prefab` innerhalb der Asset-Wurzel zurück und erstellt den Ordner `Prefabs`, falls er nicht existiert. |

### [`Objetos/Prefab.cpp`](../../FunshiEngineGL/src/Objetos/Prefab.cpp)

#### `struct (anonym)::GameObjectProps`

Aus einer Prefab-Datei gelesene Eigenschaften eines `GameObject`: Zustand, Kennung, Größe, Name und Tag.

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `void escribirGameObjectProps(GameObject * obj,std::ofstream & out)` | Schreibt in den Stream den Zustand, die Kennung, die Größe, den auf 24 Byte gekürzten Namen, den Tag-Block `TAG1` und den Block `NAM1` mit dem vollständigen Namen. |
| `GameObjectProps leerGameObjectProps(std::ifstream & in,std::uint32_t versionPrefab)` | Liest die von `escribirGameObjectProps` geschriebenen Eigenschaften eines Objekts; ist der Tag-Block ungültig, wird `Untagged` verwendet und der Stream zurückgesetzt, und nur ab Version 3 wird der vollständige Name aus `NAM1` gelesen. |
| `std::string obtenerNombreComponente(const Component * comp)` | Gibt den einfachen Namen des dynamischen Typs der Komponente ohne Namespace und ohne Klassenpräfix zurück. |
| `void escribirArbol(GameObject * obj,std::ofstream & out)` | Schreibt ein Objekt rekursiv in den Stream: seine Eigenschaften, die Anzahl der Komponenten, jede Komponente mit ihrem Typnamen, ihrer Größe in Bytes und ihren Daten sowie danach die Anzahl der Kind-`GameObject` und jedes davon. |
| `bool leerArbolDiferido(std::ifstream & in,GameObject * padre,std::uint32_t versionPrefab,AssetManager * assets,std::vector<std::pair<std::unique_ptr<GameObject>,GameObject * >> & salida)` | Liest rekursiv ein Objekt aus dem Stream und erstellt es als `SimpleObject` mit Kennung 0, ohne es in die Szene einzufügen; erstellt die Komponenten mit `ComponentFactory` (überspringt ab Version 2 solche unbekannten Typs) und fügt `salida` das Paar (Objekt, Elternteil) in Preorder hinzu. Gibt `false` zurück, wenn die Daten ungültig oder abgeschnitten sind. |

### [`Objetos/PrefabLibrary.h`](../../FunshiEngineGL/src/Objetos/PrefabLibrary.h)

#### `class PrefabLibrary`

Prefab-Bibliothek des Ordners `Prefabs` im Asset-Stammverzeichnis: hält einen Cache nach Name und einen nach kanonischem Pfad und ermöglicht das Neuladen, Erstellen, Abrufen, Auflisten, Löschen und Umbenennen von Prefabs.

| Funktion | Beschreibung |
|---|---|
| `explicit PrefabLibrary() = default` | Standardkonstruktor: erzeugt die Bibliothek mit leeren Caches. |
| `~PrefabLibrary() = default` | Standarddestruktor: gibt die gecachten Prefabs frei. |
| `void recargar()` | Leert die Caches und registriert ein Prefab für jede `.prefab`-Datei im Prefab-Ordner; existiert der Ordner nicht, wird er nicht erstellt. |
| `void limpiar()` | Gibt alle Einträge der Caches nach Name und nach Pfad frei. |
| `Prefab * crearPrefab(const std::string & nombre,GameObject * raiz,EditorController * editor)` | Speichert ein neues Prefab aus `raiz` und fügt es dem Cache hinzu, wobei dem Namen ein numerisches Suffix angehängt wird, falls er bereits existiert. Gibt `nullptr` zurück, wenn `raiz` null oder die Wurzel der Szene ist oder das Speichern fehlschlägt. |
| `Prefab * obtener(const std::string & nombre)` | Gibt das Prefab mit diesem Namen aus dem Cache zurück oder registriert es, wenn seine Datei existiert und gültig ist, und gibt es zurück; gibt `nullptr` zurück, wenn es nicht existiert oder die Datei ungültig ist. |
| `Prefab * obtenerPorRuta(const std::string & ruta)` | Gibt das Prefab einer bestimmten Datei zurück und verwendet dabei den kanonischen Pfad als Cache-Schlüssel; ist es nicht im Cache, wird die Datei validiert und registriert. Gibt `nullptr` zurück, wenn die Datei nicht existiert oder ungültig ist. |
| `std::vector<std::string> listarNombres() const` | Gibt die Namen der Prefabs im Cache nach Namen zurück. |
| `bool borrar(const std::string & nombre)` | Löscht die `.prefab`-Datei, falls sie existiert, und entfernt das Prefab aus dem Cache; gibt immer `true` zurück. |
| `bool renombrar(const std::string & viejoNombre,const std::string & nuevoNombre)` | Benennt die Prefab-Datei um und verschiebt ihren Cache-Eintrag auf den neuen Namen. Gibt `false` zurück, wenn der neue Name bereits im Cache ist oder die ursprüngliche Datei nicht existiert. |
| `std::string directorioPrefabs() const` | Gibt den Pfad des Ordners `Prefabs` innerhalb des Asset-Stammverzeichnisses zurück. |

### [`Objetos/SimpleObject.h`](../../FunshiEngineGL/src/Objetos/SimpleObject.h)

#### `class SimpleObject`

`GameObject` ohne eigene Geometrie, das nur Komponenten enthält (zum Beispiel `Transform`, Lichter oder Gitter); ist die Klasse der von `GameObjectFactory` erzeugten Objekte und die Basis von `ObjetoEscena`.

| Funktion | Beschreibung |
|---|---|
| `explicit SimpleObject(Entity * origin)` | Erzeugt das Objekt als Kind der Entität `origin`. |
| `SimpleObject()` | Erzeugt das Objekt ohne Elternknoten. |

### [`Objetos/TagRegistry.h`](../../FunshiEngineGL/src/Objetos/TagRegistry.h)

#### `class TagRegistry`

Statisches Register der Menge bekannter Tags, alphabetisch sortiert, das von einer Standardmenge ausgeht (`Untagged`, `gameObject`, `camara` usw.).

| Funktion | Beschreibung |
|---|---|
| `static void registrar(const std::string & tag)` | Fügt das Tag der Menge hinzu, wenn es nicht leer ist. |
| `static std::vector<std::string> registrados()` | Gibt die registrierten Tags in alphabetischer Reihenfolge zurück. |
| `static void reiniciarPorDefecto()` | Setzt die Tag-Menge auf die Standardwerte zurück. |
| `static std::set<std::string> & tags()` | Gibt die statische Tag-Menge zurück, die beim ersten Mal mit den Standardwerten initialisiert wird. |

## Objetos/Componentes/Audio

Audiokomponenten, die an ein `GameObject` angehängt werden. `AudioSource` spielt einen globalen oder räumlichen Soundeffekt ab, und `Musica` verwaltet eine geordnete Titelliste, die die Engine mit Crossfade abspielt; beide speichern Dateipfade und delegieren die Wiedergabe an die `AudioEngine`, die die Szene ihnen im Play-Modus injiziert.

### [`Objetos/Componentes/Audio/AudioSource.h`](../../FunshiEngineGL/src/Objetos/Componentes/Audio/AudioSource.h)

#### `class AudioSource`

Komponente für eine Klangquelle: speichert den Pfad des Clips, die Lautstärke, die Schleife, die automatische Wiedergabe beim Wechsel in den Play-Modus und ob der Klang global (2D) oder räumlich (3D) ist. Spielt den Clip über die injizierte `AudioEngine` ab und stoppt ihn und aktualisiert, falls er räumlich ist, in jedem Frame die Position des Klangs mit der des Objekts.

| Funktion | Beschreibung |
|---|---|
| `void serializeComponent(std::ostream * file) override` | Schreibt die Komponente binär: Header `AUD1` mit Version und Nutzlastlänge, den Pfad des Clips relativ zur Asset-Wurzel des Projekts, die Lautstärke und die Flags für Schleife, automatische Wiedergabe und räumlichen Klang. Tut nichts, wenn der Stream ungültig ist. |
| `void deserializeComponent(std::istream * file) override` | Liest die Komponente aus Binärdaten, wobei sowohl das Format mit Header `AUD1` als auch das Format ohne Header akzeptiert wird, und wandelt den Pfad in einen absoluten um. Setzt `failbit`, wenn der Header oder die Pfadlänge ungültig sind; fehlt im Format ohne Header das Raumklang-Flag, wird es auf `false` gesetzt. |
| `AudioSource() = default` | Standardkonstruktor: ohne Clip, Lautstärke 1, ohne Schleife, ohne automatische Wiedergabe, globaler Klang und ohne Engine. |
| `void setMotor(AudioEngine * m)` | Weist die nicht besitzende `AudioEngine` zu, die die Komponente zur Wiedergabe verwendet. |
| `AudioEngine * getMotor() const` | Gibt die zugewiesene `AudioEngine` zurück oder `nullptr`, wenn keine vorhanden ist. |
| `const std::string & getRutaClip() const` | Gibt den absoluten Pfad der Audiodatei zurück. |
| `void setRutaClip(std::string ruta)` | Weist den Pfad der Audiodatei zu. |
| `float getVolume() const` | Gibt die Lautstärke des Clips zurück. |
| `void setVolume(float v)` | Weist die Lautstärke des Clips zu, die bei der nächsten Wiedergabe angewendet wird. |
| `bool isLoop() const` | Gibt zurück, ob der Clip in einer Schleife abgespielt wird. |
| `void setLoop(bool b)` | Gibt an, ob der Clip in einer Schleife abgespielt wird. |
| `bool isReproduccionAutomatica() const` | Gibt zurück, ob der Clip beim Wechsel in den Play-Modus automatisch abgespielt wird. |
| `void setReproduccionAutomatica(bool b)` | Gibt an, ob der Clip beim Eintritt in Play automatisch abgespielt wird. |
| `bool isEspacial() const` | Gibt `true` zurück, wenn der Sound räumlich (3D) ist, und `false`, wenn er global (2D) ist. |
| `void setEspacial(bool b)` | Wählt zwischen räumlichem Sound (3D, `true`) und globalem Sound (2D, `false`). |
| `void onUpdate(GameObject & owner,float deltaTime) override` | Ist der Sound räumlich und läuft er, wird die aktuelle globale Position von `owner` für das laufende Handle an die Engine gesendet; andernfalls geschieht nichts. Die Position wird nur eingereiht, wenn sie sich seit der zuletzt für denselben Handle und dieselbe Engine gesendeten geändert hat; nach jedem `reproducir` oder `detener` wird die nächste immer gesendet. |
| `void reproducir()` | Stoppt die vorherige Wiedergabe und reiht in der Engine die Wiedergabe des Clips mit der konfigurierten Lautstärke und Schleife ein, wobei das zurückgegebene Handle gespeichert wird. Ist keine Engine zugewiesen, wird eine Warnung in `std::cerr` geschrieben und nichts abgespielt. |
| `void detener()` | Hält in der Engine den Sound des aktuellen Handles an, falls vorhanden, und markiert die Komponente als nicht spielend. |
| `bool isReproduciendo() const` | Gibt `true` zurück, wenn die letzte Wiedergabe ein gültiges Handle erhalten hat und nicht von der Komponente angehalten wurde. |

### [`Objetos/Componentes/Audio/AudioSource.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Audio/AudioSource.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `bool siguenBytesDeOtroBloqueLegacy(std::istream & file)` | Beim Lesen einer `AudioSource` im headerlosen Binärformat werden die folgenden Bytes untersucht, ohne sie zu verbrauchen, und `true` zurückgegeben, wenn sie zu einem anderen Block gehören (die Tag-Marke `TAG1` oder eine Länge von 3 bis 64, gefolgt von einem Großbuchstaben, wie der Name einer anderen Komponente). Stellt stets die Position des Streams wieder her. |

### [`Objetos/Componentes/Audio/Musica.h`](../../FunshiEngineGL/src/Objetos/Componentes/Audio/Musica.h)

#### `class Musica`

Komponente für einen Musikplayer: speichert die geordnete Liste der Titelpfade, die Lautstärke, die Dauer der Überblendung, die automatische Wiedergabe beim Wechsel in den Play-Modus und ob die Liste wiederholt wird. Übergibt die Liste an die injizierte `AudioEngine`, die mit Überblendung von Titel zu Titel wechselt.

| Funktion | Beschreibung |
|---|---|
| `void serializeComponent(std::ostream * file) override` | Schreibt die Komponente binär: Header `MUS1` mit Version und Nutzlastlänge, die Anzahl der Titel und jeden Pfad relativ zur Asset-Wurzel des Projekts, die Lautstärke, die Überblenddauer und die Flags für automatische Wiedergabe und Wiederholung. Tut nichts, wenn der Stream ungültig ist. |
| `void deserializeComponent(std::istream * file) override` | Leert die Liste und liest die Komponente aus Binärdaten, wobei sowohl das Format mit Header als auch das ohne Header akzeptiert wird, und wandelt jeden Pfad in einen absoluten um. Setzt `failbit`, wenn der Header, die Anzahl der Spuren oder eine Pfadlänge die Serialisierungsgrenzen überschreiten. |
| `Musica() = default` | Standardkonstruktor: leere Liste, Lautstärke 1, Überblendung von 2 Sekunden, automatische Wiedergabe und Wiederholung aktiviert, ohne Engine. |
| `void setMotor(AudioEngine * m)` | Weist die nicht besitzende `AudioEngine` zu, die die Komponente zur Wiedergabe verwendet. |
| `AudioEngine * getMotor() const` | Gibt die zugewiesene `AudioEngine` zurück oder `nullptr`, wenn keine vorhanden ist. |
| `const std::vector<std::string> & getRutas() const` | Gibt die Liste der Titelpfade in Wiedergabereihenfolge zurück. |
| `void setRutas(std::vector<std::string> nuevas)` | Ersetzt die Liste der Titelpfade. |
| `void anadirRuta(std::string ruta)` | Hängt `ruta` am Ende der Liste an; ignoriert leere Pfade. |
| `void quitarRuta(std::size_t indice)` | Entfernt den Titel bei `indice`; bewirkt nichts, wenn der Index außerhalb des Bereichs liegt. |
| `void moverRuta(std::size_t desde,std::size_t hasta)` | Verschiebt den Titel von der Position `desde` an die Position `hasta`; bewirkt nichts, wenn beide gleich sind oder einer außerhalb des Bereichs liegt. |
| `float getVolume() const` | Gibt die Lautstärke der Musik zurück. |
| `void setVolume(float v)` | Weist die Lautstärke der Musik zu. |
| `float getDuracionFundido() const` | Gibt die Dauer der Überblendung zwischen Spuren in Sekunden zurück. |
| `void setDuracionFundido(float d)` | Weist die Dauer der Überblendung zwischen Titeln in Sekunden zu. |
| `bool isReproduccionAutomatica() const` | Gibt zurück, ob die Musik beim Wechsel in den Play-Modus automatisch beginnt. |
| `void setReproduccionAutomatica(bool b)` | Gibt an, ob die Musik beim Eintritt in Play automatisch beginnt. |
| `bool isRepetirLista() const` | Gibt zurück, ob nach dem Ende des letzten Titels wieder zum ersten gewechselt wird. |
| `void setRepetirLista(bool b)` | Gibt an, ob nach dem Ende des letzten Titels zum ersten zurückgekehrt wird. |
| `void reproducir()` | Übergibt der Engine die vollständige Titelliste mit der Wiederholungsoption und startet den ersten Titel mit der konfigurierten Lautstärke und Überblendung; tut ohne Engine oder bei leerer Liste nichts. |
| `void detener()` | Fordert die Engine auf, die Musik mit einer Ausblendung der konfigurierten Dauer anzuhalten; tut ohne Engine nichts. |

## Objetos/Componentes/Colliders

Kollisionskomponenten, die an ein `GameObject` angehängt werden. Die abstrakte Basis `Collider` verwaltet den Radius, einen lokalen Versatz-Transform, die Wireframe-Farbe, die Kontakte und die bei Bedarf aufgebaute Bullet-Form; jede abgeleitete Klasse (Kugel, Box, Kapsel, Mesh, Terrain und Tilemap) erstellt ihre konkrete `btCollisionShape` und zeichnet ihr Wireframe. `TiposShapeBullet` identifiziert Bullet-Formen ohne RTTI.

### [`Objetos/Componentes/Colliders/CapsuleCollider.h`](../../FunshiEngineGL/src/Objetos/Componentes/Colliders/CapsuleCollider.h)

#### `class CapsuleCollider`

Kapselförmiger Collider: ein Zylinder mit `altura` und einer Halbkugel mit `radio` an jedem Ende, ausgerichtet an einer lokalen Achse X, Y oder Z. Erzeugt die der Achse entsprechende Form `btCapsuleShape` und serialisiert Höhe und Achse in einem eigenen Block nach den Daten von `Collider`.

| Funktion | Beschreibung |
|---|---|
| `CapsuleCollider(float radio,float altura,Transform * transformOfDadObject,GameObject * owner=nullptr)` | Erzeugt die Kapsel mit dem angegebenen Radius, der auf ein Minimum von 0 begrenzten Zylinderhöhe, dem Eltern-Transform und dem Besitzer; die anfängliche Achse ist Y. |
| `float getAltura() const` | Gibt die Höhe des zylindrischen Abschnitts ohne die Halbkugeln zurück. |
| `void setAltura(float altura)` | Weist die Höhe des Zylinders zu, begrenzt auf ein Minimum von 0, und invalidiert die Kollisionsform, falls sie sich geändert hat; ignoriert nicht endliche Werte. |
| `int getEje() const` | Gibt die lokale Achse der Kapsel zurück (0 = X, 1 = Y, 2 = Z). |
| `void setEje(int eje)` | Weist die lokale Achse zu, begrenzt auf den Bereich 0 bis 2, und invalidiert die Kollisionsform, falls sie sich geändert hat. |
| `void mediaCaja(float salida[3]) const` | Schreibt in `salida` die halben Abmessungen der lokalen Box, die die Kapsel enthält: den Radius auf den Querachsen und Radius plus halbe Höhe auf der Kapselachse. |
| `std::unique_ptr<btCollisionShape> createCollisionShape() override` | Erstellt je nach Achse eine `btCapsuleShapeX`, `btCapsuleShape` oder `btCapsuleShapeZ` mit dem aktuellen Radius und der aktuellen Höhe. |
| `void dibujarCollider(const float color[4]) override` | Zeichnet das Wireframe der Kapsel in ihrem globalen Transform mit der angegebenen Farbe oder in Grün, wenn sie null ist: die Kreise an den Enden des Zylinders, den Umriss in den beiden Ebenen, die die Achse enthalten, und die Seitenlinien, in einem einzigen Linien-Batch. |
| `void serializeComponent(std::ostream * fileNamePathContentObject) override` | Schreibt die Daten von `Collider` und danach einen eigenen Block mit Marke, Version, Höhe und Achse. |
| `void deserializeComponent(std::istream * fileNamePathContentObject) override` | Liest die Daten von `Collider` und danach den eigenen Block der Kapsel, wobei Höhe und Achse mit ihren Settern angewendet werden. Setzt `failbit`, wenn die Markierung oder die Version des Blocks ungültig sind. |

#### `enum CapsuleCollider::Eje`

Lokale Achse der Kapsel: `EjeX` (0), `EjeY` (1) oder `EjeZ` (2).

### [`Objetos/Componentes/Colliders/Collider.h`](../../FunshiEngineGL/src/Objetos/Componentes/Colliders/Collider.h)

#### `class Collider`

Abstrakte Basiskomponente für Kollisionen. Besitzt ihre Bullet-Form, die einmalig bei Bedarf von `createCollisionShape` erzeugt wird, einen lokalen Versatz-Transform relativ zum Besitzer und einen Linien-Batch für das Wireframe; speichert außerdem den Radius, die Sichtbarkeit in der Szene, eine optionale Farbe und die Liste der Collider in Kontakt. Die abgeleiteten Klassen implementieren `createCollisionShape` und `dibujarCollider`.

| Funktion | Beschreibung |
|---|---|
| `LineBatch & obtenerWireBatch()` | Gibt den Linien-Batch des Drahtgitters zurück und erstellt ihn beim ersten Mal mit dem aktiven Render-Backend; erfordert einen lebenden Grafikkontext. |
| `void serializeComponent(std::ostream * fileNamePathContentObject) override` | Schreibt Marke und Version (2, wenn eine benutzerdefinierte Farbe vorhanden ist, sonst 1), die Sichtbarkeit in der Szene, den Radius, den Transform des Elternobjekts und den lokalen Transform sowie in Version 2 das Flag und die vier Kanäle der Farbe. |
| `void deserializeComponent(std::istream * fileNamePathContentObject) override` | Setzt die Farbe zurück und liest die von `serializeComponent` geschriebenen Daten, wobei auch das Format ohne Markierung akzeptiert wird (in diesem Fall bleibt die Sichtbarkeit auf `false`). Setzt `failbit`, wenn die Version ungültig ist, und lässt das Gizmo des lokalen Transforms deaktiviert. |
| `virtual std::unique_ptr<btCollisionShape> createCollisionShape() = 0` | Rein virtuelle Methode: jede abgeleitete Klasse erstellt ihre konkrete Bullet-Form und gibt sie zurück. |
| `Collider(float radio,Transform * transformOfDadObject,GameObject * owner=nullptr)` | Speichert den Radius, den Eltern-Transform und den Besitzer, erzeugt einen lokalen Identitäts-Transform mit deaktiviertem Gizmo und setzt die Standardfarbe auf Grün. |
| `virtual void setRadio(float radio)` | Weist den Radius zu und invalidiert die Kollisionsform, wenn er positiv ist und sich vom aktuellen unterscheidet; andernfalls geschieht nichts. |
| `virtual float getRadio()` | Gibt den Radius des Colliders zurück. |
| `Transform * getDadTransform()` | Gibt das bei der Erstellung übergebene Transform des Elternobjekts zurück (nicht besitzend). |
| `Transform * getTransform()` | Gibt die lokale Versatz-Transform des Colliders zurück, deren Eigentümer er ist. |
| `GameObject * getOwner() const` | Gibt das besitzende `GameObject` zurück (nicht besitzend) oder `nullptr`, wenn keines vorhanden ist. |
| `bool estaVisibleEnEscena() const` | Gibt zurück, ob das Wireframe des Colliders in der Szene angezeigt wird. |
| `void setVisibleEnEscena(bool visible)` | Gibt an, ob das Wireframe des Colliders in der Szene angezeigt wird. |
| `bool tieneColorPersonalizado() const` | Gibt zurück, ob der Collider eine benutzerdefinierte Wireframe-Farbe verwendet. |
| `void setColorPersonalizado(bool activo)` | Aktiviert oder deaktiviert die Verwendung der benutzerdefinierten Wireframe-Farbe. |
| `const float * getColor() const` | Gibt einen schreibgeschützten Zeiger auf die vier RGBA-Kanäle der Wireframe-Farbe zurück. |
| `float * getColor()` | Gibt einen veränderbaren Zeiger auf die vier RGBA-Kanäle der Wireframe-Farbe zurück. |
| `void setColor(float r,float g,float b,float a=1.0f)` | Weist die RGBA-Farbe des Wireframes zu, wobei jeder Kanal auf 0 bis 1 begrenzt wird; ein nicht endlicher Kanal behält seinen vorherigen Wert. |
| `void restablecerColor()` | Deaktiviert die benutzerdefinierte Farbe und kehrt zum standardmäßigen deckenden Grün zurück. |
| `void registrarContacto(Collider * otro)` | Fügt `otro` der Kontaktliste hinzu, wenn es nicht null ist, nicht dieser Collider selbst ist und noch nicht registriert war. |
| `void limpiarContactos()` | Leert die Kontaktliste. |
| `void olvidarContacto(const Collider * otro)` | Entfernt `otro` aus der Kontaktliste, zum Beispiel wenn er die Physikwelt verlässt. |
| `std::size_t cantidadContactos() const` | Gibt die Anzahl der Collider in Kontakt zurück. |
| `Collider * contactoEnIndice(std::size_t indice) const` | Gibt den berührenden Collider an der Position `indice` zurück oder `nullptr`, wenn sie außerhalb des Bereichs liegt. |
| `Transform getGlobalTransform() const` | Gibt das globale Transform des Colliders als Wert zurück: die globale Matrix des Besitzers multipliziert mit dem lokalen Transform; ohne Besitzer wird das Transform des Elternobjekts verwendet und ohne beides eine Kopie des lokalen Transforms zurückgegeben. Das globale Transform des Besitzers wird bei jeder Abfrage angefordert; die Zusammensetzung läuft über `componerConPadre`, das das Ergebnis wiederverwendet, wenn sich nichts geändert hat. |
| `Transform componerConPadre(int camino,Transform * padre) const` | Setzt `padre` mit dem lokalen Transform zusammen und zerlegt die Matrix in ein neues `Transform` (ist sie nicht endlich, bleibt der Standardwert). Stimmen der Pfad und die 10 Werte des Elternobjekts und des lokalen Transforms bitgenau mit der vorherigen Abfrage überein, wird die gespeicherte Kopie ohne Neuberechnung zurückgegeben. |
| `btCollisionShape * getCollisionShape()` | Gibt die Bullet-Form zurück (nicht besitzend) und erstellt sie beim ersten Mal mit `createCollisionShape`; gibt die abgeleitete Klasse `nullptr` zurück, wird eine `btSphereShape` mit dem aktuellen Radius verwendet. Die Form lebt, solange der Collider existiert oder bis sie ungültig gemacht wird. |
| `void invalidateCollisionShape()` | Zerstört die zwischengespeicherte Bullet-Form, damit sie beim nächsten `getCollisionShape` neu erstellt wird; wer einen Rigid Body mit dieser Form hat, muss ihn neu erstellen. |
| `virtual void dibujarCollider(const float color[4]) = 0` | Rein virtuelle Methode: jede abgeleitete Klasse zeichnet ihr Wireframe mit der angegebenen RGBA-Farbe oder dem Standardgrün, wenn sie null ist. |
| `virtual bool soloEstatico() const` | Gibt zurück, ob die Form nur einen statischen Körper zulässt (der `RigidBody` simuliert sie mit Masse 0); in der Basisklasse wird `false` zurückgegeben. |
| `virtual bool isCollision(Collider * other)` | Gibt `true` zurück, wenn der Abstand zwischen den globalen Positionen beider Collider kleiner als die Summe ihrer Radien ist; gibt `false` zurück, wenn `other` null ist. |
| `~Collider() = default` | Virtueller Standarddestruktor, im `.cpp` definiert, um den Linien-Batch des Wireframes, die Bullet-Form und den lokalen Transform zu zerstören. |

#### `struct Collider::MemoTransformGlobal`

Letztes vom Collider zusammengesetztes globales Transform: ob es gültig ist, der verwendete Pfad (Besitzer oder Transform des Elternobjekts), die 10 Werte des Elternobjekts und des lokalen Transforms bei dieser Berechnung und das Ergebnis.

### [`Objetos/Componentes/Colliders/Collider.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Colliders/Collider.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `float acotarCanalColor(float v,float defecto)` | Gibt `v` begrenzt auf den Bereich 0 bis 1 zurück oder `defecto`, wenn `v` nicht endlich ist. |
| `void capturarTransform10(Transform * t,float out[10])` | Kopiert nach `out` die 10 Werte, die `buildMatrixFromTransform` liest: Translation (3), Rotation als Winkel und Achse (4) und Skalierung (3). |

### [`Objetos/Componentes/Colliders/CubeCollider.h`](../../FunshiEngineGL/src/Objetos/Componentes/Colliders/CubeCollider.h)

#### `class CubeCollider`

Collider in Form einer orientierten Box, definiert durch drei halbe Abmessungen; der Basisradius bleibt gleich der größten davon. Erzeugt eine `btBoxShape`.

| Funktion | Beschreibung |
|---|---|
| `void serializeComponent(std::ostream * file) override` | Schreibt eine Vier-Byte-Marke, die Daten von `Collider` und die drei Halbdimensionen; tut nichts, wenn der Stream ungültig ist. |
| `void deserializeComponent(std::istream * file) override` | Liest die Daten von `Collider` und, wenn der Block mit der Markierung der Box beginnt, die drei Halbabmessungen; ohne Markierung wird der Radius als Halbabmessung auf allen drei Achsen verwendet. |
| `CubeCollider(float radio,Transform * transformOfDadObject,GameObject * owner=nullptr)` | Erzeugt einen Würfel, dessen drei halbe Abmessungen gleich `radio` sind. |
| `CubeCollider(float hx,float hy,float hz,Transform * transformOfDadObject,GameObject * owner=nullptr)` | Erzeugt eine Box mit den gegebenen halben Abmessungen (0,5 für nicht positive) und einem Radius gleich der größten davon, mit einem Minimum von 0,01. |
| `void setRadio(float radio) override` | Ist `r` positiv, wird es als Radius und als Halbdimension auf allen drei Achsen zugewiesen und die Kollisionsform invalidiert. |
| `void setHalfExtents(float hx,float hy,float hz)` | Weist die positiven Halbdimensionen zu (nicht positive werden ignoriert), setzt den Radius auf die größte davon und invalidiert die Kollisionsform. |
| `const float * getHalfExtents() const` | Gibt einen Zeiger auf die drei Halbabmessungen der Box zurück. |
| `std::unique_ptr<btCollisionShape> createCollisionShape() override` | Erstellt eine `btBoxShape` mit den aktuellen Halbabmessungen. |
| `void dibujarCollider(const float color[4]) override` | Zeichnet die Kanten der Box in ihrem globalen Transform mit der angegebenen Farbe oder in Grün, wenn sie null ist, in einem einzigen Linien-Batch. |

### [`Objetos/Componentes/Colliders/EsfereCollider.h`](../../FunshiEngineGL/src/Objetos/Componentes/Colliders/EsfereCollider.h)

#### `class EsfereCollider`

Kugelförmiger Collider, der nur durch den Radius definiert ist. Erzeugt eine `btSphereShape`.

| Funktion | Beschreibung |
|---|---|
| `EsfereCollider(float radio,Transform * transformOfDadObject,GameObject * owner=nullptr)` | Erzeugt die Kugel mit dem angegebenen Radius, Eltern-Transform und Besitzer. |
| `std::unique_ptr<btCollisionShape> createCollisionShape() override` | Erstellt eine `btSphereShape` mit dem aktuellen Radius. |
| `void dibujarCollider(const float color[4]) override` | Zeichnet das Wireframe der Kugel in ihrem globalen Transform mit der angegebenen Farbe oder in Grün, wenn sie null ist: 8 Meridiane und 4 Breitenkreise in einem einzigen Linien-Batch. |

### [`Objetos/Componentes/Colliders/MallaCollider.h`](../../FunshiEngineGL/src/Objetos/Componentes/Colliders/MallaCollider.h)

#### `class MallaCollider`

Vom Mesh der Komponente `Model` des Besitzers abgeleiteter Collider. Im konvexen Modus erzeugt er eine konvexe Hülle der Vertices; im konkaven Modus erzeugt er eine `btBvhTriangleMeshShape` auf einem eigenen Dreiecks-Mesh, die nur statische Körper unterstützt.

| Funktion | Beschreibung |
|---|---|
| `void serializeComponent(std::ostream * file) override` | Ist das Mesh konkav, werden eine Vier-Byte-Marke und das Konkav-Flag geschrieben; danach werden die Daten von `Collider` geschrieben. Tut nichts, wenn der Stream ungültig ist. |
| `void deserializeComponent(std::istream * file) override` | Liest das Konkav-Flag, wenn der Block mit der Markierung beginnt (andernfalls bleibt sie konvex), danach die Daten von `Collider`, und verwirft die Form und das Dreiecksmesh, damit sie neu aufgebaut werden. |
| `MallaCollider(float radio,Transform * transformOfDadObject,GameObject * owner=nullptr)` | Erzeugt den Mesh-Collider im konvexen Modus mit dem angegebenen Radius, Eltern-Transform und Besitzer. |
| `bool esConcava() const` | Gibt `true` zurück, wenn die Form als konkaves Dreiecksmesh aufgebaut wird. |
| `void setConcava(bool concava)` | Wechselt zwischen konkavem und konvexem Modus und verwirft, falls er sich geändert hat, die Form und das Dreiecks-Mesh. |
| `bool soloEstatico() const override` | Gibt im konkaven Modus `true` zurück, weil Bullet keine Dreiecks-Meshes in dynamischen Körpern simuliert. |
| `std::unique_ptr<btCollisionShape> createCollisionShape() override` | Erstellt die Form aus dem `Model` des Besitzers: im konkaven Modus eine `btBvhTriangleMeshShape` mit den nicht degenerierten Dreiecken des Meshs; im konvexen Modus eine konvexe Hülle der Vertices, vereinfacht gemäß der Leistungskonfiguration. Gibt ohne Besitzer, ohne Modell oder ohne gültige Dreiecke `nullptr` zurück. |
| `~MallaCollider()` | Gibt die Kollisionsform vor dem Dreiecks-Mesh frei, auf das diese Form verweist. |
| `void dibujarCollider(const float color[4]) override` | Zeichnet in ihrem globalen Transform mit der angegebenen Farbe oder in Grün die geschlossene Polylinie der Punkte der konvexen Hülle; ist die Form keine Hülle, wird die Bounding Box des Modells gezeichnet oder, ohne diese, eine Box in der Größe des Radius. Die Linien der Hülle bleiben zwischen Zeichnungen erhalten und werden nur neu erstellt, wenn die Form neu erstellt wird oder sich die Farbe ändert; die Box wird bei jeder Zeichnung erstellt. |
| `const LineBuilder * lineasDepuracion() const` | Gibt die beim letzten `dibujarCollider` erstellten Linien des Drahtgitters zurück, oder `nullptr`, wenn noch nicht gezeichnet wurde. |

### [`Objetos/Componentes/Colliders/TerrenoCollider.h`](../../FunshiEngineGL/src/Objetos/Componentes/Colliders/TerrenoCollider.h)

#### `class TerrenoCollider`

Collider der Komponente `Terreno` desselben Objekts: baut mit `FormaFisicaTerreno` eine in vereinfachte Blöcke unterteilte zusammengesetzte Form ohne Kollision in den Zellen mit Löchern auf und hält sie mit den Revisionen von Höhen und Löchern aktuell. Unterstützt nur statische Körper.

| Funktion | Beschreibung |
|---|---|
| `TerrenoCollider(float radio,Transform * transformOfDadObject,GameObject * owner=nullptr)` | Erzeugt den Collider mit dem angegebenen Radius, Eltern-Transform und Besitzer und einer leeren `FormaFisicaTerreno`. |
| `std::unique_ptr<btCollisionShape> createCollisionShape() override` | Erstellt die aus Blöcken zusammengesetzte Form aus den Terraindaten mit vereinfachten Zellen und speichert die verwendeten Revisionen der Höhen und Löcher; ohne Terrain oder ohne Daten wird eine leere `btCompoundShape` zurückgegeben. |
| `void dibujarCollider(const float color[4]) override` | Zeichnet in ihrem globalen Transform eine Box pro Kollisionsblock mit der minimalen und maximalen Höhe des Blocks, in der angegebenen Farbe oder in Grün. Die Boxen werden nur neu berechnet, wenn sich die Höhenrevision ändert. |
| `bool soloEstatico() const override` | Gibt immer `true` zurück: Das Terrain kann nur ein statischer Körper sein. |
| `~TerrenoCollider() = default` | Standarddestruktor, im `.cpp` definiert, wo `FormaFisicaTerreno` ein vollständiger Typ ist. |
| `Sincronizacion sincronizar()` | Vergleicht die Höhen- und Lochrevisionen des Terrains mit den verwendeten und baut, falls sie sich geändert haben, nur die Blöcke der geänderten Region neu auf. Gibt `AlDia` zurück, wenn keine Änderungen vorhanden sind oder keine Form existiert, `Region`, wenn Blöcke neu aufgebaut wurden, und `Completa`, wenn die Region nicht bestimmt werden kann und die Form neu erstellt werden muss. |
| `const FormaFisicaTerreno * forma() const` | Gibt die `FormaFisicaTerreno` zurück, die die Blöcke der Form erstellt. |

#### `enum TerrenoCollider::Sincronizacion`

Ergebnis von `TerrenoCollider::sincronizar`: `AlDia` (keine Änderungen), `Region` (die betroffenen Blöcke wurden in derselben Form neu aufgebaut, und der Körper muss erneut in die Welt eingefügt werden) oder `Completa` (die Form muss neu erzeugt werden).

#### `struct TerrenoCollider::CajaBloque`

Zwischengespeicherte Box eines Kollisionsblocks des Terrains für das Wireframe: Mittelpunkt und halbe Abmessungen.

### [`Objetos/Componentes/Colliders/TerrenoCollider.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Colliders/TerrenoCollider.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `const Terreno * terrenoDe(GameObject * owner)` | Gibt die Komponente `Terreno` von `owner` zurück oder `nullptr`, wenn `owner` null ist oder sie nicht hat. |

### [`Objetos/Componentes/Colliders/TilemapCollider.h`](../../FunshiEngineGL/src/Objetos/Componentes/Colliders/TilemapCollider.h)

#### `class TilemapCollider`

Collider der Komponente `Tilemap` des Besitzers: baut eine zusammengesetzte Form mit dünnen Boxen für die Tiles mit vollständiger Box und Rechteck sowie mit extrudierten konvexen Hüllen für die Polygone auf. `sincronizar` invalidiert die Form, wenn sich die Revision der Tilemap ändert.

| Funktion | Beschreibung |
|---|---|
| `TilemapCollider(float radio,Transform * transformOfDadObject,GameObject * owner=nullptr)` | Erzeugt den Collider mit dem angegebenen Radius, Eltern-Transform und Besitzer. Zählt die Instanz zu den lebenden `TilemapCollider` hinzu. |
| `~TilemapCollider() override` | Zieht die Instanz von der Anzahl lebender `TilemapCollider` ab. |
| `static int instanciasVivas()` | Gibt die Anzahl lebender `TilemapCollider` im Prozess zurück; bei 0 durchläuft `EditorController::sincronizarTilemaps` die Szene nicht. |
| `std::unique_ptr<btCollisionShape> createCollisionShape() override` | Erstellt eine zusammengesetzte Form mit einer `btBoxShape` der halben Tiefe 0,5 für jede Box und einer extrudierten `btConvexHullShape` für jedes Polygon der Tilemap und speichert die verwendete Revision; ohne Tilemap wird die leere zusammengesetzte Form zurückgegeben. |
| `void dibujarCollider(const float color[4]) override` | Zeichnet in ihrem globalen Transform mit der angegebenen Farbe oder in Grün die Kanten jeder Box und jedes extrudierten Polygons der Tilemap; tut ohne Besitzer oder ohne Tilemap nichts. Die Linien bleiben zwischen Zeichnungen erhalten und werden nur neu erstellt, wenn sich die Tilemap, ihre Revision oder die Farbe ändern. |
| `const LineBuilder * lineasDepuracion() const` | Gibt die beim letzten `dibujarCollider` erstellten Linien des Drahtgitters zurück, oder `nullptr`, wenn noch nicht gezeichnet wurde. |
| `bool sincronizar()` | Hat sich die Revision der Tilemap seit dem letzten Aufbau geändert, wird die Kollisionsform invalidiert und `true` zurückgegeben; andernfalls wird `false` zurückgegeben. |

### [`Objetos/Componentes/Colliders/TilemapCollider.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Colliders/TilemapCollider.cpp)

#### `struct (anonym)::Tramo`

Kollisionsbox im lokalen Raum der Tilemap: ein horizontaler Abschnitt zusammengeführter vollständiger Tiles oder das Rechteck eines Tiles, mit Mittelpunkt, halben Abmessungen in X und Y und Rotation um Z.

#### `struct (anonym)::PoligonoLocal`

In den lokalen Raum der Tilemap transformiertes Kollisionspolygon eines Tiles: seine 2D-Vertices und die Z-Koordinate der Ebene, um es in die Tiefe zu extrudieren.

#### `struct (anonym)::FormasTilemap`

Satz von aus einer Tilemap gesammelten Formen: die Boxen (`Tramo`) und die Polygone (`PoligonoLocal`).

#### `class (anonym)::CompoundTilemapShape`

`btCompoundShape`, die ihre Kindformen (Boxen und konvexe Hüllen) besitzt und sie bei ihrer Zerstörung freigibt.

| Funktion | Beschreibung |
|---|---|
| `void agregarForma(const btTransform & transformada,std::unique_ptr<btCollisionShape> hija)` | Fügt `hija` als Kindform mit der angegebenen Transformation hinzu und übernimmt ihren Besitz; ignoriert Nullzeiger. |
| `~CompoundTilemapShape() override` | Entfernt alle Kindformen aus dem Compound und gibt sie anschließend frei. |

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `FormasTilemap recolectarFormas(const Tilemap & tilemap)` | Durchläuft die Ebenen der Tilemap mit Kollision unter Anwendung ihrer Position, Rotation und Skalierung und gibt die Boxen (wobei zusammenhängende Tiles mit vollständiger Box jeder Zeile zu Abschnitten zusammengefasst und die Rechtecke hinzugefügt werden) und die Polygone der Tiles zurück. Gibt eine leere Menge zurück, wenn das Tileset ungültig ist. |
| `void armarLineasFormas(const Tilemap & tilemap,const float trazo[4],LineBuilder & builder)` | Leert `builder` und fügt ihm mit der Farbe `trazo` die Kanten der Kollisionsformen des Tilemaps in seinem lokalen Raum hinzu: jede Box als um Z gedrehtes Prisma mit 12 Kanten und jedes in Z extrudierte Polygon mit seinen oberen, unteren und senkrechten Kanten. |

### [`Objetos/Componentes/Colliders/TiposShapeBullet.h`](../../FunshiEngineGL/src/Objetos/Componentes/Colliders/TiposShapeBullet.h)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `inline btCompoundShape * comoCompuesta(btCollisionShape * shape)` | Gibt `shape` in `btCompoundShape` umgewandelt zurück, wenn ihr Bullet-Typ zusammengesetzt ist, oder `nullptr`, wenn sie null ist oder einen anderen Typ hat; verwendet kein RTTI. |
| `inline btBoxShape * comoCaja(btCollisionShape * shape)` | Gibt `shape` in `btBoxShape` umgewandelt zurück, wenn ihr Bullet-Typ Box ist, oder `nullptr`, wenn sie null ist oder einen anderen Typ hat; verwendet kein RTTI. |
| `inline btConvexHullShape * comoCascoConvexo(btCollisionShape * shape)` | Gibt `shape` in `btConvexHullShape` umgewandelt zurück, wenn ihr Bullet-Typ konvexe Hülle ist, oder `nullptr`, wenn sie null ist oder einen anderen Typ hat; verwendet kein RTTI. |

## Objetos/Componentes/Efectos

Komponenten für visuelle Effekte und Animation, die einem `GameObject` hinzugefügt werden: Skelettanimation mit Skinning (`AnimadorEsqueletico`), clipbasierte `Transform`-Animation (`AnimadorTransform`), Partikelemission (`EmisorParticulas`), Bildschirm-Postprocessing (`EfectoPantalla`) und Verankerung von Objekten an Knochen (`SocketHueso`). Jede Komponente wird binär innerhalb der Szene serialisiert und speichert ihre Pfade relativ zur Asset-Wurzel.

### [`Objetos/Componentes/Efectos/AnimadorEsqueletico.h`](../../FunshiEngineGL/src/Objetos/Componentes/Efectos/AnimadorEsqueletico.h)

#### `class RitmoFueraDeCamara`

Akkumuliert die verstrichene Zeit eines Animators und entscheidet, wann er ausgewertet wird, abhängig davon, ob er gezeichnet wurde, und vom Modus `ConfigRendimiento::AnimacionFueraDeCamara`: immer, wenn er sichtbar ist oder der Modus `Normal` ist, alle 4 Frames bei `Reducir` und nie bei `Pausar`, solange er nicht zu sehen ist.

| Funktion | Beschreibung |
|---|---|
| `float paso(bool visto,float deltaTime,ConfigRendimiento::AnimacionFueraDeCamara modo)` | Addiert `deltaTime` zur akkumulierten Zeit und gibt sie vollständig zurück, wenn in diesem Frame ausgewertet werden soll (sichtbar, Modus `Normal` oder alle 4 Frames in `Reducir`); andernfalls wird -1 zurückgegeben. |
| `float tomar()` | Gibt die akkumulierte Zeit zurück und setzt den Akkumulator und den Zähler ungesehener Frames auf null zurück. |

#### `class AnimadorEsqueletico`

Komponente für Skelettanimation: spielt die Clips der `DatosEsqueleto` des `Mesh` des benachbarten `Model` ab und berechnet in jedem Frame die Knochenmatrizen, die `MeshRenderer` und der Schattendurchlauf verwenden. Unterstützt Geschwindigkeit, Schleife, Mischen zwischen Clips, eine Zustandsmaschine aus einer `.animgraph.json`, das Ignorieren der Bewegung des Wurzelknochens, das Ausblenden von Knochen in der Kamera und eine reduzierte Auswertung außerhalb der Kamera.

| Funktion | Beschreibung |
|---|---|
| `AnimadorEsqueletico()` | Standardkonstruktor: Geschwindigkeit 1, Schleife aktiv, abspielend, Mischung von 0.2 s und ohne Clip oder Graphen. |
| `const std::string & clipActivo() const` | Gibt den Namen des aktiven Clips zurück (leer bedeutet den ersten Clip des Skeletts). |
| `void setClipActivo(const std::string & nombre)` | Ändert den aktiven Clip ohne Überblendung und setzt die Zeit zurück; tut nichts, wenn der Name derselbe ist. |
| `void reproducirClip(const std::string & nombre,float duracionBlend=-1.0f,bool bucle=true)` | Wechselt zum Clip `nombre` mit der angegebenen Schleife, setzt die Zeit zurück und aktiviert die Wiedergabe. Gibt es eine vorherige Pose und ändert sich der Clip, wird eine Überblendung von `duracionBlend` Sekunden gestartet (Standarddauer bei negativem Wert, höchstens 10). |
| `float velocidad() const` | Gibt den Multiplikator der Wiedergabegeschwindigkeit zurück. |
| `void setVelocidad(float velocidad)` | Weist die Wiedergabegeschwindigkeit zu, begrenzt auf [0, 100]; ignoriert nicht endliche Werte. |
| `bool bucle() const` | Gibt `true` zurück, wenn der aktive Clip in einer Schleife wiederholt wird. |
| `void setBucle(bool bucle)` | Aktiviert oder deaktiviert die Schleifenwiederholung des aktiven Clips. |
| `bool reproduciendo() const` | Gibt `true` zurück, wenn der Animator die Zeit fortschreitet. |
| `void setReproduciendo(bool reproduciendo)` | Startet oder stoppt das Fortschreiten der Animationszeit. |
| `float duracionBlend() const` | Gibt die Standarddauer der Überblendung zwischen Clips in Sekunden zurück. |
| `void setDuracionBlend(float segundos)` | Weist die Standarddauer der Überblendung zu, begrenzt auf [0, 10] Sekunden; ignoriert nicht endliche Werte. |
| `bool ignorarRootMotion() const` | Gibt `true` zurück, wenn die Translation des Wurzelknochens beim Auswerten der Pose verworfen wird. |
| `void setIgnorarRootMotion(bool ignorar)` | Aktiviert oder deaktiviert das Verwerfen der Translation des Wurzelknochens und erzwingt die Auswertung im nächsten Frame. |
| `const std::vector<std::string> & huesosOcultos() const` | Gibt die Liste der Knochennamen zurück, die zusammen mit ihren Nachkommen im Kameradurchlauf ausgeblendet werden. |
| `std::string huesosOcultosTexto() const` | Gibt die ausgeblendeten Knochen durch Kommas verbunden zurück. |
| `void setHuesosOcultos(const std::string & listaComas)` | Ersetzt die Liste der ausgeblendeten Knochen anhand eines durch Kommas oder Semikolons getrennten Textes, wobei Leerzeichen entfernt und leere sowie wiederholte Einträge ausgelassen werden; erzwingt die Auswertung im nächsten Frame. |
| `void setHuesosOcultos(std::vector<std::string> lista)` | Ersetzt die Liste der ausgeblendeten Knochen durch die gegebenen Namen, wobei Leerzeichen entfernt und leere sowie wiederholte Einträge ausgelassen werden; erzwingt die Auswertung im nächsten Frame. |
| `bool ocultarHuesosEnSombras() const` | Gibt `true` zurück, wenn die ausgeblendeten Knochen auch im Schattendurchlauf ausgeblendet werden. |
| `void setOcultarHuesosEnSombras(bool ocultar)` | Gibt an, ob die ausgeblendeten Knochen auch in den Schatten ausgeblendet werden, und erzwingt die Auswertung im nächsten Frame. |
| `float tiempoActual() const` | Gibt die Wiedergabezeit des aktiven Clips in Sekunden zurück. |
| `void reiniciar()` | Setzt die Zeit auf 0, bricht die laufende Überblendung ab und löscht die Markierung für einen beendeten Clip. |
| `const std::string & rutaGrafoEstado() const` | Gibt den Pfad des Animationszustandsgraphen (`.animgraph.json`) zurück, leer, wenn keiner verwendet wird. |
| `void setRutaGrafoEstado(const std::string & ruta)` | Weist den Pfad des Zustandsgraphen zu und lädt ihn mit `recargarGrafoEstado` erneut von der Festplatte. |
| `void setGrafoEnMemoria(std::shared_ptr<const GrafoAnimacion> grafo)` | Verwendet den gegebenen Graphen, ohne die Festplatte zu lesen: Setzt die Zustandsmaschine mit ihm zurück und wendet seinen Anfangszustand ohne Überblendung an. |
| `const std::shared_ptr<const GrafoAnimacion> & grafo() const` | Gibt den geladenen Zustandsgraphen zurück oder einen Nullzeiger, wenn keiner vorhanden ist. |
| `const std::string & errorGrafo() const` | Gibt den Grund des letzten Fehlschlags beim Laden des Graphen zurück oder eine leere Zeichenkette. |
| `void recargarGrafoEstado()` | Verwirft den aktuellen Graphen und lädt ihn, sofern ein Pfad vorhanden ist, aus dem in einen absoluten Pfad umgewandelten JSON; bei Erfolg wird die Zustandsmaschine zurückgesetzt und der Anfangszustand angewendet, bei einem Fehler wird der Grund in `errorGrafo` gespeichert und die Zustandsmaschine bleibt ohne Graph. |
| `MaquinaEstadosAnimacion & maquinaEstados()` | Gibt eine veränderbare Referenz auf die Animationszustandsmaschine zurück. |
| `const MaquinaEstadosAnimacion & maquinaEstados() const` | Gibt eine konstante Referenz auf die Animationszustandsmaschine zurück. |
| `void setParamBool(const std::string & nombre,bool valor)` | Weist einen booleschen Parameter der Zustandsmaschine zu. |
| `void setParamInt(const std::string & nombre,int valor)` | Weist einen ganzzahligen Parameter der Zustandsmaschine zu. |
| `void setParamFloat(const std::string & nombre,float valor)` | Weist einen Gleitkommaparameter der Zustandsmaschine zu. |
| `void dispararTrigger(const std::string & nombre)` | Löst einen Trigger des Zustandsautomaten aus. |
| `std::string nombreEstadoActual() const` | Gibt den Namen des aktuellen Zustands der Zustandsmaschine zurück. |
| `const std::vector<glm::mat4> & matricesHuesos() const` | Gibt die finalen Skinning-Matrizen des Frames für den Kameradurchlauf zurück, wobei ausgeblendete Knochen auf Skalierung null zusammengefallen sind. |
| `const std::vector<glm::mat4> & matricesHuesosSombras() const` | Gibt die Skinning-Matrizen für den Schattendurchlauf zurück: die vollständigen (ohne ausgeblendete Knochen), sofern `ocultarHuesosEnSombras` nicht aktiv ist oder sie nicht existieren. |
| `bool tienePoseValida() const` | Gibt `true` zurück, wenn bereits ausgewertete Knochenmatrizen vorhanden sind. |
| `bool obtenerMatrizHueso(const std::string & nombreHueso,glm::mat4 & outMatrizModelo) const` | Schreibt in `outMatrizModelo` die globale Transformation (Modellraum, ohne Offset-Matrix) des angegebenen Knochens aus der letzten Auswertung. Gibt `false` zurück, wenn der Name leer ist, nicht existiert oder noch keine Pose vorliegt. |
| `void marcarDibujado() const` | Markiert, dass das animierte Mesh in diesem Frame gezeichnet wurde, damit die nächste Aktualisierung es als sichtbar betrachtet. |
| `void evaluar(const DatosEsqueleto & esqueleto,float deltaTime)` | Treibt den Zustandsautomaten und die Clip-Zeit voran (mit Schleife oder Clip-Ende), wertet die Pose mit `EvaluadorEsqueleto` aus, wobei bei einem Übergang mit dem vorherigen Clip überblendet wird, und erzeugt die vollständigen Matrizen sowie die Kameramatrizen, bei denen die ausgeblendeten Knochen und ihre Nachkommen in ihrem Pivot zusammengefallen sind. Behält zwischen Aufrufen keine aus dem Skelett abgeleiteten Daten. |
| `void evaluar(const std::shared_ptr<const DatosEsqueleto> & esqueleto,float deltaTime)` | Wie die Variante mit Referenz, behält aber zwischen Aufrufen die aus dem Skelett abgeleiteten Daten (Kanal jedes Knotens je Clip, Schlüsselreihenfolge, Wurzelknoten, Clipindex, Knochenkarte und Maske verborgener Knochen), solange dasselbe Objekt ausgewertet wird, das währenddessen nicht verändert werden darf. Mit einem anderen Skelett oder wenn das vorherige zerstört wurde, berechnet sie sie neu; mit einem Nullzeiger tut sie nichts. |
| `void onLoaded(GameObject & owner) override` | Lädt beim Laden der Szene den Zustandsgraphen neu, sofern ein Pfad konfiguriert ist. |
| `void onUpdate(GameObject & owner,float deltaTime) override` | Holt das Mesh des `Model` des Besitzers und fordert, wenn es Skinning hat, bei `RitmoFueraDeCamara` die auszuwertende Zeit an, abhängig davon, ob es gezeichnet wurde, und von der Qualitätskonfiguration; gegebenenfalls wird `evaluar` aufgerufen. Übergibt ihr das gemeinsam genutzte Skelett des Meshes, sodass die abgeleiteten Daten zwischen Frames erhalten bleiben. |
| `void serializeComponent(std::ostream * file) override` | Schreibt binär die Marke der Komponente, Geschwindigkeit, Überblenddauer, Schleife, Wiedergabe, aktiven Clip, relativen Pfad des Graphen, die Optionen für Root Motion und Schatten sowie die Liste der ausgeblendeten Knochen. |
| `void deserializeComponent(std::istream * file) override` | Liest die Daten der Komponente, wenn eine ihrer Formatmarkierungen (`V1`, `V2` oder `V3`) erkannt wird; andernfalls wird der Stream zurückgespult und die Standardwerte bleiben erhalten. Begrenzt zu lange Zeichenketten, indem sie übersprungen werden, und setzt am Ende die Zeit zurück. |
| `int resolverIndiceClip(const DatosEsqueleto & esqueleto,const std::string & nombre) const` | Gibt den Index des Clips mit diesem Namen im Skelett zurück, 0, wenn der Name leer ist oder nicht gefunden wird, und -1, wenn das Skelett keine Clips hat. |
| `void aplicarEstadoActual(float blendOverride=-1.0f)` | Wendet den aktuellen Zustand der Maschine an: weist seine Geschwindigkeit zu und spielt seinen Clip mit seiner Schleife ab, wobei `blendOverride` als Mischdauer verwendet wird, wenn es nicht negativ ist, andernfalls die des Zustands. |
| `int indiceClipCacheado(const DatosEsqueleto & esqueleto,const std::string & nombre,IndiceClipCacheado & cache) const` | Gibt den Index des Clips mit diesem Namen aus `cache` zurück, wenn dort derselbe Name gespeichert ist; andernfalls löst sie ihn mit `resolverIndiceClip` auf und speichert ihn. |
| `void evaluarEsqueleto(const DatosEsqueleto & esqueleto,float deltaTime,bool conservar)` | Treibt die Zustandsmaschine und die Clipzeit voran, wertet die Pose aus und wendet die Maske verborgener Knochen an. Mit `conservar` verwendet und ergänzt sie die abgeleiteten Daten des behaltenen Skeletts; ohne berechnet sie sie bei jedem Aufruf. |
| `void calcularMascaraOcultos(const DatosEsqueleto & esqueleto)` | Markiert in der Maske verborgener Knoten die Knoten, deren Name in der Liste verborgener Knochen steht, und deren Nachkommen. |
| `void olvidarEsqueleto()` | Verwirft das behaltene Skelett und seine abgeleiteten Daten: Cache des Auswerters, Clipindizes, Knochenkarte und Maske. |

#### `struct AnimadorEsqueletico::IndiceClipCacheado`

Für einen Namen auf dem behaltenen Skelett aufgelöster Clipindex, mit dem Namen und ob er gültig ist.

### [`Objetos/Componentes/Efectos/AnimadorEsqueletico.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Efectos/AnimadorEsqueletico.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `std::string recortarEspacios(const std::string & s)` | Gibt eine Kopie der Zeichenkette ohne führenden und abschließenden Leerraum zurück. |

### [`Objetos/Componentes/Efectos/AnimadorTransform.h`](../../FunshiEngineGL/src/Objetos/Componentes/Efectos/AnimadorTransform.h)

#### `class AnimadorTransform`

Komponente, die einen `ClipAnimacion` (`.anim.json`) abspielt, indem sie in jedem Spielframe Position, Rotation und Skalierung auf dem `Transform` des Objekts interpoliert, mit Geschwindigkeit, Schleife und einer optionalen Zustandsmaschine (`.animgraph.json`). Der geladene Clip und die Zeit werden nicht serialisiert; der Clip wird beim Laden der Szene erneut gelesen.

| Funktion | Beschreibung |
|---|---|
| `AnimadorTransform()` | Standardkonstruktor: Geschwindigkeit 1, Schleife aktiv, abspielend und ohne Clip oder Graphen. |
| `const std::string & rutaClip() const` | Gibt den Pfad des JSON-Clips zurück. |
| `void setRutaClip(const std::string & ruta)` | Weist den Pfad des Clips zu, setzt die Zeit zurück und lädt den Clip erneut von der Festplatte; schlägt dies fehl, steht der Grund in `errorClip`. |
| `void setClipEnMemoria(std::shared_ptr<const ClipAnimacion> clip)` | Verwendet den gegebenen Clip, ohne die Festplatte zu lesen, setzt die Zeit zurück, löscht den Fehler und übernimmt die Schleife des Clips. |
| `const std::shared_ptr<const ClipAnimacion> & clip() const` | Gibt den geladenen Clip zurück oder einen Nullzeiger, wenn keiner vorhanden ist. |
| `const std::string & errorClip() const` | Gibt den Grund des letzten Fehlschlags beim Laden des Clips zurück oder eine leere Zeichenkette. |
| `float velocidad() const` | Gibt den Multiplikator der Wiedergabegeschwindigkeit zurück. |
| `void setVelocidad(float velocidad)` | Weist die Wiedergabegeschwindigkeit zu, begrenzt auf [0, 100]; ignoriert nicht endliche Werte. |
| `bool bucle() const` | Gibt `true` zurück, wenn der Clip in einer Schleife wiederholt wird. |
| `void setBucle(bool bucle)` | Aktiviert oder deaktiviert die Schleifenwiederholung. |
| `bool reproduciendo() const` | Gibt `true` zurück, wenn der Animator die Zeit fortschreitet. |
| `void setReproduciendo(bool reproduciendo)` | Startet oder stoppt das Fortschreiten der Zeit. |
| `float tiempoActual() const` | Gibt die Wiedergabezeit in Sekunden zurück. |
| `void setTiempoActual(float tiempo)` | Weist die Wiedergabezeit zu, begrenzt auf 0 bis zur Dauer des Clips; nicht endliche oder negative Werte werden als 0 behandelt. |
| `float duracion() const` | Gibt die Dauer des Clips in Sekunden zurück oder 0, wenn kein Clip vorhanden ist. |
| `void reiniciar()` | Setzt die Zeit auf 0 und löscht die Markierung für einen beendeten Clip. |
| `const std::string & rutaGrafoEstado() const` | Gibt den Pfad des Zustandsgraphen zurück, leer, wenn keiner verwendet wird. |
| `void setRutaGrafoEstado(const std::string & ruta)` | Weist den Pfad des Zustandsgraphen zu und lädt ihn erneut von der Festplatte. |
| `void setGrafoEnMemoria(std::shared_ptr<const GrafoAnimacion> grafo)` | Verwendet den gegebenen Graphen, ohne die Festplatte zu lesen: Setzt die Zustandsmaschine mit ihm zurück und wendet seinen Anfangszustand an. |
| `const std::shared_ptr<const GrafoAnimacion> & grafo() const` | Gibt den geladenen Zustandsgraphen zurück oder einen Nullzeiger, wenn keiner vorhanden ist. |
| `const std::string & errorGrafo() const` | Gibt den Grund des letzten Fehlschlags beim Laden des Graphen zurück oder eine leere Zeichenkette. |
| `void recargarGrafoEstado()` | Verwirft den aktuellen Graphen und lädt ihn, sofern ein Pfad vorhanden ist, aus dem in einen absoluten Pfad umgewandelten JSON; bei Erfolg wird die Zustandsmaschine zurückgesetzt und der Anfangszustand angewendet, bei einem Fehler wird der Grund gespeichert und die Zustandsmaschine bleibt ohne Graph. |
| `MaquinaEstadosAnimacion & maquinaEstados()` | Gibt eine veränderbare Referenz auf die Animationszustandsmaschine zurück. |
| `const MaquinaEstadosAnimacion & maquinaEstados() const` | Gibt eine konstante Referenz auf die Animationszustandsmaschine zurück. |
| `void setParamBool(const std::string & nombre,bool valor)` | Weist einen booleschen Parameter der Zustandsmaschine zu. |
| `void setParamInt(const std::string & nombre,int valor)` | Weist einen ganzzahligen Parameter der Zustandsmaschine zu. |
| `void setParamFloat(const std::string & nombre,float valor)` | Weist einen Gleitkommaparameter der Zustandsmaschine zu. |
| `void dispararTrigger(const std::string & nombre)` | Löst einen Trigger des Zustandsautomaten aus. |
| `std::string nombreEstadoActual() const` | Gibt den Namen des aktuellen Zustands der Zustandsmaschine zurück. |
| `void aplicarPoseActual(GameObject & owner) const` | Wertet den Clip zur aktuellen Zeit aus und wendet auf den `Transform` des Objekts die von der Pose definierte Position, Rotation und Skalierung an, ohne die Zeit voranzuschreiten; haben sich Position oder Rotation geändert, synchronisiert sie den `RigidBody` mit der Physik. |
| `void onUpdate(GameObject & owner,float deltaTime) override` | Wertet die Übergänge der Zustandsmaschine aus, rückt die Zeit gemäß der Geschwindigkeit vor (in einer Schleife oder bis zum Ende, wobei der Clip als beendet markiert wird) und wendet die Pose auf den `Transform` an. |
| `void serializeComponent(std::ostream * file) override` | Schreibt binär die Marke der Komponente, die Geschwindigkeit, die Schleife, die Wiedergabe und die relativen Pfade des Clips und des Graphen. |
| `void deserializeComponent(std::istream * file) override` | Liest Geschwindigkeit, Schleife, Wiedergabe, Clip-Pfad und, mit der Markierung `V2`, den Graphpfad; wird die Markierung nicht erkannt, wird der Stream zurückgespult und die Standardwerte bleiben erhalten. Setzt die Zeit zurück, ohne den Clip zu laden. |
| `void onLoaded(GameObject & owner) override` | Lädt beim Laden der Szene den Zustandsgraphen neu, sofern ein Pfad vorhanden ist; andernfalls wird der Clip neu geladen. |
| `void recargarClip()` | Verwirft den Clip und lädt ihn, sofern ein Pfad vorhanden ist, aus dem in einen absoluten Pfad umgewandelten JSON; bei einem Fehlschlag wird der Grund in `errorClip` gespeichert. |
| `void aplicarEstadoActual()` | Wendet den aktuellen Zustand der Maschine an: übernimmt seine Geschwindigkeit und Schleife, setzt Zeit und Wiedergabe zurück und lädt, falls der Zustand einen anderen Clip angibt oder noch kein Clip geladen ist, diesen. |

### [`Objetos/Componentes/Efectos/AnimadorTransform.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Efectos/AnimadorTransform.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `void escribirPath(std::ostream * file,const std::string & path)` | Schreibt die Länge der Zeichenkette als `uint32`, gefolgt von ihren Bytes. |
| `void leerPath(std::istream * file,std::string & path)` | Liest eine Zeichenkette mit `uint32`-Längenpräfix; überschreitet sie 4096 Bytes, wird sie übersprungen und `path` bleibt leer. |

### [`Objetos/Componentes/Efectos/EfectoPantalla.h`](../../FunshiEngineGL/src/Objetos/Componentes/Efectos/EfectoPantalla.h)

#### `class EfectoPantalla`

Post-Processing-Komponente mit einem shader des Projekts, fest an eine Kamera gebunden oder auf eine Zone (Box oder Kugel) der Welt begrenzt. Ihre Daten sind ein `funshi::escena::EfectoPantalla`, serialisiert von der Szenenbibliothek, und sie speichert zur Spielzeit das Mischgewicht und die sichtbare Zeit.

| Funktion | Beschreibung |
|---|---|
| `const funshi::escena::EfectoPantalla & datos() const` | Gibt eine konstante Referenz auf die Effektdaten zurück. |
| `funshi::escena::EfectoPantalla & datos()` | Gibt eine veränderbare Referenz auf die Effektdaten zurück. |
| `void fijarDatos(const funshi::escena::EfectoPantalla & datos)` | Ersetzt die Effektdaten. |
| `void serializeComponent(std::ostream * file) override` | Schreibt eine Kopie der Daten mit relativen Pfaden im Format von `funshi::escena` und `AdaptadorFlujo`. |
| `void deserializeComponent(std::istream * file) override` | Liest die Daten mit `AdaptadorFlujo`, macht ihre Pfade absolut und setzt das Gewicht und die sichtbare Zeit zurück; ist der Block unlesbar, wird dies über `std::cerr` gemeldet und es werden Standardwerte verwendet. |

### [`Objetos/Componentes/Efectos/EfectoPantalla.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Efectos/EfectoPantalla.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `void rutasParaGuardar(Datos & d)` | Wandelt den Pfad des Shaders und die Pfade der Parameter vom Typ Textur in Pfade relativ zur Asset-Wurzel um. |
| `void rutasAlCargar(Datos & d)` | Wandelt den Pfad des Shaders und die nicht leeren Pfade der Parameter vom Typ Textur in absolute Pfade um. |

### [`Objetos/Componentes/Efectos/EmisorParticulas.h`](../../FunshiEngineGL/src/Objetos/Componentes/Efectos/EmisorParticulas.h)

#### `class EmisorParticulas`

Komponente, die Partikel in einem `SistemaParticulas` mit den im Inspektor bearbeiteten `ParametrosEmisor` emittiert; ein optionales Effektprofil (JSON) ersetzt Lebensdauer, Geschwindigkeit, Schwerkraft und Reibung. Kann der Rotation des Objekts folgen und eine eigene Textur verwenden; der Emissionsakkumulator wird nicht serialisiert.

| Funktion | Beschreibung |
|---|---|
| `EmisorParticulas()` | Standardkonstruktor: aktiver Emitter, ohne Rotationsfolge, ohne Profil und ohne eigene Textur. |
| `ParametrosEmisor & parametros()` | Gibt eine veränderbare Referenz auf die Parameter des Emitters zurück. |
| `const ParametrosEmisor & parametros() const` | Gibt eine konstante Referenz auf die Parameter des Emitters zurück. |
| `bool activa() const` | Gibt `true` zurück, wenn die kontinuierliche Emission aktiv ist. |
| `void setActiva(bool activa)` | Aktiviert oder deaktiviert die kontinuierliche Emission. |
| `bool seguirRotacion() const` | Gibt `true` zurück, wenn sich die Emissionsrichtung mit dem Objekt dreht. |
| `void setSeguirRotacion(bool seguir)` | Gibt an, ob sich die Emissionsrichtung mit dem Objekt dreht. |
| `void setDireccion(float x,float y,float z)` | Weist die normalisierte Emissionsrichtung zu; ist der Vektor nahezu null, wird (0, 1, 0) verwendet, und nicht endliche Komponenten werden ignoriert. |
| `const std::string & rutaPerfil() const` | Gibt den Pfad des Effektprofils zurück, leer, wenn keines vorhanden ist. |
| `void setRutaPerfil(const std::string & ruta)` | Weist den Pfad des Profils zu und liest es erneut; schlägt dies fehl, bleibt es ohne Profil, und der Grund steht in `errorPerfil`. |
| `const std::string & texturaParticula() const` | Gibt den Pfad der eigenen Partikeltextur zurück, leer, wenn die des Profils verwendet wird. |
| `void setTexturaParticula(const std::string & ruta)` | Weist den Pfad der Textur zu, die beim Rendern die des Profils ersetzt. |
| `const std::shared_ptr<const PerfilParticula> & perfil() const` | Gibt das geladene Profil zurück oder einen Nullzeiger, wenn keines vorhanden ist oder es nicht gelesen werden konnte. |
| `const std::string & errorPerfil() const` | Gibt den Grund des letzten Fehlschlags beim Lesen des Profils zurück oder eine leere Zeichenkette. |
| `std::size_t emitir(SistemaParticulas & sistema,const float origen[3],float deltaTime,float fraccionTasa=1.0f,const float * rotacionGlobalAxisAngle=nullptr)` | Akkumuliert `deltaTime` mal die mit `fraccionTasa` skalierte Rate pro Sekunde (wobei das Akkumulierte auf 10 begrenzt wird) und emittiert ein Partikel für jede volle Einheit mit den effektiven Parametern und der optionalen Rotation. Gibt die emittierte Anzahl zurück oder 0, wenn der Emitter inaktiv oder die Rate null ist. |
| `std::size_t emitirRafaga(SistemaParticulas & sistema,const float origen[3],int cantidad,const float * rotacionGlobalAxisAngle=nullptr)` | Emittiert sofort bis zu 1000 Partikel in `origen`, auch wenn die kontinuierliche Emission ausgeschaltet ist, wobei das Profil und die optionale Rotation angewendet werden. Gibt die emittierte Anzahl zurück oder 0, wenn `origen` null oder `cantidad` nicht positiv ist. |
| `void serializeComponent(std::ostream * file) override` | Schreibt binär die Marke der Komponente, alle Parameter des Emitters, den Aktivzustand, die relativen Pfade des Profils und der Textur sowie, falls er der Rotation folgt, diese Option. |
| `void deserializeComponent(std::istream * file) override` | Liest Parameter, Aktivzustand sowie Profil- und Texturpfade und mit der Markierung `V2` die Option zum Folgen der Rotation; wird die Markierung nicht erkannt, wird der Stream zurückgespult und die Standardwerte bleiben erhalten. Lädt das Profil nicht. |
| `void onLoaded(GameObject & owner) override` | Liest beim Laden der Szene das Effektprofil erneut aus seinem Pfad. |
| `void recargarPerfil()` | Verwirft das Profil und lädt es, sofern ein Pfad vorhanden ist, aus dem in einen absoluten Pfad umgewandelten JSON; bei einem Fehlschlag wird der Grund in `errorPerfil` gespeichert. |

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `float fraccionEmisionPorDistancia(float distancia,float sesgo)` | Gibt den Anteil der Emissionsrate für einen Emitter im Abstand `distancia` zur Kamera zurück: 1 bis 15 / `sesgo` Einheiten und danach umgekehrt proportional zum Abstand, mit einem Minimum von 0.1. Ein nicht positiver `sesgo` wird als 1 übernommen. |

### [`Objetos/Componentes/Efectos/EmisorParticulas.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Efectos/EmisorParticulas.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `void rotarVectorPorAxisAngle(float v[3],const float rot[4])` | Dreht den Vektor `v` gemäß der Rodrigues-Formel mit der Achsen-Winkel-Rotation `rot` (Winkel in Grad, gefolgt von der Achse); tut nichts, wenn `rot` null ist, der Winkel nahezu null oder nicht endlich ist oder die Achse null ist. |
| `void escribirPath(std::ostream * file,const std::string & path)` | Schreibt `path` als `uint32_t`-Länge, gefolgt von seinen Bytes, in den Binärstream. |
| `void leerPath(std::istream * file,std::string & path)` | Liest aus dem Binärstream einen als `uint32_t`-Länge plus Bytes geschriebenen Pfad. Übersteigt die Länge `kMaxRutaPerfil`, wird der Block übersprungen und `path` leer gelassen, damit das Lesen nicht aus der Ausrichtung gerät. |

### [`Objetos/Componentes/Efectos/SocketHueso.h`](../../FunshiEngineGL/src/Objetos/Componentes/Efectos/SocketHueso.h)

#### `class SocketHueso`

Komponente, die die globale Transformation des Objekts an einen Knochen des `AnimadorEsqueletico` seines Elternknotens verankert; der lokale `Transform` wirkt als Versatz relativ zum Knochen.

| Funktion | Beschreibung |
|---|---|
| `SocketHueso() = default` | Standardkonstruktor: aktiv und ohne Knochennamen. |
| `const std::string & nombreHueso() const` | Gibt den Namen des Knochens zurück, an dem das Objekt verankert ist. |
| `void setNombreHueso(const std::string & nombre)` | Weist den Namen des Knochens zu, an dem das Objekt verankert ist. |
| `bool activo() const` | Gibt `true` zurück, wenn die Verankerung aktiv ist. |
| `void setActivo(bool activo)` | Aktiviert oder deaktiviert die Verankerung. |
| `void serializeComponent(std::ostream * file) override` | Schreibt binär die Marke der Komponente, den Aktivzustand und den Namen des Knochens mit Längenpräfix. |
| `void deserializeComponent(std::istream * file) override` | Liest den Aktivzustand und den Knochennamen; stimmt die Markierung nicht überein, wird das Gelesene zurückgespult, und überschreitet der Name 512 Byte, wird er übersprungen und leer gelassen. |

## Objetos/Componentes/Escena

Szenenkomponenten, die an `GameObject` angehängt werden: `Transform` (Position, Achsen-Winkel-Rotation und Skalierung), `CameraComponent`, `Light`, `Grid` und `PropiedadesEscena` (Umgebungslicht, Nebel, Schwerkraft und 2D-Hintergrund der Wurzel). Jede definiert ihre binäre Serialisierung und stellt die Daten bereit, die Rendering, Physik und Editor lesen.

### [`Objetos/Componentes/Escena/CameraComponent.h`](../../FunshiEngineGL/src/Objetos/Componentes/Escena/CameraComponent.h)

#### `class CameraComponent`

An ein `GameObject` angehängte Kamerakomponente. Leitet Position und Ausrichtung der Ansicht aus dem globalen `Transform` des Besitzers ab, implementiert die FPS-Navigation, die Verschiebung in der Ansichtsebene und den Orbit, indem sie das Ergebnis zurück in den `Transform` schreibt, und erzeugt die Ansichtsmatrix sowie die perspektivische, orthografische und Vordergrund-Projektionsmatrix.

| Funktion | Beschreibung |
|---|---|
| `Transform * getLocalTransform() const` | Gibt das lokale `Transform` des Besitzers zurück oder `nullptr`, wenn kein Besitzer vorhanden ist. |
| `void leerDesdeTransform()` | Liest die Position des globalen `Transform` des Besitzers, dreht die Vorwärts- und Aufwärtsvektoren mit seiner Rotation, rekonstruiert Yaw und Pitch in Grad (Pitch begrenzt auf ±89°) und berechnet den Linksvektor neu; ohne `Transform` wird die Standardausrichtung im Ursprung wiederhergestellt. |
| `void calculardireccion()` | Berechnet den normalisierten Richtungsvektor aus Yaw und Pitch und den linken Vektor als Kreuzprodukt mit dem Aufwärtsvektor neu. |
| `void escribirATransform()` | Erstellt die Weltmatrix Translation mal Yaw mal Pitch mal lokale Skalierung, wandelt sie mit der Inversen des globalen `Transform` des Elternobjekts (sofern endlich und keine Einheitsmatrix) in den lokalen Raum um und zerlegt sie in das lokale `Transform` des Besitzers. |
| `void sincronizarConTransform()` | Aktualisiert den internen Zustand der Ansicht anhand des globalen `Transform` des Besitzers. |
| `void serializeComponent(std::ostream * file) override` | Schreibt die Marke `CAM2`, die Version und die Felder FOV, Near- und Far-Ebene, Geschwindigkeit, Vorschau, Projektion und orthografische Größe; fügt die Near-Ebene und das FOV für den Vordergrund (Version 3) nur hinzu, wenn sie von den Standardwerten abweichen. |
| `void deserializeComponent(std::istream * file) override` | Liest den Kamerablock: mit der Markierung `CAM2` werden die Projektionsfelder und ab Version 3 die Vordergrundfelder gelesen; ohne Markierung wird zurückgegangen und FOV, Ebenen, Geschwindigkeit und Vorschau gelesen, wobei Perspektive und orthografische Größe 5 bleiben. |
| `CameraComponent()` | Konstruiert die Kamera mit Blick nach -Z und +Y als Oben, perspektivisch mit einem FOV von 45°, Ebenen 0.1 und 1000 und Geschwindigkeit 5. |
| `void setUp(GameObject * objeto)` | Setzt das `GameObject`, dem die Kamera gehört. |
| `void onLoaded(GameObject & owner) override` | Verknüpft nach Abschluss des Ladens den Besitzer und leitet den Zustand der Ansicht aus dessen globalem `Transform` ab. |
| `void refreshFromTransform()` | Erzwingt das Lesen von Position und Richtung aus dem globalen `Transform` des Besitzers. |
| `void getViewMatrix(float * outMatrix) const` | Liest den `Transform` des Besitzers erneut und schreibt die `lookAt`-View-Matrix aus 16 floats in `outMatrix`. |
| `void getProjectionMatrix(float * outMatrix,float aspect) const` | Schreibt in `outMatrix` die Projektionsmatrix für das angegebene `aspect` unter Verwendung der Fernebene der Kamera. |
| `void getProjectionMatrix(float * outMatrix,float aspect,float limiteFarPlane) const` | Schreibt in `outMatrix` die Projektion: orthografisch mit halber Höhe `orthoSize` und halber Breite `orthoSize * aspect` oder perspektivisch mit dem FOV und der durch `limiteFarPlane` begrenzten Fernebene (nicht unter der Nahebene plus 0.01). |
| `void getViewmodelProjectionMatrix(float * outMatrix,float aspect) const` | Schreibt die Projektion der Vordergrundebene in `outMatrix`: Perspektive mit dem Vordergrund-FOV (oder dem der Kamera, wenn es kleiner oder gleich 1 ist), nahe Vordergrund-Clippingebene begrenzt auf [0.0005, 0.5] und ferne Ebene von mindestens 30; im orthografischen Modus wird die normale Projektion verwendet. |
| `void moverDireccion(const float direccion[3],float dt)` | Bewegt die Kamera gemäß dem Vektor [rechts, oben, vorwärts] auf ihren lokalen Achsen, skaliert mit `speed * dt`, und schreibt das Ergebnis in den `Transform`. |
| `void desplazarPlanoVista(float deltaDerecha,float deltaArriba)` | Verschiebt die Kamera in Welteinheiten entlang ihrer Rechts- und Aufwärtsachse, ohne Geschwindigkeit oder Zeit anzuwenden, und schreibt das Ergebnis in das `Transform`. |
| `void updateYaw(float dYawX,float dYawY)` | Addiert die Yaw- und Pitch-Deltas in Grad (Pitch auf ±89° begrenzt), berechnet die Richtung neu und schreibt die Ausrichtung in den `Transform`. |
| `float orbitAround(const float * origen,float radio,float dYawX,float dYawY)` | Dreht die Kamera horizontal um `origen`, indem `dYawX` addiert wird, und platziert sie auf dem XZ-Kreis mit dem angegebenen Radius, wobei ihre Höhe beibehalten wird und sie auf den Ursprung blickt; `dYawY` wird nicht angewendet. Gibt den verwendeten, auf [`radioMin`, `radioMax`] begrenzten Radius zurück. |
| `const float * getPosition() const` | Gibt einen Zeiger auf die interne Position der Kamera (3 Floats) zurück. |
| `void setPosition(const float pos[3])` | Kopiert die interne Position der Kamera, ohne sie in den `Transform` zu schreiben. |
| `const float * getDirection() const` | Gibt einen Zeiger auf den internen Richtungsvektor (3 Floats) zurück. |
| `float getYawX() const` | Gibt den horizontalen Yaw in Grad zurück. |
| `float getFov() const` | Gibt das vertikale Sichtfeld in Grad zurück. |
| `void setFov(float v)` | Setzt das vertikale Sichtfeld in Grad. |
| `Projection getProjection() const` | Gibt den Projektionstyp zurück. |
| `void setProjection(Projection v)` | Setzt den Projektionstyp. |
| `float getOrthoSize() const` | Gibt die halbe Höhe des orthografischen Volumens in Welteinheiten zurück. |
| `void setOrthoSize(float v)` | Setzt die halbe Höhe des orthografischen Volumens in Welteinheiten. |
| `float getNearPlane() const` | Gibt den Abstand der Nahebene zurück. |
| `void setNearPlane(float v)` | Setzt die Distanz der Near-Ebene. |
| `float getFarPlane() const` | Gibt den Abstand der Fernebene zurück. |
| `void setFarPlane(float v)` | Setzt die Distanz der Far-Ebene. |
| `float getNearPrimerPlano() const` | Gibt die Nahebene der Vordergrundprojektion zurück. |
| `void setNearPrimerPlano(float v)` | Setzt die Near-Ebene für den Vordergrund mit einem Minimum von 0.0005. |
| `float getFovPrimerPlano() const` | Gibt das FOV der Vordergrundprojektion in Grad zurück (0 verwendet das FOV der Kamera). |
| `void setFovPrimerPlano(float v)` | Setzt das FOV für den Vordergrund: 0, wenn der Wert kleiner oder gleich null ist; andernfalls wird er auf [15, 120] Grad begrenzt. |
| `float getSpeed() const` | Gibt die Navigationsgeschwindigkeit in Einheiten pro Sekunde zurück. |
| `void setSpeed(float v)` | Setzt die Navigationsgeschwindigkeit in Einheiten pro Sekunde. |
| `bool getPintar() const` | Gibt an, ob die Szene aus dieser Kamera in eine Textur gerendert wird, um sie als Vorschau anzuzeigen. |
| `void setPintar(bool v)` | Aktiviert oder deaktiviert die Vorschau dieser Kamera. |

#### `enum CameraComponent::Projection`

Projektionstyp der Kamera: `Perspective` (0) oder `Orthographic` (1); der Ganzzahlwert ist derjenige, der serialisiert wird.

### [`Objetos/Componentes/Escena/CameraComponent.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Escena/CameraComponent.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `void rotarVector(const float * vec,float anguloGrados,const float * eje,float out[3])` | Dreht `vec` um den Winkel in Grad um `eje` mit der Rodrigues-Formel und schreibt das Ergebnis in `out`; ist der Winkel null oder die Achse nahezu null, wird der Vektor ungedreht kopiert. |

### [`Objetos/Componentes/Escena/Grid.h`](../../FunshiEngineGL/src/Objetos/Componentes/Escena/Grid.h)

#### `class Grid`

Komponente für das Bodengitter der Szene: speichert Sichtbarkeit und RGB-Farbe, die der Gitter-Renderer liest; wird über den `Transform` ihres Objekts positioniert. Die Felder `tam` und `separacion` werden serialisiert, wirken aber nicht am Zeichnen mit, das ein unendliches Gitter fester Dichte verwendet.

| Funktion | Beschreibung |
|---|---|
| `void serializeComponent(std::ostream * file) override` | Schreibt die Marke `GRD1`, die Version, die Nutzlastgröße und die Felder Sichtbarkeit, Farbe, Größe und Abstand. |
| `void deserializeComponent(std::istream * file) override` | Liest den Rasterblock: mit der Markierung `GRD1` werden Version und Größe geprüft (setzt einen Fehler im Stream, wenn sie nicht ausreichen), die Felder gelesen und zusätzliche Daten übersprungen; ohne Markierung wird an den Anfang zurückgegangen und die Felder werden ohne Header gelesen. |
| `Grid() = default` | Standardkonstruktor: sichtbares Gitter mit der Standardfarbe, Größe 70 und Abstand 1. |
| `bool getVisible() const` | Gibt an, ob das Raster sichtbar ist. |
| `void setVisible(bool value)` | Blendet das Raster ein oder aus. |
| `const float * getColor() const` | Gibt einen Zeiger auf die interne RGB-Farbe des Rasters zurück. |
| `void setColor(float r,float g,float b)` | Setzt die RGB-Farbe des Rasters. |
| `float getTam() const` | Gibt den serialisierten Wert `tam` zurück. |
| `void setTam(float value)` | Setzt den serialisierten Wert `tam`. |
| `float getSeparacion() const` | Gibt den serialisierten Wert `separacion` zurück. |
| `void setSeparacion(float value)` | Setzt den serialisierten Wert `separacion`. |

### [`Objetos/Componentes/Escena/Light.h`](../../FunshiEngineGL/src/Objetos/Componentes/Escena/Light.h)

#### `enum LightType`

Lichttyp: `DIRECTIONAL`, `POINT` oder `SPOT`.

#### `class Light`

An ein `GameObject` angehängte Lichtkomponente, deren Position und Richtung aus dem `Transform` des Besitzers abgeleitet werden. Speichert den Typ, die Umgebungs-, diffuse und spekulare Farbe, die konstanten, linearen und quadratischen Abschwächungskoeffizienten und den Cutoff-Winkel des Spots.

| Funktion | Beschreibung |
|---|---|
| `void serializeComponent(std::ostream * file) override` | Schreibt die Marke `LGT1`, die Version, die Nutzlastgröße, den Typ als 32-Bit-Ganzzahl, die drei Farben, die Abschwächung und den Cutoff-Winkel. |
| `void deserializeComponent(std::istream * file) override` | Liest den Lichtblock: mit der Markierung `LGT1` werden Version und Größe geprüft (setzt einen Fehler im Stream, wenn sie nicht ausreichen), die Felder gelesen und zusätzliche Daten übersprungen; ohne Markierung wird an den Anfang zurückgegangen und die Felder werden ohne Header gelesen. |
| `Light()` | Standardkonstruktor: weißes gerichtetes Licht mit Umgebung 0.1, Abschwächung (1, 0.09, 0.032) und Cutoff von 45°. |
| `LightType getType() const` | Gibt den Lichttyp zurück. |
| `void setType(LightType value)` | Setzt den Lichttyp. |
| `const float * getAmbient() const` | Gibt einen Zeiger auf die RGB-Umgebungsfarbe zurück. |
| `const float * getDiffuse() const` | Gibt einen Zeiger auf die RGB-Diffusfarbe zurück. |
| `const float * getSpecular() const` | Gibt einen Zeiger auf die spiegelnde RGB-Farbe zurück. |
| `void setAmbient(float r,float g,float b)` | Setzt die RGB-Umgebungsfarbe. |
| `void setDiffuse(float r,float g,float b)` | Setzt die diffuse RGB-Farbe. |
| `void setSpecular(float r,float g,float b)` | Setzt die spekulare RGB-Farbe. |
| `float getConstant() const` | Gibt den konstanten Abschwächungskoeffizienten zurück. |
| `float getLinear() const` | Gibt den linearen Abschwächungskoeffizienten zurück. |
| `float getQuadratic() const` | Gibt den quadratischen Abschwächungskoeffizienten zurück. |
| `void setAttenuation(float c,float l,float q)` | Setzt die Koeffizienten der konstanten, linearen und quadratischen Abschwächung. |
| `float getSpotCutOff() const` | Gibt den Abschneidewinkel des Spotlights in Grad zurück. |
| `void setSpotCutOff(float angle)` | Setzt den Cutoff-Winkel des Spotlichts in Grad. |

### [`Objetos/Componentes/Escena/PropiedadesEscena.h`](../../FunshiEngineGL/src/Objetos/Componentes/Escena/PropiedadesEscena.h)

#### `class PropiedadesEscena`

Komponente der Szenenwurzel mit dem Umgebungslicht, dem Nebel (Aktivierung, Farbe und Entfernungen), der Schwerkraft und dem eigenen 2D-Hintergrund. Umschließt `funshi::escena::PropiedadesEscena`, validiert die Werte beim Setzen und wird im Format von `FunshiEngineSceneSerialization` serialisiert.

| Funktion | Beschreibung |
|---|---|
| `void serializeComponent(std::ostream * file) override` | Kodiert die Daten mit dem Writer von `funshi::escena` und schreibt sie in den Stream. |
| `void deserializeComponent(std::istream * file) override` | Liest die Daten mit dem Leser von `funshi::escena`; kann der Block nicht gelesen werden, wird dies über `stderr` gemeldet und die Standardwerte werden wiederhergestellt. |
| `PropiedadesEscena() = default` | Standardkonstruktor: Standardwerte von `funshi::escena::PropiedadesEscena`. |
| `const funshi::escena::PropiedadesEscena & datos() const` | Gibt die vollständigen Daten der Szeneneigenschaften zurück. |
| `void fijarDatos(const funshi::escena::PropiedadesEscena & datos)` | Ersetzt alle Daten, ohne sie zu prüfen. |
| `const float * luzAmbiente() const` | Gibt einen Zeiger auf die RGB-Farbe des Umgebungslichts zurück. |
| `void fijarLuzAmbiente(float r,float g,float b)` | Legt das Umgebungslicht fest, wobei jeder Kanal auf [0, 1] begrenzt wird. |
| `bool nieblaActiva() const` | Gibt an, ob der Nebel aktiv ist. |
| `void fijarNieblaActiva(bool activa)` | Aktiviert oder deaktiviert den Nebel. |
| `const float * nieblaColor() const` | Gibt einen Zeiger auf die RGB-Farbe des Nebels zurück. |
| `void fijarNieblaColor(float r,float g,float b)` | Legt die Nebelfarbe fest, wobei jeder Kanal auf [0, 1] begrenzt wird. |
| `float nieblaInicio() const` | Gibt die Entfernung zurück, ab der der Nebel beginnt. |
| `float nieblaFin() const` | Gibt die Entfernung zurück, ab der der Nebel vollständig ist. |
| `void fijarNieblaDistancias(float inicio,float fin)` | Legt die Nebelabstände fest: behält den vorherigen Wert bei, wenn einer nicht endlich ist, der Anfang fällt nicht unter 0 und das Ende liegt mindestens 0.01 hinter dem Anfang. |
| `const float * gravedad() const` | Gibt einen Zeiger auf den Schwerkraftvektor der Szene zurück. |
| `void fijarGravedad(float x,float y,float z)` | Legt den Schwerkraftvektor fest, wobei nicht endliche Komponenten durch 0 ersetzt werden. |
| `bool fondo2DPropio() const` | Gibt an, ob die 2D-Szene eine eigene Hintergrundfarbe verwendet. |
| `void fijarFondo2DPropio(bool propio)` | Aktiviert oder deaktiviert die eigene Hintergrundfarbe der 2D-Szene. |
| `const float * fondo2D() const` | Gibt einen Zeiger auf die RGB-Farbe des 2D-Hintergrunds zurück. |
| `void fijarFondo2D(float r,float g,float b)` | Legt die Farbe des 2D-Hintergrunds fest, wobei jeder Kanal auf [0, 1] begrenzt wird. |
| `void tomarNieblaDe(const Skybox & skybox)` | Kopiert Aktivierung, Farbe und Distanzen des Nebels aus einer `Skybox` und validiert sie wie die Setter; wird verwendet, wenn die Szene diese Komponente nicht enthält. |

### [`Objetos/Componentes/Escena/PropiedadesEscena.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Escena/PropiedadesEscena.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `float finito(float v,float porDefecto)` | Gibt `v` zurück, wenn es endlich ist, andernfalls `porDefecto`. |
| `float color01(float v)` | Gibt den auf [0, 1] begrenzten Wert zurück, wobei nicht endliche Werte als 0 behandelt werden. |

### [`Objetos/Componentes/Escena/Transform.h`](../../FunshiEngineGL/src/Objetos/Componentes/Escena/Transform.h)

#### `class Transform`

Komponente der lokalen Transformation eines Objekts: Translation, Rotation als Winkel in Grad plus Achse und Skalierung, das Flag `childsFreeze` (wird serialisiert) und `gizmoHabilitado` (nur Editor, wird nicht serialisiert). Die Werte werden nur über die Setter oder beim Lesen der Binärdatei geschrieben; die Getter geben schreibgeschützte Arrays zurück und jede Änderung nimmt eine neue Revision.

| Funktion | Beschreibung |
|---|---|
| `void serializeComponent(std::ostream * fileNamePathContentObject) override` | Wandelt den Transform in `funshi::escena::Transform` um und schreibt ihn mit dem Codec von `FunshiEngineSceneSerialization`. |
| `void deserializeComponent(std::istream * fileNamePathContentObject) override` | Liest ein `funshi::escena::Transform` mit dem Codec von `FunshiEngineSceneSerialization` (mit oder ohne Markierung `TRF2`) und wendet es an. |
| `funshi::escena::Transform aDatosEscena() const` | Gibt die Daten des Transforms als `funshi::escena::Transform` zurück: Position, Rotation, Skalierung und Einfrieren der Kinder. |
| `void desdeDatosEscena(const funshi::escena::Transform & datos)` | Kopiert Position, Rotation, Skalierung und das Einfrieren der Kinder aus einem `funshi::escena::Transform`, aktualisiert die Kopien, die die Getter zurückgeben, und nimmt eine neue Revision, wenn sich Position, Rotation oder Skalierung geändert haben. |
| `void marcarCambio()` | Nimmt eine neue Revision vom globalen (atomaren) Zähler. |
| `Transform()` | Konstruiert einen Identitäts-Transform: Translation 0, Skalierung 1 und Nullrotation. |
| `void setTranslatef(float x,float y,float z)` | Setzt die Translation und aktualisiert die Kopie, die `getTranslatef` zurückgibt; nimmt eine neue Revision, wenn sich ein Wert geändert hat (bitweise verglichen). |
| `void setRotatef(float angle,float x,float y,float z)` | Setzt die Rotation als Winkel in Grad und Achse (x, y, z) und aktualisiert die Kopie, die `getRotatef` zurückgibt; nimmt eine neue Revision, wenn sich ein Wert geändert hat (bitweise verglichen). |
| `void setScalef(float x,float y,float z)` | Setzt die Skalierung und aktualisiert die Kopie, die `getScalef` zurückgibt; nimmt eine neue Revision, wenn sich ein Wert geändert hat (bitweise verglichen). |
| `const float * getTranslatef() const` | Gibt die Translation (3 floats) schreibgeschützt zurück. |
| `const float * getScalef() const` | Gibt die Skalierung (3 floats) schreibgeschützt zurück. |
| `const float * getRotatef() const` | Gibt die Rotation (Winkel und Achse, 4 floats) schreibgeschützt zurück. |
| `std::uint64_t getRevision() const` | Gibt die Revision von Position, Rotation und Skalierung zurück: eine Nummer aus einem prozessweiten Zähler, die jedes Mal genommen wird, wenn ein Setter oder das Lesen der Binärdatei einen Wert ändert; zwei `Transform`s mit derselben Revision haben daher dieselben Werte (die Kopie eines `Transform` kopiert seine Revision). 0 ist ein `Transform` mit den Standardwerten, das sich nie geändert hat. |
| `static std::uint64_t revisionGlobal()` | Gibt die zuletzt vom globalen Zähler ausgegebene Revision zurück: Sie ändert sich jedes Mal, wenn sich irgendein `Transform` des Prozesses ändert. |

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `void buildMatrixFromTransform(const class Transform * t,float outMatrix[16])` | Schreibt in `outMatrix` die Matrix aus Translation mal Achse-Winkel-Rotation (sofern die Achse nicht nahezu null ist) mal Skalierung des `Transform` in Spaltenreihenfolge mit 16 floats. |
| `void decomposeMatrixToTransform(float inMatrix[16],class Transform * t)` | Zerlegt die Matrix in Translation, Achse-Winkel-Rotation und Skalierung und schreibt sie in das `Transform`. Ändert nichts, wenn die Matrix oder das Ergebnis nicht endliche Werte enthält; hat eine Spalte eine nahezu null betragende Skalierung, werden die Translation, eine Nullrotation und diese Skalierung auf 0 gesetzt. |

### [`Objetos/Componentes/Escena/Transform.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Escena/Transform.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `bool difieren(const float * a,const float * b,std::size_t n)` | Gibt `true` zurück, wenn sich die `n` Floats von `a` und `b` in irgendeinem Bit unterscheiden (Vergleich mit `memcmp`). |

## Objetos/Componentes/Interfaz

Benutzeroberflächenkomponenten des Spiels, die an Objekte der Szene angehängt werden. Enthält die Komponenten des nativen Canvas (Leinwand, Rechtecktransformationen, Bilder, Panels, Texte, Schaltflächen, Gruppen und Steuerelemente), die am Spielbereich verankerte HTML-Oberflächenkomponente und die vereinheitlichte Komponente `InterfazGrafica`, die native, Web- und Kotlin-Ebenen mit gemeinsamem Zustand kombiniert.

### [`Objetos/Componentes/Interfaz/CanvasUI.h`](../../FunshiEngineGL/src/Objetos/Componentes/Interfaz/CanvasUI.h)

#### `class ComponenteUI`

Basis-Template der Canvas-Komponenten, die eine Datenstruktur der Szenenserialisierungsbibliothek (`funshi::escena`) speichern. Serialisiert und deserialisiert diese Daten mit den Codecs der Bibliothek, passt die Dateipfade zwischen relativ und absolut an und bietet Lese- und Schreibzugriff auf die Daten.

| Funktion | Beschreibung |
|---|---|
| `void serializeComponent(std::ostream * file) override` | Kopiert die Daten, wandelt ihre Pfade in relative um und schreibt sie mit dem Codec der Szenenbibliothek mittels `AdaptadorFlujo` in den Stream. |
| `void deserializeComponent(std::istream * file) override` | Liest die Daten aus dem Stream mit dem Codec der Szenenbibliothek und wandelt ihre Pfade in absolute um. Ist der Block unlesbar, wird eine Warnung in `std::cerr` geschrieben und die Standardwerte bleiben erhalten. |
| `const Datos & datos() const` | Gibt eine konstante Referenz auf die Komponentendaten zurück. |
| `Datos & datos()` | Gibt eine veränderbare Referenz auf die Komponentendaten zurück. |
| `void fijarDatos(const Datos & datos)` | Ersetzt die Komponentendaten durch eine Kopie von `datos`. |

#### `class Canvas`

Wurzelkomponente eines Canvas: das Objekt, das sie besitzt, und seine Nachkommen mit `RectTransformUI` und einer visuellen Komponente bilden die Oberfläche, die in der Reihenfolge der Hierarchie gezeichnet wird. Neben ihren serialisierbaren Daten hält sie den nicht persistierten Spielzustand: die `LienzoUI` mit den im letzten Frame erzeugten Widgets und das `SistemaUI` mit der Mausinteraktion.

| Funktion | Beschreibung |
|---|---|
| `LienzoUI & lienzo()` | Gibt die Leinwand mit den aus den Elementen des Canvas erzeugten Widgets zurück. |
| `const LienzoUI & lienzo() const` | Gibt die Leinwand mit den erzeugten Widgets schreibgeschützt zurück. |
| `SistemaUI & sistema()` | Gibt das Interaktionssystem zurück, das registriert, welches Widget die Maus hat. |
| `const SistemaUI & sistema() const` | Gibt das Interaktionssystem des Canvas schreibgeschützt zurück. |

#### `class RectTransformUI`

Canvas-Elementkomponente mit der rechteckigen Transformation des Elements (Verankerung, Position und Größe), definiert durch `funshi::escena::RectTransformUI`.

#### `class ImagenUI`

Visuelle Canvas-Komponente, die ein Bild mit den Daten von `funshi::escena::ImagenUI` zeichnet, einschließlich eines Texturpfads, der relativ zu den Assets des Projekts gespeichert wird.

#### `class PanelUI`

Visuelle Canvas-Komponente, die ein rechteckiges Panel mit den Daten von `funshi::escena::PanelUI` zeichnet.

#### `class TextoUI`

Visuelle Canvas-Komponente, die einen Text mit den Daten von `funshi::escena::TextoUI` zeichnet.

#### `class BotonUI`

Visuelle Canvas-Komponente, die eine interaktive Schaltfläche mit den Daten von `funshi::escena::BotonUI` darstellt.

#### `struct DatosGrupoUI`

Daten von `GrupoUI`: Deckkraft `alfa` (standardmäßig 1), ob die Nachkommen interaktiv sind und ob die Gruppe die Maus blockiert.

#### `class GrupoUI`

Canvas-Komponente, die auf alle Nachkommen ihres Elements eine geerbte Deckkraft und Interaktivität anwendet, ohne deren eigene Farben zu ändern. Wird in einem Binärformat mit der Signatur `FUG1` serialisiert.

| Funktion | Beschreibung |
|---|---|
| `const DatosGrupoUI & datos() const` | Gibt eine konstante Referenz auf die Daten der Gruppe zurück. |
| `DatosGrupoUI & datos()` | Gibt eine veränderbare Referenz auf die Daten der Gruppe zurück. |
| `void fijarDatos(const DatosGrupoUI & d)` | Ersetzt die Daten der Gruppe. |
| `void serializeComponent(std::ostream * file) override` | Schreibt die Signatur `FUG1`, die Formatversion, das Alpha und die Indikatoren für Interaktivität und Maussperre als Bytes. |
| `void deserializeComponent(std::istream * file) override` | Stellt die Standardwerte wieder her und liest, wenn Signatur und Version gültig sind, den Alphawert (auf [0, 1] begrenzt) und die Flags für Interaktivität und Mausblockierung. |

#### `struct DatosDeslizadorUI`

Daten von `DeslizadorUI`: Minimal-, Maximal- und aktueller Wert, Rasterschritt (0 für stufenlos), ob er interaktiv ist, und die Farben für Hintergrund, Füllung und Knopf.

#### `class DeslizadorUI`

Natives Canvas-Steuerelement, das einen horizontalen Schieberegler darstellt. Wird in einem Binärformat mit der Signatur `FUD1` serialisiert.

| Funktion | Beschreibung |
|---|---|
| `const DatosDeslizadorUI & datos() const` | Gibt eine konstante Referenz auf die Daten des Schiebereglers zurück. |
| `DatosDeslizadorUI & datos()` | Gibt eine veränderbare Referenz auf die Daten des Schiebereglers zurück. |
| `void fijarDatos(const DatosDeslizadorUI & d)` | Ersetzt die Daten des Schiebereglers. |
| `void serializeComponent(std::ostream * file) override` | Schreibt die Signatur `FUD1`, die Version, den Bereich, den Wert, die Schrittweite, den Interaktivitätsindikator und die drei Farben des Schiebereglers. |
| `void deserializeComponent(std::istream * file) override` | Stellt die Standardwerte wieder her und liest, wenn Signatur und Version gültig sind, Bereich, Wert, Schrittweite, Interaktivität und Farben des Schiebereglers. |

#### `struct DatosCasillaUI`

Daten von `CasillaUI`: ob es aktiviert ist, ob es interaktiv ist, der Beschriftungstext, die Schriftgröße und die Farben für Hintergrund, Häkchen und Text.

#### `class CasillaUI`

Natives Canvas-Steuerelement, das ein Kontrollkästchen mit Beschriftung darstellt. Wird in einem Binärformat mit der Signatur `FUC1` serialisiert.

| Funktion | Beschreibung |
|---|---|
| `const DatosCasillaUI & datos() const` | Gibt eine konstante Referenz auf die Daten des Kontrollkästchens zurück. |
| `DatosCasillaUI & datos()` | Gibt eine veränderbare Referenz auf die Daten des Kontrollkästchens zurück. |
| `void fijarDatos(const DatosCasillaUI & d)` | Ersetzt die Daten des Kontrollkästchens. |
| `void serializeComponent(std::ostream * file) override` | Schreibt die Signatur `FUC1`, die Version, die Indikatoren für markiert und interaktiv, den Text, die Schriftgröße und die Farben des Kontrollkästchens. |
| `void deserializeComponent(std::istream * file) override` | Stellt die Standardwerte wieder her und liest, wenn Signatur und Version gültig sind, die Flags, den Text, die Schriftgröße und die Farben; bricht ab, wenn der Text nicht gelesen werden kann. |

#### `struct DatosDesplegableUI`

Daten von `DesplegableUI`: Liste der Optionen, ausgewählter Index, ob es interaktiv ist, Schriftgröße und Farben für Hintergrund, Liste, Hervorhebung und Text.

#### `class DesplegableUI`

Natives Canvas-Steuerelement, das eine Dropdown-Liste von Optionen darstellt. Wird in einem Binärformat mit der Signatur `FUL1` serialisiert.

| Funktion | Beschreibung |
|---|---|
| `const DatosDesplegableUI & datos() const` | Gibt eine konstante Referenz auf die Daten der Dropdown-Liste zurück. |
| `DatosDesplegableUI & datos()` | Gibt eine veränderbare Referenz auf die Daten der Dropdown-Liste zurück. |
| `void fijarDatos(const DatosDesplegableUI & d)` | Ersetzt die Daten der Dropdown-Liste. |
| `void serializeComponent(std::ostream * file) override` | Schreibt die Signatur `FUL1`, die Version, die Anzahl und den Text jeder Option, den ausgewählten Index, die Interaktivität, die Schriftgröße und die vier Farben. |
| `void deserializeComponent(std::istream * file) override` | Stellt die Standardwerte wieder her und liest, wenn Signatur und Version gültig sind, bis zu 1024 Optionen, den ausgewählten Index, die Interaktivität, die Schriftgröße und die Farben; bricht ab, wenn eine Option nicht gelesen werden kann. |

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `template<typename Datos> void rutasParaGuardar(Datos &)` | Generisches Template, das die Daten nicht ändert: Canvas-Datentypen ohne Dateipfade erfordern beim Speichern keine Umwandlung. |
| `template<typename Datos> void rutasAlCargar(Datos &)` | Generisches Template, das die Daten nicht ändert: Canvas-Datentypen ohne Dateipfade erfordern beim Laden keine Umwandlung. |
| `void rutasParaGuardar(funshi::escena::ImagenUI & datos)` | Wandelt den Texturpfad der Daten von `ImagenUI` in einen Pfad relativ zur Asset-Wurzel des Projekts um, um ihn in der Szene zu speichern. |
| `void rutasAlCargar(funshi::escena::ImagenUI & datos)` | Ist der Texturpfad der Daten von `ImagenUI` nicht leer, wird er nach dem Laden aus der Szene in einen absoluten Pfad umgewandelt. |
| `GameObject * canvasQueContiene(GameObject & objeto)` | Durchläuft `objeto` und seine Vorfahren und gibt den ersten mit einer Komponente `Canvas` zurück oder `nullptr`, wenn keiner sie hat. |

### [`Objetos/Componentes/Interfaz/CanvasUI.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Interfaz/CanvasUI.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `void escribirStr(std::ostream * f,const std::string & s)` | Schreibt in den Stream die Länge der Zeichenkette als vorzeichenlose 32-Bit-Ganzzahl, gefolgt von ihren Bytes. |
| `bool leerStr(std::istream * f,std::string & out,std::uint32_t limite=65536u)` | Liest aus dem Stream eine Zeichenkette, der ihre 32-Bit-Länge vorangestellt ist, und speichert sie in `out`. Gibt `false` zurück, wenn das Lesen fehlschlägt oder die Länge `limite` überschreitet (standardmäßig 65536). |

### [`Objetos/Componentes/Interfaz/InterfaceComponent.h`](../../FunshiEngineGL/src/Objetos/Componentes/Interfaz/InterfaceComponent.h)

#### `enum AnclaInterfaz`

Ankerposition einer Oberfläche relativ zum Spielbereich in einem Drei-mal-drei-Raster: `ArribaIzquierda`, `ArribaCentro`, `ArribaDerecha`, `MedioIzquierda`, `Centro`, `MedioDerecha`, `AbajoIzquierda`, `AbajoCentro` und `AbajoDerecha`. Ihr numerischer Wert wird serialisiert.

#### `class InterfaceComponent`

Komponente, die einem Objekt eine in einer `.html`-Datei des Projekts definierte Spieleroberfläche zuordnet, die im Spielmodus als HUD vor der Hauptkamera angezeigt wird. Speichert den Pfad, ob sie aktiv ist, den Anker, den Versatz, die automatische oder feste Größe und die Stapelreihenfolge `z` zwischen Oberflächen.

| Funktion | Beschreibung |
|---|---|
| `void serializeComponent(std::ostream * file) override` | Schreibt eine Formatmarke, den Pfad des HTML relativ zu den Assets des Projekts, den Aktiv-Indikator, den Anker, den Versatz, den Größenmodus, die Größe und `z`. |
| `void deserializeComponent(std::istream * file) override` | Liest die Formatmarkierung und, falls vorhanden, den Pfad (in einen absoluten umgewandelt, maximal 4096 Byte), die Aktivierung, den Anker (Centro, wenn ungültig), den Versatz, die Größe und `z`. Ohne Markierung wird der Header als Länge eines Asset-Namens von bis zu 256 Byte interpretiert und dieser als Pfad geladen, der Rest bleibt auf Standardwerten. |
| `InterfaceComponent() = default` | Standardkonstruktor: ohne Pfad, aktiv, in der Mitte verankert, ohne Versatz, mit automatischer Größe und `z` gleich 0. |
| `const std::string & getRutaHtml() const` | Gibt den Pfad der `.html`-Datei der Oberfläche zurück; leer, wenn keine vorhanden ist. |
| `void setRutaHtml(const std::string & ruta)` | Weist den Pfad der `.html`-Datei der Oberfläche zu. |
| `bool estaActiva() const` | Gibt `true` zurück, wenn die Oberfläche aktiv ist und angezeigt werden soll. |
| `void setActivo(bool valor)` | Aktiviert oder deaktiviert die Oberfläche. |
| `AnclaInterfaz getAncla() const` | Gibt den Anker der Oberfläche relativ zum Spielbereich zurück. |
| `void setAncla(AnclaInterfaz valor)` | Weist den Anker der Oberfläche zu. |
| `const glm::vec2 & getDesplazamiento() const` | Gibt den von ihrem Anker aus gemessenen Versatz der Oberfläche zurück. |
| `void setDesplazamiento(const glm::vec2 & valor)` | Weist den Versatz der Oberfläche von ihrem Anker aus zu. |
| `bool usaTamanoAuto() const` | Gibt `true` zurück, wenn die Größe durch das CSS des HTML bestimmt wird. |
| `void setTamanoAuto(bool valor)` | Wählt zwischen automatischer, durch das CSS bestimmter Größe und fester Größe. |
| `const glm::vec2 & getTamano() const` | Gibt die feste Größe der Oberfläche zurück, die verwendet wird, wenn die automatische Größe deaktiviert ist. |
| `void setTamano(const glm::vec2 & valor)` | Weist die feste Größe der Oberfläche zu. |
| `float getZ() const` | Gibt die Stapelreihenfolge der Oberfläche relativ zu den anderen zurück. |
| `void setZ(float valor)` | Weist die Stapelreihenfolge der Oberfläche zu. |

### [`Objetos/Componentes/Interfaz/InterfazGrafica.h`](../../FunshiEngineGL/src/Objetos/Componentes/Interfaz/InterfazGrafica.h)

#### `enum TipoCapaInterfaz`

Typ der Engine, die eine Ebene von `InterfazGrafica` antreibt: `Nativa` (Widgets von `LienzoUI`), `Web` (HTML/CSS/JS) oder `Kotlin` (deklarative Oberfläche in Kotlin).

#### `struct ConfigCapaWeb`

Konfiguration einer Web-Ebene: Pfad des HTML, Anker, Versatz, automatische oder feste Größe und Größe.

#### `struct ConfigCapaKotlin`

Konfiguration einer Kotlin-Ebene: Pfad des Skripts `.kt`, Name der Oberflächenklasse und Parameter in JSON.

#### `class EstadoInterfazCompartido`

Von allen Ebenen einer `InterfazGrafica` gemeinsam genutzter Schlüssel-Wert-Speicher für JSON-Werte. Führt einen Revisionszähler, der mit jeder Änderung steigt, wird als JSON-Objekt serialisiert und löst Platzhalter `{{clave}}` in Texten auf.

| Funktion | Beschreibung |
|---|---|
| `bool establecer(const std::string & clave,const std::string & valorJson)` | Speichert `valorJson` unter `clave` und erhöht die Revision, wenn sich der Wert geändert hat. Gibt `false` zurück, wenn der Schlüssel leer ist. |
| `std::string leer(const std::string & clave) const` | Gibt das unter `clave` gespeicherte JSON zurück oder eine leere Zeichenkette, wenn es nicht existiert. |
| `bool existe(const std::string & clave) const` | Gibt `true` zurück, wenn unter `clave` ein Wert gespeichert ist. |
| `void limpiar()` | Löscht alle Werte und erhöht die Revision, falls welche vorhanden waren. |
| `const std::map<std::string,std::string> & entradas() const` | Gibt die vollständige Zuordnung von Schlüsseln und JSON-Werten zurück. |
| `std::size_t revision() const` | Gibt den Revisionszähler zurück, der sich bei jeder Änderung des Zustands ändert. |
| `std::string serializarJson() const` | Gibt den Zustand als JSON-Objekt zurück; Werte, die kein gültiges JSON sind, werden als Zeichenketten gespeichert. |
| `bool deserializarJson(const std::string & jsonObjeto)` | Interpretiert `jsonObjeto` und fügt jeden seiner Schlüssel mit dem als JSON ausgegebenen Wert hinzu oder ersetzt ihn, wobei die Revision erhöht wird. Gibt `false` zurück, wenn der Text kein gültiges JSON-Objekt ist. |
| `std::string resolverPlaceholders(const std::string & texto) const` | Gibt `texto` zurück, wobei jeder Platzhalter `{{clave}}` durch den gespeicherten lesbaren Wert ersetzt ist; Platzhalter für nicht existierende Schlüssel oder ohne Abschluss bleiben unverändert. |

#### `struct CapaInterfaz`

Sortierbare Ebene innerhalb einer `InterfazGrafica` mit Kennung, Typ, Aktivierung und lokaler Reihenfolge `zLocal`. Enthält die Daten jedes Typs (native Leinwand, Web- und Kotlin-Konfiguration) und den nicht serialisierten Laufzeitzustand: das Interaktionssystem, den `InterfaceComponent`-Adapter für die Web-Ebene sowie Handle und Fehler der Kotlin-Instanz.

| Funktion | Beschreibung |
|---|---|
| `CapaInterfaz() = default` | Standardkonstruktor: aktive native Ebene mit `zLocal` 0 und ohne Laufzeitzustand. |
| `CapaInterfaz(const CapaInterfaz & otra)` | Kopiert Kennung, Typ, Aktivierung, `zLocal`, native Leinwand sowie Web- und Kotlin-Konfigurationen; der Laufzeitzustand (Interaktionssystem, Web-Adapter und Kotlin-Instanz) wird nicht kopiert. |
| `CapaInterfaz & operator =(const CapaInterfaz & otra)` | Zerstört die eigene Kotlin-Instanz, falls vorhanden, kopiert die konfigurierbaren Daten von `otra` und setzt das Interaktionssystem, den Web-Adapter und den Kotlin-Fehler zurück. |
| `CapaInterfaz(CapaInterfaz &&) = default` | Standard-Move-Konstruktor. |
| `CapaInterfaz & operator =(CapaInterfaz &&) = default` | Standard-Verschiebezuweisungsoperator. |
| `InterfaceComponent * sincronizarAdaptadorWeb(bool componenteActivo,float zComponente)` | Erstellt bei einer Webebene bei Bedarf die Adapter-`InterfaceComponent` und kopiert Pfad, Anker, Versatz und Größe hinein, mit kombinierter Aktivierung und `z` gleich `zComponente + zLocal * 0.001`. Gibt den Adapter zurück oder `nullptr`, wenn die Ebene keine Webebene ist. |

#### `class InterfazGrafica`

Vereinheitlichte Komponente für die grafischen Oberflächen des Spiels, die native, Web- und Kotlin-Ebenen mit Stapelreihenfolge nach `z` und `zLocal`, Eingabeverteilung von der obersten zur untersten Ebene und einem `EstadoInterfazCompartido` zusammenfasst. Wird in einem Binärblock mit der Markierung `IGU1` serialisiert.

| Funktion | Beschreibung |
|---|---|
| `InterfazGrafica() = default` | Standardkonstruktor: aktiv, mit `z` 0, ohne Ebenen und mit leerem gemeinsamem Zustand. |
| `bool estaActiva() const` | Gibt `true` zurück, wenn die Komponente aktiv ist. |
| `void setActiva(bool valor)` | Aktiviert oder deaktiviert die Komponente. |
| `float getZ() const` | Gibt die Stapelreihenfolge der Komponente zurück. |
| `void setZ(float valor)` | Weist die Stapelreihenfolge der Komponente zu. |
| `EstadoInterfazCompartido & estado()` | Gibt den zwischen Ebenen gemeinsam genutzten Zustand veränderbar zurück. |
| `const EstadoInterfazCompartido & estado() const` | Gibt den zwischen Ebenen gemeinsam genutzten Zustand schreibgeschützt zurück. |
| `std::vector<CapaInterfaz> & capas()` | Gibt die änderbare Ebenenliste zurück. |
| `const std::vector<CapaInterfaz> & capas() const` | Gibt die Ebenenliste schreibgeschützt zurück. |
| `CapaInterfaz * buscarCapa(const std::string & id)` | Gibt die Ebene mit der Kennung `id` zurück oder `nullptr`, wenn sie nicht existiert. |
| `const CapaInterfaz * buscarCapa(const std::string & id) const` | Gibt die konstante Ebene mit der Kennung `id` zurück oder `nullptr`, wenn sie nicht existiert. |
| `CapaInterfaz & agregarCapaNativa(const std::string & id,float zLocal=0.0f)` | Fügt am Ende eine native Ebene mit `zLocal` hinzu und gibt sie zurück; ist `id` leer, erzeugt sie `capa_nativa_<n>`. |
| `CapaInterfaz & agregarCapaWeb(const std::string & id,const std::string & rutaHtml="",float zLocal=0.0f)` | Fügt am Ende eine Web-Ebene mit dem angegebenen HTML-Pfad und `zLocal` hinzu und gibt sie zurück; ist `id` leer, erzeugt sie `capa_web_<n>`. |
| `CapaInterfaz & agregarCapaKotlin(const std::string & id,const std::string & rutaScriptKt="",const std::string & nombreClase="",float zLocal=0.0f)` | Fügt am Ende eine Kotlin-Ebene mit dem angegebenen Skript, der Klasse und `zLocal` hinzu und gibt sie zurück; ist `id` leer, erzeugt sie `capa_kotlin_<n>`. |
| `bool quitarCapa(const std::string & id)` | Entfernt die erste Ebene mit der Kennung `id`. Gibt `false` zurück, wenn sie nicht existiert. |
| `bool quitarCapaIndice(std::size_t indice)` | Zerstört die Kotlin-Instanz der Ebene bei `indice`, falls vorhanden, und entfernt sie aus der Liste. Gibt `false` zurück, wenn der Index außerhalb des Bereichs liegt. |
| `bool moverCapa(std::size_t desde,std::size_t hasta)` | Verschiebt die Ebene von der Position `desde` an die Position `hasta`. Gibt `false` zurück, wenn ein Index außerhalb des Bereichs liegt oder beide gleich sind. |
| `std::vector<CapaInterfaz * > capasActivasOrdenadas()` | Gibt Zeiger auf die aktiven Ebenen zurück, stabil sortiert nach aufsteigendem `zLocal` (von hinten nach vorne); leer, wenn die Komponente inaktiv ist. |
| `bool actualizarInteraccion(const EntradaUI & entrada,float anchoPantalla,float altoPantalla)` | Aktualisiert die Interaktion der Ebenen mit `actualizarInteraccionFiltrando` und gibt `true` zurück, wenn eine interaktive Ebene den Zeiger erfasst hat. |
| `EntradaUI actualizarInteraccionFiltrando(const EntradaUI & entrada,float anchoPantalla,float altoPantalla,bool * outCapturoAlgo=nullptr)` | Synchronisiert die Kotlin-Ebenen mit ihrem Skript und durchläuft die nativen und Kotlin-Ebenen von vorne nach hinten: berechnet ihr Layout, aktualisiert die Interaktion und entfernt die verdeckten Zeiger aus der Eingabe; bei Kotlin-Ebenen stellt sie die Klicks an deren Instanz zu und synchronisiert erneut, wenn sich der Zustand geändert hat. Gibt die verbleibende Eingabe zurück und gibt in `outCapturoAlgo` an, ob eine Erfassung erfolgte. |
| `bool hayInteractivoSobre() const` | Gibt `true` zurück, wenn die Komponente aktiv ist und eine aktive native oder Kotlin-Ebene ein interaktives Widget unter dem Zeiger hat. |
| `static std::unique_ptr<InterfazGrafica> desdeInterfaceComponent(const InterfaceComponent & web,const std::string & idCapa="capa_web")` | Erstellt eine `InterfazGrafica` mit der Aktivierung und `z` von `web` und einer einzigen Webebene `idCapa`, die deren Pfad, Anker, Versatz und Größe kopiert. |
| `void serializeComponent(std::ostream * file) override` | Schreibt die Marke `IGU1`, die Version und einen Block mit Größe, der die Aktivierung, `z`, den gemeinsamen Zustand in JSON und jede Ebene mit ihren Daten je nach Typ enthält: native Widgets, Web-Konfiguration oder Kotlin-Konfiguration, mit Pfaden relativ zum Projekt. |
| `void deserializeComponent(std::istream * file) override` | Prüft Markierung und Größe des Blocks (setzt einen Fehler im Stream, wenn er 8 MiB überschreitet) und liest die Aktivierung, `z`, den gemeinsamen Zustand und bis zu 256 Ebenen mit ihren Daten und absoluten Pfaden. Zerstört die Kotlin-Instanzen der vorhandenen Ebenen und ersetzt sie durch die gelesenen; eine unlesbare Ebene beendet das Lesen. |
| `~InterfazGrafica()` | Zerstört in `MotorInterfazKotlin` die den Ebenen zugeordneten Kotlin-Instanzen. |

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `inline const char * nombreTipoCapaInterfaz(TipoCapaInterfaz tipo)` | Gibt den textuellen Namen des Ebenentyps zurück: `nativa`, `web` oder `kotlin`. |
| `inline bool tipoCapaInterfazDesdeNombre(const std::string & nombre,TipoCapaInterfaz & out)` | Wandelt einen Namen in `TipoCapaInterfaz` um, wobei Synonyme akzeptiert werden (`native`/`ui`, `html`, `kt`), und schreibt ihn in `out`. Gibt `false` zurück, wenn der Name keinem Typ entspricht. |

### [`Objetos/Componentes/Interfaz/InterfazGrafica.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Interfaz/InterfazGrafica.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `void escribirStr(std::ostream & out,const std::string & s)` | Schreibt `s` als `std::size_t`-Länge, gefolgt von seinen Bytes, in den Binärstream. |
| `bool leerStr(std::istream & in,std::string & s,std::size_t cota)` | Liest eine Zeichenkette, der ihre Länge als `std::size_t` vorangestellt ist. Gibt `false` zurück, wenn das Lesen fehlschlägt oder die Länge `cota` überschreitet. |
| `void escribirWidgetBin(std::ostream & out,const WidgetUI & w)` | Schreibt binär ein `WidgetUI` einer nativen Ebene: Kennung, Typ, Anker, Versatz, Größe, Hintergrund- und Textfarben, Text, relativer Texturpfad, Textgröße, Sichtbarkeit, Ausrichtung und Zeilenumbruch. |
| `bool leerWidgetBin(std::istream & in,WidgetUI & w)` | Liest ein von `escribirWidgetBin` geschriebenes `WidgetUI`, wandelt den Texturpfad in einen absoluten Pfad um und ersetzt Typ, Anker oder Ausrichtung außerhalb des Bereichs durch Standardwerte. Gibt `false` zurück, wenn der Stream fehlschlägt oder eine Zeichenkette ihr Limit überschreitet. |
| `std::string valorLegibleDeJson(const std::string & rawJson)` | Interpretiert `rawJson`: Gibt den Inhalt ohne Anführungszeichen zurück, wenn es sich um eine JSON-Zeichenkette handelt, seine kompakte Ausgabe bei einem anderen Wert oder den ursprünglichen Text, wenn es kein gültiges JSON ist. |

## Objetos/Componentes/Juego2D

Spezifische Komponenten für 2D-Spiele. Enthält `Animador2D`, das Sprite-Sheets rasterbasiert mit optionaler Zustandsmaschine animiert, und `Tilemap`, ein geschichtetes Kachelraster mit Atlas, Kollisionskarte und Zeichen-Cache, zusammen mit den Pinselwerkzeugen des Editors, die sie ändern und die Änderungen für das Rückgängigmachen registrieren.

### [`Objetos/Componentes/Juego2D/Animador2D.h`](../../FunshiEngineGL/src/Objetos/Componentes/Juego2D/Animador2D.h)

#### `class Animador2D`

Komponente, die ein Spritesheet animiert: teilt die Textur des benachbarten `SpriteRenderer` in ein Raster aus Spalten mal Zeilen und durchläuft einen Frame-Bereich mit festen fps, wobei sie die UV-Region jedes Frames in den Sprite schreibt. Kann Textur, Raster, Bereich, fps und Schleife an einen Animationszustandsgraphen (`.animgraph.json`) delegieren, der von einer `MaquinaEstadosAnimacion` ausgewertet wird. Der aktuelle Frame und die akkumulierte Zeit werden nicht serialisiert.

| Funktion | Beschreibung |
|---|---|
| `Animador2D()` | Standardkonstruktor: Raster von 1x1, vollständiger Bereich, 8 fps, in Schleife, abspielend und ohne Zustandsgraphen. |
| `int getColumnas() const` | Gibt die Anzahl der Spalten des Rasters der Vorlage zurück. |
| `void setColumnas(int columnas)` | Weist die Anzahl der Spalten des Rasters zu. |
| `int getFilas() const` | Gibt die Anzahl der Zeilen des Rasters der Vorlage zurück. |
| `void setFilas(int filas)` | Weist die Anzahl der Zeilen des Rasters zu. |
| `int getPrimerFrame() const` | Gibt den Index des ersten Einzelbilds des animierten Bereichs zurück. |
| `void setPrimerFrame(int frame)` | Weist den Index des ersten Frames des animierten Bereichs zu. |
| `int getUltimoFrame() const` | Gibt den Index des letzten Frames des Bereichs zurück; ein negativer Wert bezeichnet den letzten Frame des Rasters. |
| `void setUltimoFrame(int frame)` | Weist den letzten Frame des Bereichs zu; ein negativer Wert bezeichnet den letzten des Rasters. |
| `float getFps() const` | Gibt die Geschwindigkeit der Animation in Einzelbildern pro Sekunde zurück. |
| `void setFps(float fps)` | Weist die Geschwindigkeit der Animation in Frames pro Sekunde zu. |
| `bool getBucle() const` | Gibt `true` zurück, wenn die Animation nach dem Ende zum ersten Einzelbild zurückkehrt. |
| `void setBucle(bool bucle)` | Aktiviert oder deaktiviert die Schleifenwiederholung. |
| `bool getReproduciendo() const` | Gibt `true` zurück, wenn die Animation mit der Zeit voranschreitet. |
| `void setReproduciendo(bool reproduciendo)` | Spielt die Animation ab oder pausiert sie. |
| `int getFrameActual() const` | Gibt den Index des aktuell angezeigten Einzelbilds zurück. |
| `int getTotalFrames() const` | Gibt die Gesamtzahl der Frames des Rasters zurück (Spalten mal Zeilen). |
| `void reiniciar()` | Kehrt zum ersten Frame des Bereichs zurück (0, wenn negativ), setzt die akkumulierte Zeit auf null und löscht die Markierung für einen beendeten Clip. |
| `const std::string & rutaGrafoEstado() const` | Gibt den Pfad des zugewiesenen Animationszustandsgraphen zurück; leer, wenn keiner vorhanden ist. |
| `void setRutaGrafoEstado(const std::string & ruta)` | Weist den Pfad des Zustandsgraphen zu und lädt ihn erneut von der Festplatte. |
| `void setGrafoEnMemoria(std::shared_ptr<const GrafoAnimacion> grafo)` | Verwendet einen bereits im Speicher geladenen Graphen, löscht den Fehler, setzt die Zustandsmaschine mit ihm zurück und wendet die Parameter des Anfangszustands an, ohne die Textur des Sprites zu verändern. |
| `const std::shared_ptr<const GrafoAnimacion> & grafo() const` | Gibt den geladenen Zustandsgraphen zurück oder einen leeren Zeiger, wenn keiner vorhanden ist. |
| `const std::string & errorGrafo() const` | Gibt die Meldung des letzten Ladefehlers des Graphen zurück; leer, wenn er korrekt geladen wurde. |
| `void recargarGrafoEstado()` | Lädt den Graphen aus dem zugewiesenen (in einen absoluten Pfad umgewandelten) Pfad und setzt die Zustandsmaschine damit zurück, wobei der Anfangszustand angewendet wird. Ohne Pfad oder bei einem Ladefehler bleibt die Zustandsmaschine ohne Graph; im zweiten Fall wird die Fehlermeldung gespeichert. |
| `MaquinaEstadosAnimacion & maquinaEstados()` | Gibt die Animationszustandsmaschine veränderbar zurück. |
| `const MaquinaEstadosAnimacion & maquinaEstados() const` | Gibt die Animationszustandsmaschine schreibgeschützt zurück. |
| `void setParamBool(const std::string & nombre,bool valor)` | Weist einen booleschen Parameter der Zustandsmaschine zu. |
| `void setParamInt(const std::string & nombre,int valor)` | Weist einen ganzzahligen Parameter der Zustandsmaschine zu. |
| `void setParamFloat(const std::string & nombre,float valor)` | Weist einen reellen Parameter der Zustandsmaschine zu. |
| `void dispararTrigger(const std::string & nombre)` | Aktiviert einen Auslöser des Zustandsautomaten. |
| `std::string nombreEstadoActual() const` | Gibt den Namen des aktuellen Zustands der Zustandsmaschine zurück. |
| `void aplicarFrameActual(GameObject & owner)` | Schreibt die UV-Region des aktuellen Frames in den `SpriteRenderer` von `owner`, ohne die Zeit voranzuschreiten, und korrigiert zuvor den Frame, falls er außerhalb des Bereichs liegt. Tut nichts, wenn das Raster ungültig ist oder kein Sprite vorhanden ist. |
| `void onLoaded(GameObject & owner) override` | Lädt beim Laden des Objekts den Zustandsgraphen neu, sofern er einen Pfad hat, wendet dessen Zustand an (einschließlich der Sprite-Textur) und wendet anschließend den UV-Bereich des aktuellen Frames an. |
| `void onUpdate(GameObject & owner,float deltaTime) override` | Mit Graph wird der Zustand angewendet, wenn er sich geändert hat oder ein Übergang ausgelöst wird. Bei laufender Wiedergabe werden die Frames gemäß `deltaTime` mit höchstens 200 Schritten pro Aufruf vorgerückt, wobei in einer Schleife zum Anfang zurückgekehrt oder angehalten und der Clip als beendet markiert wird. Der UV-Bereich des Sprites wird immer aktualisiert. |
| `void serializeComponent(std::ostream * file) override` | Schreibt die Signatur `FA22`, Spalten, Zeilen, ersten und letzten Frame, FPS, die Indikatoren für Schleife und Wiedergabe sowie den Pfad des Graphen relativ zum Projekt. |
| `void deserializeComponent(std::istream * file) override` | Liest die Daten mit Signatur `FA21` oder `FA22`, begrenzt Raster, Bereich und fps (8, wenn ungültig) und liest den Graphpfad nur bei `FA22`; setzt den Ausführungszustand auf das erste Einzelbild zurück. Bei einer anderen Signatur wird der Stream zurückgesetzt und nichts geändert. |
| `int finEfectivo() const` | Gibt den Index des letzten effektiven Einzelbilds zurück: das letzte des Rasters, wenn `ultimoFrame` negativ ist, oder `ultimoFrame` auf das Raster begrenzt. |
| `void aplicarEstadoActual(GameObject * owner)` | Kopiert Raster, Bereich, fps (8, falls ungültig) und Schleife des aktuellen Zustands der Maschine in den Animator, setzt die Wiedergabe auf den ersten Frame zurück und weist, falls `owner` nicht null ist und der Zustand eine Textur definiert, diese dem `SpriteRenderer` zu, wenn sie abweicht. Tut ohne aktuellen Zustand nichts. |

### [`Objetos/Componentes/Juego2D/Animador2D.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Juego2D/Animador2D.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `int acotar(int valor,int minimo,int maximo)` | Gibt `valor` begrenzt auf das Intervall [`minimo`, `maximo`] zurück. |
| `void escribirRuta(std::ostream * file,const std::string & ruta)` | Schreibt die Länge des Pfads als 32-Bit-Ganzzahl, gefolgt von seinen Bytes. |
| `void leerRuta(std::istream * file,std::string & ruta)` | Liest einen Pfad, dem seine 32-Bit-Länge vorangestellt ist; überschreitet die Länge 4096 Bytes, werden diese Bytes im Stream übersprungen und der Pfad bleibt leer. |

### [`Objetos/Componentes/Juego2D/PincelTilemap.h`](../../FunshiEngineGL/src/Objetos/Componentes/Juego2D/PincelTilemap.h)

#### `struct CeldaTilemap`

Ganzzahlige Koordinaten (`x`, `y`) einer Zelle einer Tilemap-Ebene; Zeile 0 ist die oberste.

#### `struct CambioTile`

Eintrag einer Tilemap-Zellenänderung für Rückgängig und Wiederholen: Ebene, Koordinaten, vorherige ID und neue ID.

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `std::optional<CeldaTilemap> celdaDesdeLocal(const Tilemap & tilemap,int capa,float lx,float ly)` | Wandelt den Punkt in lokalen Objektkoordinaten (`lx`, `ly`) in die Zelle der angegebenen Ebene um, wobei die Zelle (x, y) in X den Bereich [x, x+1] und in Y den Bereich [-(y+1), -y] einnimmt. Gibt einen leeren Wert zurück, wenn die Ebene nicht existiert, der Punkt nicht endlich ist oder außerhalb des Rasters liegt. |
| `std::vector<CambioTile> pintar(Tilemap & tilemap,int capa,CeldaTilemap celda,std::uint32_t id)` | Malt eine Zelle der Ebene mit `id` (0 löscht) und gibt die Liste der tatsächlichen Änderungen zurück, leer, wenn die Zelle außerhalb der Ebene liegt oder bereits diesen Wert hatte. |
| `std::vector<CambioTile> rellenar(Tilemap & tilemap,int capa,CeldaTilemap celda,std::uint32_t id)` | Füllt mit `id` die zusammenhängende Region (vier Nachbarn) von Zellen mit demselben Wert wie die Startzelle mittels eines expliziten Stapels und gibt die angewendeten Änderungen zurück. Tut nichts, wenn die Zelle außerhalb liegt oder bereits diesen Wert hat. |
| `std::vector<CambioTile> rectangulo(Tilemap & tilemap,int capa,CeldaTilemap a,CeldaTilemap b,std::uint32_t id)` | Malt mit `id` alle Zellen des Rechtecks zwischen den Ecken `a` und `b`, einschließlich und in beliebiger Reihenfolge, auf die Ebene zugeschnitten. Gibt die tatsächlichen Änderungen zurück. |
| `void deshacer(Tilemap & tilemap,const std::vector<CambioTile> & cambios)` | Durchläuft die Änderungen in umgekehrter Reihenfolge und stellt in jeder Zelle ihren vorherigen Wert wieder her. |
| `void rehacer(Tilemap & tilemap,const std::vector<CambioTile> & cambios)` | Durchläuft die Änderungen der Reihe nach und wendet in jeder Zelle erneut ihren neuen Wert an. |

### [`Objetos/Componentes/Juego2D/PincelTilemap.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Juego2D/PincelTilemap.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `bool dentro(const CapaTilemap & c,int x,int y)` | Gibt `true` zurück, wenn die Zelle (`x`, `y`) innerhalb der Abmessungen der Ebene liegt. |
| `void aplicarUna(Tilemap & tilemap,int capa,int x,int y,std::uint32_t id,std::vector<CambioTile> & cambios)` | Malt die Zelle mit `id`, wenn sich ihr aktueller Wert unterscheidet, und fügt `cambios` den Eintrag mit dem vorherigen und dem neuen Wert hinzu. |

### [`Objetos/Componentes/Juego2D/Tilemap.h`](../../FunshiEngineGL/src/Objetos/Componentes/Juego2D/Tilemap.h)

#### `struct CapaTilemap`

Ebene einer `Tilemap`: Name, Sichtbarkeit, ob sie Kollision erzeugt, Abmessungen und Raster der Tile-IDs (0 ist eine leere Zelle, der Rest indiziert das Tileset) sowie eine lokale Transformation (Position, Rotation um Z und Skalierung in X und Y) relativ zum Objekt. Ihr mit Gizmo bearbeitbarer `Transform` wird nicht serialisiert.

#### `class Tilemap`

Komponente für eine 2D-Kachelkarte: speichert den Pfad eines externen Tilesets in JSON mit seinem Atlas und Kollisionen pro Tile sowie eine Liste zellenweise bearbeitbarer Ebenen. Backt die sichtbaren Ebenen pro Revision in ein einziges zwischengespeichertes Mesh, das der Renderer verwendet, und ihr Revisionszähler ermöglicht es Rendering und Physik, Änderungen zu erkennen. Hängt weder von OpenGL noch von der Physik-Engine ab.

| Funktion | Beschreibung |
|---|---|
| `Tilemap()` | Erzeugt eine Tilemap ohne Tileset und ohne Ebenen und weist ihr eine eindeutige, aus einem globalen atomaren Zähler entnommene Instanzkennung zu. |
| `const std::string & getRutaTileset() const` | Gibt den Pfad des zugewiesenen Tilesets zurück. |
| `void setRutaTileset(const std::string & ruta)` | Weist den Pfad des Tilesets zu, absolut oder relativ zu den Assets, und lädt seine Metadaten erneut. |
| `const Tileset & getTileset() const` | Gibt das geladene Tileset zurück. |
| `bool tilesetValido() const` | Gibt `true` zurück, wenn das Tileset korrekt geladen wurde. |
| `const std::string & getUltimoErrorTileset() const` | Gibt die Meldung des letzten Fehlers beim Laden oder Speichern des Tilesets zurück. |
| `void recargarTileset()` | Liest das JSON des Tilesets aus dem zugewiesenen Pfad erneut von der Festplatte, speichert bei einem Fehlschlag den Fehler und erhöht die Revision. |
| `std::string rutaImagenTileset() const` | Gibt den absoluten Pfad des Atlasbildes des Tilesets zurück oder eine leere Zeichenkette, wenn kein Tileset-Pfad vorhanden ist. |
| `int cantidadCapas() const` | Gibt die Anzahl der Ebenen zurück. |
| `const CapaTilemap * capa(int indice) const` | Gibt die Ebene bei `indice` zurück oder `nullptr`, wenn er außerhalb des Bereichs liegt. |
| `CapaTilemap * capa(int indice)` | Gibt die änderbare Ebene bei `indice` zurück oder `nullptr`, wenn er außerhalb des Bereichs liegt. |
| `int agregarCapa(const std::string & nombre,int ancho,int alto,bool colision)` | Fügt eine sichtbare Ebene mit allen Zellen leer und initialisiertem lokalem `Transform` hinzu und erhöht die Revision. Gibt ihren Index zurück oder -1, wenn die Abmessungen nicht zwischen 1 und 4096 liegen oder bereits 256 Ebenen vorhanden sind. |
| `bool eliminarCapa(int indice)` | Entfernt die Ebene an `indice` und erhöht die Revision. Gibt `false` zurück, wenn der Index ungültig ist. |
| `bool moverCapa(int indice,int nuevoIndice)` | Verschiebt die Ebene von `indice` nach `nuevoIndice` und erhöht die Revision. Gibt `false` zurück, wenn ein Index ungültig ist oder beide gleich sind. |
| `std::string generarNombreCapaUnico(const std::string & base="Capa") const` | Gibt den ersten Namen der Form `<base> <n>` zurück, den keine Ebene verwendet; bei leerem `base` wird `Capa` verwendet. |
| `void setCapaVisible(int indice,bool visible)` | Ändert die Sichtbarkeit der Ebene und erhöht die Revision, falls sich der Wert geändert hat. |
| `void setCapaColision(int indice,bool colision)` | Gibt an, ob die Ebene Kollisionen erzeugt, und erhöht die Revision, falls sich der Wert geändert hat. |
| `void setCapaNombre(int indice,const std::string & nombre)` | Benennt die Ebene um; ein leerer Name wird durch `Capa` ersetzt. |
| `void setCapaPosicion(int indice,float x,float y,float z)` | Weist die lokale Position der Ebene zu, aktualisiert ihren `Transform` und erhöht die Revision, falls sie sich geändert hat. |
| `void setCapaRotacionZ(int indice,float grados)` | Weist die Rotation der Ebene in Grad um Z zu, aktualisiert ihren `Transform` und erhöht die Revision, falls sie sich geändert hat. |
| `void setCapaEscala(int indice,float sx,float sy)` | Weist die X- und Y-Skalierung der Ebene zu, wobei ein absoluter Mindestwert von 0.0001 unter Beibehaltung des Vorzeichens erzwungen wird; aktualisiert ihren `Transform` und erhöht die Revision, falls sie sich geändert hat. |
| `Transform * transformDeCapa(int indice)` | Gibt den lokalen `Transform` der Ebene zurück, wobei er erstellt und synchronisiert wird, falls er nicht existiert, oder `nullptr`, wenn der Index ungültig ist. |
| `void sincronizarDesdeTransformCapa(int indice)` | Liest Position, Rotation und Skalierung aus dem `Transform` der Ebene (zum Beispiel nach einer Manipulation mit dem Gizmo), übernimmt nur die Drehung um Z, verwirft nicht endliche Werte und wendet sie auf die Ebene an; anschließend werden Rotation und Skalierung des `Transform` normalisiert. |
| `int capaConGizmoActivo() const` | Gibt den Index der Ebene mit aktiviertem Gizmo zurück oder -1, wenn keine. |
| `void setGizmoCapa(int indice,bool activo)` | Aktiviert oder deaktiviert das Gizmo der Ebene; beim Aktivieren wird es in den übrigen Ebenen deaktiviert, sodass nur eine es besitzt. |
| `void matrizLocalCapa(int indice,float out[16]) const` | Schreibt in `out` die 4x4-Matrix der Ebene in Spaltenreihenfolge T(Position)·Rz(Rotation)·S(SkalierungX, SkalierungY, 1); ist der Index ungültig, bleibt die Einheitsmatrix. |
| `void pintar(int indice,int x,int y,std::uint32_t id)` | Weist der Zelle (`x`, `y`) der Ebene `id` zu (0 leert sie) und erhöht die Revision, falls sich etwas geändert hat; ungültige Zellen oder Ebenen werden ignoriert. |
| `std::uint32_t tileEn(int indice,int x,int y) const` | Gibt die ID der Zelle (`x`, `y`) der Ebene zurück oder 0, wenn Ebene oder Zelle ungültig sind. |
| `ColisionTile colisionDeTile(std::uint32_t id) const` | Gibt die im Tileset für das Tile `id` definierte Kollisionsform zurück. |
| `bool fijarColisionTile(std::uint32_t id,const ColisionTile & colision,bool guardarEnDisco=true)` | Weist im Tileset die Kollisionsform des Tiles `id` zu, erhöht die Revision und schreibt, wenn `guardarEnDisco`, das JSON des Tilesets. Gibt `false` zurück, wenn das Tileset ungültig ist, die ID außerhalb des Bereichs liegt oder das Schreiben fehlschlägt. |
| `std::uint64_t idInstancia() const` | Gibt die eindeutige Kennung dieser laufenden Instanz zurück. |
| `std::uint64_t revision() const` | Gibt den Revisionszähler zurück, der sich bei jeder Bearbeitung von Tiles, Ebenen oder Tileset ändert. |
| `bool construirGeometria(Mesh & out) const` | Erzeugt in `out` ein Quad pro nicht leerer Zelle jeder sichtbaren Ebene, mit der Transformation der Ebene, den UVs des Atlas und Normale +Z, im lokalen Raum (1 Tile = 1 Einheit, Zeile 0 oben). Gibt `false` zurück, wenn das Tileset ungültig ist oder keine bemalten Zellen vorhanden sind. |
| `const Mesh & mallaHorneada() const` | Gibt das zwischengespeicherte gebackene Mesh zurück und baut es mit `construirGeometria` nur dann neu auf, wenn sich die Revision geändert hat; eine Map ohne Zellen liefert ein leeres Mesh. |
| `void onLoaded(GameObject & dueno) override` | Lädt das Tileset beim Laden des Objekts erneut von der Festplatte. |
| `void serializeComponent(std::ostream * file) override` | Schreibt die Signatur `FTM1`, die Version 2, den Pfad des Tilesets relativ zum Projekt und pro Ebene Name, Flags für Sichtbarkeit und Kollision, Abmessungen, lokale Transformation und das ID-Raster. |
| `void deserializeComponent(std::istream * file) override` | Liest das Format mit Signatur `FTM1` in Version 1 oder 2, mit absolutem Pfad und bis zu 256 Ebenen mit auf 4096 begrenzter Seitenlänge; Version 2 enthält die Transformation jeder Ebene. Setzt das Tileset zurück und erhöht die Revision. Bei einer anderen Signatur wird der Stream zurückgesetzt, ohne etwas zu ändern. |

### [`Objetos/Componentes/Juego2D/Tilemap.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Juego2D/Tilemap.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `vec3 transformarPuntoCapa(const CapaTilemap & c,float lx,float ly)` | Wendet auf den lokalen Punkt (`lx`, `ly`) die Skalierung, die Rotation um Z und die Translation der Ebene an und gibt den resultierenden Punkt im lokalen Raum des Objekts zurück. |
| `void escribirCadena(std::ostream * file,const std::string & texto)` | Schreibt die Länge des Texts als 32-Bit-Ganzzahl, gefolgt von seinen Bytes. |
| `void leerCadena(std::istream * file,std::string & texto,std::size_t cota)` | Liest einen Text, dem seine 32-Bit-Länge vorangestellt ist; überschreitet die Länge `cota`, werden diese Bytes übersprungen und der Text bleibt leer, um den Stream nicht zu verschieben. |
| `void sincronizarTransformDesdeCapa(CapaTilemap & c)` | Erstellt den lokalen `Transform` der Ebene, falls er nicht existiert, mit deaktiviertem Gizmo, und kopiert Position, Rotation um Z und Skalierung der Ebene hinein. |

## Objetos/Componentes/Nucleo

Kern des Komponentensystems. Definiert die Basis `Component` mit ihrer Serialisierung und ihren Hooks, den `CatalogoComponentes`, der jeden Typ mit seinen Erzeugern und Panels beschreibt, und die `ComponentFactory`, die Komponenten nach Namen erstellt.

### [`Objetos/Componentes/Nucleo/CatalogoComponentes.h`](../../FunshiEngineGL/src/Objetos/Componentes/Nucleo/CatalogoComponentes.h)

#### `enum DimensionesComponente`

Projektdimension, in der eine Komponente sinnvoll ist und im Menü zum Hinzufügen von Komponenten angeboten wird: `DosD`, `TresD` oder `Ambas`.

#### `struct ContextoPanel`

Daten, die die Ersteller der Inspektor-Panels erhalten: das inspizierte Objekt und die von der Szene injizierten Dienste (`EditorController`, `AudioEngine`, Projektdimension und Materialvorschau, die `nullptr` sein kann).

#### `struct DescriptorComponente`

Metadaten eines Komponententyps im Katalog: Typname (Schlüssel und persistierter Name), lokalisierbarer Text und spanische Beschriftung, alternativer Alias, Dimensionen, Untermenü, Symbol, Voraussetzung und deren Erläuterung, die Flags `soloRaiz`, `permiteMultiples` und `esCollider` sowie die Funktionen, die die Komponente und ihr Inspektor-Panel erzeugen.

#### `class CatalogoComponentes`

Singleton mit der Tabelle aller Komponententypen der Engine, jeweils beschrieben durch einen `DescriptorComponente`. Wird von `ComponentFactory`, `Entity::addComponent` und dem Inspektor abgefragt, um Komponenten und Panels zu erzeugen, Typen nach Namen zu suchen und die Eindeutigkeitsrichtlinie anzuwenden.

| Funktion | Beschreibung |
|---|---|
| `static const CatalogoComponentes & instancia()` | Gibt die einzige Instanz des Katalogs zurück, die beim ersten Zugriff konstruiert wird. |
| `const std::vector<DescriptorComponente> & descriptores() const` | Gibt die Liste der Komponentendeskriptoren in der Reihenfolge ihrer Registrierung zurück. |
| `const DescriptorComponente * buscar(const std::string & nombre) const` | Normalisiert den Namen auf den einfachen Typnamen (ohne Namensraum und ohne Präfix `class`/`struct`) und gibt den Deskriptor zurück, dessen Name oder Alias übereinstimmt, oder `nullptr`, wenn der Typ nicht im Katalog ist. |
| `bool puedeAgregar(const GameObject & objeto,const std::string & tipo) const` | Gibt zurück, ob das Objekt eine neue Instanz des Typs zulässt: immer, wenn der Typ mehrere erlaubt, bei einem Collider nur, wenn es keinen `Collider` hat, und in den übrigen Fällen (einschließlich Typen außerhalb des Katalogs), wenn es noch keine Komponente dieses Typs hat. |
| `CatalogoComponentes()` | Registriert die Deskriptoren aller Komponenten der Engine (Transform, Kamera, 3D- und 2D-Rendering, Terrain, Schatten, Collider, Starrkörper, Skripte, Audio, Effekte, Animation sowie Web- und native Oberfläche) mit ihrem Ersteller, Panel, Symbol, ihren Dimensionen, ihrem Untermenü, ihren Voraussetzungen und Flags. |

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `inline bool dimensionesIncluyen(DimensionesComponente d,DimensionProyecto p)` | Gibt `true` zurück, wenn die Dimensionen der Komponente die Dimension des Projekts einschließen: immer bei `Ambas` und nur bei exakter Übereinstimmung bei `DosD` oder `TresD`. |

### [`Objetos/Componentes/Nucleo/Component.h`](../../FunshiEngineGL/src/Objetos/Componentes/Nucleo/Component.h)

#### `class Component`

Abstrakte Basisklasse aller Komponenten eines `GameObject`. Jede abgeleitete Klasse implementiert ihre Serialisierung in einen Binärstrom (Datei oder Speicher) und kann nach dem Laden (`onLoaded`) und in jedem Frame (`onUpdate`) reagieren.

| Funktion | Beschreibung |
|---|---|
| `virtual void serializeComponent(std::ostream * fileNamePathContentObject) = 0` | Schreibt den Zustand der Komponente in den Ausgabestream; wird von jeder abgeleiteten Klasse implementiert. |
| `virtual void deserializeComponent(std::istream * fileNamePathContentObject) = 0` | Liest den Zustand der Komponente aus dem Eingabestream; wird von jeder abgeleiteten Klasse implementiert. |
| `virtual ~Component()` | Leerer virtueller Destruktor. |
| `void saveComponent(std::ostream * fileNamePathContentObject)` | Einstiegspunkt der Engine zum Speichern der Komponente: leitet an `serializeComponent` weiter. |
| `void loadComponent(std::istream * fileNamePathContentObject)` | Einstiegspunkt der Engine zum Laden der Komponente: leitet an `deserializeComponent` weiter. |
| `virtual void onLoaded(GameObject &)` | Hook, um den Zustand auf den Besitzer anzuwenden: beim Laden einer Szene wird er nach dem Laden und Hinzufügen aller Komponenten des Objekts in Lesereihenfolge aufgerufen; beim Instanziieren eines Prefabs direkt nach dem Laden der Komponente und vor dem Hinzufügen; die Basisimplementierung bewirkt nichts. |
| `virtual void onUpdate(GameObject &,float)` | Hook pro Frame, der `GameObject::update` mit dem Besitzer und dem Zeit-Delta aufruft; die Basisimplementierung bewirkt nichts. |

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `inline bool flujoSalidaValido(const std::ostream * flujo)` | Gibt `true` zurück, wenn der Ausgabestream weder null noch im Zustand `bad` ist und, falls es ein `std::ofstream` ist, geöffnet ist; bei anderen Streams, wenn er in gutem Zustand ist. |
| `inline bool flujoEntradaValido(const std::istream * flujo)` | Gibt `true` zurück, wenn der Eingabestream weder null noch im Zustand `bad` ist und, falls es ein `std::ifstream` ist, geöffnet ist; bei anderen Streams, wenn er in gutem Zustand ist. |

### [`Objetos/Componentes/Nucleo/ComponentFactory.h`](../../FunshiEngineGL/src/Objetos/Componentes/Nucleo/ComponentFactory.h)

#### `class ComponentFactory`

Fabrik für Komponenten nach Typname, die beim Deserialisieren von Objekten verwendet wird; delegiert die Erzeugung an den `CatalogoComponentes`.

| Funktion | Beschreibung |
|---|---|
| `static std::unique_ptr<Component> create(const std::string & typeName,GameObject & owner)` | Sucht den Typ im Katalog und erstellt die Komponente für `owner` mit ihrem Ersteller. Gibt `nullptr` zurück, wenn der Typ nicht registriert ist, keinen Ersteller hat oder seine Voraussetzung nicht erfüllt ist. |

## Objetos/Componentes/Render

Komponenten für Erscheinungsbilddaten, die die Render-Schicht verwendet: einfarbige Fläche, Material mit Beleuchtung und Texturen, Materialien pro Mesh-Region, 3D-Modell mit Zeichenebene, Impostor-Modus und verformbarem Mesh, 2D-Sprite und Skybox mit Nebel. Enthält die Schnittstellen `IMaterial` und `IResolutorMateriales`, mit denen der Renderer das Material jeder Region erhält, ohne von den konkreten Komponenten abzuhängen.

### [`Objetos/Componentes/Render/Color.h`](../../FunshiEngineGL/src/Objetos/Componentes/Render/Color.h)

#### `class Color`

Komponente, die eine einfache RGB-Farbe des Objekts speichert, bereitgestellt als RGBA-Array mit Alpha 1. Wird mit der Signatur `CLR1` serialisiert und kopiert beim Laden die Farbe in den buffer `auxColor` des besitzenden Objekts, den der Inspektor verwendet.

| Funktion | Beschreibung |
|---|---|
| `void serializeComponent(std::ostream * file) override` | Schreibt die Signatur `CLR1`, die Version 1, die Blockgröße und die drei RGB-Komponenten als `float`. |
| `void deserializeComponent(std::istream * file) override` | Liest das Format mit Signatur `CLR1`, prüft Version und Größe (setzt einen Fehler im Stream, wenn sie ungültig sind) und überspringt zusätzliche Bytes des Blocks. Ohne Signatur wird zurückgespult und die Farbe mit dem Codec der Szenenbibliothek über `AdaptadorFlujo` gelesen. Meldet in `std::cerr`, wenn der Stream ungültig ist. |
| `Color()` | Erzeugt die Komponente mit schwarzer Farbe und Alpha 1. |
| `void setColor(const color cor)` | Weist die ersten drei Komponenten von `cor` als RGB-Farbe zu und setzt Alpha auf 1. |
| `void setColor(float r,float g,float b)` | Weist die RGB-Farbe zu und setzt Alpha auf 1. |
| `void onLoaded(GameObject & owner) override` | Kopiert nach dem Laden die RGBA-Farbe in das Array `auxColor` des besitzenden Objekts. |
| `const float * getColor() const` | Gibt einen Zeiger auf das interne RGBA-Array aus vier `float` zurück. |

### [`Objetos/Componentes/Render/IMaterial.h`](../../FunshiEngineGL/src/Objetos/Componentes/Render/IMaterial.h)

#### `class IMaterial`

Schreibgeschützte Schnittstelle eines Materials für die Render-Schicht: Umgebungs-, diffuse, spekulare und Emissionsfarbe, Glanz, Pfade der diffusen, spekularen, Normal- und Emissionstextur, UV-Skalierung und -Versatz, Doppelseitigkeit, Transparenzmodus mit Clipping-Schwellenwert und optionale benutzerdefinierte shader. Implementiert von `Material`; die optionalen Eigenschaften haben eine Standardimplementierung.

| Funktion | Beschreibung |
|---|---|
| `virtual ~IMaterial() = default` | Virtueller Standarddestruktor. |
| `virtual const float * getAmbient() const = 0` | Gibt die RGBA-Umgebungsfarbe des Materials zurück. |
| `virtual const float * getDiffuse() const = 0` | Gibt die RGBA-Diffusfarbe des Materials zurück; der Alphakanal ist die Deckkraft. |
| `virtual const float * getSpecular() const = 0` | Gibt die spiegelnde RGBA-Farbe des Materials zurück. |
| `virtual const float * getEmission() const = 0` | Gibt die RGBA-Emissionsfarbe des Materials zurück. |
| `virtual float getShininess() const = 0` | Gibt den Glanzexponenten der Spiegelung (Specular) zurück. |
| `virtual const std::string & getDiffuseMapPath() const = 0` | Gibt den Pfad der Diffustextur zurück; leer, wenn keine vorhanden ist. |
| `virtual const std::string & getSpecularMapPath() const = 0` | Gibt den Pfad der Specular-Textur zurück; leer, wenn keine vorhanden ist. |
| `virtual const std::string & getNormalMapPath() const = 0` | Gibt den Pfad der Normal Map zurück; leer, wenn keine vorhanden ist. |
| `virtual const std::string & getEmissionMapPath() const = 0` | Gibt den Pfad der Emissionstextur zurück; leer, wenn keine vorhanden ist. |
| `virtual bool hasDiffuseMap() const = 0` | Gibt `true` zurück, wenn das Material eine Diffuse-Textur hat. |
| `virtual bool hasSpecularMap() const = 0` | Gibt `true` zurück, wenn das Material eine Specular-Textur hat. |
| `virtual bool hasNormalMap() const = 0` | Gibt `true` zurück, wenn das Material eine Normal Map hat. |
| `virtual bool hasEmissionMap() const = 0` | Gibt `true` zurück, wenn das Material eine Emissionstextur hat. |
| `virtual const float * getUvScale() const` | Gibt die Skalierung der UV-Koordinaten zurück; standardmäßig (1, 1). |
| `virtual const float * getUvOffset() const` | Gibt den Versatz der UV-Koordinaten zurück; standardmäßig (0, 0). |
| `virtual bool esDobleCara() const` | Gibt `true` zurück, wenn die Rückseiten gezeichnet werden sollen, auch wenn das Projekt Rückseiten verwirft; standardmäßig `false`. |
| `virtual ModoTransparencia modoTransparencia() const` | Gibt den Transparenzmodus des Materials zurück; standardmäßig `Opaco`. |
| `virtual float umbralRecorteAlfa() const` | Gibt den im Cutout-Modus verwendeten Alpha-Schwellenwert zurück; standardmäßig 0.5. |
| `virtual const std::string & getShaderFragmentPath() const` | Gibt den Pfad des benutzerdefinierten Fragment-Shaders zurück; standardmäßig leer, was den Standard-Shader für Meshes bedeutet. |
| `virtual const std::string & getShaderVertexPath() const` | Gibt den Pfad des benutzerdefinierten Vertex-Shaders zurück; standardmäßig leer. |
| `virtual bool hasCustomShader() const` | Gibt `true` zurück, wenn das Material einen Pfad für einen benutzerdefinierten Shader definiert, Fragment- oder Vertex-Shader. |
| `virtual std::uint64_t revision() const` | Gibt die Revision des Materialinhalts zurück: Sie ändert sich bei jeder Wertänderung und wiederholt sich weder zwischen Materialien noch zwischen Änderungen, sodass sie einen Inhalt bestimmt. 0 bedeutet, dass das Material keine Revision hat und der Renderer nichts daraus Berechnetes speichert. Standardmäßig 0. |

#### `enum IMaterial::ModoTransparencia`

Transparenzmodus der Oberfläche: `Opaco` ignoriert das Alpha, `RecorteAlfa` verwirft im opaken Durchlauf Fragmente mit Alpha unter dem Schwellenwert, und `Transparente` mischt nach Alpha, von hinten nach vorne sortiert und ohne Tiefe zu schreiben.

### [`Objetos/Componentes/Render/IResolutorMateriales.h`](../../FunshiEngineGL/src/Objetos/Componentes/Render/IResolutorMateriales.h)

#### `class IResolutorMateriales`

Schnittstelle, die entscheidet, welches `IMaterial` jeder Region des Meshes eines Objekts entspricht. Der Renderer fragt sie pro Region ab, ohne zu wissen, ob das Objekt ein einzelnes Material, Materialien pro Region oder keines hat; `ResolvedorMateriales` ist die Implementierung.

| Funktion | Beschreibung |
|---|---|
| `virtual ~IResolutorMateriales() = default` | Virtueller Standarddestruktor. |
| `virtual const IMaterial * materialDeRegion(const GameObject * objeto,const std::string & nombreRegion) const = 0` | Gibt das Material des Bereichs `nombreRegion` des Objekts zurück oder `nullptr`, wenn keines vorhanden ist; in diesem Fall verwendet der Renderer die Farbe des Objekts oder Standardwerte. |

### [`Objetos/Componentes/Render/Material.h`](../../FunshiEngineGL/src/Objetos/Componentes/Render/Material.h)

#### `class Material`

Materialkomponente eines Objekts, die `IMaterial` implementiert: Farben des Beleuchtungsmodells, Glanz, Pfade der vier Texturen, UV-Skalierung und -Versatz, Doppelseitigkeit, Transparenzmodus mit Schwellenwert und Pfade benutzerdefinierter shader. Enthält nur Daten; wird je nach verwendeten Feldern mit den Signaturen `FMtC`, `FMtD` oder `FMtE` serialisiert und liest auch die Formate `FMtA`, `FMtB` und ohne Signatur. Jeder Setter, das Lesen von der Festplatte und der Konstruktor geben ihm eine neue Revision aus einem globalen Zähler.

| Funktion | Beschreibung |
|---|---|
| `void leerPathTextura(std::istream * file,std::string & out)` | Liest einen Pfad, dem seine 32-Bit-Länge vorangestellt ist, und wandelt ihn in einen absoluten Pfad um. Überschreitet die Länge 4096 Bytes, werden diese Bytes übersprungen und der Pfad bleibt leer. |
| `void tocar()` | Weist der Revision einen neuen Wert aus einem globalen atomaren Zähler zu; wird vom Konstruktor, jedem Setter und `deserializeComponent` aufgerufen. |
| `void serializeComponent(std::ostream * file) override` | Schreibt die Signatur (`FMtE`, wenn Transparenz, ein von 0.5 abweichender Schwellenwert oder eigene Shader verwendet werden; `FMtD`, wenn doppelseitig; sonst `FMtC`), die Farben, den Glanz, die vier relativen Texturpfade, die UV-Skalierung und den UV-Versatz sowie je nach Signatur das Flag-Byte und die Transparenz- und Shader-Daten. |
| `void deserializeComponent(std::istream * file) override` | Erkennt die Signatur und liest Farben und Glanz; je nach Format werden die vier Texturen, UV-Skalierung und -Versatz (eine Nullskalierung wird zu 1), Doppelseitigkeit, Transparenz und Shader gelesen oder mit `FMtA` nur die Diffustextur. Ohne Signatur wird zurückgespult und nur Farben und Glanz gelesen. Fehlende Felder bleiben auf Standardwerten. |
| `Material()` | Erzeugt das Material mit Umgebung 0.25, deckendem weißem Diffus, Spekular 0.5, ohne Emission, Glanz 32, UV-Skalierung 1 und Versatz 0. |
| `void setAmbient(float r,float g,float b)` | Weist die RGB-Umgebungsfarbe mit Alpha 1 zu. |
| `void setDiffuse(float r,float g,float b)` | Weist die diffuse RGB-Farbe zu, ohne die Deckkraft zu ändern. |
| `void setDiffuseRgba(float r,float g,float b,float a)` | Weist die diffuse RGB-Farbe und die Deckkraft mittels `setOpacidad` zu. |
| `void setOpacidad(float a)` | Weist das Alpha der diffusen Farbe zu, begrenzt auf [0, 1]; ein nicht endlicher Wert wird in 1 umgewandelt. |
| `float getOpacidad() const` | Gibt die Deckkraft zurück, den Alphakanal der Diffusfarbe. |
| `void setSpecular(float r,float g,float b)` | Weist die spekulare RGB-Farbe mit Alpha 1 zu. |
| `void setEmission(float r,float g,float b)` | Weist die RGB-Emissionsfarbe mit Alpha 1 zu. |
| `void setShininess(float value)` | Weist den Exponenten des spekularen Glanzes zu. |
| `void setUvScale(float u,float v)` | Weist die UV-Skalierung zu; eine Komponente gleich 0 wird durch 1 ersetzt. |
| `void setUvOffset(float u,float v)` | Weist den UV-Versatz zu. |
| `const float * getAmbient() const override` | Gibt die RGBA-Umgebungsfarbe zurück. |
| `const float * getDiffuse() const override` | Gibt die RGBA-Diffusfarbe zurück. |
| `const float * getSpecular() const override` | Gibt die spiegelnde RGBA-Farbe zurück. |
| `const float * getEmission() const override` | Gibt die RGBA-Emissionsfarbe zurück. |
| `float getShininess() const override` | Gibt den Glanzexponenten zurück. |
| `const float * getUvScale() const override` | Gibt die UV-Skalierung des Materials zurück. |
| `const float * getUvOffset() const override` | Gibt den UV-Versatz des Materials zurück. |
| `void setDiffuseMapPath(const std::string & path)` | Weist den Pfad der diffusen Textur zu; ein leerer Pfad entfernt sie. |
| `void setSpecularMapPath(const std::string & path)` | Weist den Pfad der spekularen Textur zu; ein leerer Pfad entfernt sie. |
| `void setNormalMapPath(const std::string & path)` | Weist den Pfad der Normal-Map zu; ein leerer Pfad entfernt sie. |
| `void setEmissionMapPath(const std::string & path)` | Weist den Pfad der Emissionstextur zu; ein leerer Pfad entfernt sie. |
| `const std::string & getDiffuseMapPath() const override` | Gibt den Pfad der Diffustextur zurück. |
| `const std::string & getSpecularMapPath() const override` | Gibt den Pfad der Specular-Textur zurück. |
| `const std::string & getNormalMapPath() const override` | Gibt den Pfad der Normal Map zurück. |
| `const std::string & getEmissionMapPath() const override` | Gibt den Pfad der Emissionstextur zurück. |
| `bool hasDiffuseMap() const override` | Gibt `true` zurück, wenn ein Pfad für die Diffuse-Textur vorhanden ist. |
| `bool hasSpecularMap() const override` | Gibt `true` zurück, wenn ein Pfad für die Specular-Textur vorhanden ist. |
| `bool hasNormalMap() const override` | Gibt `true` zurück, wenn ein Pfad für die Normal Map vorhanden ist. |
| `bool hasEmissionMap() const override` | Gibt `true` zurück, wenn ein Pfad für die Emissionstextur vorhanden ist. |
| `bool esDobleCara() const override` | Gibt `true` zurück, wenn das Material doppelseitig ist. |
| `void setDobleCara(bool valor)` | Gibt an, ob das Material seine Rückseiten zeichnet. |
| `ModoTransparencia modoTransparencia() const override` | Gibt den Transparenzmodus des Materials zurück. |
| `void setModoTransparencia(ModoTransparencia modo)` | Weist den Transparenzmodus zu. |
| `void setModoTransparencia(std::uint8_t modo)` | Weist den Transparenzmodus anhand seines numerischen Wertes zu; Werte größer als 2 werden in `Opaco` umgewandelt. |
| `float umbralRecorteAlfa() const override` | Gibt den Alpha-Cutoff-Schwellenwert zurück. |
| `void setUmbralRecorteAlfa(float umbral)` | Weist den Alpha-Cutoff-Schwellenwert zu, begrenzt auf [0.01, 0.99]; ein nicht endlicher Wert wird in 0.5 umgewandelt. |
| `void setShaderFragmentPath(const std::string & path)` | Weist den Pfad des benutzerdefinierten Fragment-Shaders zu. |
| `void setShaderVertexPath(const std::string & path)` | Weist den Pfad des benutzerdefinierten Vertex-Shaders zu. |
| `const std::string & getShaderFragmentPath() const override` | Gibt den Pfad des benutzerdefinierten Fragment-Shaders zurück. |
| `const std::string & getShaderVertexPath() const override` | Gibt den Pfad des benutzerdefinierten Vertex-Shaders zurück. |
| `std::uint64_t revision() const override` | Gibt die aktuelle Revision des Materialinhalts zurück (nie 0). |

### [`Objetos/Componentes/Render/Material.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Render/Material.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `void escribirPath(std::ostream * file,const std::string & path)` | Schreibt `path` als `uint32_t`-Länge, gefolgt von seinen Bytes, in den Binärstream. |

### [`Objetos/Componentes/Render/Materiales.h`](../../FunshiEngineGL/src/Objetos/Componentes/Render/Materiales.h)

#### `class Materiales`

Komponente für Materialien pro Region: ordnet jeder Region des Meshes, identifiziert durch den Namen, den die Modelldatei deklariert, ein eigenes `Material` zu. Speichert außerdem die im Editor ausgewählte Region und wird mit der Signatur `FMtR` serialisiert.

| Funktion | Beschreibung |
|---|---|
| `void leerRegion(std::istream * file,Region & region)` | Liest den Namen eines Bereichs (überschreitet er 256 Bytes, werden diese Bytes übersprungen und der Bereich bleibt ohne Namen) und lädt dessen Material mit `loadComponent`. |
| `void escribirRegion(std::ostream * file,const Region & region)` | Schreibt die Länge und den Namen der Region, gefolgt von ihrem Material; hat die Region kein Material, wird ein Standardmaterial geschrieben, um das Format beizubehalten. |
| `void serializeComponent(std::ostream * file) override` | Schreibt die Signatur `FMtR`, die Anzahl der Regionen und jede Region mit ihrem Material. |
| `void deserializeComponent(std::istream * file) override` | Leert die Regionen und liest, wenn die Signatur `FMtR` ist, bis zu 1024 Regionen, wobei die ohne Namen verworfen werden. Bei unbekannter Signatur wird der Stream zurückgespult und die Komponente bleibt leer; Probleme werden in `std::cerr` gemeldet. |
| `Materiales()` | Erzeugt die Komponente ohne Regionen und ohne ausgewählte Region. |
| `const std::vector<Region> & regiones() const` | Gibt die Regionen in der Reihenfolge zurück, in der sie hinzugefügt wurden. |
| `std::size_t cantidadRegiones() const` | Gibt die Anzahl der Regionen zurück. |
| `bool agregarRegion(const std::string & nombre)` | Fügt eine Region mit einem Standardmaterial hinzu. Gibt `false` zurück, wenn der Name leer ist oder bereits existiert. |
| `bool quitarRegion(const std::string & nombre)` | Entfernt den Bereich mit diesem Namen und passt die Auswahl an, wenn sie außerhalb des Bereichs liegt. Gibt `false` zurück, wenn er nicht existiert. |
| `const Region * region(const std::string & nombre) const` | Gibt den Bereich mit diesem Namen zurück oder `nullptr`, wenn er nicht existiert. |
| `Region * region(const std::string & nombre)` | Gibt den veränderbaren Bereich mit diesem Namen zurück oder `nullptr`, wenn er nicht existiert. |
| `const Material * materialDe(const std::string & nombre) const` | Gibt das Material des Bereichs mit diesem Namen zurück oder `nullptr`, wenn er nicht existiert. |
| `Material * materialDe(const std::string & nombre)` | Gibt das veränderbare Material des Bereichs mit diesem Namen zurück oder `nullptr`, wenn er nicht existiert. |
| `int sincronizarCon(const std::vector<std::string> & nombres)` | Fügt mit Standardmaterial die fehlenden Regionen aus `nombres` hinzu, ohne die vorhandenen zu entfernen, und gibt zurück, wie viele hinzugefügt wurden. |
| `void setRegionSeleccionada(int indice)` | Weist den Index der Region zu, die im Panel bearbeitet wird. |
| `int regionSeleccionada() const` | Gibt den Index der ausgewählten Region zurück oder -1, wenn keine ausgewählt ist. |

#### `struct Materiales::Region`

Mesh-Region mit ihrem Namen und dem `Material`, das sie besitzt.

### [`Objetos/Componentes/Render/Model.h`](../../FunshiEngineGL/src/Objetos/Componentes/Render/Model.h)

#### `class Model`

Komponente für ein 3D-Modell: speichert den Pfad des Assets und das geladene Mesh, das über den `AssetManager` gemeinsam genutzt wird, wenn dieser injiziert ist, und andernfalls mit Assimp geladen wird. Legt die Zeichenebene, eine Tiefenpriorität von -8 bis 8 und den Impostor-Modus fest und erlaubt eine dynamische Kopie des Meshes, um es zur Laufzeit zu verformen. Wird mit der Signatur `MDL1` serialisiert.

| Funktion | Beschreibung |
|---|---|
| `void cargarMalla()` | Verwirft das aktuelle und das dynamische Mesh und lädt das Mesh des Pfads, aus dem `AssetManager`, falls dieser injiziert ist, andernfalls mit `AssimpMeshLoader`. Löst das Laden eine Ausnahme aus, wird sie in der Diagnose und in `std::cerr` protokolliert und das Modell bleibt ohne Mesh. |
| `void setPath(std::string path)` | Kopiert den Pfad des Assets, gekürzt auf 4095 Zeichen, und lädt das Mesh sofort. |
| `std::string getPath()` | Gibt den Pfad des Modell-Assets zurück. |
| `std::uint8_t capaDibujo() const` | Gibt die Zeichenebene als Ganzzahl zurück: 0 Welt, 1 Vordergrund, 2 3D-Overlay. |
| `void setCapaDibujo(std::uint8_t capa)` | Weist die Zeichenebene zu; Werte größer als 2 werden in 2 umgewandelt. |
| `std::int8_t prioridadRender() const` | Gibt die Render-Priorität von -8 bis 8 zurück; ein höherer Wert wird bei Überlappung davor gezeichnet. |
| `void setPrioridadRender(int prioridad)` | Weist die Render-Priorität zu, begrenzt auf [-8, 8]. |
| `bool esPrimerPlano() const` | Gibt `true` zurück, wenn sich das Modell in der Vordergrundebene befindet. |
| `void setPrimerPlano(bool primerPlano)` | Platziert das Modell auf der Vordergrund- oder auf der Weltebene. |
| `ModoImpostor modoImpostor() const` | Gibt den Impostor-Modus des Modells zurück. |
| `void setModoImpostor(ModoImpostor modo)` | Weist den Impostor-Modus zu. |
| `void setModoImpostor(std::uint8_t modo)` | Weist den Impostor-Modus anhand seines numerischen Wertes zu; Werte größer als 2 werden in `Automatico` umgewandelt. |
| `void setAssetManager(AssetManager * assets)` | Injiziert den Asset-Manager, mit dem die nächsten Ladevorgänge gecachte Meshes teilen. |
| `void setRegistroDiagnosticos(RegistroDiagnosticos * registro)` | Injiziert das Register, in dem Fehler beim Laden von Meshes gemeldet werden. |
| `const Mesh * getMesh() const` | Gibt das aktive Mesh zurück: das dynamische, falls vorhanden, andernfalls das gemeinsam genutzte, oder `nullptr`, wenn kein Mesh geladen ist. |
| `bool esMallaDinamica() const` | Gibt `true` zurück, wenn das Modell eine dynamische Kopie des Meshs verwendet. |
| `bool habilitarMallaDinamica()` | Erstellt eine veränderbare Kopie des gemeinsam genutzten Meshes mit einer neuen Instanzkennung und Geometrierevision 1. Gibt `true` zurück, wenn sie bereits existierte oder erstellt wurde, und `false`, wenn kein Mesh geladen ist. |
| `void asignarMallaDinamica(std::shared_ptr<Mesh> malla)` | Verwendet `malla` als dynamisches Mesh und setzt dessen Geometrierevision auf mindestens 1; mit `nullptr` verwirft sie das dynamische Mesh. |
| `std::size_t cantidadVertices() const` | Gibt die Vertexanzahl des aktiven Meshes zurück oder 0, wenn kein Mesh vorhanden ist. |
| `std::size_t leerVertices(float * salidaXyz,std::size_t maxVertices,std::size_t * cantidadTotal=nullptr) const` | Kopiert in `salidaXyz` die XYZ-Koordinaten von bis zu `maxVertices` Vertices des aktiven Meshes und gibt zurück, wie viele kopiert wurden; wird `cantidadTotal` übergeben, wird dort die Gesamtzahl der Vertices geschrieben. |
| `bool actualizarVerticesDinamicos(const float * xyz,std::size_t cantidadVertices,bool recalcularNormales=true)` | Ersetzt die Positionen des dynamischen Meshes durch die angegebenen XYZ-Werte und erzeugt es bei Bedarf; berechnet optional Normalen und Tangenten neu und erhöht die Geometrierevision. Gibt `false` zurück, wenn die Anzahl nicht übereinstimmt, nicht endliche Werte vorliegen oder kein Mesh vorhanden ist. |
| `const std::vector<vec3> & getVertices() const` | Gibt die Vertices des aktiven Meshes im lokalen Raum zurück oder eine Referenz auf einen statischen leeren Vektor, wenn kein Mesh vorhanden ist. |
| `bool getBoundingBox(vec3 & outMin,vec3 & outMax) const` | Berechnet die lokale Bounding Box des aktiven Meshs in `outMin` und `outMax`. Gibt `false` zurück, wenn kein Mesh vorhanden ist oder sie nicht berechnet werden konnte. |
| `void serializeComponent(std::ostream * fileNamePathContentObject) override` | Schreibt die Signatur `MDL1`, die minimal erforderliche Version (1 bis 4), die Blockgröße und den Pfad relativ zum Projekt, gefolgt von den Bytes für Ebene, Priorität und Impostor nur dann, wenn sie von ihren Standardwerten abweichen. |
| `void deserializeComponent(std::istream * fileNamePathContentObject) override` | Mit der Signatur `MDL1` werden Version und Größe geprüft (setzt einen Fehler im Stream, wenn sie ungültig sind oder der Pfad 4096 Byte überschreitet), der Pfad als absoluter und die optionalen Felder je nach Version gelesen und ans Ende des Blocks gesprungen. Ohne Signatur wird zurückgespult und ein Pfad mit vorangestelltem `size_t` gelesen. |
| `void onLoaded(GameObject & owner) override` | Lädt nach dem Deserialisieren der Komponente das Mesh aus dem Pfad. |

#### `enum Model::CapaDibujo`

3D-Zeichenebene des Modells: `Mundo` (Haupttiefe und -projektion), `PrimerPlano` (leert die Tiefe und verwendet die Vordergrundprojektion) und `Overlay3D` (leert die Tiefe nach dem Vordergrund).

#### `enum Model::ModoImpostor`

Verwendung des Impostors (Billboard mit gebackener Normal-Map) anstelle des Meshes: `Automatico` gemäß der Leistungskonfiguration des Projekts, `Siempre` in jeder Entfernung oder `Nunca`.

### [`Objetos/Componentes/Render/ResolvedorMateriales.h`](../../FunshiEngineGL/src/Objetos/Componentes/Render/ResolvedorMateriales.h)

#### `class ResolvedorMateriales`

Implementierung von `IResolutorMateriales`: gibt für jede Region zuerst das Material dieser Region in der Komponente `Materiales` zurück, dann das einzelne `Material` des Objekts und, wenn keines vorhanden ist, `nullptr`.

| Funktion | Beschreibung |
|---|---|
| `const IMaterial * materialDeRegion(const GameObject * objeto,const std::string & nombreRegion) const override` | Gibt das Material des Bereichs in der Komponente `Materiales` des Objekts zurück oder das einzelne `Material` des Objekts, wenn der Bereich keines hat, oder `nullptr`, wenn das Objekt null ist oder kein Material hat. |

### [`Objetos/Componentes/Render/Skybox.h`](../../FunshiEngineGL/src/Objetos/Componentes/Render/Skybox.h)

#### `class Skybox`

Himmelskomponente: Pfade der sechs Seiten einer Cubemap (+X, -X, +Y, -Y, +Z, -Z), die, wenn sie sichtbar ist, den Himmelsverlauf ersetzt, und ein optionaler atmosphärischer Nebel mit Farbe sowie Start- und Endentfernung, der auf die 3D-Meshes angewendet wird. Verwendet wird die erste sichtbare Skybox der Szene.

| Funktion | Beschreibung |
|---|---|
| `void serializeComponent(std::ostream * file) override` | Schreibt die sechs Pfade der Flächen relativ zum Projekt und die Sichtbarkeit, gefolgt von einem Block mit der Signatur `FSk2` mit dem Nebel: Aktivierung, Farbe, Anfang und Ende. |
| `void deserializeComponent(std::istream * file) override` | Akzeptiert die Signatur `FSk2` am Anfang oder am Ende: liest die sechs Pfade als absolute und die Sichtbarkeit, setzt den Nebel auf Standardwerte zurück und liest seine Daten, wenn die Signatur gefunden wird. |
| `Skybox() = default` | Standardkonstruktor: ohne zugewiesene Seiten, sichtbar und mit deaktiviertem Nebel (Sandfarbe, Beginn 22 und Ende 95). |
| `const std::string & getCaraMasX() const` | Gibt den Pfad der Fläche +X (rechts) der Cubemap zurück. |
| `void setCaraMasX(const std::string & s)` | Weist den Pfad der Fläche +X (rechts) zu. |
| `const std::string & getCaraMenosX() const` | Gibt den Pfad der Fläche -X (links) der Cubemap zurück. |
| `void setCaraMenosX(const std::string & s)` | Weist den Pfad der Fläche -X (links) zu. |
| `const std::string & getCaraMasY() const` | Gibt den Pfad der Fläche +Y (oben) der Cubemap zurück. |
| `void setCaraMasY(const std::string & s)` | Weist den Pfad der Fläche +Y (oben) zu. |
| `const std::string & getCaraMenosY() const` | Gibt den Pfad der Fläche -Y (unten) der Cubemap zurück. |
| `void setCaraMenosY(const std::string & s)` | Weist den Pfad der Fläche -Y (unten) zu. |
| `const std::string & getCaraMasZ() const` | Gibt den Pfad der Fläche +Z (vorne) der Cubemap zurück. |
| `void setCaraMasZ(const std::string & s)` | Weist den Pfad der Fläche +Z (vorne) zu. |
| `const std::string & getCaraMenosZ() const` | Gibt den Pfad der Fläche -Z (hinten) der Cubemap zurück. |
| `void setCaraMenosZ(const std::string & s)` | Weist den Pfad der Fläche -Z (hinten) zu. |
| `bool getVisible() const` | Gibt `true` zurück, wenn die Cubemap gezeichnet werden soll. |
| `void setVisible(bool v)` | Blendet die Cubemap ein oder aus. |
| `bool getFogEnabled() const` | Gibt `true` zurück, wenn der Nebel aktiv ist. |
| `void setFogEnabled(bool v)` | Aktiviert oder deaktiviert den Nebel. |
| `const float * getFogColor() const` | Gibt die RGB-Farbe des Nebels zurück. |
| `void setFogColor(float r,float g,float b)` | Weist die RGB-Farbe des Nebels zu. |
| `float getFogStart() const` | Gibt den Abstand zurück, ab dem der Nebel beginnt. |
| `void setFogStart(float v)` | Weist die Distanz zu, bei der der Nebel beginnt. |
| `float getFogEnd() const` | Gibt den Abstand zurück, ab dem der Nebel vollständig ist. |
| `void setFogEnd(float v)` | Weist die Distanz zu, bei der der Nebel vollständig ist. |

### [`Objetos/Componentes/Render/SpriteRenderer.h`](../../FunshiEngineGL/src/Objetos/Componentes/Render/SpriteRenderer.h)

#### `class SpriteRenderer`

2D-Sprite-Komponente: bearbeitbarer Zustand eines auf das Objekt zentrierten texturierten Quads (Texturpfad, RGBA-Tönung, Größe in Welteinheiten, UV-Region, horizontale Spiegelung und Nearest-Filterung). Wird vom Sprite-Durchlauf des Szenen-Renderers mit der Transformation des Objekts gezeichnet; wird mit der Signatur `FSp2` serialisiert.

| Funktion | Beschreibung |
|---|---|
| `SpriteRenderer()` | Standardkonstruktor: ohne Textur, deckende weiße Tönung, Größe 1x1, vollständige UV-Region, ohne Spiegelung und mit linearer Filterung. |
| `void setRutaTextura(const std::string & ruta)` | Weist den Pfad der Textur des Sprites zu. |
| `const std::string & getRutaTextura() const` | Gibt den Pfad der Textur des Sprites zurück. |
| `const float * getTint() const` | Gibt die RGBA-Tönung zurück; ihr Alpha wird mit dem der Textur multipliziert. |
| `void setTint(float r,float g,float b,float a)` | Weist die RGBA-Tönung des Sprites zu. |
| `const float * getTamano() const` | Gibt Breite und Höhe des Sprites in Welteinheiten zurück. |
| `void setTamano(float ancho,float alto)` | Weist Breite und Höhe des Sprites in Welteinheiten zu. |
| `const float * getUvRect() const` | Gibt den Bereich der Textur (u0, v0, u1, v1) zurück, den das Sprite anzeigt. |
| `void setUvRect(float u0,float v0,float u1,float v1)` | Weist die Region der Textur zu, die das Sprite anzeigt, zum Beispiel einen Frame eines Sprite-Sheets. |
| `bool getFlipX() const` | Gibt `true` zurück, wenn das Sprite horizontal gespiegelt wird. |
| `void setFlipX(bool flip)` | Aktiviert oder deaktiviert die horizontale Spiegelung des Sprites. |
| `bool getFiltroCercano() const` | Gibt `true` zurück, wenn die Textur mit Nearest-Filterung (`GL_NEAREST`) abgetastet wird. |
| `void setFiltroCercano(bool cercano)` | Wählt zwischen Nearest- und linearer Filterung für die Textur. |
| `void serializeComponent(std::ostream * file) override` | Schreibt die Signatur `FSp2`, die Tönung, die Größe, die UV-Region, den Texturpfad relativ zum Projekt und ein Flag-Byte mit der Nearest-Filterung. |
| `void deserializeComponent(std::istream * file) override` | Liest Tönung, Größe und UV-Region; mit Signatur `FSp1` oder `FSp2` wird zusätzlich der Pfad gelesen (in einen absoluten umgewandelt und verworfen, wenn er 4096 Byte überschreitet) und mit `FSp2` die Nearest-Filterung. Ohne Signatur wird zurückgespult und kein Pfad gelesen. |

### [`Objetos/Componentes/Render/SpriteRenderer.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Render/SpriteRenderer.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `void escribirPath(std::ostream * file,const std::string & path)` | Schreibt `path` als `uint32_t`-Länge, gefolgt von seinen Bytes, in den Binärstream. |
| `void leerPath(std::istream * file,std::string & path)` | Liest aus dem Binärstream einen als `uint32_t`-Länge plus Bytes geschriebenen Pfad und wandelt ihn mit `EditorConfig::absolutizarRuta` in einen absoluten Pfad um. Übersteigt die Länge `kMaxSpritePathLength`, wird der Block übersprungen und `path` leer gelassen. |

## Objetos/Componentes/RigidBody

Komponente `RigidBody`, die ein `GameObject` mit der Bullet-Physiksimulation verbindet: Besitzt den auf der Form des `Collider` (und der Kind-Collider ohne eigenen Körper als zusammengesetzte Form) aufgebauten `btRigidBody`, synchronisiert die Pose zwischen Physik und `Transform` und stellt Masse, Schwerkraft, Reibung, Sperren pro Achse, Sensor, Ebenen, CCD und Impulse bereit. Enthält die binäre Serialisierung ihres Zustands.

### [`Objetos/Componentes/RigidBody/RigidBody.h`](../../FunshiEngineGL/src/Objetos/Componentes/RigidBody/RigidBody.h)

#### `class RigidBody`

Physikkörper-Komponente, die ihren `btRigidBody`, ihren `btDefaultMotionState` und, falls es Kind-Collider ohne Körper gibt, eine `btCompoundShape` besitzt; die Basisform stellt der zugehörige `Collider` bereit. Synchronisiert die Pose in beide Richtungen mit dem `Transform`, wendet Masse, Schwerkraft pro Körper, Reibung, Achsensperren, Sensor, Kollisionsebene, CCD und Ruhezustand an und bietet Impulse und Geschwindigkeiten für Skripte.

| Funktion | Beschreibung |
|---|---|
| `void serializeComponent(std::ostream * fileNamePathContentObject) override` | Schreibt die Marke der Komponente, die Formatrevision (4, wenn Ebene, CCD oder Ruhezustand von ihren Standardwerten abweichen, sonst 3), Aktivzustand, Masse, Position, Rotation, Schwerkraft, Reibung, Sperren pro Achse, Sensor und in Revision 4 Ebene, CCD und Ruhezustand. |
| `void deserializeComponent(std::istream * fileNamePathContentObject) override` | Liest den Zustand mit `leerEstado` und erstellt anschließend den Physikkörper mit `createRigidBody` neu. |
| `void leerEstado(std::istream * fileNamePathContentObject)` | Liest den gespeicherten Zustand: mit der Markierung der Komponente werden die Felder gemäß der Formatrevision (1 bis 4) interpretiert, wobei für fehlende Felder Standardwerte gelten und Ebene und CCD begrenzt werden; ohne Markierung wird zurückgespult und nur Masse, Position und Rotation gelesen. Setzt `failbit`, wenn die Revision unbekannt ist. |
| `void aplicarPropiedades()` | Wendet auf den `btRigidBody` die Reibung, die linearen und angularen Faktoren gemäß den Sperren, das Kennzeichen für fehlende Kontaktreaktion bei Sensoren, die CCD-Parameter, den Ruhemodus (je nach Körper und Projektkonfiguration) und die skalierte oder auf null gesetzte Schwerkraft an. |
| `RigidBody(Collider * collider,float mass)` | Speichert den Collider und die Masse, initialisiert die Pose im Ursprung mit Identitätsrotation und erzeugt den Physikkörper mit `createRigidBody`. |
| `~RigidBody()` | Standarddestruktor: gibt den eigenen `btRigidBody`, den Motion State und die zusammengesetzte Form frei. |
| `void createRigidBody()` | Verwirft den vorherigen Körper und erstellt, falls ein Collider mit Form vorhanden ist, einen `btRigidBody` in der globalen Pose des Colliders mit dessen Skalierung, wobei die Kind-Collider ohne eigenen Körper in einer `btCompoundShape` gruppiert werden. Berechnet die Trägheit mit der effektiven Masse, registriert sich als Benutzerzeiger, deaktiviert die Simulation, wenn er nicht aktiv ist, und wendet seine Eigenschaften an. |
| `void detachCollider()` | Löst die Zuordnung zum Collider und zerstört den Physikkörper, wodurch die Komponente inaktiv bleibt. Muss aufgerufen werden, nachdem der Körper bereits aus der Physikwelt entfernt wurde. |
| `void setCollider(Collider * nuevoCollider)` | Ersetzt den zugeordneten Collider, invalidiert die letzte Synchronisation und erstellt den physischen Körper neu. Muss aufgerufen werden, während sich der Körper außerhalb der Physikwelt befindet. |
| `void syncPhysicsToGameObject()` | Kopiert die simulierte Pose auf das Objekt: Ohne Elternobjekt wird die Position in den Collider geschrieben; mit Elternobjekt wird die globale Pose des Besitzers aus dem Körper und dem lokalen Versatz des Colliders rekonstruiert, und nur Position und Rotation werden geschrieben. Überspringt die Berechnung, wenn sich nichts geändert hat, und behält den `Transform` bei, wenn das Ergebnis nicht endlich ist. |
| `void syncGameObjectToPhysics(bool restablecerVelocidades=true)` | Überträgt die aktuelle globale Pose und Skalierung des Colliders auf den physischen Körper, nur wenn sie sich geändert haben oder `restablecerVelocidades` angefordert wird (was zusätzlich die Geschwindigkeiten auf null setzt). Aktualisiert die zusammengesetzten Formen, aktiviert oder pausiert den Körper je nach seinem Zustand und markiert die AABB als veraltet. |
| `bool estaActivo() const` | Gibt den eigenen Aktiv-Indikator der Komponente zurück. |
| `void setActivo(bool activo)` | Ändert den Aktiv-Indikator; bleibt die Simulation aktiv, wird der Körper reaktiviert und vom Objekt aus synchronisiert, andernfalls wird sie angehalten und die Geschwindigkeiten werden auf null gesetzt. |
| `void setDuenoActivo(bool activo)` | Registriert, ob das besitzende `GameObject` in der Hierarchie aktiv ist; je nach resultierendem Zustand wird der Körper reaktiviert und synchronisiert oder die Simulation angehalten und die Geschwindigkeiten aufgehoben. |
| `bool estaSimulacionActiva() const` | Gibt `true` zurück, wenn die Komponente und ihr Besitzer aktiv sind. |
| `bool fijarVelocidadHorizontal(float x,float z)` | Weist die X- und Z-Komponente der linearen Geschwindigkeit unter Beibehaltung von Y zu und aktiviert den Körper. Gibt nur dann `false` zurück, wenn kein Körper vorhanden ist; ist die Simulation inaktiv oder sind die Werte nicht endlich, wird nichts geändert und `true` zurückgegeben. |
| `bool saltar(float velocidad)` | Steht der Körper auf dem Boden, wird die vertikale Geschwindigkeit zugewiesen, der Körper aktiviert und markiert, dass er den Boden verlassen hat. Gibt `false` zurück, wenn kein Körper vorhanden ist, die Simulation inaktiv ist, er nicht auf dem Boden steht oder der Wert nicht endlich ist. |
| `bool aplicarImpulso(float x,float y,float z)` | Wendet einen Impuls im Massenschwerpunkt an und aktiviert den Körper. Gibt `false` zurück, wenn kein Körper vorhanden ist, die Simulation inaktiv ist, die effektive Masse nicht positiv ist oder ein Wert nicht endlich ist. |
| `bool aplicarImpulsoEnPunto(float ix,float iy,float iz,float px,float py,float pz)` | Wendet den Impuls (`ix`, `iy`, `iz`) am Weltpunkt (`px`, `py`, `pz`) an, wodurch auch eine Rotation entsteht, und aktiviert den Körper. Gibt unter denselben Bedingungen wie `aplicarImpulso` `false` zurück. |
| `bool aplicarTorque(float x,float y,float z)` | Wendet einen Drehmomentimpuls an und aktiviert den Körper. Gibt `false` zurück, wenn kein Körper vorhanden ist, die Simulation inaktiv ist, die effektive Masse nicht positiv ist oder ein Wert nicht endlich ist. |
| `bool fijarVelocidadLineal(float x,float y,float z)` | Weist die lineare Geschwindigkeit zu und aktiviert den Körper. Gibt `false` zurück, wenn kein aktiver dynamischer Körper vorhanden ist oder ein Wert nicht endlich ist. |
| `bool obtenerVelocidadLineal(float * outX,float * outY,float * outZ) const` | Schreibt die lineare Geschwindigkeit in die nicht-null Zeiger. Gibt `false` zurück, wenn kein Körper vorhanden ist. |
| `bool fijarVelocidadAngular(float x,float y,float z)` | Weist die Winkelgeschwindigkeit zu und aktiviert den Körper. Gibt `false` zurück, wenn kein aktiver dynamischer Körper vorhanden ist oder ein Wert nicht endlich ist. |
| `bool obtenerVelocidadAngular(float * outX,float * outY,float * outZ) const` | Schreibt die Winkelgeschwindigkeit in die nicht-null Zeiger. Gibt `false` zurück, wenn kein Körper vorhanden ist. |
| `void actualizarEstadoSuelo(bool apoyado)` | Registriert, ob der Körper auf dem Boden aufliegt, eine Bedingung, die `saltar` verwendet. |
| `float masa() const` | Gibt die konfigurierte Masse zurück (0 bedeutet statisch). |
| `float masaEfectiva() const` | Gibt die Masse zurück, mit der simuliert wird: 0, wenn der Collider nur statisch sein kann (zum Beispiel ein Terrain), andernfalls die konfigurierte Masse. |
| `bool fijarMasa(float masa)` | Weist die Masse zu (negative Werte werden als 0 übernommen), berechnet die Trägheit und den Indikator für statische Objekte des Körpers neu und aktiviert ihn. Gibt `false` zurück, wenn der Wert nicht endlich ist. |
| `bool usaGravedad() const` | Gibt `true` zurück, wenn der Körper durch die Schwerkraft der Welt beschleunigt wird. |
| `void fijarUsoGravedad(bool usar)` | Aktiviert oder deaktiviert die Schwerkraft für diesen Körper und wendet die Eigenschaften an. |
| `float escalaGravedad() const` | Gibt den Faktor zurück, mit dem die Schwerkraft der Welt für diesen Körper multipliziert wird. |
| `bool fijarEscalaGravedad(float escala)` | Weist den Schwerkraftfaktor zu und wendet die Eigenschaften an. Gibt `false` zurück, wenn der Wert nicht endlich ist. |
| `float friccion() const` | Gibt die Kontaktreibung zurück (0 gleitet). |
| `bool fijarFriccion(float friccion)` | Weist die Kontaktreibung zu (negative Werte werden als 0 übernommen) und wendet die Eigenschaften an. Gibt `false` zurück, wenn der Wert nicht endlich ist. |
| `bool posicionCongelada(int eje) const` | Gibt `true` zurück, wenn die Translation auf der angegebenen Achse (0 = X, 1 = Y, 2 = Z) gesperrt ist; `false` für Achsen außerhalb des Bereichs. |
| `void fijarFreezePosicion(bool x,bool y,bool z)` | Sperrt oder gibt die Translation auf jeder Achse frei und wendet die Eigenschaften an. |
| `bool rotacionCongelada(int eje) const` | Gibt `true` zurück, wenn die Rotation um die angegebene Achse gesperrt ist; `false` für Achsen außerhalb des Bereichs. |
| `void fijarFreezeRotacion(bool x,bool y,bool z)` | Sperrt oder gibt die Rotation um jede Achse frei und wendet die Eigenschaften an. |
| `void fijarRestricciones2D()` | Beschränkt den Körper auf die XY-Ebene, indem die Translation in Z und die Rotation in X und Y gesperrt werden, ohne die übrigen Sperren aufzuheben, und wendet die Eigenschaften an. |
| `bool esSensor() const` | Gibt `true` zurück, wenn der Körper ein Sensor ist, der Kontakte ohne physikalische Reaktion erkennt. |
| `void fijarSensor(bool esSensor)` | Macht den Körper zum Sensor oder zum festen Körper und wendet die Eigenschaften an. |
| `int capaColision() const` | Gibt die Kollisionsebene des Körpers zurück (0 bis 31). |
| `void fijarCapaColision(int nuevaCapa)` | Weist die auf 0..31 begrenzte Kollisionsebene zu und erhöht, wenn sie sich geändert hat, den globalen Revisionszähler der Ebenen, damit die Welt die Paare erneut filtert. |
| `int modoCcd() const` | Gibt den Modus der kontinuierlichen Kollisionserkennung zurück (0, 1 oder 2). |
| `void fijarModoCcd(int modo)` | Weist den auf 0..2 begrenzten CCD-Modus zu und wendet die Eigenschaften an. |
| `bool puedeDormirCuerpo() const` | Gibt `true` zurück, wenn der Körper in den Ruhezustand übergehen kann, sobald er stillsteht. |
| `void fijarPuedeDormir(bool puede)` | Erlaubt oder verhindert, dass der Körper in den Ruhezustand übergeht, und wendet die Eigenschaften an. |
| `static std::uint64_t revisionCapas()` | Gibt den globalen Zähler zurück, der jedes Mal erhöht wird, wenn ein Körper seine Kollisionsebene wechselt. |
| `void aplicarGravedadMundo(float x,float y,float z)` | Speichert die endlichen Komponenten der vom Backend empfangenen Weltschwerkraft und wendet die Eigenschaften des Körpers an. |
| `btRigidBody * getRigidBody()` | Gibt den eigenen `btRigidBody` zurück oder `nullptr`, wenn kein Körper vorhanden ist. |
| `Collider * getCollider() const` | Gibt den zugeordneten Collider zurück oder `nullptr`. |
| `bool esCompuesto() const` | Gibt `true` zurück, wenn der Körper eine zusammengesetzte Form mit mehr als einem Collider verwendet. |
| `Collider * colliderDeSubShape(int indice) const` | Gibt den Collider der Teilform mit dem Index `indice` der zusammengesetzten Form zurück oder den Haupt-Collider, wenn der Index ungültig ist. |
| `void actualizarSubShapesCompuestas()` | Berechnet Skalierung und relative Transformation jedes Kind-Colliders der zusammengesetzten Form relativ zum Körper neu und aktualisiert die geänderten; hat sich einer geändert, berechnet sie die lokale AABB neu und markiert sie als veraltet. |
| `bool consumirAabbSucia()` | Gibt zurück, ob die AABB des Körpers in der Broadphase veraltet ist, und löscht die Markierung. |

#### `struct RigidBody::UltimaSincronizacion`

Daten des letzten Schreibvorgangs von `syncPhysicsToGameObject`: Matrix des Körpers, Versatz des Colliders und in den Besitzer geschriebene Pose, die verwendet werden, um die Neuberechnung auszulassen, wenn sich nichts geändert hat.

#### `enum RigidBody::ModoCcd`

Modus der kontinuierlichen Kollisionserkennung: `CcdApagado`, `CcdSiempre` oder `CcdAutomatico` (nur wenn die Verschiebung pro Schritt einen halben Radius überschreitet).

### [`Objetos/Componentes/RigidBody/RigidBody.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/RigidBody/RigidBody.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `btTransform transformGlobalABullet(Transform & gt)` | Wandelt die Translation und die Achsen-Winkel-Rotation (in Grad) eines globalen `Transform` in einen `btTransform` um; verwendet die Y-Achse, wenn die Rotationsachse nahezu null ist. |
| `void recolectarCollidersHijosSinCuerpo(Entity * nodo,Collider * excluir,std::vector<Collider * > & salida)` | Durchläuft rekursiv die Kinder von `nodo` und fügt `salida` die `Collider` mit Kollisionsform der Kinder hinzu, die keinen eigenen `RigidBody` haben, unter Ausschluss von `excluir`. |
| `std::uint64_t & contadorCapas()` | Gibt eine Referenz auf den statischen Zähler der Kollisionsebenenänderungen zurück. |

### [`Objetos/Componentes/RigidBody/RigidBodyDetalle.h`](../../FunshiEngineGL/src/Objetos/Componentes/RigidBody/RigidBodyDetalle.h)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `static void bulletWorldToMatrices(const btTransform & t,glm::vec3 & pos,glm::quat & rot)` | Extrahiert aus einer `btTransform` die Position als `glm::vec3` und die Rotation als `glm::quat`. |

## Objetos/Componentes/Scripting

Komponente `Script`, die einem `GameObject` ein in C++, Java, Rust oder Kotlin geschriebenes Benutzerverhalten zuordnet. Koordiniert mit `ScriptRuntime` die Kompilierung, das Hot-Loading und den Lebenszyklus des Verhaltens (Start, Aktivierung, Aktualisierung, Kontakte, Stopp) und serialisiert den Pfad der Quelle zusammen mit den Werten und Metadaten ihrer `SerializeField`-Felder.

### [`Objetos/Componentes/Scripting/Script.h`](../../FunshiEngineGL/src/Objetos/Componentes/Scripting/Script.h)

#### `class Script`

Komponente für benutzerdefiniertes Verhalten. Verweist auf eine Quelldatei (`.cpp`, `.java`, `.rs` oder `.kt`), die das entsprechende Backend kompiliert und per Hot-Reloading lädt, führt den Zyklus `onStart`/`onEnable`/`onUpdate`/`onDisable`/`onStop` und die Kontaktbenachrichtigungen aus, lädt bei Änderung des Quelltexts neu und speichert die reflektierten Felder (`SerializeField`), die der Inspektor bearbeitet.

| Funktion | Beschreibung |
|---|---|
| `~Script()` | Ruft `liberarComportamiento` auf: entlädt das geladene Verhalten, ohne `onStop` aufzurufen. |
| `void extraerValores()` | Ist das Verhalten gültig, werden die gespeicherten Werte durch die der laufenden Instanz ersetzt. |
| `bool cargarActual(std::string & error)` | Kompiliert und lädt den zugewiesenen Quelltext über `ScriptRuntime::compilarYCargar`. Gibt `false` zurück und schreibt den Grund in `error`, wenn kein Quelltext zugewiesen ist oder das Laden fehlschlägt. |
| `bool cambioFuenteConThrottle() const` | Gibt `true` zurück, wenn sich der Quelltext seit dem letzten Laden geändert hat, wobei `ScriptRuntime` höchstens alle 500 ms abgefragt wird; stets `false`, wenn es nicht geladen ist, vorkompiliert ist oder das Hot-Reloading deaktiviert ist. |
| `void serializeComponent(std::ostream * fileNamePathContentObject) override` | Schreibt die magische Zahl und die Version, den Pfad der Quelle relativ zur Asset-Wurzel, den Klassennamen, die Werte von `SerializeField` (aus der Instanz entnommen, falls im Spiel), den Namen der Komponente und die Metadaten der Felder. |
| `void deserializeComponent(std::istream * fileNamePathContentObject) override` | Liest die Komponente unter Prüfung der Längen: mit magischer Zahl den absolut gemachten Pfad, die Klasse, die Werte, den Namen und die Metadaten je nach Version; ohne sie nur Pfad und Klasse über `setDllPath`. Bei ungültigen Daten wird im Stream `failbit` gesetzt, und am Ende wird das Verhalten entladen, damit es neu geladen wird. |
| `Script() = default` | Standardkonstruktor: ohne zugewiesenen Quelltext und ohne geladenes Verhalten. |
| `Script(const Script &) = delete` | Gelöschter Kopierkonstruktor: `Script` kann nicht kopiert werden. |
| `Script & operator =(const Script &) = delete` | Gelöschter Kopierzuweisungsoperator: `Script` kann nicht kopiert werden. |
| `void setDllPath(std::string dllPath)` | Weist den Pfad der Quelle zu, leitet den Klassennamen aus dem Dateinamen ab (oder speichert eine Formatmeldung, wenn die Endung ungültig ist), gibt das vorherige Verhalten frei und setzt den Lade-, Start- und Fehlerzustand zurück. |
| `void setRegistroDiagnosticos(RegistroDiagnosticos * registro)` | Setzt das Diagnoseregister, in dem Ladefehler gemeldet werden; `nullptr` verwendet das globale. |
| `std::string getPath() const` | Gibt eine Kopie des Pfads des zugewiesenen Quelltexts zurück. |
| `const std::string & getNameClass() const` | Gibt den aus dem Quelltext abgeleiteten Klassennamen zurück. |
| `const std::string & getNombreComponente() const` | Gibt den benutzerdefinierten Namen der Komponente zurück (leer, wenn keiner vorhanden ist). |
| `void setNombreComponente(std::string nombre)` | Setzt den benutzerdefinierten Namen der Komponente. |
| `std::string nombreParaMostrar() const` | Gibt den benutzerdefinierten Namen zurück oder, wenn keiner vorhanden ist, den Klassennamen oder `"Script"`, wenn beide leer sind. |
| `void iniciarSiNecesario(GameObject * owner)` | Ist eine Quelle vorhanden, das Laden nicht aufgeschoben und noch nicht gestartet, wird das Verhalten geladen, falls es fehlt, die gespeicherten Werte werden injiziert, `onStart` und, wenn das Objekt in der Hierarchie aktiv ist, `onEnable` aufgerufen; ein etwaiger Ausführungsfehler wird gespeichert. |
| `void sincronizarEstadoActivo(GameObject * owner)` | Hat sich während des Spiels der Aktivzustand des Objekts in der Hierarchie geändert, wird entsprechend `onEnable` oder `onDisable` aufgerufen. |
| `void actualizar(GameObject * owner,float deltaTime)` | Zyklus pro Frame: lädt das Verhalten, falls es fehlt (außer bei aufgeschobenem Laden), lädt es neu, wenn sich der Quelltext geändert hat, startet es beim ersten Mal (Einspeisen der Werte, `onStart` und `onEnable`) und ruft `onUpdate` mit `deltaTime` auf. Tut nichts ohne Quelltext oder wenn das Verhalten fehlgeschlagen ist. |
| `void detener(GameObject * owner)` | War es gestartet, wird `onDisable` (falls es aktiv war) und `onStop` aufgerufen, das Skript als angehalten markiert und die letzten Werte der Instanz für den Inspektor beibehalten. |
| `void notificarContacto(GameObject * owner,Collider * propio,Collider * otro,TipoContacto tipo)` | Ist das Skript gestartet und geladen, wird der Kontakt zwischen dem eigenen und dem anderen Collider mit seiner Phase an das Verhalten weitergeleitet. |
| `void recargar(GameObject * owner)` | Erzwingt die Neukompilierung: befand es sich im Spiel, werden die Werte beibehalten und `onDisable` und `onStop` aufgerufen; das Verhalten wird entladen und erneut geladen, ohne es zu starten. |
| `void cargarSiNecesario()` | Kompiliert und lädt den Quelltext ein einziges Mal, ohne `onStart` aufzurufen: protokolliert bei einem Fehlschlag `SCRIPT_LOAD_FAILED` in der Diagnose, verbindet die Diensttabelle mit einer C++-Instanz, ordnet die gespeicherten Werte nach Namen den Feldern des Skripts zu und injiziert sie in die Instanz. |
| `void liberarComportamiento()` | Ist ein Verhalten geladen, werden die Metadaten seiner Felder gespeichert, es wird ohne Aufruf von `onStop` entladen (wobei Backend und globale Referenzen freigegeben werden) und die Indikatoren für Laden, Start, Aktivität und Aufschub werden zurückgesetzt. |
| `bool necesitaCompilar() const` | Gibt `true` zurück, wenn eine Quelle zugewiesen ist und noch nicht geladen wurde oder sich die Quelle geändert hat. |
| `bool listoEnCache() const` | Gibt `true` zurück, wenn für die aktuelle Quelldatei und Klasse ein gültiges kompiliertes Artefakt existiert. |
| `bool aplicarCarga(GameObject * owner)` | Führt das fehlende Laden aus oder lädt neu, falls sich der Quelltext geändert hat; wird von der Kompilierwarteschlange der Spielszene verwendet. Gibt zurück, ob das Verhalten gültig ist. |
| `void setAplazarCarga(bool aplazar)` | Gibt an, ob das Laden in die Kompilierwarteschlange der Szene verschoben ist; solange dies der Fall ist, kompilieren `actualizar` und `iniciarSiNecesario` nicht. |
| `bool getAplazarCarga() const` | Gibt zurück, ob das Laden auf die Kompilierungswarteschlange verschoben ist. |
| `const std::string & rutaFuente() const` | Gibt eine Referenz auf den Pfad der zugewiesenen Quelle zurück. |
| `const std::vector<ReflejoScripts::DefCampo> & obtenerCampos() const` | Gibt die Definitionen der reflektierten Felder zurück, die der Inspector anzeigt. |
| `std::vector<ReflejoScripts::ValorCampo> & obtenerValores()` | Gibt eine veränderbare Referenz auf die Werte der reflektierten Felder zurück. |
| `const std::vector<ReflejoScripts::ValorCampo> & obtenerValores() const` | Gibt eine konstante Referenz auf die Werte der reflektierten Felder zurück. |
| `void escribirCampo(int indice,const ReflejoScripts::ValorCampo & valor)` | Ersetzt den Wert des Felds `indice` (ignoriert Indizes außerhalb des Bereichs) und injiziert, wenn eine gültige Instanz vorhanden ist, alle Werte erneut in sie. |
| `bool estaCargado() const` | Gibt `true` zurück, wenn das Verhalten geladen und gültig ist. |
| `bool estaEnPlay() const` | Gibt `true` zurück, wenn `onStart` bereits aufgerufen wurde und das Skript nicht angehalten wurde. |
| `std::string ultimoError() const` | Gibt die letzte Fehlermeldung beim Laden oder Ausführen zurück. |

### [`Objetos/Componentes/Scripting/ScriptDetalle.h`](../../FunshiEngineGL/src/Objetos/Componentes/Scripting/ScriptDetalle.h)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `ReflejoScripts::DefCampo metadatosCampo(const ReflejoScripts::DefCampo & campo)` | Gibt eine Kopie der Felddefinition zurück, die nur Name, Typ-Tag, Komponententyp und Unterfelder enthält, rekursiv kopiert. |
| `std::vector<ReflejoScripts::DefCampo> metadatosCampos(const std::vector<ReflejoScripts::DefCampo> & campos)` | Wendet `metadatosCampo` auf jede Definition an und gibt den resultierenden Vektor zurück. |

### [`Objetos/Componentes/Scripting/ScriptSerializacion.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Scripting/ScriptSerializacion.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `std::vector<ReflejoScripts::DefCampo> metadatosDesdeValores(const std::vector<ReflejoScripts::ValorCampo> & valores)` | Rekonstruiert die Felddefinitionen (Name, Tag und Unterfelder) aus einem Wertebaum; bei wiederholten Gruppen wird die Struktur des ersten Elements übernommen. |
| `void guardarMetadatos(std::ostream & archivo,const std::vector<ReflejoScripts::DefCampo> & campos)` | Schreibt binär die Anzahl der Felder und für jedes Feld den Namen, das Typ-Tag und rekursiv seine Unterfelder. |
| `std::vector<ReflejoScripts::DefCampo> cargarMetadatos(std::istream & archivo,unsigned profundidad=0)` | Liest rekursiv die von `guardarMetadatos` geschriebenen Definitionen und prüft dabei Anzahlen, Längen, Bezeichnungen und maximale Tiefe; bei ungültigen Daten wird `failbit` gesetzt und ein leerer Vektor zurückgegeben. |

## Objetos/Componentes/Sombras

Komponente `Sombras`, die die Einstellungen des von einem Licht geworfenen Schattens speichert. Sie wird an dasselbe Objekt wie das Licht angehängt, und der Renderer fragt sie ab, um den Schattendurchlauf zu konfigurieren; begrenzt jede Einstellung auf einen gültigen Bereich und wird mit einer eigenen Formatmarke serialisiert.

### [`Objetos/Componentes/Sombras/Sombras.h`](../../FunshiEngineGL/src/Objetos/Componentes/Sombras/Sombras.h)

#### `class Sombras`

Komponente, die die Schatteneinstellungen des Lichts desselben Objekts speichert: ob er aktiviert ist, die Auflösung der Shadow-Map (Zweierpotenz), der Bias in Welteinheiten, die Stärke der Verdunkelung, der Radius des orthografischen Frustums und die maximale Entfernung der Schattenwerfer. Der Renderer sucht diese Komponente beim Besitzer jedes Lichts, um diese Werte zu lesen.

| Funktion | Beschreibung |
|---|---|
| `void serializeComponent(std::ostream * file) override` | Schreibt eine Formatmarke, die Formatversionsnummer (2) und die sechs Schatteneinstellungen binär in den Stream. Tut nichts, wenn der Stream ungültig ist. |
| `void deserializeComponent(std::istream * file) override` | Liest die Schatteneinstellungen aus dem Stream; erscheint die Formatmarkierung nicht oder ist die gelesene Version kleiner als 2, übernimmt der Bias `kSesgoPorDefecto`. Begrenzt alle Werte mit den Settern und meldet, wenn der Stream ungültig ist, dies über `std::cerr`, ohne die Komponente zu ändern. |
| `Sombras()` | Standardkonstruktor: Schatten aktiviert, Auflösung 1024, Bias `kSesgoPorDefecto`, Stärke 1, Radius 20 und Entfernung 60. |
| `bool estaActivado() const` | Gibt an, ob das Licht Schatten wirft. |
| `void setActivado(bool valor)` | Aktiviert oder deaktiviert den Schattenwurf, ohne die übrigen Einstellungen zu ändern. |
| `int getResolucion() const` | Gibt die Seitenlänge der Shadow Map in Pixeln zurück. |
| `void setResolucion(int valor)` | Setzt die Auflösung der Shadow-Map, begrenzt auf 256 bis 4096 und abgerundet auf die nächste Zweierpotenz. |
| `float getSesgo() const` | Gibt den Tiefenversatz (Depth Bias) in Welteinheiten zurück. |
| `void setSesgo(float valor)` | Setzt den Bias, begrenzt auf 0 bis `kSesgoMaximo` (2). |
| `float getFuerza() const` | Gibt die Stärke des Schattens zurück, zwischen 0 (keine Wirkung) und 1 (voller Schatten). |
| `void setFuerza(float valor)` | Setzt die Schattenstärke, begrenzt auf 0 bis 1. |
| `float getRadio() const` | Gibt die halbe Seitenlänge des orthografischen Frustums des Lichts zurück. |
| `void setRadio(float valor)` | Setzt die halbe Seitenlänge des orthografischen Frustums, begrenzt auf 0,5 bis 1000. |
| `float getDistancia() const` | Gibt den maximalen Abstand vom Licht zurück, bis zu dem Schattenwerfer gezeichnet werden. |
| `void setDistancia(float valor)` | Setzt die maximale Schattendistanz, begrenzt auf 1 bis 5000. |

## Objetos/Componentes/Terreno

Heightmap-Terrainkomponente und Bearbeitungswerkzeuge. `Terreno` verwaltet die Daten der `.ftern`-Datei (Höhen, ebenenweise Bemalung und Löcher), die Texturebenen und ein Register der geänderten Regionen pro Map; `PincelTerreno` und `TrazoTerreno` modellieren, bemalen und durchlöchern das Terrain und erzeugen Patches für Rückgängig und Wiederherstellen.

### [`Objetos/Componentes/Terreno/PincelTerreno.h`](../../FunshiEngineGL/src/Objetos/Componentes/Terreno/PincelTerreno.h)

#### `enum ModoPincelTerreno`

Modus des Terrainpinsels: `Subir`, `Bajar`, `Fijar` (bringt auf eine Höhe), `Suavizar`, `Pintar` (erhöht das Gewicht einer Schicht), `Hueco` (durchbricht) und `Tapar` (schließt Löcher).

#### `struct OpcionesPincelTerreno`

Optionen des Terrainpinsels: Modus, Radius in lokalen Einheiten, Stärke (0–1), Härte (0 weicher Rand, 1 gleichmäßige Scheibe), Zielhöhe von `Fijar` und zu malende Schicht.

#### `struct ToquePincelTerreno`

Von einem Pinseldurchgang in jeder Map geänderte Regionen: Höhen, Bemalung und Löcher.

| Funktion | Beschreibung |
|---|---|
| `bool vacio() const` | Gibt `true` zurück, wenn die Berührung keine Map geändert hat. |

#### `struct ParcheMapa`

Kopie der geänderten Region einer Terrain-Map für Rückgängig und Wiederholen: betroffenes Rechteck, Zeilenbreite der Map, Kanäle pro Zelle und der Inhalt dieser Region vor und nach der Änderung.

| Funktion | Beschreibung |
|---|---|
| `bool vacio() const` | Gibt `true` zurück, wenn das gespeicherte Rechteck leer ist. |

#### `struct ParcheTerreno`

Vollständiger Eintrag eines Pinselstrichs: Auflösung des Terrains, für die er gilt, und je ein `ParcheMapa` für Höhen, für Bemalung und für Löcher. Wird zum Rückgängigmachen und Wiederholen von Strichen verwendet.

| Funktion | Beschreibung |
|---|---|
| `bool vacio() const` | Gibt `true` zurück, wenn die drei Patches leer sind. |
| `std::size_t bytes() const` | Gibt die von den Daten vor und nach ihren drei `ParcheMapa` belegten Bytes zurück. |

#### `class TrazoTerreno`

Pinselstrich auf einem Terrain vom Drücken bis zum Loslassen. Kopiert jede Map, wenn der Strich sie zum ersten Mal ändert, akkumuliert die berührten Regionen und erzeugt am Ende einen `ParcheTerreno` zum Rückgängigmachen.

| Funktion | Beschreibung |
|---|---|
| `bool activo() const` | Gibt `true` zurück, wenn ein Strich läuft. |
| `void empezar(const Terreno & terreno)` | Beginnt einen Strich unter Verwerfung des vorherigen; er bleibt nur aktiv, wenn das Terrain Daten hat, und registriert dessen Auflösung. |
| `ToquePincelTerreno aplicar(Terreno & terreno,const OpcionesPincelTerreno & opciones,float x,float z,float dt)` | Wendet innerhalb des Strichs einen Pinseldurchgang an, wobei die betroffene Map beim ersten Mal zuvor kopiert und die berührten Regionen akkumuliert werden. Bricht den Strich ab und gibt eine leere Berührung zurück, wenn die Terraindaten während des Strichs ihre Auflösung oder ihre Kanäle geändert haben. |
| `ParcheTerreno terminar(const Terreno & terreno)` | Beendet den Strich und gibt einen `ParcheTerreno` mit dem Zustand vor und nach den berührten Regionen in jeder kopierten Map zurück; gibt ihn leer zurück, wenn der Strich nicht aktiv war oder das Terrain seine Auflösung geändert hat. Hinterlässt den Strich stets abgebrochen. |
| `void cancelar()` | Bricht den Strich ab und gibt die Kopien der Maps und die akkumulierten Regionen frei. |
| `const std::vector<std::uint16_t> * alturasIniciales() const` | Gibt die Höhen des Terrains zu Beginn des Strichs zurück oder `nullptr`, wenn der Strich nicht aktiv ist oder noch keine Höhen geändert hat. |

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `float peso(float t,float dureza)` | Gibt das Pinselgewicht bei der normalisierten Entfernung `t` zurück: 1 innerhalb des durch die Härte definierten Kerns, ein weicher Abfall (Smoothstep) bis zum Rand und 0 ab `t = 1`. |
| `ToquePincelTerreno aplicar(Terreno & terreno,const OpcionesPincelTerreno & opciones,float x,float z,float dt)` | Wendet an der lokalen Position (`x`, `z`) einen Pinseldurchgang auf die dem Modus entsprechende Map an und markiert im Terrain die geänderte Region. Gibt die Berührung zurück, leer, wenn das Terrain keine Daten hat oder der Radius oder `dt` nicht positiv sind. |
| `bool cortarRayo(const Terreno & terreno,const glm::vec3 & origen,const glm::vec3 & direccion,glm::vec3 & punto,const std::vector<std::uint16_t> * alturas=nullptr)` | Berechnet den Schnitt eines Strahls im lokalen Raum mit der Terrainoberfläche, unter Verwendung der aktuellen Höhen oder der alternativen Heightmap `alturas`, wenn sie die richtige Größe hat: beschneidet den Strahl mit der Box des Terrains, schreitet in halben Zellen voran und verfeinert per Bisektion. Gibt `true` und den Punkt zurück, wenn ein Schnitt vorliegt. |
| `bool aplicarParche(Terreno & terreno,const ParcheTerreno & parche,bool antes)` | Wendet auf das Terrain den vorherigen oder nachfolgenden Zustand eines `ParcheTerreno` an (die Bemalung nur, wenn die Kanäle der Splatmap übereinstimmen) und markiert die geänderte Region. Gibt `false` zurück, wenn die Auflösung nicht übereinstimmt oder nichts angewendet wurde. |

### [`Objetos/Componentes/Terreno/PincelTerreno.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Terreno/PincelTerreno.cpp)

#### `enum (anonym)::MapaPincel`

Terrain-Map, auf die ein Pinselmodus wirkt: `Alturas`, `Splat` (Bemalung von Schichten) oder `Huecos`.

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `MapaPincel mapaDe(ModoPincelTerreno modo)` | Gibt die Map zurück, die jeder Pinselmodus verändert: `Pintar` wirkt auf die Splatmap, `Hueco` und `Tapar` auf die Lochmap und die übrigen auf die Höhen. |
| `void agregar(RectMapa & rect,int x,int z)` | Erweitert das Rechteck so, dass es die Zelle (`x`, `z`) einschließt. |
| `void rango(float centro,float radio,float paso,int maximo,int & i0,int & i1)` | Berechnet den Indexbereich `[i0, i1]` eines Rasters mit dem Abstand `paso`, der `centro ± radio` abdeckt, begrenzt auf `[0, maximo]`. |
| `RegionTerreno regionVertices(const fa::DatosTerrenoAsset & d,const ToquePincelTerreno & t)` | Wandelt die von einem Pinsel berührten Regionen in eine Vertex-Region der Heightmap um: Vereinigt die Höhenregion, die von der Auflösung der Splatmap skalierte Malregion mit einem Rand von einem Vertex und die um einen Vertex erweiterte Lochregion. |
| `void marcar(Terreno & terreno,const ToquePincelTerreno & t)` | Meldet dem Terrain den von der Berührung betroffenen Vertex-Bereich und gibt an, welche Maps sich geändert haben; bewirkt nichts, wenn die Berührung leer ist. |
| `std::uint16_t aAltura(float valor)` | Rundet einen Wert und begrenzt ihn auf den vorzeichenlosen 16-Bit-Bereich, um ihn als Höhe zu speichern. |
| `ToquePincelTerreno pincelAlturas(fa::DatosTerrenoAsset & d,const OpcionesPincelTerreno & o,float cx,float cz,float dt)` | Wendet einen Durchgang des Höhenpinsels bei (`cx`, `cz`) an: je nach Modus wird angehoben, abgesenkt, auf die Zielhöhe gebracht oder mit dem Mittelwert der 3 × 3 Nachbarn (aus einer vorherigen Kopie gelesen) geglättet, gewichtet mit dem radialen Pinselgewicht und `dt`. Gibt die geänderten Zellen zurück. |
| `ToquePincelTerreno pincelPintura(fa::DatosTerrenoAsset & d,const OpcionesPincelTerreno & o,float cx,float cz,float dt)` | Wendet einen Durchgang des Malpinsels an: erhöht das Gewicht der gewählten Ebene in jedem Texel der Splatmap innerhalb des Radius und verringert die übrigen Kanäle proportional, damit die Summe weiterhin 255 beträgt. Gibt eine leere Berührung zurück, wenn die Splatmap oder die Ebene ungültig ist. |
| `ToquePincelTerreno pincelHuecos(fa::DatosTerrenoAsset & d,const OpcionesPincelTerreno & o,float cx,float cz)` | Markiert jede Zelle der Lochmap, deren Mittelpunkt innerhalb des Radius liegt, als Loch (`Hueco`) oder als massiv (`Tapar`), ohne Härte anzuwenden. Gibt die geänderten Zellen zurück. |
| `template<typename T> void copiarRect(const std::vector<T> & origen,int lado,int canales,const RectMapa & r,std::vector<T> & destino)` | Kopiert das Rechteck `r` einer Karte mit Seitenlänge `lado` und `canales` Werten pro Zelle nach `destino`. |
| `template<typename T> void pegarRect(std::vector<T> & destino,int lado,int canales,const RectMapa & r,const std::vector<T> & origen)` | Schreibt den Inhalt von `origen` in das Rechteck `r` einer Map der Seitenlänge `lado` mit `canales` Werten pro Zelle. |
| `template<typename T> ParcheMapa<T> armarParche(const std::vector<T> & antes,const std::vector<T> & despues,int lado,int canales,const RectMapa & rect)` | Konstruiert eine `ParcheMapa` mit dem Inhalt des Rechtecks vor und nach einer Änderung; gibt sie leer zurück, wenn das Rechteck leer ist. |
| `template<typename T> bool pegarParche(std::vector<T> & mapa,const ParcheMapa<T> & parche,bool antes)` | Schreibt in die Map den im `ParcheMapa` gespeicherten vorherigen (`antes` wahr) oder nachfolgenden Zustand. Gibt `false` zurück, wenn er leer ist oder die Map kleiner ist als erforderlich. |

### [`Objetos/Componentes/Terreno/Terreno.h`](../../FunshiEngineGL/src/Objetos/Componentes/Terreno/Terreno.h)

#### `enum MapaTerreno`

Terrain-Maps mit eigener Revision: `Alturas`, `Pintura` und `Huecos`.

#### `struct RegionTerreno`

Rechteckige Region von Heightmap-Vertices mit inklusiven Grenzen; ist leer, wenn die Endgrenze kleiner als die Anfangsgrenze ist.

| Funktion | Beschreibung |
|---|---|
| `bool vacia() const` | Gibt `true` zurück, wenn die Region keinen Vertex enthält. |
| `void unir(const RegionTerreno & otra)` | Erweitert die Region, sodass sie auch `otra` enthält; ist die Region leer, wird die andere übernommen. |

#### `struct CapaTerreno`

Malschicht des Terrains: Name, Farbe, Textur und Weltgröße jeder Wiederholung, optionale Normal-Map mit ihrer Intensität (0–2) und stochastisches Sampling gegen Wiederholungen.

#### `struct EstadoCapasTerreno`

Momentaufnahme der Terrainschichten und optional der Splatmap mit ihrer Kanalanzahl; wird zum Rückgängigmachen von Änderungen an den Schichten verwendet.

#### `class Terreno`

Terrainkomponente auf Basis einer in einer `.ftern`-Datei gespeicherten Heightmap. Hält die Daten (Höhen, Splatmap der Schichten und Lochmap), die Liste der Malschichten und Zeichenparameter und führt Revisionen sowie ein Register geänderter Regionen pro Map, damit Renderer und Collider nur das Geänderte neu aufbauen; die Pinsel bearbeiten sie über `PincelTerreno`.

| Funktion | Beschreibung |
|---|---|
| `~Terreno() = default` | Standarddestruktor; gibt die Daten des Terrains frei. |
| `static int canalesPara(int capas)` | Gibt die für eine Schichtanzahl nötige Kanalanzahl der Splatmap zurück: mindestens 4, aufgerundet auf das nächste Vielfache von 4. |
| `Terreno()` | Konstruktor: erzeugt die vier Anfangsschichten mit dem Standardnamen, der Standardfarbe und der Standardtexturgröße, ohne geladene Daten. |
| `const std::string & getRutaDatos() const` | Gibt den Pfad der `.ftern`-Datei des Terrains zurück. |
| `void setRutaDatos(const std::string & ruta)` | Ändert den Pfad der `.ftern`, ohne sie erneut zu lesen; hatte das Terrain noch keine Daten, werden sie aus diesem Pfad geladen. |
| `bool cargarDatos(const std::string & ruta)` | Lädt die Daten aus der `.ftern` unter `ruta` und speichert diese als Pfad des Terrains. Ist der Pfad leer oder schlägt das Lesen fehl, bleibt das Terrain ohne Daten und der Grund steht im letzten Fehler. Gibt `true` zurück, wenn geladen wurde. |
| `bool guardarDatos()` | Schreibt die Daten in ihre aktuelle `.ftern`-Datei; entspricht `guardarDatosComo` mit dem Pfad des Terrains. |
| `bool guardarDatosComo(const std::string & ruta)` | Schreibt die Daten in die `.ftern`-Datei unter `ruta`, die zum Pfad des Terrains wird, und löscht die Markierung für ungespeicherte Änderungen. Gibt `false` mit dem Grund im letzten Fehler zurück, wenn keine Daten vorhanden sind, der Pfad leer ist oder das Schreiben fehlschlägt. |
| `bool generar(const funshi::assets::ParametrosGeneracionTerreno & parametros,const std::string & rutaDestino)` | Erzeugt ein prozedurales Terrain mit den angegebenen Parametern, speichert es in `rutaDestino` und weist es als Terraindaten zu. Gibt `false` mit dem Grund im letzten Fehler zurück, wenn Erzeugung oder Speichern fehlschlagen. |
| `bool crearPlano(int resolucion,float ancho,float alto,float largo,float alturaNormalizada,const std::string & rutaDestino)` | Erstellt ein flaches Terrain der angegebenen Auflösung (2^n + 1 innerhalb des zulässigen Bereichs) auf der angegebenen normalisierten Höhe, mit bemalter erster Ebene und ohne Löcher, speichert es in `rutaDestino` und weist es zu. Gibt `false` mit dem Grund zurück, wenn die Auflösung ungültig ist oder das Speichern fehlschlägt. |
| `bool cambiarResolucion(int resolucion)` | Ändert die Anzahl der Vertices pro Seite durch Resampling von Höhen und Löchern, ohne die Bemalung zu ändern, und markiert alle Maps als geändert. Gibt `false` mit dem Grund zurück, wenn keine Daten vorhanden sind oder die Auflösung ungültig ist. |
| `std::shared_ptr<const funshi::assets::DatosTerrenoAsset> copiaDatos() const` | Gibt eine gemeinsam genutzte, unveränderliche Kopie der aktuellen Daten zurück, um Änderungen rückgängig zu machen, die die gesamte Karte ersetzen, oder `nullptr`, wenn keine Daten vorhanden sind. |
| `void restaurarDatos(const funshi::assets::DatosTerrenoAsset & datos)` | Ersetzt die Daten durch eine Kopie von `datos`, ohne den Pfad zu ändern, passt die Kanäle der Splatmap an die aktuellen Ebenen an und markiert alle Maps als geändert. |
| `bool tieneDatos() const` | Gibt `true` zurück, wenn Daten mit einer Auflösung von mindestens 2 und eine nicht leere Heightmap vorhanden sind. |
| `const funshi::assets::DatosTerrenoAsset * datos() const` | Gibt einen schreibgeschützten Zeiger auf die Terraindaten zurück oder `nullptr`, wenn keine vorhanden sind. |
| `funshi::assets::DatosTerrenoAsset * datosEditables()` | Gibt einen veränderbaren Zeiger auf die Daten für die Pinsel zurück; nach dem Ändern muss mit `marcarModificado` oder `marcarRegion` benachrichtigt werden. |
| `void marcarModificado(bool alturas,bool pintura,bool huecos)` | Markiert die angegebenen Maps als vollständig geändert (neue Revision und geleertes Protokoll) und das Terrain als ungespeichert geändert. |
| `void marcarRegion(const RegionTerreno & region,bool alturas,bool pintura,bool huecos)` | Registriert für jede angegebene Map eine Änderung in einem Vertex-Bereich mit einer neuen Revision; behält die letzten 256 Änderungen pro Map bei und rückt beim Verwerfen einer Änderung die Basisrevision vor. Markiert das Terrain als ungespeichert geändert. |
| `bool regionDesde(MapaTerreno mapa,std::uint64_t vista,RegionTerreno & region) const` | Berechnet in `region` die Vereinigung der Änderungen der Map nach der Revision `vista`. Gibt `false` zurück, wenn diese Revision vor der Basis des Protokolls liegt; in diesem Fall muss die gesamte Map neu aufgebaut werden. |
| `bool tieneCambiosSinGuardar() const` | Gibt `true` zurück, wenn die Daten Änderungen enthalten, die nicht in die `.ftern` geschrieben wurden. |
| `const std::string & getUltimoError() const` | Gibt den Grund des letzten Fehlers beim Laden, Speichern oder Bearbeiten zurück. |
| `float ancho() const` | Gibt die Breite des Terrains im lokalen Raum (X-Achse) zurück oder 0 ohne Daten. |
| `float alto() const` | Gibt die maximale Höhe des Terrains im lokalen Raum (Y-Achse) zurück oder 0 ohne Daten. |
| `float largo() const` | Gibt die Länge des Terrains im lokalen Raum (Z-Achse) zurück oder 0 ohne Daten. |
| `int resolucion() const` | Gibt die Anzahl der Vertices pro Seite der Heightmap zurück oder 0 ohne Daten. |
| `void setTamano(float ancho,float alto,float largo)` | Ändert die Größe des Terrains in der Welt (mindestens 0.01 pro Achse), ohne die normalisierten Höhen zu ändern, und markiert die Höhen als geändert. |
| `float alturaEn(float x,float z) const` | Gibt die bilinear interpolierte Höhe an der lokalen Position (`x`, `z`) zurück; außerhalb des Terrains wird die des nächstgelegenen Rands verwendet, und ohne Daten wird 0 zurückgegeben. |
| `std::array<float,3> normalEn(float x,float z) const` | Gibt die normalisierte, durch zentrale Höhendifferenzen berechnete Oberflächennormale bei (`x`, `z`) zurück; ohne Daten wird (0, 1, 0) zurückgegeben. |
| `bool esHuecoEn(float x,float z) const` | Gibt `true` zurück, wenn die lokale Position (`x`, `z`) in eine als Loch markierte Zelle fällt. |
| `int capaDominanteEn(float x,float z) const` | Gibt den Index der Schicht mit dem größten Gewicht in der Splatmap an der lokalen Position (`x`, `z`) zurück oder -1, wenn keine Daten oder keine Splatmap vorhanden sind. |
| `int cantidadCapas() const` | Gibt die Anzahl der Malschichten zurück. |
| `const std::vector<CapaTerreno> & capas() const` | Gibt die Liste der Malschichten zurück. |
| `const CapaTerreno & capa(int indice) const` | Gibt die Ebene des angegebenen Index zurück, begrenzt auf den Bereich der Liste. |
| `int agregarCapa(const CapaTerreno & capa)` | Fügt am Ende eine Schicht ohne Gewicht in der Splatmap hinzu, begrenzt ihre Farbe und Texturgröße und erweitert bei Bedarf die Kanäle der Splatmap. Gibt ihren Index zurück oder -1, wenn bereits 256 Schichten vorhanden sind. |
| `CapaTerreno capaNueva() const` | Gibt eine neue Schicht mit dem ersten freien Namen `"Capa N"` und einer je nach Schichtanzahl aus der Palette entnommenen Farbe zurück. |
| `bool quitarCapa(int indice)` | Entfernt die Ebene des Index: verschiebt die folgenden Kanäle, verteilt ihr Gewicht proportional zu dem bereits vorhandenen auf die übrigen Ebenen (oder weist es der ersten zu) und reduziert die Kanäle, wenn welche übrig sind. Gibt `false` zurück, wenn der Index ungültig ist oder es die einzige Ebene ist. |
| `void setCantidadCapas(int cantidad)` | Passt die Anzahl der Ebenen an (zwischen 1 und 256), indem neue Ebenen hinzugefügt oder die letzten entfernt werden. |
| `void setCapaNombre(int indice,const std::string & nombre)` | Ändert den Namen der angegebenen Ebene und erhöht die Ebenenrevision; ignoriert Indizes außerhalb des Bereichs. |
| `void setCapaColor(int indice,float r,float g,float b)` | Ändert die Farbe der angegebenen Ebene, wobei jede Komponente auf [0, 1] begrenzt wird, und erhöht die Ebenenrevision. |
| `void setCapaTextura(int indice,const std::string & ruta)` | Ändert den Texturpfad der angegebenen Ebene und erhöht die Ebenenrevision. |
| `void setCapaTamanoTextura(int indice,float tamano)` | Ändert die Weltgröße jeder Wiederholung der Textur der Ebene (mindestens 0.01) und erhöht die Ebenenrevision; ignoriert nicht endliche Werte. |
| `void setCapaNormal(int indice,const std::string & ruta)` | Ändert den Pfad der Normal-Map der angegebenen Ebene und erhöht die Ebenenrevision. |
| `void setCapaFuerzaNormal(int indice,float fuerza)` | Ändert die Intensität der Normal-Map der Ebene, begrenzt auf [0, 2], und erhöht die Ebenenrevision; ignoriert nicht endliche Werte. |
| `void setCapaAntiTiling(int indice,bool activar)` | Aktiviert oder deaktiviert das Anti-Wiederholungs-Sampling der angegebenen Ebene und erhöht die Ebenenrevision. |
| `EstadoCapasTerreno estadoCapas(bool conPintura) const` | Gibt einen Schnappschuss der Ebenen zurück und, wenn `conPintura` wahr ist und Daten vorhanden sind, der Splatmap mit ihrer Kanalanzahl. |
| `void restaurarCapas(const EstadoCapasTerreno & estado)` | Stellt die Ebenen einer Momentaufnahme wieder her und ersetzt, sofern sie enthalten ist und ihre Größe übereinstimmt, die gesamte Splatmap, wobei die Bemalung als geändert markiert wird; anschließend werden die Kanäle angepasst und die Ebenenrevision erhöht. |
| `float getDistanciaDetalle() const` | Gibt den Abstand zurück, bis zu dem das volle Detail des Terrains gezeichnet wird (0 = automatisch). |
| `void setDistanciaDetalle(float distancia)` | Setzt die Distanz für volle Details, nicht negativ; ignoriert nicht endliche Werte. |
| `float getContrasteMezcla() const` | Gibt den Kontrast der höhenbasierten Mischung zwischen Ebenen zurück (0 = lineare Mischung). |
| `void setContrasteMezcla(float contraste)` | Setzt den höhenbasierten Mischkontrast, begrenzt auf [0, 8]; ignoriert nicht endliche Werte. |
| `std::uint64_t revisionAlturas() const` | Gibt die aktuelle Revision der Höhenkarte zurück. |
| `std::uint64_t revisionPintura() const` | Gibt die aktuelle Revision der Splatmap zurück. |
| `std::uint64_t revisionHuecos() const` | Gibt die aktuelle Revision der Lochkarte zurück. |
| `std::uint64_t revisionCapas() const` | Gibt die aktuelle Revision der Ebenenliste zurück. |
| `void onLoaded(GameObject & dueno) override` | Liest nach dem Laden des Objekts in die Szene die Daten aus der `.ftern`-Datei, sofern ein Pfad vorhanden ist und noch keine Daten vorliegen. |
| `void serializeComponent(std::ostream * file) override` | Serialisiert die Komponente binär: Sind ungespeicherte Änderungen vorhanden, wird zuvor die `.ftern` geschrieben, danach der Header `FTE1`, die Version, der relative Pfad der Daten, die Detaildistanz, der Mischkontrast und jede Ebene mit ihren relativen Pfaden. |
| `void deserializeComponent(std::istream * file) override` | Liest die Komponente aus Binärdaten: prüft den Header (stimmt er nicht überein, wird der Stream zurückgesetzt), akzeptiert Versionen von 1 bis zur aktuellen und ergänzt fehlende Felder mit Standardwerten, passt die Anzahl der Ebenen an und wandelt die Pfade in absolute um. Die Daten der `.ftern` werden später in `onLoaded` geladen. |
| `std::uint64_t & revision(MapaTerreno mapa)` | Gibt eine änderbare Referenz auf den Revisionszähler der angegebenen Map zurück. |
| `std::uint64_t revision(MapaTerreno mapa) const` | Gibt den Revisionswert der angegebenen Map zurück. |
| `void cambioCompleto(MapaTerreno mapa)` | Markiert eine Map als vollständig geändert: erhöht ihre Revision, setzt sie als Basis und leert ihr Änderungsregister. |
| `void asignarDatos(std::unique_ptr<funshi::assets::DatosTerrenoAsset> datos,const std::string & ruta)` | Übernimmt den Besitz der neuen Daten und ihres Pfads, löscht den Fehler und die Markierung ungespeicherter Änderungen, passt die Kanäle an die Schichten an und markiert die drei Maps als vollständig geändert. |
| `bool ajustarCanales()` | Erweitert die Kanäle der Splatmap, falls die Schichtanzahl es erfordert, und markiert die Bemalung als geändert. Gibt `true` zurück, wenn sie die Kanäle neu angeordnet hat. |
| `void reacomodarCanales(int canales)` | Organisiert die Splatmap auf `canales` Kanäle pro Texel um (Vielfaches von 4, mindestens 4), wobei vorhandene Werte kopiert und mit Nullen aufgefüllt wird. |
| `bool celdaEn(float x,float z,float & fx,float & fz) const` | Wandelt die lokale Position (`x`, `z`) in gebrochene Zellkoordinaten um, begrenzt auf das Terrain. Gibt `false` zurück, wenn keine Daten vorhanden sind oder die Abmessungen nicht positiv sind. |

#### `struct Terreno::RegistroCambios`

Register der letzten Änderungen pro Region einer Map: Basisrevision, ab der sie rekonstruiert werden können, und Warteschlange von Paaren aus Revision und Region.

### [`Objetos/Componentes/Terreno/TerrenoCapas.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Terreno/TerrenoCapas.cpp)

#### `struct (anonym)::CapaPorDefecto`

Standardwerte einer anfänglichen Terrainschicht: Name, Farbe und Texturgröße.

### [`Objetos/Componentes/Terreno/TerrenoSerializacion.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Terreno/TerrenoSerializacion.cpp)

#### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `void escribirCadena(std::ostream * file,const std::string & texto)` | Schreibt `texto` als `uint32_t`-Länge, gefolgt von seinen Bytes, in den Binärstream. |
| `void leerCadena(std::istream * file,std::string & texto)` | Liest aus dem Stream eine Zeichenkette mit vorangestellter 32-Bit-Länge; überschreitet die Länge 4096, wird sie übersprungen und die Zeichenkette bleibt leer. |
| `void escribirFloat(std::ostream * file,float valor)` | Schreibt einen `float` binär in den Stream. |
| `float leerFloat(std::istream * file,float porDefecto)` | Liest einen binären `float` aus dem Stream; gibt `porDefecto` zurück, wenn der gelesene Wert nicht endlich ist. |
| `std::string relativa(const std::string & ruta)` | Wandelt einen absoluten Pfad in einen Pfad relativ zur Asset-Wurzel um; leere Pfade werden unverändert zurückgegeben. |
| `std::string absoluta(const std::string & ruta)` | Wandelt einen gespeicherten relativen Pfad in einen absoluten Pfad relativ zum Asset-Stammverzeichnis um; leere Pfade werden unverändert zurückgegeben. |
