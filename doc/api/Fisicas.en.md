# API Reference — Fisicas

[Español](Fisicas.md) · **English** · [Português](Fisicas.pt.md) · [Русский](Fisicas.ru.md) · [Deutsch](Fisicas.de.md) · [日本語](Fisicas.ja.md)

The engine's physics simulation subsystem on top of Bullet. Exposes the `PhysicsEngine` facade, which delegates to an `IPhysicsBackend` backend (implemented by `BulletPhysicsAdapter`) for the simulation step, raycasts, gravity and contact events, and adds collision shape utilities (convex hulls, block-based terrains) and overlap detection for colliders without a `RigidBody`.

Each file of `FunshiEngineGL/src/` is listed with its classes, structs, unions and enums; under each type, a table lists all of its member functions. Functions that do not belong to a type (free, namespace-level or file-internal) are listed at the end of each file.

## [`Fisicas/BulletPhysicsAdapter.h`](../../FunshiEngineGL/src/Fisicas/BulletPhysicsAdapter.h)

### `struct FiltroCapasFisica`

Bullet broadphase filter (`btOverlapFilterCallback`) installed by `BulletPhysicsAdapter`. Only accepts pairs whose collision layer groups and masks match in both directions, and discards pairs of two static or kinematic bodies.

| Function | Description |
|---|---|
| `bool needBroadphaseCollision(btBroadphaseProxy * a,btBroadphaseProxy * b) const override` | Returns `true` if each proxy's group is in the other's mask and they are not both static or kinematic objects; otherwise, `false`. |

### `class BulletPhysicsAdapter`

`IPhysicsBackend` implementation on top of a Bullet `btDiscreteDynamicsWorld`. Keeps the registry of `RigidBody` instances and which ones are inserted into the world, applies the project's physics configuration (frequency, substeps, sleeping, invisible floor, layer matrix), advances the simulation with a fixed step, and translates contact manifolds into begin, persist and end `EventoContacto` events.

