# API-Referenz — Fisicas

[Español](Fisicas.md) · [English](Fisicas.en.md) · [Português](Fisicas.pt.md) · [Русский](Fisicas.ru.md) · **Deutsch** · [日本語](Fisicas.ja.md)

Physiksimulations-Subsystem der Engine auf Basis von Bullet. Stellt die Fassade `PhysicsEngine` bereit, die für Simulationsschritt, Strahlen, Schwerkraft und Kontaktereignisse an ein Backend `IPhysicsBackend` (implementiert durch `BulletPhysicsAdapter`) delegiert, und fügt Hilfsfunktionen für Kollisionsformen (konvexe Hüllen, blockweise Terrains) sowie die Überlappungserkennung für Collider ohne `RigidBody` hinzu.

Jede Datei von `FunshiEngineGL/src/` wird mit ihren Klassen, Structs, Unions und Enums aufgeführt; unter jedem Typ listet eine Tabelle alle seine Memberfunktionen. Funktionen, die zu keinem Typ gehören (frei, auf Namespace-Ebene oder dateiintern), stehen am Ende jeder Datei.

## [`Fisicas/BulletPhysicsAdapter.h`](../../FunshiEngineGL/src/Fisicas/BulletPhysicsAdapter.h)

### `struct FiltroCapasFisica`

Filter der Broadphase von Bullet (`btOverlapFilterCallback`), den `BulletPhysicsAdapter` installiert. Akzeptiert nur Paare, deren Kollisionsebenen-Gruppen und -Masken in beiden Richtungen übereinstimmen, und verwirft Paare aus zwei statischen oder kinematischen Körpern.

| Funktion | Beschreibung |
|---|---|
| `bool needBroadphaseCollision(btBroadphaseProxy * a,btBroadphaseProxy * b) const override` | Gibt `true` zurück, wenn die Gruppe jedes Proxys in der Maske des anderen enthalten ist und nicht beide statische oder kinematische Objekte sind; andernfalls `false`. |

### `class BulletPhysicsAdapter`

Implementierung von `IPhysicsBackend` auf einer `btDiscreteDynamicsWorld` von Bullet. Führt das Register der `RigidBody` und darüber, welche davon in die Welt eingefügt sind, wendet die Physikkonfiguration des Projekts an (Frequenz, Teilschritte, Ruhezustand, unsichtbarer Boden, Ebenenmatrix), schreitet die Simulation mit festem Schritt voran und übersetzt die Kontakt-Manifolds in `EventoContacto` für Beginn, Andauern und Ende.

