# API-Referenz — Entity

[Español](Entity.md) · [English](Entity.en.md) · [Português](Entity.pt.md) · [Русский](Entity.ru.md) · **Deutsch** · [日本語](Entity.ja.md)

Gemeinsame Basis der Szenenobjekte. `Entity` verwaltet den Besitz der Komponenten, die Eltern-Kind-Hierarchie, die Berechnung des globalen Transforms und den gemeinsamen Teil des binären Objektformats.

Jede Datei von `FunshiEngineGL/src/` wird mit ihren Klassen, Structs, Unions und Enums aufgeführt; unter jedem Typ listet eine Tabelle alle seine Memberfunktionen. Funktionen, die zu keinem Typ gehören (frei, auf Namespace-Ebene oder dateiintern), stehen am Ende jeder Datei.

## [`Entity/Entity.h`](../../FunshiEngineGL/src/Entity/Entity.h)

### `class Entity`

Abstrakte Basisklasse der Szenenobjekte: besitzt ihre Komponenten (erzeugt immer einen eigenen `Transform`), hält ihren Platz in der Hierarchie (Elternknoten, Kinder und Ursprungs-Transform) und berechnet den globalen Transform mit Cache. Implementiert den gemeinsamen Teil der binären Serialisierung (Header, Ursprungs-Transform und Komponenten mit Blockgröße) und delegiert die eigenen Attribute und die Dateinamen an die abgeleitete Klasse, etwa `GameObject`.