| Function | Description |
|---|---|
| `void sincronizarCuerpoEnMundo(RigidBody * body)` | Inserts or removes a body from the world depending on whether it has a Bullet body, a collider and active simulation: on entry it assigns the layer group and mask, sleeping and the current gravity; if it was already there, it updates compound subshapes and their AABB if it became dirty; on removal it removes it, clears its ground state and forgets its contacts. |
| `void sincronizarTodosEnMundo()` | Applies `sincronizarCuerpoEnMundo` to each registered body. |
| `void olvidarContactosDe(Collider * quitado)` | Clears the contacts of the given collider, removes it from the contact list of the other registered colliders and deletes the pairs from the previous step and the pending events that include it. |
| `void aplicarConfiguracion()` | Reads the physics configuration from `ConfigRendimiento`: if the layer signature changed it reinserts the bodies with their new group and mask, adds or removes the invisible floor according to `pisoInvisible` and, if `dormir` changed, reapplies sleeping to the world's bodies. |
| `void aplicarReposo(RigidBody * body) const` | Forces `DISABLE_DEACTIVATION` on the Bullet body if sleeping is disabled in the project or the body cannot sleep; otherwise it returns to `ACTIVE_TAG` a body that had deactivation disabled. |
| `static int grupoCapa(int capa)` | Returns the Bullet collision group of a project layer: the bit `1 << (capa & 31)`. |
| `static int mascaraCapa(int capa)` | Returns the Bullet collision mask of a layer according to the layer matrix of the project's physics configuration. |
| `RigidBody * cuerpoRegistrado(const btCollisionObject * objeto) const` | Returns the `RigidBody` stored in the `userPointer` of the Bullet object if it is inserted in the world and with simulation active; `nullptr` for the floor, an inactive body or an unregistered one. |
| `BulletPhysicsAdapter()` | Creates the collision configuration, the dispatcher, the DBVT broadphase, the sequential impulse solver and the dynamics world with gravity `kGravedadPorDefectoY`; installs the layer filter and the substep start callback, creates the static flat floor at y = -1 and applies the project configuration. |
| `void stepSimulation(float deltaTime) override` | Applies the configuration, synchronizes the bodies and advances the world `deltaTime` seconds at a fixed step of `1/hz` with a substep cap, flagging whether it was exceeded. Then it iterates over the manifolds: updates each collider's ground state and contacts and generates one `EventoContacto` per pair (begin or persist, with the point of highest impulse) and end events for pairs that stopped touching. |
| `void addRigidBody(RigidBody * body) override` | Registers the body (if it has a Bullet body), inserts it into the world if appropriate, forces `DISABLE_SIMULATION` if its simulation is not active, and applies the world's current gravity to it. |
| `void removeRigidBody(RigidBody * body) override` | Removes the body from the registry and, if it was inserted, from the Bullet world, and forgets all contacts of its collider. |
| `std::vector<EventoContacto> tomarEventosContacto() override` | Returns the contact events accumulated in the last step and clears the internal list. |
| `void tomarEventosContacto(std::vector<EventoContacto> & salida) override` | Leaves in `salida` the contact events accumulated in the last step by swapping its storage with the internal list, which is left empty; neither vector loses its capacity. |
| `void fijarGravedad(float x,float y,float z) override` | Sets the Bullet world's gravity and propagates it to each registered body through `aplicarGravedadMundo`. |
| `void gravedad(float & x,float & y,float & z) const override` | Writes the current world gravity into `x`, `y`, `z`; without a world it returns (0, `kGravedadPorDefectoY`, 0). |
| `ResultadoRaycast raycast(float ox,float oy,float oz,float dx,float dy,float dz,float alcance,std::uint32_t mascaraCapas) override` | Applies the configuration, synchronizes the bodies and casts a ray from the origin in the given direction up to `alcance`, limited to the layers in `mascaraCapas`. Returns the closest hit with distance, point, normal and the hit collider (the exact sub-collider if the body is compound); without a hit, `impacto` stays `false`. |
| `ResultadoRaycast raycastIgnorando(float ox,float oy,float oz,float dx,float dy,float dz,float alcance,std::uint32_t mascaraCapas,const void * ignorarObjeto) override` | Like `raycast`, but collects all hits and returns the closest one whose collider (or root collider) does not belong to the object `ignorarObjeto`. If `ignorarObjeto` is `nullptr`, delegates to `raycast`. |
| `EstadisticasMundoFisico estadisticas() const override` | Returns the number of active and sleeping non-static bodies in the world, the overlapping broadphase pairs and whether the last step exceeded the substep cap. |
| `void fijarAvisoPasoFijo(std::function<void (float)> aviso) override` | Stores the function invoked at the start of each Bullet fixed substep with its duration; an empty function disables the notification. |
| `static ParColliders ordenarPar(Collider * a,Collider * b)` | Returns the pair of colliders ordered by memory address, so that `(a, b)` and `(b, a)` identify the same contact. |
| `static void alEmpezarSubpaso(btDynamicsWorld * mundo,btScalar paso)` | Bullet pre-tick callback: retrieves the adapter from the world's user info and invokes the fixed-step notification with the substep duration, if there is one. |
| `~BulletPhysicsAdapter()` | Removes the invisible floor from the world if it was inserted and frees the floor's body and shape, the dynamics world, the solver, the broadphase, the dispatcher and Bullet's collision configuration. |

### `struct BulletPhysicsAdapter::PuntoPaso`

Contact point of a simulation step: ordered pair of colliders, world position, normal from the first collider of the pair, applied impulse, and whether either body is a sensor. The vector that holds them is reused across frames.

## [`Fisicas/BulletPhysicsAdapter.cpp`](../../FunshiEngineGL/src/Fisicas/BulletPhysicsAdapter.cpp)

### `struct BulletPhysicsAdapter::raycast::ClosestSubShapeCallback`

Local callback of `BulletPhysicsAdapter::raycast` derived from `btCollisionWorld::ClosestRayResultCallback`. In addition to the closest hit, it stores in `subShapeIdx` the index of the subshape (or triangle) hit, to resolve the sub-collider of a compound body.

