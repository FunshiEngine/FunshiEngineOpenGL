# API-Referenz — Entity

[Español](Entity.md) · [English](Entity.en.md) · [Português](Entity.pt.md) · [Русский](Entity.ru.md) · **Deutsch** · [日本語](Entity.ja.md)

Gemeinsame Basis der Szenenobjekte. `Entity` verwaltet den Besitz der Komponenten, die Eltern-Kind-Hierarchie, die Berechnung des globalen Transforms und den gemeinsamen Teil des binären Objektformats.

Jede Datei von `FunshiEngineGL/src/` wird mit ihren Klassen, Structs, Unions und Enums aufgeführt; unter jedem Typ listet eine Tabelle alle seine Memberfunktionen. Funktionen, die zu keinem Typ gehören (frei, auf Namespace-Ebene oder dateiintern), stehen am Ende jeder Datei.

## [`Entity/Entity.h`](../../FunshiEngineGL/src/Entity/Entity.h)

### `class Entity`

Abstrakte Basisklasse der Szenenobjekte: besitzt ihre Komponenten (erzeugt immer einen eigenen `Transform`), hält ihren Platz in der Hierarchie (Elternknoten, Kinder und Ursprungs-Transform) und berechnet den globalen Transform mit Cache. Implementiert den gemeinsamen Teil der binären Serialisierung (Header, Ursprungs-Transform und Komponenten mit Blockgröße) und delegiert die eigenen Attribute und die Dateinamen an die abgeleitete Klasse, etwa `GameObject`.