| Funktion | Beschreibung |
|---|---|
| `void sincronizarCuerpoEnMundo(RigidBody * body)` | Fügt einen Körper in die Welt ein oder entfernt ihn daraus, je nachdem, ob er einen Bullet-Körper, einen Collider und eine aktive Simulation hat: Beim Eintritt werden ihm Gruppe und Ebenenmaske, Ruhezustand und geltende Schwerkraft zugewiesen; war er bereits vorhanden, werden zusammengesetzte Teilformen und seine AABB aktualisiert, falls diese verschmutzt ist; beim Austritt wird er entfernt, sein Bodenzustand gelöscht und seine Kontakte vergessen. |
| `void sincronizarTodosEnMundo()` | Wendet `sincronizarCuerpoEnMundo` auf jeden registrierten Körper an. |
| `void olvidarContactosDe(Collider * quitado)` | Löscht die Kontakte des angegebenen Colliders, entfernt ihn aus der Kontaktliste der übrigen registrierten Collider und entfernt die Paare des vorherigen Schritts und die ausstehenden Ereignisse, die ihn enthalten. |
| `void aplicarConfiguracion()` | Liest die Physikkonfiguration aus `ConfigRendimiento`: hat sich die Ebenensignatur geändert, fügt sie die Körper mit ihrer neuen Gruppe und Maske erneut ein, fügt den unsichtbaren Boden gemäß `pisoInvisible` hinzu oder entfernt ihn und wendet, falls sich `dormir` geändert hat, den Ruhezustand erneut auf die Körper der Welt an. |
| `void aplicarReposo(RigidBody * body) const` | Erzwingt `DISABLE_DEACTIVATION` im Bullet-Körper, wenn der Ruhezustand im Projekt deaktiviert ist oder der Körper nicht schlafen kann; andernfalls setzt sie einen Körper mit deaktivierter Deaktivierung wieder auf `ACTIVE_TAG`. |
| `static int grupoCapa(int capa)` | Gibt die Bullet-Kollisionsgruppe einer Projektebene zurück: das Bit `1 << (capa & 31)`. |
| `static int mascaraCapa(int capa)` | Gibt die Bullet-Kollisionsmaske einer Ebene gemäß der Ebenenmatrix der Physikkonfiguration des Projekts zurück. |
| `RigidBody * cuerpoRegistrado(const btCollisionObject * objeto) const` | Gibt den im `userPointer` des Bullet-Objekts gespeicherten `RigidBody` zurück, wenn er in die Welt eingefügt und die Simulation aktiv ist; `nullptr` für den Boden, einen inaktiven oder einen nicht registrierten Körper. |
| `BulletPhysicsAdapter()` | Erzeugt die Kollisionskonfiguration, den Dispatcher, die DBVT-Broadphase, den Solver für sequenzielle Impulse und die dynamische Welt mit der Schwerkraft `kGravedadPorDefectoY`; installiert den Ebenenfilter und den Callback für den Beginn des Teilschritts, erzeugt den statischen flachen Boden bei y = -1 und wendet die Projektkonfiguration an. |
| `void stepSimulation(float deltaTime) override` | Wendet die Konfiguration an, synchronisiert die Körper und schreitet die Welt um `deltaTime` Sekunden mit festem Zeitschritt `1/hz` und einer Obergrenze für Teilschritte fort, wobei markiert wird, ob diese überschritten wurde. Anschließend werden die Manifolds durchlaufen: Der Bodenzustand und die Kontakte jedes Colliders werden aktualisiert, pro Paar wird ein `EventoContacto` erzeugt (Beginn oder Fortdauer, mit dem Punkt des größten Impulses), und für Paare, die sich nicht mehr berühren, werden Endereignisse erzeugt. |
| `void addRigidBody(RigidBody * body) override` | Registriert den Körper (falls er einen Bullet-Körper hat), fügt ihn gegebenenfalls in die Welt ein, erzwingt `DISABLE_SIMULATION`, wenn seine Simulation nicht aktiv ist, und wendet die aktuelle Schwerkraft der Welt auf ihn an. |
| `void removeRigidBody(RigidBody * body) override` | Entfernt den Körper aus der Registry und, falls er eingefügt war, aus der Bullet-Welt und vergisst alle Kontakte seines Colliders. |
| `std::vector<EventoContacto> tomarEventosContacto() override` | Gibt die im letzten Schritt akkumulierten Kontaktereignisse zurück und leert die interne Liste. |
| `void tomarEventosContacto(std::vector<EventoContacto> & salida) override` | Legt die im letzten Schritt gesammelten Kontaktereignisse in `salida` ab, indem ihr Speicher mit der internen Liste getauscht wird, die leer zurückbleibt; keiner der beiden Vektoren verliert seine Kapazität. |
| `void fijarGravedad(float x,float y,float z) override` | Legt die Schwerkraft der Bullet-Welt fest und gibt sie mittels `aplicarGravedadMundo` an jeden registrierten Körper weiter. |
| `void gravedad(float & x,float & y,float & z) const override` | Schreibt die aktuelle Schwerkraft der Welt in `x`, `y`, `z`; ohne Welt wird (0, `kGravedadPorDefectoY`, 0) zurückgegeben. |
| `ResultadoRaycast raycast(float ox,float oy,float oz,float dx,float dy,float dz,float alcance,std::uint32_t mascaraCapas) override` | Wendet die Konfiguration an, synchronisiert die Körper und wirft einen Strahl vom Ursprung in der angegebenen Richtung bis `alcance`, beschränkt auf die Ebenen von `mascaraCapas`. Gibt den nächstgelegenen Treffer mit Entfernung, Punkt, Normale und getroffenem Collider zurück (den exakten Sub-Collider, wenn der Körper zusammengesetzt ist); ohne Treffer bleibt `impacto` auf `false`. |
| `ResultadoRaycast raycastIgnorando(float ox,float oy,float oz,float dx,float dy,float dz,float alcance,std::uint32_t mascaraCapas,const void * ignorarObjeto) override` | Wie `raycast`, sammelt jedoch alle Treffer und gibt den nächstgelegenen zurück, dessen Collider (oder Wurzel-Collider) nicht zum Objekt `ignorarObjeto` gehört. Ist `ignorarObjeto` `nullptr`, wird an `raycast` delegiert. |
| `EstadisticasMundoFisico estadisticas() const override` | Gibt die Anzahl der aktiven und schlafenden nicht statischen Körper der Welt, die überlappenden Paare der Broadphase und ob der letzte Schritt die Obergrenze der Teilschritte überschritten hat, zurück. |
| `void fijarAvisoPasoFijo(std::function<void (float)> aviso) override` | Speichert die Funktion, die zu Beginn jedes festen Bullet-Teilschritts mit dessen Dauer aufgerufen wird; eine leere Funktion deaktiviert die Benachrichtigung. |
| `static ParColliders ordenarPar(Collider * a,Collider * b)` | Gibt das nach Speicheradresse geordnete Collider-Paar zurück, damit `(a, b)` und `(b, a)` denselben Kontakt bezeichnen. |
| `static void alEmpezarSubpaso(btDynamicsWorld * mundo,btScalar paso)` | Pre-Tick-Callback von Bullet: holt den Adapter aus den Benutzerinformationen der Welt und ruft, falls vorhanden, die Benachrichtigung über den festen Schritt mit der Dauer des Teilschritts auf. |
| `~BulletPhysicsAdapter()` | Entfernt den unsichtbaren Boden aus der Welt, falls er eingefügt war, und gibt Körper und Form des Bodens, die dynamische Welt, den Solver, die Broadphase, den Dispatcher und die Kollisionskonfiguration von Bullet frei. |