| Function | Description |
|---|---|
| `ClosestSubShapeCallback(const btVector3 & from,const btVector3 & to)` | Constructs the callback for the ray between `from` and `to`, with `subShapeIdx` at -1. |
| `btScalar addSingleResult(btCollisionWorld::LocalRayResult & rayResult,bool normalInWorldSpace) override` | Records the subshape index of the result (`m_shapePart` or, if negative, `m_triangleIndex`; -1 without local information) and delegates to the base implementation, whose return value it returns. |

### `struct BulletPhysicsAdapter::raycastIgnorando::AllHitsSubShapeCallback`

Local callback of `BulletPhysicsAdapter::raycastIgnorando` derived from `btCollisionWorld::AllHitsRayResultCallback`. Alongside each ray hit it stores in `subShapeIndices` the index of the subshape or triangle hit, in the same order as the collision objects.

| Function | Description |
|---|---|
| `AllHitsSubShapeCallback(const btVector3 & from,const btVector3 & to)` | Constructs the callback that accumulates all ray hits between `from` and `to`. |
| `btScalar addSingleResult(btCollisionWorld::LocalRayResult & rayResult,bool normalInWorldSpace) override` | Appends to `subShapeIndices` the subshape or triangle index of the hit (-1 without local information) and delegates to the base implementation, whose value it returns. |

## [`Fisicas/CascoConvexo.h`](../../FunshiEngineGL/src/Fisicas/CascoConvexo.h)

### Free and internal functions

| Function | Description |
|---|---|
| `std::unique_ptr<btConvexHullShape> crearCascoConvexo(const std::vector<vec3> & vertices,bool simplificar)` | Creates a `btConvexHullShape` with the given vertices and optimizes it to keep only the hull points; if it degenerates it uses the vertices as they are and, with `simplificar` and more than `kMaxPuntosCasco` points, replaces it with an approximate hull from `btShapeHull`. Returns `nullptr` with fewer than 4 vertices. |

## [`Fisicas/ContactoFisico.h`](../../FunshiEngineGL/src/Fisicas/ContactoFisico.h)

### `enum TipoContacto`

Phase of a contact between two colliders: `Inicio` (first step in which they touch), `Persistencia` (still in contact) or `Fin` (stopped touching).

### `struct EventoContacto`

Contact event between two colliders emitted by the physics backend and `DetectorColisionesSinCuerpo`: the two colliders, the phase (`TipoContacto`), the contact point and normal, the applied impulse, and whether the contact is a sensor contact (without physical response).

## [`Fisicas/DetectorColisionesSinCuerpo.h`](../../FunshiEngineGL/src/Fisicas/DetectorColisionesSinCuerpo.h)

### `class DetectorColisionesSinCuerpo`

Geometric overlap detector for colliders without a `RigidBody`. Uses its own `btCollisionWorld` to evaluate the pairs in which at least one object lacks a body, without applying physical response, and emits begin, persist and end contact events marked as sensor.

| Function | Description |
|---|---|
| `DetectorColisionesSinCuerpo()` | Creates the collision configuration, the dispatcher, the DBVT broadphase and the `btCollisionWorld` it uses for pair tests. |
| `~DetectorColisionesSinCuerpo()` | Default destructor: releases the collision world and its Bullet components. |
| `DetectorColisionesSinCuerpo(const DetectorColisionesSinCuerpo &) = delete` | Deleted copy constructor: `DetectorColisionesSinCuerpo` cannot be copied. |
| `DetectorColisionesSinCuerpo & operator =(const DetectorColisionesSinCuerpo &) = delete` | Deleted copy assignment operator: `DetectorColisionesSinCuerpo` cannot be copied. |
| `std::vector<EventoContacto> detectar(ListaDE<GameObject * > * objetos)` | Walks the active objects with a collider, filters with a sweep along X and the layer matrix the pairs with at least one collider without a `RigidBody` whose AABBs touch, and tests them with `contactPairTest`. Records the contacts in the colliders and returns the frame's begin, persist and end events; with a null or empty list it clears the history and returns an empty vector. |
| `void limpiar()` | Discards the history of pairs in contact from the previous frame. |
| `static ParColliders ordenarPar(Collider * a,Collider * b)` | Returns the pair of colliders ordered by memory address, to identify a contact regardless of order. |

