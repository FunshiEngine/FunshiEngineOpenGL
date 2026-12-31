# API-Referenz — Inspeccion

[Español](Inspeccion.md) · [English](Inspeccion.en.md) · [Português](Inspeccion.pt.md) · [Русский](Inspeccion.ru.md) · **Deutsch** · [日本語](Inspeccion.ja.md)

API zur Inspektion und Bearbeitung von Szenen ohne grafische Oberfläche, die von der CLI und von fensterlosen Tests verwendet wird. Definiert den Vertrag `IApiEscena` mit Ansichten von Objekten, Komponenten und Variablen, seine Implementierung auf der Registry der Szene und dem Befehlsmanager des Editors (sodass jede Änderung rückgängig gemacht werden kann), den Katalog lesbarer und schreibbarer Eigenschaften jedes Komponententyps und die Umwandlung zwischen Werten und Text.

Jede Datei von `FunshiEngineGL/src/` wird mit ihren Klassen, Structs, Unions und Enums aufgeführt; unter jedem Typ listet eine Tabelle alle seine Memberfunktionen. Funktionen, die zu keinem Typ gehören (frei, auf Namespace-Ebene oder dateiintern), stehen am Ende jeder Datei.

## [`Inspeccion/ApiEscena.h`](../../FunshiEngineGL/src/Inspeccion/ApiEscena.h)

### `struct MotorInspeccion::FiltroObjetos`

Kombinierbarer Filter zum Auflisten von Objekten der Szene: Komponententyp (kanonischer Name oder Alias), exaktes Tag, exakter oder teilweiser Name, exakte ID, Objekttyp und Ergebnislimit (0 ohne Limit). Leere Felder filtern nicht.

### `struct MotorInspeccion::VistaObjeto`

Zusammenfassung eines Objekts der Szene: ID, Name, Tag, Objekttyp, ID des Elternknotens (0 an der Wurzel), globale und lokale Position und Anzahl der Komponenten.

### `struct MotorInspeccion::VistaVariable`

Von der API bereitgestellte Variable einer Komponente: Name, Name des Werttyps und aktueller Wert als Text.

### `struct MotorInspeccion::VistaComponente`

Von der API bereitgestellte Komponente eines Objekts: kanonischer Typ, lesbare Beschriftung und Liste der Variablen mit ihren Werten.

### `class MotorInspeccion::IApiEscena`

Öffentliche Schnittstelle zum Inspizieren und Ändern einer Szene ohne GUI: Objekte auflisten und abfragen, Komponenten und Variablen lesen, Objekte erstellen, Tags ändern, Komponenten hinzufügen und entfernen, Variablen aus Text zuweisen, Positionen abfragen und die Szene speichern oder laden. Implementiert von `InspeccionEscena`; die ändernden Methoden geben `false` mit dem Grund in `error` zurück, ohne halbfertige Änderungen zu hinterlassen.

| Funktion | Beschreibung |
|---|---|
| `virtual ~IApiEscena() = default` | Virtueller Standarddestruktor. |
| `virtual std::vector<VistaObjeto> listarObjetos(const FiltroObjetos & filtro) = 0` | Rein virtuelle Methode: gibt die Ansichten der Szenenobjekte zurück, die `filtro` erfüllen. |
| `virtual std::optional<VistaObjeto> objetoPorId(int id) = 0` | Rein virtuelle Methode: gibt die Ansicht des Objekts mit der angegebenen id zurück oder `std::nullopt`, wenn es nicht existiert. |
| `virtual std::vector<VistaComponente> componentesDe(int idObjeto) = 0` | Rein virtuelle Methode: gibt die Komponenten eines Objekts mit ihren Variablen und Werten zurück; mit ID 0 werden die Szeneneigenschaften zurückgegeben und, wenn das Objekt nicht existiert, eine leere Liste. |
| `virtual std::vector<std::string> tiposDeComponente() = 0` | Rein virtuelle Methode: Gibt die kanonischen Namen der Komponententypen zurück, die hinzugefügt werden können. |
| `virtual bool crearObjeto(const std::string & nombre,int idPadre,int & idCreado,std::string & error) = 0` | Rein virtuelle Methode: erstellt ein einfaches Objekt mit `nombre` unter `idPadre` (0 für die Wurzel) und legt seine ID in `idCreado` ab. |
| `virtual bool establecerEtiqueta(int idObjeto,const std::string & etiqueta,std::string & error) = 0` | Rein virtuelle Methode: legt das Tag eines Objekts fest. |
| `virtual bool crearComponente(int idObjeto,const std::string & tipo,std::string & error) = 0` | Rein virtuelle Methode: fügt einem Objekt eine Komponente des angegebenen Typs unter Beachtung der Voraussetzungen des Komponentenkatalogs hinzu. |
| `virtual bool quitarComponente(int idObjeto,const std::string & tipo,std::string & error) = 0` | Rein virtuelle Methode: entfernt die Komponente des angegebenen Typs von einem Objekt. |
| `virtual bool asignarVariable(int idObjeto,const std::string & tipoComponente,const std::string & variable,const std::string & valor,std::string & error) = 0` | Rein virtuelle Methode: schreibt eine Variable einer Komponente aus ihrem Wert als Text; mit ID 0 schreibt sie eine Eigenschaft der Szene. |
| `virtual bool posicionGlobal(int idObjeto,std::array<float,3> & xyz) = 0` | Rein virtuelle Methode: ermittelt in `xyz` die globale Position eines Objekts. |
| `virtual bool guardarEscena(const std::string & prefijo,std::string & error) = 0` | Rein virtuelle Methode: speichert die Szene mit dem angegebenen Pfadpräfix (Index `<prefijo>BBDDObjetos.txt` und Binärdateien im Ordner `<prefijo>/`). |
| `virtual bool cargarEscena(const std::string & prefijo,std::string & error) = 0` | Rein virtuelle Methode: lädt die mit dem angegebenen Pfadpräfix gespeicherte Szene. |
| `virtual int version() const = 0` | Rein virtuelle Methode: Gibt die Version des API-Vertrags zurück. |