### `struct BulletPhysicsAdapter::PuntoPaso`

Kontaktpunkt eines Simulationsschritts: geordnetes Collider-Paar, Position in der Welt, Normale vom ersten Collider des Paares aus, angewendeter Impuls und ob einer der Körper ein Sensor ist. Der Vektor, der sie enthält, wird zwischen Frames wiederverwendet.

## [`Fisicas/BulletPhysicsAdapter.cpp`](../../FunshiEngineGL/src/Fisicas/BulletPhysicsAdapter.cpp)

### `struct BulletPhysicsAdapter::raycast::ClosestSubShapeCallback`

Lokaler Callback von `BulletPhysicsAdapter::raycast`, abgeleitet von `btCollisionWorld::ClosestRayResultCallback`. Speichert zusätzlich zum nächstgelegenen Treffer in `subShapeIdx` den Index der getroffenen Teilform (oder des Dreiecks), um den Sub-Collider eines zusammengesetzten Körpers aufzulösen.

| Funktion | Beschreibung |
|---|---|
| `ClosestSubShapeCallback(const btVector3 & from,const btVector3 & to)` | Konstruiert den Callback für den Strahl zwischen `from` und `to`, mit `subShapeIdx` auf -1. |
| `btScalar addSingleResult(btCollisionWorld::LocalRayResult & rayResult,bool normalInWorldSpace) override` | Registriert den Teilformindex des Ergebnisses (`m_shapePart` oder, falls negativ, `m_triangleIndex`; -1 ohne lokale Information) und delegiert an die Basisimplementierung, deren Rückgabewert sie zurückgibt. |