| Funktion | Beschreibung |
|---|---|
| `void clearComponents()` | Leert die Komponentenliste und zerstört alle Komponenten, die die Entität besitzt. |
| `virtual std::uint32_t serializeFlags() const` | Gibt die Flags zurück, die in den Header der Binärdatei der Entität geschrieben werden; die Basisimplementierung gibt 0 zurück. |
| `virtual void serializeLocalAtributes() = 0` | Schreibt die eigenen Attribute der konkreten Entität (ID, Name, Zustand, Tag) in die Binärdatei; wird von jeder abgeleiteten Klasse implementiert. |
| `virtual void deserializeLocalAtributes() = 0` | Liest aus den Binärdaten die eigenen Attribute der konkreten Entität; wird von jeder abgeleiteten Klasse implementiert. |
| `void serializeGlobalAtributes()` | Schreibt den Header der Binärdatei (Marke `FOB2`, Version 2 und Flags der abgeleiteten Klasse), danach den Ursprungs-Transform und zuletzt die lokalen Attribute der abgeleiteten Klasse. |
| `void serializeExternalAtributes()` | Schreibt die Attribute, die nicht zur Entität selbst gehören; derzeit den Ursprungs-Transform. |
| `void serializeTransformOrigin()` | Schreibt ein Byte, das angibt, ob ein Ursprungs-Transform vorhanden ist, und, falls ja, den Typnamen `TransformOrigin`, eine Blockgröße und die Daten des `Transform`, wobei am Ende zurückgesprungen wird, um die tatsächlich geschriebene Größe einzutragen. |
| `void deserializeGlobalAtributes()` | Erkennt den Header `FOB2` und speichert, wenn er gültig ist, die Version und die Leseflags; andernfalls wird zurückgespult und das Format von Version 1 angenommen. Anschließend werden das Ursprungs-Transform und die lokalen Attribute der abgeleiteten Klasse gelesen. |
| `void deserializeExternalAtributes()` | Liest die Attribute, die nicht zur Entität selbst gehören; derzeit das Ursprungs-Transform. |
| `void deserializeTransformOrigin()` | Liest das Ursprungs-Transform entsprechend der Version der Binärdaten: ist es vorhanden und der Name `TransformOrigin`, wird ein eigenes `Transform` erstellt, wenn keines vorhanden ist, und seine Daten werden geladen; in Version 2 geht das Lesen nicht über die Größe des Blocks hinaus (`AdaptadorFlujo::LimitePayload`) und springt danach ans Ende des Blocks. Bei fehlenden oder ungültigen Daten bleibt das Ursprungs-Transform `nullptr`. |
| `void serializeEntityComponents()` | Schreibt die Anzahl der Komponenten und jede einzelne als Typname, Blockgröße und Daten in zwei Durchläufen: zuerst alle außer `PropiedadesEscena` und `RigidBody` und danach diese beiden, damit der `RigidBody` beim Lesen seinen Collider vorfindet. |
| `void deserializeEntityComponents(GameObject & owner)` | Leert die Komponenten und liest aus den Binärdaten die Anzahl und jede Komponente, die mit `ComponentFactory` für `owner` erstellt, mit ihren Daten geladen und hinzugefügt wird; in Version 2 geht das Lesen jeder Komponente nicht über die Größe ihres Blocks hinaus (`AdaptadorFlujo::LimitePayload`), unbekannte Typen werden anhand der Größe übersprungen und bei ungültigen Werten wird abgebrochen. Am Ende wird für jede Komponente, die `addComponent` angenommen hat, `onLoaded(owner)` aufgerufen. |
| `virtual void serializeEntity()` | Erweiterungspunkt des Schreibens; die Basisimplementierung schreibt die globalen Attribute mit `serializeGlobalAtributes`. |
| `virtual void deserializeEntity()` | Erweiterungspunkt des Lesens; die Basisimplementierung liest die globalen Attribute mit `deserializeGlobalAtributes`. |
| `Entity()` | Erzeugt eine Entität ohne Elternknoten mit einer Komponentenliste, die einen eigenen `Transform` enthält. |
| `Entity(Entity * origin)` | Erzeugt eine Entität mit einem eigenen `Transform`, übernimmt `origin` als Elternknoten und dessen `Transform` als Ursprungs-Transform und registriert sich als Kind von `origin`, falls dieses nicht null ist. |
| `virtual ~Entity()` | Entfernt sich aus der Kinderliste seines Elternobjekts, löst seine Kinder (Elternobjekt und Ursprungs-Transform auf `nullptr`) und zerstört seine Komponenten. |
| `Binario * getMyBinario()` | Gibt das zum Lesen und Schreiben der Entität verwendete `Binario` zurück oder `nullptr`, wenn keines vorhanden ist. |
| `void setOriginTransform(Transform * newOriginTransform)` | Gibt den eigenen Ursprungs-Transform frei, falls vorhanden, und verwendet den angegebenen Transform als Ursprung, ohne dessen Besitz zu übernehmen. |
| `Transform * getOriginTransform() const` | Gibt das Ursprungs-Transform zurück (das des Elternobjekts oder ein aus den Binärdaten gelesenes) oder `nullptr`, wenn keines vorhanden ist. |
| `void setParentEntity(Entity * parent)` | Ändert das Elternobjekt: Entfernt sich aus den Kindern des vorherigen Elternobjekts, fügt sich denen des neuen hinzu und verwendet dessen `Transform` als Ursprungs-Transform (oder keinen, wenn das Elternobjekt `nullptr` ist); tut nichts, wenn sich das Elternobjekt nicht ändert. |
| `Entity * getParentEntity() const` | Gibt die Elternentität zurück oder `nullptr`, wenn keine vorhanden ist. |
| `const std::vector<Entity * > & getChildEntities() const` | Gibt die Liste der direkten Kindentitäten zurück. |
| `bool addComponent(Component * component)` | Ist der Zeiger bereits eine Komponente der Entität, wird `false` zurückgegeben, ohne ihn anzurühren; andernfalls wird sein Besitz übernommen und er über die Überladung hinzugefügt, die einen `std::unique_ptr` erhält, deren Ergebnis zurückgegeben wird. |
| `bool addComponent(std::unique_ptr<Component> component)` | Fügt die Komponente hinzu und übernimmt ihren Besitz, es sei denn, sie ist null. Erlaubt nur einen Collider pro Objekt und nur eine Komponente pro Typ, außer bei den Typen, die der `CatalogoComponentes` als mehrfach markiert; wird sie abgelehnt, wird die Komponente zerstört. Gibt `true` zurück, wenn sie hinzugefügt wurde, und `false`, wenn sie abgelehnt wurde. |
| `void deleteComponent(Component * component)` | Entfernt die Komponente aus der Liste und zerstört sie; tut nichts, wenn sie null ist oder nicht zur Entität gehört. |
| `std::unique_ptr<Component> extractComponent(Component * component)` | Entfernt die Komponente aus der Entität, ohne sie zu zerstören, und gibt ihren Besitz zurück oder `nullptr`, wenn sie null ist oder nicht zur Entität gehört. |
| `Component * getComponentByName(const std::string & typeName)` | Gibt die erste Komponente zurück, deren einfacher Typname mit `typeName` übereinstimmt, oder `nullptr`, wenn keine vorhanden ist. |
| `const Component * getComponentByName(const std::string & typeName) const` | Konstante Version: durchläuft die Komponenten und gibt die erste zurück, deren einfacher Typname aus dem Cache von `nombreSimpleTipo` mit `typeName` übereinstimmt, oder `nullptr`, wenn keine vorhanden ist. |
| `bool hasComponent(const std::string & typeName) const` | Gibt `true` zurück, wenn die Entität eine Komponente mit diesem einfachen Typnamen besitzt. |
| `ListaDE<Component * > * getComponents()` | Gibt die (nicht besitzende) Komponentenliste der Entität zurück. |
| `const ListaDE<Component * > * getComponents() const` | Gibt die (nicht besitzende) Komponentenliste der Entität in konstanter Version zurück. |
| `template<typename T> T * getComponent()` | Template, das die erste mit `dynamic_cast` in `T` konvertierbare Komponente zurückgibt oder `nullptr`, wenn keine vorhanden ist. |
| `template<typename T> const T * getComponent() const` | Schreibgeschütztes Template, das die erste in `const T` konvertierbare Komponente zurückgibt oder `nullptr`, wenn keine vorhanden ist. |
| `virtual bool saveEntity(std::string filename) = 0` | Speichert die Entität in ihrer Binärdatei (den endgültigen Namen bestimmt die abgeleitete Klasse). Gibt `false` zurück, wenn die Datei nicht geöffnet werden konnte. |
| `virtual bool loadEntity(std::string filename) = 0` | Lädt die Entität aus ihrer Binärdatei (den endgültigen Namen bestimmt die abgeleitete Klasse). Gibt `false` zurück, wenn die Datei nicht geöffnet werden konnte. |
| `virtual Transform * getGlobalTransform()` | Gibt das globale `Transform` zurück: das lokale, zusammengesetzt mit dem globalen des Elternobjekts (oder dem Ursprungs-Transform) und, wenn ein aktiver `SocketHueso` vorhanden ist, mit der Knochenmatrix des `AnimadorEsqueletico` des Elternobjekts. Der `SocketHueso` wird nur gesucht, wenn die Entität einen hat, gemäß dem Zähler, den `addComponent`, `deleteComponent`, `extractComponent` und `clearComponents` pflegen. Gibt das lokale zurück, wenn kein Elternobjekt vorhanden ist oder dieses die Einheit ist, verwendet die Berechnung wieder, wenn sich nichts geändert hat, und verweist immer auf dasselbe interne Member; `nullptr`, wenn kein `Transform` vorhanden ist. |

### `struct Entity::CacheTransformGlobal`

Cache des zuletzt berechneten globalen Transforms: gibt an, ob er gültig ist, den verwendeten Eltern-Transform und die 10 Werte (Position, Winkel und Achse, Skalierung) des lokalen und des Eltern-Transforms bei dieser Berechnung.

## [`Entity/EntitySerializacion.cpp`](../../FunshiEngineGL/src/Entity/EntitySerializacion.cpp)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `void saltarInterfazNativaAnterior(std::ifstream * file)` | Überspringt im Stream den Binärblock einer `UIComponent`-Komponente (Marke, Version, aktiv, z, Größe und Daten), damit das Lesen des Objekts ausgerichtet bleibt; setzt `failbit`, wenn die Marke nicht übereinstimmt oder die Größe 4 MiB übersteigt. |
| `void capturarTransform10(const Transform * t,float out[10])` | Kopiert die 10 Werte des Transforms in `out`: Translation (3), Rotation als Winkel und Achse (4) und Skalierung (3). |
| `bool esTransformIdentidad(const Transform * t)` | Gibt `true` zurück, wenn das Transform eine Nulltranslation, einen Rotationswinkel von null und auf allen drei Achsen die Skalierung 1 hat (Toleranz 1e-6). |