## [`Inspeccion/InspeccionEscena.h`](../../FunshiEngineGL/src/Inspeccion/InspeccionEscena.h)

### `class MotorInspeccion::InspeccionEscena`

Implementierung von `IApiEscena` auf einer injizierten `SceneRegistry`, einem `EditorController` und einem `SceneSerializer`, die nichts erzeugt oder zerstört. Die Änderungen werden als Befehle in der Befehlsverwaltung des Editors ausgeführt, und sie hängt weder von der GUI noch vom Grafikstack ab.

| Funktion | Beschreibung |
|---|---|
| `InspeccionEscena(SceneRegistry * escena,EditorController * editor,SceneSerializer * serializador=nullptr)` | Speichert die Zeiger auf die Szene, den Editor-Controller und den Serialisierer (letzterer optional). |
| `~InspeccionEscena() override = default` | Standarddestruktor: gibt die injizierten Abhängigkeiten nicht frei. |
| `std::vector<VistaObjeto> listarObjetos(const FiltroObjetos & filtro) override` | Durchläuft die Objekte der Szene, nachdem ihre Ansicht aktualisiert wurde, und gibt diejenigen zurück, die den Filter nach id, Tag, Name, Objekttyp und Komponente erfüllen, bis zum angegebenen Limit. Gibt eine leere Liste zurück, wenn keine Szene vorhanden ist oder der Komponententyp nicht existiert. |
| `std::optional<VistaObjeto> objetoPorId(int id) override` | Gibt die Ansicht des Objekts mit der angegebenen id zurück oder `std::nullopt`, wenn es nicht existiert. |
| `std::vector<VistaComponente> componentesDe(int idObjeto) override` | Gibt jede Komponente des Objekts (oder der Wurzel bei ID 0, nur die als wurzelexklusiv markierten) mit ihrer Katalogbezeichnung und ihren gemäß `CatalogoPropiedades` als Text gelesenen Variablen zurück. Gibt eine leere Liste zurück, wenn das Objekt nicht existiert oder keine Komponenten hat. |
| `std::vector<std::string> tiposDeComponente() override` | Gibt die kanonischen Namen aller Deskriptoren von `CatalogoComponentes` zurück. |
| `bool crearObjeto(const std::string & nombre,int idPadre,int & idCreado,std::string & error) override` | Erstellt ein einfaches Objekt mit `GameObjectFactory` und fügt es über einen `CrearObjetoComando` unter dem angegebenen Elternobjekt zur Szene hinzu; legt die ID in `idCreado` ab. Gibt `false` zurück, wenn keine Szene oder kein Editor vorhanden ist, das Elternobjekt nicht existiert oder die Erstellung keine gültige ID ergab. |
| `bool establecerEtiqueta(int idObjeto,const std::string & etiqueta,std::string & error) override` | Legt das Tag des Objekts über einen `EstablecerTagComando` fest. Gibt `false` zurück, wenn das Objekt oder der Editor nicht existieren. |
| `bool crearComponente(int idObjeto,const std::string & tipo,std::string & error) override` | Erstellt die Komponente des angegebenen Typs und fügt sie mit einem `AgregarComponenteComando` hinzu. Gibt `false` zurück, wenn das Objekt oder der Typ nicht existieren, die Komponente wurzelexklusiv ist, das Objekt diese Komponente oder einen Collider bereits besitzt, die Voraussetzung nicht erfüllt ist oder die Erstellung fehlschlägt. |
| `bool quitarComponente(int idObjeto,const std::string & tipo,std::string & error) override` | Entfernt die Komponente des angegebenen Typs mit einem `QuitarComponenteComando`. Gibt `false` zurück, wenn das Objekt oder der Typ nicht existiert, das Objekt diese Komponente nicht hat oder die Komponente der Wurzel vorbehalten ist. |
| `bool asignarVariable(int idObjeto,const std::string & tipoComponente,const std::string & variable,const std::string & valor,std::string & error) override` | Validiert den Text mit der Katalogeigenschaft und wendet den Wert mit einem `AjustarVariableComando` an. Gibt `false` zurück, wenn das Objekt, die Komponente oder die Variable nicht existieren, wenn bei ID 0 die Komponente nicht zur Szene gehört, wenn der Text ungültig ist oder wenn die Komponente den Wert ablehnt. |
| `bool posicionGlobal(int idObjeto,std::array<float,3> & xyz) override` | Kopiert in `xyz` die Translation der globalen Transformation des Objekts. Gibt `false` zurück, wenn das Objekt nicht existiert oder keine globale Transformation hat. |
| `bool guardarEscena(const std::string & prefijo,std::string & error) override` | Erstellt den Ordner `prefijo`, speichert die Szene mit dem Serialisierer und prüft, ob der Index geschrieben wurde. Gibt `false` zurück, wenn kein Serialisierer vorhanden ist oder das Erstellen des Ordners oder das Speichern fehlschlägt. |
| `bool cargarEscena(const std::string & prefijo,std::string & error) override` | Lädt die Szene mit dem Serialisierer aus `<prefijo>BBDDObjetos.txt` und dem Ordner `prefijo`. Gibt `false` zurück, wenn kein Serialisierer vorhanden ist, der Index nicht existiert oder das Laden fehlschlägt. |
| `int version() const override` | Gibt `versionApiEscena` zurück. |
| `GameObject * objetoPorIdInterno(int id) const` | Gibt das Objekt der Szene mit der angegebenen id zurück oder `nullptr`, wenn keine Szene vorhanden ist oder die id nicht positiv ist. |
| `GameObject * raizSiEsEscena(int id) const` | Gibt die Wurzel der Szene zurück, wenn `id` 0 ist und eine Szene vorhanden ist; andernfalls `nullptr`. |
| `VistaObjeto vistaDe(GameObject * objeto) const` | Erstellt die `VistaObjeto` eines Objekts: ID, Name, Tag, Objekttyp, ID des Elternobjekts, lokale und globale Positionen und Anzahl der Komponenten. |
| `std::string canonicalizarTipo(const std::string & tipo) const` | Gibt den kanonischen Namen eines Komponententyps zurück, indem die Aliase von `CatalogoComponentes` aufgelöst werden, oder eine leere Zeichenkette, wenn der Typ nicht existiert. |