### `struct BulletPhysicsAdapter::raycastIgnorando::AllHitsSubShapeCallback`

Lokaler Callback von `BulletPhysicsAdapter::raycastIgnorando`, abgeleitet von `btCollisionWorld::AllHitsRayResultCallback`. Speichert zu jedem Treffer des Strahls in `subShapeIndices` den Index der getroffenen Teilform oder des Dreiecks, in derselben Reihenfolge wie die Kollisionsobjekte.

| Funktion | Beschreibung |
|---|---|
| `AllHitsSubShapeCallback(const btVector3 & from,const btVector3 & to)` | Konstruiert den Callback, der alle Treffer des Strahls zwischen `from` und `to` sammelt. |
| `btScalar addSingleResult(btCollisionWorld::LocalRayResult & rayResult,bool normalInWorldSpace) override` | Fügt `subShapeIndices` den Teilform- oder Dreiecksindex des Treffers hinzu (-1 ohne lokale Information) und delegiert an die Basisimplementierung, deren Wert sie zurückgibt. |

## [`Fisicas/CascoConvexo.h`](../../FunshiEngineGL/src/Fisicas/CascoConvexo.h)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `std::unique_ptr<btConvexHullShape> crearCascoConvexo(const std::vector<vec3> & vertices,bool simplificar)` | Erstellt eine `btConvexHullShape` mit den angegebenen Vertices und optimiert sie, sodass nur die Punkte der Hülle erhalten bleiben; degeneriert sie, werden die Vertices unverändert verwendet, und mit `simplificar` und mehr als `kMaxPuntosCasco` Punkten wird sie durch eine angenäherte Hülle aus `btShapeHull` ersetzt. Gibt bei weniger als 4 Vertices `nullptr` zurück. |

## [`Fisicas/ContactoFisico.h`](../../FunshiEngineGL/src/Fisicas/ContactoFisico.h)

### `enum TipoContacto`

Phase eines Kontakts zwischen zwei Collidern: `Inicio` (erster Schritt, in dem sie sich berühren), `Persistencia` (bleiben in Kontakt) oder `Fin` (berühren sich nicht mehr).

### `struct EventoContacto`

Kontaktereignis zwischen zwei Collidern, das vom Physik-Backend und von `DetectorColisionesSinCuerpo` ausgegeben wird: die beiden Collider, die Phase (`TipoContacto`), Kontaktpunkt und -normale, der angewendete Impuls und ob der Kontakt ein Sensorkontakt ist (ohne physikalische Reaktion).

## [`Fisicas/DetectorColisionesSinCuerpo.h`](../../FunshiEngineGL/src/Fisicas/DetectorColisionesSinCuerpo.h)

### `class DetectorColisionesSinCuerpo`

Geometrischer Überlappungsdetektor für Collider ohne `RigidBody`. Verwendet eine eigene `btCollisionWorld`, um die Paare auszuwerten, bei denen mindestens einem Objekt der Körper fehlt, ohne physikalische Reaktion anzuwenden, und gibt als Sensor markierte Kontaktereignisse für Beginn, Andauern und Ende aus.