## [`Fisicas/DetectorColisionesSinCuerpo.cpp`](../../FunshiEngineGL/src/Fisicas/DetectorColisionesSinCuerpo.cpp)

### `struct (anonymous)::EntradaCollider`

Data of an active collider for a pass of `DetectorColisionesSinCuerpo::detectar`: the collider, its Bullet shape, global transformation, AABB, whether it has a `RigidBody`, its collision layer and the mask of layers it collides with.

### `struct (anonymous)::CallbackPar`

Bullet `contactPairTest` callback that records whether there was contact within the tolerance, and the point and normal of the closest point.

| Function | Description |
|---|---|
| `btScalar addSingleResult(btManifoldPoint & cp,const btCollisionObjectWrapper *,int,int,const btCollisionObjectWrapper *,int,int) override` | If the point's distance is less than or equal to the contact tolerance and to the best one recorded, flags the contact and stores the midpoint and the normal. Returns 0. |

### Free and internal functions

| Function | Description |
|---|---|
| `btTransform construirTransformBullet(const Transform & globalTransform)` | Converts a global engine `Transform` (translation and axis-angle rotation in degrees) into a `btTransform`; uses the Y axis if the rotation axis is null. |
| `bool aabbSeSolapan(const btVector3 & minA,const btVector3 & maxA,const btVector3 & minB,const btVector3 & maxB)` | Returns `true` if the two axis-aligned boxes overlap on all three axes, with the contact tolerance as margin. |

## [`Fisicas/FormaFisicaTerreno.h`](../../FunshiEngineGL/src/Fisicas/FormaFisicaTerreno.h)

### `class FormaFisicaTerreno`

Bullet collision shape for a terrain, split into blocks within a `btCompoundShape` in the terrain's local space. Each block without holes is a `btHeightfieldTerrainShape` with its own height buffer, each block with holes is a `btBvhTriangleMeshShape` mesh without the punched-out cells, and a completely hollow block is omitted; it keeps the child shapes and their buffers alive and allows rebuilding only the blocks of a region.