## [`Inspeccion/InspeccionEscena.cpp`](../../FunshiEngineGL/src/Inspeccion/InspeccionEscena.cpp)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `std::string minusculas(const std::string & texto)` | Gibt eine mit `std::tolower` in Kleinbuchstaben umgewandelte Kopie von `texto` zurück. |
| `bool coincideNombre(const std::string & texto,const std::string & patron,bool parcial)` | Vergleicht einen Namen ohne Unterscheidung der Groß- und Kleinschreibung mit einem Muster: exakte Gleichheit oder, wenn `parcial` wahr ist, dass der Text das Muster enthält. |

## [`Inspeccion/PropiedadesComponentes.h`](../../FunshiEngineGL/src/Inspeccion/PropiedadesComponentes.h)

### `struct MotorInspeccion::DefPropiedad`

Über die API zugängliche Variable einer Komponente: stabiler Name, Beschriftung, `TipoValor`, zulässige Werte für Aufzählungen, Funktionen zum Lesen als Text, Validieren von Text und Schreiben über die öffentlichen Getter und Setter der Komponente, optionaler Bereich und Standardwert als Text.

### `class MotorInspeccion::CatalogoPropiedades`

Singleton-Katalog der von jedem Komponententyp bereitgestellten Variablen, indiziert nach kanonischem Namen. Ist die Quelle, die `InspeccionEscena` und die CLI abfragen, um Variablen zu lesen und zu schreiben.