| Funktion | Beschreibung |
|---|---|
| `DetectorColisionesSinCuerpo()` | Erzeugt die Kollisionskonfiguration, den Dispatcher, die DBVT-Broadphase und die `btCollisionWorld`, die er für die Paartests verwendet. |
| `~DetectorColisionesSinCuerpo()` | Standarddestruktor: gibt die Kollisionswelt und ihre Bullet-Komponenten frei. |
| `DetectorColisionesSinCuerpo(const DetectorColisionesSinCuerpo &) = delete` | Gelöschter Kopierkonstruktor: `DetectorColisionesSinCuerpo` kann nicht kopiert werden. |
| `DetectorColisionesSinCuerpo & operator =(const DetectorColisionesSinCuerpo &) = delete` | Gelöschter Kopierzuweisungsoperator: `DetectorColisionesSinCuerpo` kann nicht kopiert werden. |
| `std::vector<EventoContacto> detectar(ListaDE<GameObject * > * objetos)` | Durchläuft die aktiven Objekte mit Collider, filtert mit einem Sweep entlang X und der Ebenenmatrix die Paare mit mindestens einem Collider ohne `RigidBody`, deren AABBs sich berühren, und prüft sie mit `contactPairTest`. Registriert die Kontakte in den Collidern und gibt die Ereignisse für Beginn, Fortdauer und Ende des Bildes zurück; bei einer Null- oder leeren Liste wird der Verlauf geleert und ein leerer Vektor zurückgegeben. |
| `void limpiar()` | Verwirft den Verlauf der Kontaktpaare des vorherigen Frames. |
| `static ParColliders ordenarPar(Collider * a,Collider * b)` | Gibt das nach Speicheradresse geordnete Collider-Paar zurück, um einen Kontakt unabhängig von der Reihenfolge zu identifizieren. |

## [`Fisicas/DetectorColisionesSinCuerpo.cpp`](../../FunshiEngineGL/src/Fisicas/DetectorColisionesSinCuerpo.cpp)

### `struct (anonym)::EntradaCollider`

Daten eines aktiven Colliders für einen Durchlauf von `DetectorColisionesSinCuerpo::detectar`: der Collider, seine Bullet-Form, globale Transformation, AABB, ob er einen `RigidBody` hat, seine Kollisionsebene und die Maske der Ebenen, mit denen er kollidiert.

### `struct (anonym)::CallbackPar`

Callback von `contactPairTest` von Bullet, der speichert, ob innerhalb der Toleranz ein Kontakt bestand, sowie Punkt und Normale des Punkts mit der geringsten Entfernung.

| Funktion | Beschreibung |
|---|---|
| `btScalar addSingleResult(btManifoldPoint & cp,const btCollisionObjectWrapper *,int,int,const btCollisionObjectWrapper *,int,int) override` | Ist die Entfernung des Punkts kleiner oder gleich der Kontakttoleranz und der besten registrierten, markiert sie den Kontakt und speichert den Mittelpunkt und die Normale. Gibt 0 zurück. |

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `btTransform construirTransformBullet(const Transform & globalTransform)` | Wandelt ein globales `Transform` der Engine (Translation und Achse-Winkel-Rotation in Grad) in eine `btTransform` um; verwendet die Y-Achse, wenn die Rotationsachse null ist. |
| `bool aabbSeSolapan(const btVector3 & minA,const btVector3 & maxA,const btVector3 & minB,const btVector3 & maxB)` | Gibt `true` zurück, wenn sich die beiden achsenparallelen Boxen auf allen drei Achsen überlappen, mit der Kontakttoleranz als Rand. |

## [`Fisicas/FormaFisicaTerreno.h`](../../FunshiEngineGL/src/Fisicas/FormaFisicaTerreno.h)

### `class FormaFisicaTerreno`

Bullet-Kollisionsform für ein Terrain, aufgeteilt in Blöcke innerhalb einer `btCompoundShape` im lokalen Raum des Terrains. Jeder Block ohne Löcher ist ein `btHeightfieldTerrainShape` mit eigenem Höhen-buffer, jeder Block mit Löchern ist ein Mesh `btBvhTriangleMeshShape` ohne die durchbrochenen Zellen, und ein vollständig hohler Block wird ausgelassen; hält die Kindformen und ihre buffer am Leben und erlaubt es, nur die Blöcke einer Region neu aufzubauen.