| Function | Description |
|---|---|
| `FormaFisicaTerreno()` | Default constructor: no blocks, with step 1 and blocks of 64 cells. |
| `~FormaFisicaTerreno()` | Default destructor: releases the block shapes, their meshes and their height buffers. |
| `FormaFisicaTerreno(const FormaFisicaTerreno &) = delete` | Deleted copy constructor: `FormaFisicaTerreno` cannot be copied. |
| `FormaFisicaTerreno & operator =(const FormaFisicaTerreno &) = delete` | Deleted copy assignment operator: `FormaFisicaTerreno` cannot be copied. |
| `std::unique_ptr<btCompoundShape> construir(const funshi::assets::DatosTerrenoAsset & datos,int tamanoChunk=0,int paso=1)` | Builds all the chunks from the terrain data with the given chunk size (0 = the asset's or 64) and sampling step, and returns the compound shape that contains them, whose ownership passes to the caller. If the heightmap does not match the resolution it returns an empty compound. |
| `static int pasoSimplificado(const funshi::assets::DatosTerrenoAsset & datos,float celdaMaxima=0.5f)` | Returns the largest power of 2 (up to 16) that leaves the collision cells at `celdaMaxima` or less and divides the terrain's cells; 1 if the cells already measure that or more. |
| `void reconstruirRegion(btCompoundShape & compuesta,const funshi::assets::DatosTerrenoAsset & datos,int x0,int z0,int x1,int z1)` | Rebuilds the blocks that touch the cell rectangle [`x0`, `x1`] × [`z0`, `z1`] (plus a border cell): removes their shapes from the compound, rebuilds them with the compound's current scale and recomputes its AABB. |
| `int bloquesPorLado() const` | Returns the number of blocks per side of the grid. |
| `int paso() const` | Returns the height sampling step used (1 = all vertices). |
| `int tamanoChunk() const` | Returns the size of each block in collision cells. |
| `int bloquesHeightfield() const` | Returns how many blocks are heightfields (with a shape and without a triangle mesh). |
| `int bloquesMalla() const` | Returns how many blocks are triangle meshes because they have holes. |
| `int bloquesVacios() const` | Returns how many blocks have no shape because they are completely hollow. |
| `void armarBloque(Bloque & bloque,const funshi::assets::DatosTerrenoAsset & datos,int bx,int bz,float origen[3]) const` | Frees the previous shape of block (`bx`, `bz`) and rebuilds it: a centered heightfield if it has no holes, a triangle mesh without the hole cells if it has some, or nothing if it is completely hollow. Writes to `origen` the local position of the child within the compound shape. |

### `struct FormaFisicaTerreno::Bloque`

Block of the terrain shape: the heightfield height buffer, the triangle mesh if the block has holes, and the resulting collision shape (null if it is completely hollow).

## [`Fisicas/FormaFisicaTerreno.cpp`](../../FunshiEngineGL/src/Fisicas/FormaFisicaTerreno.cpp)

### Free and internal functions

| Function | Description |
|---|---|
| `bool esHuecoFino(const fa::DatosTerrenoAsset & datos,int cx,int cz)` | Returns `true` if the terrain's fine cell (`cx`, `cz`) is marked as a hole in the `holemap` (value less than 128). |
| `bool esHueco(const fa::DatosTerrenoAsset & datos,int paso,int cx,int cz)` | Returns `true` if the collision cell (`cx`, `cz`), which spans `paso` × `paso` fine cells, is a hole because most of its fine cells are; `false` if the terrain has no `holemap`. |
| `int pasoValido(int celdas,int paso)` | Returns the largest power of 2, up to the minimum between `paso` and 16, that exactly divides `celdas`. |

## [`Fisicas/IPhysicsBackend.h`](../../FunshiEngineGL/src/Fisicas/IPhysicsBackend.h)

### `struct ResultadoRaycast`

Result of a physics world raycast: whether there was a hit, the distance, the hit point and normal, and the `Collider` hit.

### `struct EstadisticasMundoFisico`

Diagnostic counters of the physics world: active and sleeping bodies, broadphase pairs, and whether the last step needed more substeps than the cap.

### `class IPhysicsBackend`

Interface of the physics simulation backend used by `PhysicsEngine`: simulation step, addition and removal of `RigidBody` instances, contact events, global gravity, raycasts, statistics and fixed substep notification. `BulletPhysicsAdapter` implements it on top of Bullet.

| Function | Description |
|---|---|
| `virtual ~IPhysicsBackend() = default` | Default virtual destructor. |
| `virtual void stepSimulation(float deltaTime) = 0` | Advances the simulation `deltaTime` seconds. Pure virtual. |
| `virtual void addRigidBody(RigidBody * body) = 0` | Registers a `RigidBody` in the physics world. Pure virtual. |
| `virtual void removeRigidBody(RigidBody * body) = 0` | Removes a `RigidBody` from the physics world. Pure virtual. |
| `virtual std::vector<EventoContacto> tomarEventosContacto() = 0` | Returns and consumes the contact events generated by the last step. Pure virtual. |
| `virtual void tomarEventosContacto(std::vector<EventoContacto> & salida)` | Replaces the contents of `salida` with the contact events of the last step and consumes them, so that a caller that runs every frame keeps the vector's capacity. The default implementation copies the result of `tomarEventosContacto()`. |
| `virtual void fijarGravedad(float x,float y,float z) = 0` | Sets the world's global gravity. Pure virtual. |
| `virtual void gravedad(float & x,float & y,float & z) const = 0` | Writes the current global gravity into the three output parameters. Pure virtual. |
| `virtual ResultadoRaycast raycast(float ox,float oy,float oz,float dx,float dy,float dz,float alcance,std::uint32_t mascaraCapas) = 0` | Casts a ray from the origin in the given direction up to `alcance`, against the layers in `mascaraCapas` (bit 0 = layer 0), and returns the hit. Pure virtual. |
| `virtual ResultadoRaycast raycastIgnorando(float ox,float oy,float oz,float dx,float dy,float dz,float alcance,std::uint32_t mascaraCapas,const void * ignorarObjeto)` | Raycast that excludes the object `ignorarObjeto`. The default implementation ignores that parameter and delegates to `raycast`. |
| `virtual EstadisticasMundoFisico estadisticas() const` | Returns the world statistics; the default implementation returns all counters at zero. |
| `virtual void fijarAvisoPasoFijo(std::function<void (float)> aviso) = 0` | Sets the function the backend invokes at the start of each fixed substep with its duration; empty means no notification. Pure virtual. |

## [`Fisicas/PhysicsEngine.h`](../../FunshiEngineGL/src/Fisicas/PhysicsEngine.h)

### `class PhysicsEngine`

Facade of the physics world used by the rest of the engine without exposing Bullet. Owns an `IPhysicsBackend` injected through the constructor (by default `BulletPhysicsAdapter`) and delegates every operation to it; without a backend it responds with neutral values.

| Function | Description |
|---|---|
| `PhysicsEngine()` | Creates the facade with a `BulletPhysicsAdapter` as the backend. |
| `explicit PhysicsEngine(std::unique_ptr<IPhysicsBackend> backend)` | Creates the facade with the received backend, taking ownership of it; it may be `nullptr` to operate without a physics world. |
| `~PhysicsEngine()` | Default destructor: destroys the backend. |
| `PhysicsEngine(const PhysicsEngine &) = delete` | Deleted copy constructor: `PhysicsEngine` cannot be copied. |
| `PhysicsEngine & operator =(const PhysicsEngine &) = delete` | Deleted copy assignment operator: `PhysicsEngine` cannot be copied. |
| `void stepSimulation(float deltaTime)` | Advances the backend's simulation `deltaTime` seconds; without a backend it does nothing. |
| `EstadisticasMundoFisico estadisticas() const` | Returns the backend's statistics, or zeroed counters if there is no backend. |
| `void addRigidBody(RigidBody * body)` | Registers the body in the backend, if it exists. |
| `void removeRigidBody(RigidBody * body)` | Removes the body from the backend, if it exists. |
| `std::vector<EventoContacto> tomarEventosContacto()` | Returns and consumes the backend's contact events; without a backend it returns an empty vector. |
| `void tomarEventosContacto(std::vector<EventoContacto> & salida)` | Replaces the contents of `salida` with the backend's contact events and consumes them; without a backend it leaves `salida` empty. |
| `void fijarGravedad(float x,float y,float z)` | Sets the global gravity in the backend, if it exists. |
| `void gravedad(float & x,float & y,float & z) const` | Writes the backend's gravity into the output parameters; without a backend it returns (0, `kGravedadPorDefectoY`, 0). |
| `ResultadoRaycast raycast(float ox,float oy,float oz,float dx,float dy,float dz,float alcance,std::uint32_t mascaraCapas=0xFFFFFFFFu)` | Delegates the raycast to the backend against the layers in `mascaraCapas` (all by default); without a backend it returns a result without a hit. |
| `ResultadoRaycast raycastIgnorando(float ox,float oy,float oz,float dx,float dy,float dz,float alcance,std::uint32_t mascaraCapas,const void * ignorarObjeto)` | Delegates to the backend a raycast that excludes the object `ignorarObjeto`; without a backend it returns a result without a hit. |
| `void fijarAvisoPasoFijo(std::function<void (float)> aviso)` | Passes the backend the function invoked at the start of each fixed substep, if there is a backend. |