| Funktion | Beschreibung |
|---|---|
| `static const CatalogoPropiedades & instancia()` | Gibt die einzige Instanz des Katalogs zurück, die bei der ersten Verwendung konstruiert wird. |
| `const std::vector<DefPropiedad> * de(const std::string & tipo) const` | Gibt die Eigenschaften des angegebenen Komponententyps zurück oder `nullptr`, wenn dieser Typ keine Variablen bereitstellt. |
| `const DefPropiedad * buscar(const std::string & tipo,const std::string & variable) const` | Sucht innerhalb eines Komponententyps die Eigenschaft, deren Name ohne Unterscheidung von Groß- und Kleinschreibung mit `variable` übereinstimmt. Gibt `nullptr` zurück, wenn der Typ oder die Variable nicht existieren. |
| `const std::vector<std::string> & tipos() const` | Gibt die Komponententypen, die Variablen bereitstellen, in alphabetischer Reihenfolge zurück. |
| `CatalogoPropiedades()` | Registriert die Eigenschaften aller Komponentenfamilien (Szene, Physik, Rendering, Oberfläche und Effekte) und sortiert die Typenliste alphabetisch. |
| `void registrar(const std::string & tipo,std::vector<DefPropiedad> propiedades)` | Ordnet die Eigenschaftsliste dem Komponententyp zu; ist die Liste leer, wird nichts registriert. |
| `void registrarEscena()` | Registriert die Eigenschaften der Szenenkomponenten: `Transform`, `Light`, `CameraComponent`, `Color`, `Grid`, `Skybox` und `PropiedadesEscena`. |
| `void registrarFisica()` | Registriert die Eigenschaften von `RigidBody` und der Collider (`EsfereCollider`, `CubeCollider`, `CapsuleCollider`, `MallaCollider`, `TilemapCollider` und `TerrenoCollider`), letztere mit ihren gemeinsamen visuellen Eigenschaften. |
| `void registrarRender()` | Registriert die Eigenschaften der Render- und Animationskomponenten: `Material`, `SocketHueso`, `EmisorParticulas`, `Materiales`, `SpriteRenderer`, `Animador2D`, `Model`, `Tilemap`, `Terreno`, `AnimadorTransform` und `AnimadorEsqueletico`. |
| `void registrarInterfaz()` | Registriert die Eigenschaften von `AudioSource`, `Musica`, `InterfaceComponent`, `Canvas` und `Script`. |
| `void registrarEfectos()` | Registriert die skalaren Eigenschaften von `EfectoPantalla`, etwa den Shader des Projekts und den Fixierungsmodus. |

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `DefPropiedad conMinimo(DefPropiedad propiedad,float minimo)` | Gibt die Eigenschaft mit einem zulässigen Minimum zurück; kleinere Werte werden beim Validieren und Schreiben abgelehnt. |
| `DefPropiedad conRango(DefPropiedad propiedad,float minimo,float maximo)` | Gibt die Eigenschaft mit einem zulässigen Bereich `[minimo, maximo]` zurück; Werte außerhalb davon oder nicht endliche Werte werden beim Validieren und Schreiben abgelehnt. |
| `DefPropiedad conDefecto(DefPropiedad propiedad,std::string texto)` | Gibt die Eigenschaft mit `porDefecto` gleich `texto` zurück. |

## [`Inspeccion/PropiedadesComponentes.cpp`](../../FunshiEngineGL/src/Inspeccion/PropiedadesComponentes.cpp)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `DefPropiedad aplicarRango(DefPropiedad p)` | Umschließt `validar` und `escribir` der Eigenschaft mit einer Bereichsprüfung: Der Text muss ein endlicher Gleitkommawert innerhalb des definierten Minimums und Maximums sein; andernfalls schlägt die Operation mit dem Grund in `error` fehl. |