| Funktion | Beschreibung |
|---|---|
| `FormaFisicaTerreno()` | Standardkonstruktor: ohne Blöcke, mit Schrittweite 1 und Blöcken von 64 Zellen. |
| `~FormaFisicaTerreno()` | Standarddestruktor: gibt die Formen der Blöcke, ihre Meshes und ihre Höhenpuffer frei. |
| `FormaFisicaTerreno(const FormaFisicaTerreno &) = delete` | Gelöschter Kopierkonstruktor: `FormaFisicaTerreno` kann nicht kopiert werden. |
| `FormaFisicaTerreno & operator =(const FormaFisicaTerreno &) = delete` | Gelöschter Kopierzuweisungsoperator: `FormaFisicaTerreno` kann nicht kopiert werden. |
| `std::unique_ptr<btCompoundShape> construir(const funshi::assets::DatosTerrenoAsset & datos,int tamanoChunk=0,int paso=1)` | Erstellt alle Blöcke aus den Terraindaten mit der angegebenen Blockgröße (0 = die des Assets oder 64) und Abtastschrittweite und gibt die zusammengesetzte Form zurück, die sie enthält und deren Besitz an den Aufrufer übergeht. Stimmt die Heightmap nicht mit der Auflösung überein, wird eine leere zusammengesetzte Form zurückgegeben. |
| `static int pasoSimplificado(const funshi::assets::DatosTerrenoAsset & datos,float celdaMaxima=0.5f)` | Gibt die größte Zweierpotenz (bis 16) zurück, mit der die Kollisionszellen höchstens `celdaMaxima` groß sind und die die Zellen des Terrains teilt; 1, wenn die Zellen bereits so groß oder größer sind. |
| `void reconstruirRegion(btCompoundShape & compuesta,const funshi::assets::DatosTerrenoAsset & datos,int x0,int z0,int x1,int z1)` | Baut die Blöcke neu auf, die das Zellenrechteck [`x0`, `x1`] × [`z0`, `z1`] (plus eine Randzelle) berühren: entfernt ihre Formen aus der zusammengesetzten Form, baut sie mit der aktuellen Skalierung der zusammengesetzten Form neu auf und berechnet ihre AABB neu. |
| `int bloquesPorLado() const` | Gibt die Anzahl der Blöcke pro Seite des Rasters zurück. |
| `int paso() const` | Gibt die verwendete Schrittweite der Höhenabtastung zurück (1 = alle Vertices). |
| `int tamanoChunk() const` | Gibt die Größe jedes Blocks in Kollisionszellen zurück. |
| `int bloquesHeightfield() const` | Gibt zurück, wie viele Blöcke Heightfields sind (mit Form und ohne Dreiecks-Mesh). |
| `int bloquesMalla() const` | Gibt zurück, wie viele Blöcke Dreiecks-Meshes sind, weil sie Löcher haben. |
| `int bloquesVacios() const` | Gibt zurück, wie viele Blöcke keine Form haben, weil sie vollständig hohl sind. |
| `void armarBloque(Bloque & bloque,const funshi::assets::DatosTerrenoAsset & datos,int bx,int bz,float origen[3]) const` | Gibt die vorherige Form des Blocks (`bx`, `bz`) frei und baut sie neu auf: zentriertes Heightfield, wenn er keine Löcher hat, Dreiecks-Mesh ohne die Lochzellen, wenn er einige hat, oder nichts, wenn er vollständig hohl ist. Schreibt in `origen` die lokale Position des Kindes innerhalb der zusammengesetzten Form. |

### `struct FormaFisicaTerreno::Bloque`

Block der Terrainform: der Höhen-buffer des Heightfields, das Dreiecks-Mesh, falls der Block Löcher hat, und die resultierende Kollisionsform (null, wenn er vollständig hohl ist).

## [`Fisicas/FormaFisicaTerreno.cpp`](../../FunshiEngineGL/src/Fisicas/FormaFisicaTerreno.cpp)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `bool esHuecoFino(const fa::DatosTerrenoAsset & datos,int cx,int cz)` | Gibt `true` zurück, wenn die feine Zelle (`cx`, `cz`) des Terrains in der `holemap` als Loch markiert ist (Wert kleiner als 128). |
| `bool esHueco(const fa::DatosTerrenoAsset & datos,int paso,int cx,int cz)` | Gibt `true` zurück, wenn die Kollisionszelle (`cx`, `cz`), die `paso` × `paso` feine Zellen umfasst, ein Loch ist, weil die Mehrheit ihrer feinen Zellen Löcher sind; `false`, wenn das Terrain keine `holemap` hat. |
| `int pasoValido(int celdas,int paso)` | Gibt die größte Zweierpotenz bis zum Minimum aus `paso` und 16 zurück, die `celdas` exakt teilt. |