| Funktion | Beschreibung |
|---|---|
| `void clearComponents()` | Leert die Komponentenliste und den Typindex von `getComponent` und zerstört danach alle Komponenten, die die Entität besitzt. |
| `void invalidarConsultasPorTipo()` | Leert den Typindex von `getComponent`. Wird von `addComponent`, `deleteComponent` und `extractComponent` nach dem Ändern der Liste (vor dem Zerstören der entfernten Komponente) und von `clearComponents` aufgerufen. Meldet außerdem eine Hierarchieänderung mit `avisarCambioJerarquia`. |
| `void avisarCambioComponentes()` | Erhöht den Komponenten-Änderungszähler der Szenen-Registry, falls die Entität einen hat. Aufgerufen von `addComponent` (beim Hinzufügen), `deleteComponent`, `extractComponent` und `clearComponents`. |
| `template<typename T> T * buscarComponente() const` | Löst `getComponent<T>` über den Typindex auf; ist der Typ dort noch nicht vorhanden, durchläuft es die Liste mit `dynamic_cast` bis zur ersten Komponente, die ein `T` ist oder von `T` abgeleitet ist, und vermerkt das Ergebnis, auch wenn es `nullptr` ist. |
| `virtual std::uint32_t serializeFlags() const` | Gibt die Flags zurück, die in den Header der Binärdatei der Entität geschrieben werden; die Basisimplementierung gibt 0 zurück. |
| `virtual void serializeLocalAtributes() = 0` | Schreibt die eigenen Attribute der konkreten Entität (ID, Name, Zustand, Tag) in die Binärdatei; wird von jeder abgeleiteten Klasse implementiert. |
| `virtual void deserializeLocalAtributes() = 0` | Liest aus den Binärdaten die eigenen Attribute der konkreten Entität; wird von jeder abgeleiteten Klasse implementiert. |
| `void serializeGlobalAtributes()` | Schreibt den Header der Binärdatei (Marke `FOB2`, Version 2 und Flags der abgeleiteten Klasse), danach den Ursprungs-Transform und zuletzt die lokalen Attribute der abgeleiteten Klasse. |
| `void serializeExternalAtributes()` | Schreibt die Attribute, die nicht zur Entität selbst gehören; derzeit den Ursprungs-Transform. |
| `void serializeTransformOrigin()` | Schreibt ein Byte, das angibt, ob ein Ursprungs-Transform vorhanden ist, und, falls ja, den Typnamen `TransformOrigin`, eine Blockgröße und die Daten des `Transform`, wobei am Ende zurückgesprungen wird, um die tatsächlich geschriebene Größe einzutragen. |
| `void deserializeGlobalAtributes()` | Erkennt den Header `FOB2` und speichert, wenn er gültig ist, die Version und die Leseflags; andernfalls wird zurückgespult und das Format von Version 1 angenommen. Anschließend werden das Ursprungs-Transform und die lokalen Attribute der abgeleiteten Klasse gelesen. |
| `void deserializeExternalAtributes()` | Liest die Attribute, die nicht zur Entität selbst gehören; derzeit das Ursprungs-Transform. |
| `void deserializeTransformOrigin()` | Liest das Ursprungs-Transform entsprechend der Version der Binärdaten: ist es vorhanden und der Name `TransformOrigin`, wird ein eigenes `Transform` erstellt, wenn keines vorhanden ist, und seine Daten werden geladen; in Version 2 geht das Lesen nicht über die Größe des Blocks hinaus (`AdaptadorFlujo::LimitePayload`) und springt danach ans Ende des Blocks. Bei fehlenden oder ungültigen Daten bleibt das Ursprungs-Transform `nullptr`. Beim Verlassen meldet sie eine Hierarchieänderung mit `avisarCambioJerarquia`. |
| `void serializeEntityComponents()` | Schreibt die Anzahl der Komponenten und jede einzelne als Typname, Blockgröße und Daten in zwei Durchläufen: zuerst alle außer `PropiedadesEscena` und `RigidBody` und danach diese beiden, damit der `RigidBody` beim Lesen seinen Collider vorfindet. |
| `void deserializeEntityComponents(GameObject & owner)` | Leert die Komponenten und liest aus den Binärdaten die Anzahl und jede Komponente, die mit `ComponentFactory` für `owner` erstellt, mit ihren Daten geladen und hinzugefügt wird; in Version 2 geht das Lesen jeder Komponente nicht über die Größe ihres Blocks hinaus (`AdaptadorFlujo::LimitePayload`), unbekannte Typen werden anhand der Größe übersprungen und bei ungültigen Werten wird abgebrochen. Am Ende wird für jede Komponente, die `addComponent` angenommen hat, `onLoaded(owner)` aufgerufen. |
| `virtual void serializeEntity()` | Erweiterungspunkt des Schreibens; die Basisimplementierung schreibt die globalen Attribute mit `serializeGlobalAtributes`. |
| `virtual void deserializeEntity()` | Erweiterungspunkt des Lesens; die Basisimplementierung liest die globalen Attribute mit `deserializeGlobalAtributes`. |
| `Entity()` | Erzeugt eine Entität ohne Elternknoten mit einer Komponentenliste, die einen eigenen `Transform` enthält. |
| `Entity(Entity * origin)` | Erzeugt eine Entität mit einem eigenen `Transform`, übernimmt `origin` als Elternknoten und dessen `Transform` als Ursprungs-Transform und registriert sich als Kind von `origin`, falls dieses nicht null ist. |
| `virtual ~Entity()` | Entfernt sich aus der Kinderliste seines Elternobjekts, löst seine Kinder (Elternobjekt und Ursprungs-Transform auf `nullptr`) und zerstört seine Komponenten. Meldet außerdem eine Hierarchieänderung mit `avisarCambioJerarquia`. |
| `Binario * getMyBinario()` | Gibt das zum Lesen und Schreiben der Entität verwendete `Binario` zurück oder `nullptr`, wenn keines vorhanden ist. |
| `void setOriginTransform(Transform * newOriginTransform)` | Gibt den eigenen Ursprungs-Transform frei, falls vorhanden, und verwendet den angegebenen Transform als Ursprung, ohne dessen Besitz zu übernehmen. Meldet außerdem eine Hierarchieänderung mit `avisarCambioJerarquia`. |
| `Transform * getOriginTransform() const` | Gibt das Ursprungs-Transform zurück (das des Elternobjekts oder ein aus den Binärdaten gelesenes) oder `nullptr`, wenn keines vorhanden ist. |
| `void setParentEntity(Entity * parent)` | Ändert das Elternobjekt: Entfernt sich aus den Kindern des vorherigen Elternobjekts, fügt sich denen des neuen hinzu und verwendet dessen `Transform` als Ursprungs-Transform (oder keinen, wenn das Elternobjekt `nullptr` ist); tut nichts, wenn sich das Elternobjekt nicht ändert. |
| `Entity * getParentEntity() const` | Gibt die Elternentität zurück oder `nullptr`, wenn keine vorhanden ist. |
| `const std::vector<Entity * > & getChildEntities() const` | Gibt die Liste der direkten Kindentitäten zurück. |
| `bool addComponent(Component * component)` | Ist der Zeiger bereits eine Komponente der Entität, wird `false` zurückgegeben, ohne ihn anzurühren; andernfalls wird sein Besitz übernommen und er über die Überladung hinzugefügt, die einen `std::unique_ptr` erhält, deren Ergebnis zurückgegeben wird. |
| `bool addComponent(std::unique_ptr<Component> component)` | Fügt die Komponente hinzu und übernimmt ihren Besitz, es sei denn, sie ist null. Erlaubt nur einen Collider pro Objekt und nur eine Komponente pro Typ, außer bei den Typen, die der `CatalogoComponentes` als mehrfach markiert; wird sie abgelehnt, wird die Komponente zerstört. Gibt `true` zurück, wenn sie hinzugefügt wurde, und `false`, wenn sie abgelehnt wurde. |
| `void deleteComponent(Component * component)` | Entfernt die Komponente aus der Liste und zerstört sie; tut nichts, wenn sie null ist oder nicht zur Entität gehört. |
| `std::unique_ptr<Component> extractComponent(Component * component)` | Entfernt die Komponente aus der Entität, ohne sie zu zerstören, und gibt ihren Besitz zurück oder `nullptr`, wenn sie null ist oder nicht zur Entität gehört. |
| `Component * getComponentByName(const std::string & typeName)` | Gibt die erste Komponente zurück, deren einfacher Typname mit `typeName` übereinstimmt, oder `nullptr`, wenn keine vorhanden ist. |
| `void fijarContadorCambiosComponentes(std::uint64_t * contador)` | Setzt den Komponenten-Änderungszähler der Szenen-Registry, in der sich die Entität befindet; die Registry übergibt ihn beim Registrieren und `nullptr` beim Herausnehmen. Außerhalb einer Szene melden Hinzufügungen und Entfernungen von Komponenten niemandem etwas. |
| `const Component * getComponentByName(const std::string & typeName) const` | Konstante Version: durchläuft die Komponenten und gibt die erste zurück, deren einfacher Typname aus dem Cache von `nombreSimpleTipo` mit `typeName` übereinstimmt, oder `nullptr`, wenn keine vorhanden ist. |
| `bool hasComponent(const std::string & typeName) const` | Gibt `true` zurück, wenn die Entität eine Komponente mit diesem einfachen Typnamen besitzt. |
| `ListaDE<Component * > * getComponents()` | Gibt die (nicht besitzende) Komponentenliste der Entität zurück. Sie dient nur zur Abfrage: Hinzufügen und Entfernen laufen über `addComponent`, `deleteComponent` und `extractComponent`, die den Typindex von `getComponent` aktuell halten. |
| `const ListaDE<Component * > * getComponents() const` | Gibt die (nicht besitzende) Komponentenliste der Entität in konstanter Version zurück. |
| `template<typename T> T * getComponent()` | Template, das die erste Komponente in Einfügereihenfolge zurückgibt, die ein `T` ist oder von `T` abgeleitet ist (`getComponent<Collider>()` findet jeden Collider), oder `nullptr`, wenn keine vorhanden ist. Die Antwort stammt aus dem Typindex der Entität: Eine wiederholte Abfrage, ob der Typ vorhanden ist oder nicht, durchläuft die Liste nicht erneut. |
| `template<typename T> const T * getComponent() const` | Schreibgeschütztes Template mit demselben Ergebnis wie die veränderliche Version, als `const T *`; es teilt sich den Typindex. |
| `virtual bool saveEntity(std::string filename) = 0` | Speichert die Entität in ihrer Binärdatei (den endgültigen Namen bestimmt die abgeleitete Klasse). Gibt `false` zurück, wenn die Datei nicht geöffnet werden konnte. |
| `virtual bool loadEntity(std::string filename) = 0` | Lädt die Entität aus ihrer Binärdatei (den endgültigen Namen bestimmt die abgeleitete Klasse). Gibt `false` zurück, wenn die Datei nicht geöffnet werden konnte. |
| `virtual Transform * getGlobalTransform()` | Gibt das globale `Transform` zurück: das lokale, zusammengesetzt mit dem globalen des Elternobjekts (oder dem Ursprungs-Transform) und, wenn ein aktiver `SocketHueso` vorhanden ist, mit der Knochenmatrix des `AnimadorEsqueletico` des Elternobjekts. Die Abfrage des `SocketHueso` auf jeder Ebene stammt aus dem Typindex von `getComponent`, ohne die Liste zu durchlaufen, wenn keiner vorhanden ist. Gibt das lokale zurück, wenn kein Elternobjekt vorhanden ist oder dieses die Einheit ist, verwendet die Berechnung wieder, wenn sich nichts geändert hat, und verweist immer auf dasselbe interne Member; `nullptr`, wenn kein `Transform` vorhanden ist. Die Berechnung wird wiederverwendet, solange das verwendete lokale `Transform` und das globale des Elternteils dieselben Objekte mit derselben Revision (`Transform::getRevision()`) sind; mit aktivem `SocketHueso` wird bei jeder Abfrage neu berechnet. Hat ein Durchlauf von `SceneRegistry::actualizarTransformsGlobales` das globale Transform der Entität festgehalten und hat sich seitdem keine `Transform`-Revision und keine Hierarchie geändert, gibt sie das festgehaltene Ergebnis zurück, ohne die Eltern hinaufzugehen; Entitäten mit einem `SocketHueso` an sich oder an einem Vorfahren werden nicht festgehalten. |
| `static void avisarCambioJerarquia()` | Erhöht den globalen Zähler der Änderungen, die ein globales Transform ändern können, ohne ein `Transform` zu schreiben: Elternteil, Ursprungs-Transform oder Komponenten einer Entität. |
| `static std::uint64_t empezarPasadaTransforms()` | Beginnt einen Durchlauf der globalen Transforms: macht die vom vorherigen Durchlauf festgehaltenen Ergebnisse ungültig und gibt die Nummer des neuen Durchlaufs zurück. |
| `void actualizarGlobalEnPasada(std::uint64_t pasada)` | Berechnet das globale Transform der Entität aus dem im selben Durchlauf festgehaltenen globalen Transform ihres Elternteils (oder mit `getGlobalTransform` abgefragt, wenn das Elternteil den Durchlauf nicht durchlaufen hat) und hält es mit der Durchlaufnummer fest. Vermerkt, ob das globale Transform einem Knochen folgen kann: die Entität hat ein `SocketHueso`, ihr Elternteil folgt einem oder das Elternteil hat den Durchlauf nicht durchlaufen. |
| `static void terminarPasadaTransforms(std::uint64_t pasada)` | Vermerkt den Revisionszähler von `Transform` und den Zähler der Hierarchieänderungen und macht den Durchlauf gültig. |
| `static bool pasadaTransformsVigente(std::uint64_t pasada)` | Gibt `true` zurück, wenn der Durchlauf der zuletzt beendete ist und sich seitdem keine `Transform`-Revision und keine Hierarchie geändert hat. |
| `Transform * calcularGlobal(Transform * local,Transform * parentGlobal)` | Setzt das lokale `Transform` mit dem globalen des Elternteils (oder dem Ursprungs-Transform) zusammen: ohne Elternteil gibt sie das lokale zurück; mit aktivem `SocketHueso` und einem `AnimadorEsqueletico` am Elternteil geht sie über die Knochenmatrix und berechnet immer neu; mit einem Identitäts-Elternteil gibt sie das lokale zurück; andernfalls verwendet sie `globalTransformCache` wieder, wenn sich die verwendeten `Transform`s und ihre Revisionen nicht geändert haben, und berechnet und zerlegt es sonst neu. |