## [`Inspeccion/PropiedadesComponentesDetalle.h`](../../FunshiEngineGL/src/Inspeccion/PropiedadesComponentesDetalle.h)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `template<typename T> DefPropiedad propiedadFlotante(std::string nombre,std::string etiqueta,std::function<float (T *)> getter,std::function<void (T *,float)> setter)` | Erstellt eine Gleitkomma-Eigenschaft für die Komponente `T` aus einem Getter und einem Setter: liest mit `textoFlotante` und validiert und schreibt mit `leerFlotante`. |
| `template<typename T> DefPropiedad propiedadFlotanteValidado(std::string nombre,std::string etiqueta,std::function<float (T *)> getter,std::function<bool (T *,float)> setter)` | Erstellt eine Gleitkomma-Eigenschaft, deren Setter `bool` zurückgibt; lehnt die Komponente den Wert ab, schlägt `escribir` mit der Meldung "el motor rechazo el valor" fehl. |
| `template<typename T> DefPropiedad propiedadBooleana(std::string nombre,std::string etiqueta,std::function<bool (T *)> getter,std::function<void (T *,bool)> setter)` | Erstellt eine boolesche Eigenschaft für die Komponente `T`, die als `true`/`false` gelesen und geschrieben wird (akzeptiert auch `1`/`0`). |
| `template<typename T> DefPropiedad propiedadEntera(std::string nombre,std::string etiqueta,std::function<int (T *)> getter,std::function<void (T *,int)> setter)` | Erstellt eine Ganzzahl-Eigenschaft für die Komponente `T`, die mit `textoEntero` gelesen und mit `leerEntero` validiert und geschrieben wird. |
| `template<typename T> DefPropiedad propiedadTexto(std::string nombre,std::string etiqueta,std::function<std::string (T *)> getter,std::function<void (T *,const std::string &)> setter)` | Erstellt eine Texteigenschaft für die Komponente `T`; jeder Text ist gültig und wird unverändert an den Setter übergeben. |
| `template<typename T> DefPropiedad propiedadEnumeracion(std::string nombre,std::string etiqueta,std::vector<std::string> admitidos,std::function<int (T *)> getter,std::function<void (T *,int)> setter)` | Erstellt eine Aufzählungseigenschaft, die über den Namen ihres Werts in `admitidos` gelesen und geschrieben wird; liegt die gelesene Ganzzahl außerhalb des Bereichs, wird ihre Zahl angezeigt, und nicht zugelassene Texte schlagen mit der Liste der gültigen Werte fehl. |
| `template<typename T> DefPropiedad propiedadVec2(std::string nombre,std::string etiqueta,std::function<std::array<float,2> (T *)> getter,std::function<void (T *,float,float)> setter)` | Erstellt eine `Vec2`-Eigenschaft für die Komponente `T`, die als zwei durch Leerzeichen getrennte Zahlen gelesen und mit `leerVec2` geschrieben wird. |
| `template<typename T> DefPropiedad propiedadVec3(std::string nombre,std::string etiqueta,std::function<std::array<float,3> (T *)> getter,std::function<void (T *,float,float,float)> setter)` | Erstellt eine `Vec3`-Eigenschaft für die Komponente `T`, die als drei durch Leerzeichen getrennte Zahlen gelesen und mit `leerVec3` geschrieben wird. |
| `template<typename T> DefPropiedad propiedadVec4(std::string nombre,std::string etiqueta,std::function<std::array<float,4> (T *)> getter,std::function<void (T *,float,float,float,float)> setter)` | Erstellt eine `Vec4`-Eigenschaft für die Komponente `T`, die als vier durch Leerzeichen getrennte Zahlen gelesen und mit `leerVec4` geschrieben wird. |
| `std::vector<DefPropiedad> propiedadesCapasTerreno()` | Gibt die Ebeneneigenschaften des `Terreno` zurück: `layerCount`, `blendContrast` und `layers`, letztere mit der vollständigen Ebenenliste in JSON, die beim Schreiben die Anzahl und die Daten jeder Ebene anpasst. |

## [`Inspeccion/PropiedadesComponentesFisica.cpp`](../../FunshiEngineGL/src/Inspeccion/PropiedadesComponentesFisica.cpp)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `template<typename T> void agregarVisualesCollider(std::vector<DefPropiedad> & props)` | Fügt `props` die gemeinsamen visuellen Eigenschaften eines Colliders `T` hinzu: lokaler Versatz, Sichtbarkeit in der Szene, ob eine benutzerdefinierte Farbe verwendet wird, und RGBA-Farbe. |