## [`Fisicas/IPhysicsBackend.h`](../../FunshiEngineGL/src/Fisicas/IPhysicsBackend.h)

### `struct ResultadoRaycast`

Ergebnis eines Raycasts der Physikwelt: ob ein Treffer vorlag, die Entfernung, Punkt und Normale des Treffers und der getroffene `Collider`.

### `struct EstadisticasMundoFisico`

Diagnosezähler der Physikwelt: aktive und schlafende Körper, Paare der Broadphase und ob der letzte Schritt mehr Teilschritte als das Maximum benötigte.

### `class IPhysicsBackend`

Schnittstelle des Physiksimulations-Backends, das `PhysicsEngine` verwendet: Simulationsschritt, Hinzufügen und Entfernen von `RigidBody`, Kontaktereignisse, globale Schwerkraft, Raycasts, Statistiken und Benachrichtigung über den festen Teilschritt. `BulletPhysicsAdapter` implementiert sie auf Basis von Bullet.

| Funktion | Beschreibung |
|---|---|
| `virtual ~IPhysicsBackend() = default` | Virtueller Standarddestruktor. |
| `virtual void stepSimulation(float deltaTime) = 0` | Schreitet die Simulation um `deltaTime` Sekunden fort. Rein virtuell. |
| `virtual void addRigidBody(RigidBody * body) = 0` | Registriert einen `RigidBody` in der Physikwelt. Rein virtuell. |
| `virtual void removeRigidBody(RigidBody * body) = 0` | Entfernt einen `RigidBody` aus der Physikwelt. Rein virtuell. |
| `virtual std::vector<EventoContacto> tomarEventosContacto() = 0` | Gibt die vom letzten Schritt erzeugten Kontaktereignisse zurück und verbraucht sie. Rein virtuell. |
| `virtual void tomarEventosContacto(std::vector<EventoContacto> & salida)` | Ersetzt den Inhalt von `salida` durch die Kontaktereignisse des letzten Schritts und verbraucht sie, damit ein Aufrufer, der jeden Frame läuft, die Kapazität des Vektors behält. Die Standardimplementierung kopiert das Ergebnis von `tomarEventosContacto()`. |
| `virtual void fijarGravedad(float x,float y,float z) = 0` | Legt die globale Schwerkraft der Welt fest. Rein virtuell. |
| `virtual void gravedad(float & x,float & y,float & z) const = 0` | Schreibt die aktuelle globale Schwerkraft in die drei Ausgabeparameter. Rein virtuell. |
| `virtual ResultadoRaycast raycast(float ox,float oy,float oz,float dx,float dy,float dz,float alcance,std::uint32_t mascaraCapas) = 0` | Wirft einen Strahl vom Ursprung in der angegebenen Richtung bis `alcance` gegen die Ebenen von `mascaraCapas` (Bit 0 = Ebene 0) und gibt den Treffer zurück. Rein virtuell. |
| `virtual ResultadoRaycast raycastIgnorando(float ox,float oy,float oz,float dx,float dy,float dz,float alcance,std::uint32_t mascaraCapas,const void * ignorarObjeto)` | Raycast, der das Objekt `ignorarObjeto` ausschließt. Die Standardimplementierung ignoriert diesen Parameter und delegiert an `raycast`. |
| `virtual EstadisticasMundoFisico estadisticas() const` | Gibt die Statistiken der Welt zurück; die Standardimplementierung gibt alle Zähler mit null zurück. |
| `virtual void fijarAvisoPasoFijo(std::function<void (float)> aviso) = 0` | Legt die Funktion fest, die das Backend zu Beginn jedes festen Teilschritts mit dessen Dauer aufruft; leer bedeutet keine Benachrichtigung. Rein virtuell. |