### `struct Entity::CacheTransformGlobal`

Eingaben des zuletzt berechneten globalen Transforms: ob es gültig ist, das verwendete lokale `Transform` und das globale des Elternteils (oder das Ursprungs-Transform) und ihre Revisionen bei dieser Berechnung.

### `struct Entity::ConsultaPorTipo`

Eintrag des Typindex von `getComponent`: die Adresse des `std::type_info` des angefragten Typs und die gefundene Komponente als `void *` (`nullptr`, wenn keine vorhanden ist).

## [`Entity/EntitySerializacion.cpp`](../../FunshiEngineGL/src/Entity/EntitySerializacion.cpp)

### `struct Entity::deserializeTransformOrigin::AvisoAlSalir`

Lokaler Wächter von `Entity::deserializeTransformOrigin`, der beim Verlassen der Funktion auf jedem Weg die Änderung der Hierarchie meldet.

| Funktion | Beschreibung |
|---|---|
| `~AvisoAlSalir()` | Ruft `Entity::avisarCambioJerarquia` auf. |

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `void saltarInterfazNativaAnterior(std::ifstream * file)` | Überspringt im Stream den Binärblock einer `UIComponent`-Komponente (Marke, Version, aktiv, z, Größe und Daten), damit das Lesen des Objekts ausgerichtet bleibt; setzt `failbit`, wenn die Marke nicht übereinstimmt oder die Größe 4 MiB übersteigt. |
| `bool esTransformIdentidad(const Transform * t)` | Gibt `true` zurück, wenn das Transform eine Nulltranslation, einen Rotationswinkel von null und auf allen drei Achsen die Skalierung 1 hat (Toleranz 1e-6). |