## [`Inspeccion/PropiedadesTerreno.cpp`](../../FunshiEngineGL/src/Inspeccion/PropiedadesTerreno.cpp)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `json capasAJson(const Terreno & t)` | Wandelt die Malschichten des Terrains in ein JSON-Array mit Name, Farbe, Textur, Texturgröße, Normal-Map, Normalenstärke und Anti-Tiling jeder Schicht um. |
| `bool capasDesdeJson(const std::string & texto,const Terreno & t,std::vector<CapaTerreno> & capas,std::string & error)` | Interpretiert ein JSON-Array von 1 bis `Terreno::kCapasMax` Schichten; jedes ausgelassene Feld übernimmt den Wert der an dieser Position vorhandenen Schicht oder einer neuen Schicht. Gibt `false` mit dem Grund in `error` zurück, wenn die JSON keine gültige Liste ist, eine Schicht kein Objekt ist oder eine Farbe keine drei Zahlen hat. |

## [`Inspeccion/TextoValor.h`](../../FunshiEngineGL/src/Inspeccion/TextoValor.h)

### `enum MotorInspeccion::TipoValor`

Datentypen, die die Inspektions-API als Text liest und schreibt: `Entero`, `Flotante`, `Booleano`, `Texto`, `Vec2`, `Vec3`, `Vec4` und `Enumeracion`.

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `const char * nombreDeTipoValor(TipoValor tipo)` | Gibt den lesbaren Namen eines `TipoValor` zurück oder `"Desconocido"`, wenn er nicht erkannt wird. |
| `std::string textoEntero(int valor)` | Gibt die Ganzzahl als Dezimaltext zurück. |
| `std::string textoFlotante(float valor)` | Gibt die kürzeste Darstellung (zwischen 6 und 9 signifikanten Stellen) zurück, die wieder als derselbe `float` gelesen wird; nicht endliche Werte werden als `nan`, `inf` oder `-inf` geschrieben. |
| `std::string textoBooleano(bool valor)` | Gibt `"true"` oder `"false"` zurück. |
| `std::string textoVec2(float x,float y)` | Gibt die beiden Gleitkommawerte durch ein Leerzeichen getrennt zurück. |
| `std::string textoVec3(float x,float y,float z)` | Gibt die drei Gleitkommawerte durch Leerzeichen getrennt zurück. |
| `std::string textoVec4(float x,float y,float z,float w)` | Gibt die vier Gleitkommawerte durch Leerzeichen getrennt zurück. |
| `bool leerEntero(const std::string & texto,int & valor,std::string & error)` | Interpretiert den gekürzten Text als dezimale Ganzzahl. Gibt `false` mit dem Grund in `error` zurück, ohne `valor` zu verändern, wenn er leer ist, überzählige Zeichen enthält oder den Bereich von `int` überschreitet. |
| `bool leerFlotante(const std::string & texto,float & valor,std::string & error)` | Interpretiert den gekürzten Text als Gleitkommazahl. Gibt `false` mit dem Grund in `error` zurück, ohne `valor` zu verändern, wenn er leer, nicht numerisch oder nicht endlich ist. |
| `bool leerBooleano(const std::string & texto,bool & valor,std::string & error)` | Interpretiert `true`/`1` oder `false`/`0` ohne Berücksichtigung der Groß-/Kleinschreibung. Gibt für jeden anderen Text `false` mit dem Grund in `error` zurück. |
| `bool leerVec2(const std::string & texto,float & x,float & y,std::string & error)` | Interpretiert genau zwei Gleitkommazahlen, getrennt durch Leerzeichen, Kommas oder Semikolons. Gibt `false` mit dem Grund zurück, wenn die Anzahl oder eine Zahl ungültig ist. |
| `bool leerVec3(const std::string & texto,float & x,float & y,float & z,std::string & error)` | Interpretiert genau drei Gleitkommazahlen, getrennt durch Leerzeichen, Kommas oder Semikolons. Gibt `false` mit dem Grund zurück, wenn die Anzahl oder eine Zahl ungültig ist. |
| `bool leerVec4(const std::string & texto,float & x,float & y,float & z,float & w,std::string & error)` | Interpretiert genau vier Gleitkommazahlen, getrennt durch Leerzeichen, Kommas oder Semikolons. Gibt `false` mit dem Grund zurück, wenn die Anzahl oder eine Zahl ungültig ist. |

## [`Inspeccion/TextoValor.cpp`](../../FunshiEngineGL/src/Inspeccion/TextoValor.cpp)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `std::string recortar(const std::string & texto)` | Gibt `texto` ohne führenden und abschließenden Leerraum zurück. |
| `std::vector<std::string> separarNumeros(const std::string & texto)` | Teilt `texto` in durch Leerzeichen, Kommas oder Semikolons getrennte Teile, wobei wiederholte Trennzeichen verworfen werden. |