## [`Fisicas/PhysicsEngine.h`](../../FunshiEngineGL/src/Fisicas/PhysicsEngine.h)

### `class PhysicsEngine`

Fassade der Physikwelt, die der Rest der Engine verwendet, ohne Bullet offenzulegen. Besitzt ein per Konstruktor injiziertes `IPhysicsBackend` (standardmäßig `BulletPhysicsAdapter`) und delegiert alle Operationen daran; ohne Backend antwortet sie mit neutralen Werten.

| Funktion | Beschreibung |
|---|---|
| `PhysicsEngine()` | Erzeugt die Fassade mit einem `BulletPhysicsAdapter` als Backend. |
| `explicit PhysicsEngine(std::unique_ptr<IPhysicsBackend> backend)` | Erzeugt die Fassade mit dem empfangenen Backend, dessen Besitz sie übernimmt; kann `nullptr` sein, um ohne Physikwelt zu arbeiten. |
| `~PhysicsEngine()` | Standarddestruktor: zerstört das Backend. |
| `PhysicsEngine(const PhysicsEngine &) = delete` | Gelöschter Kopierkonstruktor: `PhysicsEngine` kann nicht kopiert werden. |
| `PhysicsEngine & operator =(const PhysicsEngine &) = delete` | Gelöschter Kopierzuweisungsoperator: `PhysicsEngine` kann nicht kopiert werden. |
| `void stepSimulation(float deltaTime)` | Schreitet die Simulation des Backends um `deltaTime` Sekunden fort; ohne Backend geschieht nichts. |
| `EstadisticasMundoFisico estadisticas() const` | Gibt die Statistiken des Backends zurück oder Zähler mit null, wenn kein Backend vorhanden ist. |
| `void addRigidBody(RigidBody * body)` | Registriert den Körper im Backend, falls vorhanden. |
| `void removeRigidBody(RigidBody * body)` | Entfernt den Körper aus dem Backend, falls vorhanden. |
| `std::vector<EventoContacto> tomarEventosContacto()` | Gibt die Kontaktereignisse des Backends zurück und verbraucht sie; ohne Backend wird ein leerer Vektor zurückgegeben. |
| `void tomarEventosContacto(std::vector<EventoContacto> & salida)` | Ersetzt den Inhalt von `salida` durch die Kontaktereignisse des Backends und verbraucht sie; ohne Backend bleibt `salida` leer. |
| `void fijarGravedad(float x,float y,float z)` | Legt die globale Schwerkraft im Backend fest, sofern vorhanden. |
| `void gravedad(float & x,float & y,float & z) const` | Schreibt die Schwerkraft des Backends in die Ausgabeparameter; ohne Backend wird (0, `kGravedadPorDefectoY`, 0) zurückgegeben. |
| `ResultadoRaycast raycast(float ox,float oy,float oz,float dx,float dy,float dz,float alcance,std::uint32_t mascaraCapas=0xFFFFFFFFu)` | Delegiert den Raycast gegen die Ebenen von `mascaraCapas` (standardmäßig alle) an das Backend; ohne Backend wird ein Ergebnis ohne Treffer zurückgegeben. |
| `ResultadoRaycast raycastIgnorando(float ox,float oy,float oz,float dx,float dy,float dz,float alcance,std::uint32_t mascaraCapas,const void * ignorarObjeto)` | Delegiert an das Backend einen Raycast, der das Objekt `ignorarObjeto` ausschließt; ohne Backend wird ein Ergebnis ohne Treffer zurückgegeben. |
| `void fijarAvisoPasoFijo(std::function<void (float)> aviso)` | Übergibt dem Backend die Funktion, die zu Beginn jedes festen Teilschritts aufgerufen wird, sofern ein Backend vorhanden ist. |
