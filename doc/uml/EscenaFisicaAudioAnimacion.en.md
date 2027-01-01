# Scene, Physics, Animation, Navigation, Particles, Audio, and UI — FunshiEngineOpenGL

[Español](EscenaFisicaAudioAnimacion.md) · **English** · [Português](EscenaFisicaAudioAnimacion.pt.md) · [Русский](EscenaFisicaAudioAnimacion.ru.md) · [Deutsch](EscenaFisicaAudioAnimacion.de.md) · [日本語](EscenaFisicaAudioAnimacion.ja.md)

Step-by-step technical documentation of the entity-component hierarchy, scene and prefab persistence, `GameScene::update` simulation loop, Bullet physics + sensors + layers, animation, `NavGrid2D` navigation, particles, audio/music, and native/3D/Kotlin UI.

---

## 1. Entity-Component Model, `SceneRegistry`, and Component Catalog

Location: `src/Entity/`, `src/Objetos/`, `src/Scenes/Registro/`, `src/Events/EventBus.{h,cpp}`.

Relationship conventions: `<|--` inheritance, `<|..` interface implementation, `*--` composition (ownership), `o--` aggregation, `-->` association/use, `..>` dependency (use without ownership).

```mermaid
classDiagram
    class SceneRegistry {
        -ownedGameObjects: vector~unique_ptr~GameObject~~
        -entitys: ArbolEnlazado~GameObject*~
        -gameObjects: ListaDE~GameObject*~
        -slots_: vector~SlotObjeto~
        -vistasComponentes_: VistasComponentes
        -revisionComponentes_: uint64_t
        -pasadaTransforms_: uint64_t
        -slotsLibres_: vector~uint32_t~
        -slotPorHandle_: unordered_map~uint64_t, uint32_t~
        -posicionPorObjeto_: unordered_map~GameObject*, Position*~
        -indicePorId_: unordered_map~int, GameObject*~
        -indicePorEtiqueta_: unordered_map (tag → objects)
        -idsLibres_: set~int~
        -viewDirty: bool
        -idsRepetidos_: bool
    }
    class Comparable~E~ {
        <<interface>>
    }
    class Entity {
        <<abstract>>
        #componentOwners: vector~unique_ptr~Component~~
        #components: unique_ptr~ListaDE~Component*~~
        #globalTransformCache: Transform
        #cacheGlobal_: CacheTransformGlobal
        #pasadaGlobal_: uint64_t
        #globalDePasada_: Transform*
        #consultasPorTipo_: vector~ConsultaPorTipo~
        #contadorCambiosComponentes_: uint64_t*
    }
    class GameObject {
        -handleRuntime_: ObjetoHandle
        -id: int
        -inputName: char[256]
        -tag_: string
        -state: bool
        -dirty_: bool
    }
    class VistasComponentes {
        -vistas_: vector~Vista~
        -tipos_: vector~TipoConcreto~
        +obtener(tipo, filtro, objetos, revision) vector~ParComponente~
        +reconstrucciones() uint64_t
    }
    class SimpleObject
    class ObjetoEscena
    class PropiedadesEscena
    class Component {
        <<abstract>>
    }
    class CatalogoComponentes {
        <<singleton>>
        +descriptores() vector~DescriptorComponente~
    }
    class ComponentFactory {
        <<static>>
        +create(typeName, owner) unique_ptr~Component~
    }
    class EventBus {
        +subscribe(cb) size_t
        +publish(event)
    }
    class GameScene
    class EditorController

    Comparable <|-- GameObject
    Entity <|-- GameObject
    GameObject <|-- SimpleObject
    SimpleObject <|-- ObjetoEscena
    SceneRegistry *-- GameObject : ownedGameObjects
    SceneRegistry *-- VistasComponentes
    SceneRegistry *-- ObjetoEscena : root
    ObjetoEscena *-- PropiedadesEscena
    Entity *-- Component : componentOwners
    Entity ..> CatalogoComponentes : validates uniqueness and esCollider
    ComponentFactory ..> CatalogoComponentes
    GameScene *-- SceneRegistry
    GameScene *-- EventBus
    EditorController --> SceneRegistry
    EditorController --> EventBus : publishes changes
```

- **`SceneRegistry` O(1) indices**: by `ObjetoHandle` (`slotPorHandle_`), by position in the tree (`posicionPorObjeto_`), by ID (`indicePorId_`), and by tag (`indicePorEtiqueta_`, built on demand); `idsLibres_` stores released IDs to reuse them from lowest to highest. `cambiarId()` changes the ID of a registered object keeping `indicePorId_`, `idsLibres_` and the maximum seen up to date, and rejects IDs already used by another object. `indicePorIdCoincideConVista()` tells that the linear view is up to date and that no ID is repeated (`idsRepetidos_`); then the scripts' `objetoPorId` resolves with `getObjectByID` the same object as the walk of the view.
- **Dense slots and identity**: each registered object occupies a slot in `slots_` (object and `ObjetoHandle`); `slotPorHandle_` maps the handle to the slot and `slotsLibres_` keeps the slots left by objects deleted or extracted with `takeSubtree()`, which are reused before the vector grows. Since an `ObjetoHandle` is never repeated, it acts as the generation: `resolver()`/`contiene()` compare the handle stored in the slot, so a new object at the address of a deleted one does not pass with the deleted one's handle, even though `contains()` (by address) accepts it. An object restored with `restoreSubtree()` keeps its handle and takes a free slot. `slotDe()`, `objetoEnSlot()`, `handleEnSlot()` and `capacidadSlots()` expose the slots. Code that keeps objects across frames (deferred script requests, requested camera, objects persistent across scenes, tree anchor and clipboard) also stores the handle and validates with it.
- **Per-component-type views**: `VistasComponentes` (owned by `SceneRegistry`) keeps, for each type requested with `vistaComponentes<T>()`, a dense list of `ParComponente` (object, component) in the order of the linear view and, within an object, in insertion order, without the root. Each registered object receives the address of `revisionComponentes_` (`Entity::fijarContadorCambiosComponentes`) and increments it on every component addition, removal or extraction; together with the structural revision it decides when the views are rebuilt, all of them in a single pass. `recorrerConComponente<T>()` visits the objects with a `T` through the view when it receives the registry's linear view and through the list otherwise; it is used by lights, terrains, tilemaps, sprites, canvases, scripts, emitters and rigid bodies. The main render pass and `GameObject::update` still traverse all objects.
- **`ObjetoEscena`**: root of the registry (`id = 0`, name `Scene`), created with its `PropiedadesEscena`.
- **`GameObject`**: `ObjetoHandle` (`handleRuntime_`, assigned from the atomic counter `gSiguienteHandleRuntime`), `id`, `inputName[256]` (`kMaxNombre`), `tag_`, `state`, and `dirty_`.
- **`CatalogoComponentes`** (singleton): 42 `DescriptorComponente`; `ComponentFactory` creates each component by its persisted name.
- **`EventBus`** (owned by `GameScene`): events with `ObjetoHandle` and a maximum emission depth of 16 (`kMaxProfundidadEmision`).

### Technical rules of `Entity`, `GameObject`, and `SceneRegistry`
- **Ownership and views**: `SceneRegistry::ownedGameObjects` is the sole owner of `GameObject` instances. `ArbolEnlazado<GameObject*>` and `ListaDE<GameObject*>` are non-owning views rebuilt on demand (`viewDirty`) and batched during bulk loading (`iniciarCargaLote()`/`finalizarCargaLote()`). The linear view is rebuilt with `ArbolEnlazado::recorrerDescendientesPreorden`, a preorder walk that does not validate each position among its siblings.
- **Global Transform (`Entity::getGlobalTransform()`)**:
  1. If the entity has an active `SocketHueso` and its parent has `AnimadorEsqueletico`, it queries `obtenerMatrizHueso()` and composes `mGlobal = mParent * mHueso * mLocal`.
  2. If the parent is identity, it takes an O(1) fast path and returns the local `Transform`; otherwise, it compares the local `Transform` and the parent global used, with their revisions (`Transform::getRevision()`), against `cacheGlobal_` and only recomputes and decomposes `mParent * mLocal` when one of them changed. The `Transform` is written only through its setters or by reading the binary, which take a new revision when a value changes; its getters return `const float*`.
  3. `SceneRegistry::actualizarTransformsGlobales()` (in `GameScene::update` before particles are emitted and in `GameScene::gameScene` before lights are collected) computes the globals in pre-order over the linear view, each one from the parent global already computed, and pins them. While no `Transform` revision and no hierarchy (parent, origin transform or components) changes, `getGlobalTransform()` returns the pinned result without walking up the parents. Objects with a `SocketHueso` and their descendants are not pinned.
- **Queries by type (`Entity::getComponent<T>`)**: they return the first component, in insertion order, that is a `T` or derives from `T` (`getComponent<Collider>()` finds any collider). The result, also an absent one, is kept in `consultasPorTipo_` and discarded on every component addition, removal or extraction and in `clearComponents`.
- **Component uniqueness (`Entity::addComponent`)**:
  - Only one `Collider` subclass per entity (`esCollider == true`).
  - Multiple instances allowed only when `permiteMultiples == true`: `Script`, `EfectoPantalla`, `InterfaceComponent`, `InterfazGrafica`.
  - Remaining 42 descriptors in `CatalogoComponentes`: unique per entity.
- **Complete catalog (42 descriptors in `CatalogoComponentes`)**:
  - Core: `Transform`, `Color`, `CameraComponent` (alias `"Camera"`), `PropiedadesEscena` (`soloRaiz`).
  - 3D Rendering: `Material`, `Materiales`, `Light`, `Model`, `Grid`, `Skybox`, `Terreno`, `Sombras` (req. `Light`).
  - 2D Rendering: `SpriteRenderer`, `Animador2D` (req. `SpriteRenderer`), `Tilemap`.
  - Colliders (`esCollider`): `EsfereCollider`, `CubeCollider`, `CapsuleCollider`, `MallaCollider`, `TilemapCollider` (req. `Tilemap`), `TerrenoCollider` (req. `Terreno`).
  - Physics: `RigidBody` (req. `Collider`).
  - Scripting/Audio/Effects: `Script`, `AudioSource`, `Musica`, `EmisorParticulas`, `EfectoPantalla`, `AnimadorTransform`, `AnimadorEsqueletico`, `SocketHueso`.
  - UI: `InterfaceComponent`, `InterfazGrafica`, `Canvas`, and (under a `Canvas`) `RectTransformUI`, `ImagenUI`, `PanelUI`, `TextoUI`, `BotonUI`, `GrupoUI`, `DeslizadorUI`, `CasillaUI`, `DesplegableUI`.

---

## 2. Binary Serialization v2 (`FOB2`), `SceneAssets.json`, `Prefab` v3, and Multi-Scene

Location: `src/Entity/EntitySerializacion.cpp`, `src/Objetos/{GameObject,Prefab,PrefabLibrary,ClonadorObjetos}.{h,cpp}`, `src/Scenes/Serializacion/`, `src/Scenes/Indice/`.

```mermaid
flowchart TD
    SAVE["GameScene::saveScene(prefijo)"] --> CLEAN["SceneSerializer: limpiarBinariosHuérfanos()<br/>(deletes obsolete ObjectN#.db, never ObjectN0.db)"]
    CLEAN --> IDX["Write BBDDObjetos.txt<br/># FUNSHI_SCENE_VERSION 2 + preorder with => and <="]
    IDX --> BIN["For each GameObject: ObjectN&lt;id&gt;.db (FOB2 v2)<br/>1. Magic FOB2 + version=2 + flags (kObjetoFlagNombreExtendido)<br/>2. TransformOrigin (with payloadLen)<br/>3. Local attributes (state, id, tam, nombreLegacy[25])<br/>4. Components in 2 passes (Pass 0: rest; Pass 1: PropiedadesEscena and RigidBody)<br/>5. TAG1 block (tag_) + optional NAM1 (name > 24 bytes)"]
    BIN --> MAN["ManifiestoAssets::guardar(SceneAssets.json v2)<br/>paths relative to src&lt;Proyecto&gt;/ (malla, 4 textures, scripts[],<br/>6 skybox faces, interfazHtml, uiTexturas[], particulasPerfil, particulasTextura, animacionClip, animacionGrafo)"]

    LOAD["GameScene::loadScene(pathTxt, semiPath)"] --> L1["Open BBDDObjetos.txt in std::ios::binary (exact look-ahead)<br/>GuardCargaLote + validate ObjectN&lt;int&gt;.db"]
    L1 --> L2["loadEntity(): detects the FOB2 v2 format or the v1 format<br/>ComponentFactory::create(nombreSimpleTipo) + skip unknowns via payloadLen<br/>v2: each component read bounded to its payloadLen (AdaptadorFlujo::LimitePayload)<br/>Invoke onLoaded(owner) on all components after registration"]
    L2 --> L3["PropiedadesEscenaRaiz::garantizar() + ManifiestoAssets::cargar() (precedence over .db)"]
    L3 --> L4["EditorController::registerSceneRigidBodies() + sanarRutasInexistentes() + purge caches"]
```

- **Pass order**: pass 1 writes `RigidBody` and `PropiedadesEscena`; on load, the sibling `Collider` is already registered when `RigidBody` is deserialized.
- **Index reading**: `BBDDObjetos.txt` is opened in `std::ios::binary` (the `seekg`/`tellg` offsets of the look-ahead are exact bytes) and each line is read with `getlineLimpio()` (`SceneSerializerDetalle.h`), which trims the trailing `\r`.
- **Persisted name of each component**: `TypeUtils::nombreSimpleTipo()` produces the name that is written and normalizes the one that is read (without `class`/`struct` prefixes or namespaces, identical on Windows and Linux); it is used by `Entity` (`EntitySerializacion.cpp`), `Prefab`, `ClonadorObjetos`, `PortapapelesComponente`, and `CatalogoComponentes`.
- **Bounded lengths**: `EntitySerializacion.cpp` bounds each type name to 256 bytes, the component count to `kMaxComponentesV2` (4096), and each `payloadLen` to `kMaxPayloadComponente` (16 MiB) before allocating memory; the payloads of `Script`, `AudioSource`, `Musica`, and the reflected fields read their lengths with `LimitesSerializacion::leerLongitud`/`longitudValida`, which apply a per-type bound (`kRuta`, `kNombre`, `kTexto`, `kCantidad`, `kProfundidad`) and check with `hayContenidoSuficiente()` that the stream contains the announced bytes. An out-of-range value stops reading the object with an error.
- **`Prefab` v3 format (`Objetos/Prefab.cpp`)**: `PREFAB_MAGIC` (`"PREB"`) header + version `3`, recursive tree with properties (`TAG1` + `NAM1`), component list with `payloadLen`, and recursive children. When instantiated (`id = 0`), `SceneRegistry` assigns fresh IDs. `PrefabLibrary` caches by name and by canonical path.
- **Multi-scene (`Scenes/Indice/`)**: `Memory/Escenas.json` (`IndiceEscenas`) feeds `CatalogoEscenasJuego`; during simulation scripts queue switches via `CambioEscenaJuego` (only the first request of the frame succeeds).

---

## 3. Simulation Loop of `GameScene::update(float dt)`

Location: `src/Scenes/GameSceneUpdate.cpp`, `GameSceneSimulacion.cpp`, `GameSceneEscenasJuego.cpp`, `VigilanteEscenaExterna.{h,cpp}`, `Editor/RastreadorCambiosEscena.{h,cpp}`.

```mermaid
flowchart TD
    U1["1. Compute dtJuego = dt * (start && !simulacionPausada ? obtenerEscalaTiempo() : 1.0)"]
    U2["2. audioEngine->actualizarMusica(dt) (always with unscaled dt)"]
    U3["3. Editor (managerGUI && !modoJuego): RastreadorCambiosEscena::actualizarFrame()<br/>-> recargarEscenaDesdeDisco() if the scene changed on disk"]
    U4["4. actualizarInterfazNativa() (before scripts: the frame's clicks reach the scripts in the same frame)"]
    U5["5. sistemaParticulas.actualizar(dtParticulas) + emitirParticulas(dtParticulas)<br/>dtParticulas = start ? dtJuego : dt"]
    U6{"6. Reset or start edge?"}
    R_RST["Reset (resetSimulacionPendiente && start): restaurarEstadoVentanaEditorSiModificada -> reiniciarEstadoRuntimeV32<br/>-> limpiarRuntimeSimulacion -> restaurarSnapshotSimulacionValidado -> descartarHastaMarca (trims undo)<br/>-> inputScripts.avanzarFrame() and return"]
    R_IN["Play Start (start && !previousStart): inicializarSimulacionEscena()<br/>capturarEstadoVentanaEditor -> reiniciarEstadoRuntimeV32 -> guardarSnapshotSimulacion (in memory)<br/>-> syncGameObjectToPhysics -> sincronizarAudioPlay -> inyectarServiciosScript -> encolarScriptsIniciales"]
    R_OUT["Play End (previousStart && !start): restaurarEstadoVentanaEditorSiModificada -> reiniciarEstadoRuntimeV32<br/>-> limpiarRuntimeSimulacion(true) -> restaurarSnapshotSimulacion -> descartarHastaMarca (trims undo)<br/>-> eliminarSnapshotSimulacion"]
    U7["7. aplicarPropiedadesEscena() (ambient light + gravity if changed)"]
    U8["8. If start && !gizmoInUse && !simulacionPausada:<br/>phisics->stepSimulation(dtJuego) + detectorColisionesSinCuerpo_->detectar()<br/>Dispatch onCollision* and EventosScript::emitirColision()"]
    U9["9. procesarColaCompilacion() + RedScripts::global().actualizar(dt) (if start)"]
    U10["10. If start && !gizmoInUse && !simulacionPausada:<br/>ScriptRuntime::tareas().procesar(dtJuego) -> sincronizarScriptsActivosEscena()<br/>-> GameObject::update(dtJuego) (syncPhysicsToGameObject + Script + Component::onUpdate)<br/>-> procesarPeticionesObjetos() -> avisarEscenaCargadaSiCorresponde()<br/>-> aplicarCambioEscenaPendiente()"]
    U11["11. Update loading screen, compilation overlay, and inputScripts.avanzarFrame()"]

    U1 --> U2 --> U3 --> U4 --> U5 --> U6
    U6 -->|"Reset"| R_RST
    U6 -->|"Start"| R_IN --> U7
    U6 -->|"End"| R_OUT --> U7
    U6 -->|"Steady"| U7
    U7 --> U8 --> U9 --> U10 --> U11
```

- **Hot scene switching (`aplicarCambioEscenaPendiente`)**: emits `DescargarEscena`, extracts persistent subtrees (`takeSubtree`), clears the outgoing scene, loads the new scene, removes duplicates of unique persistent objects, reinjects subtrees (`restoreSubtree`), refreshes `RigidBody` instances, and immediately invokes `inicializarSimulacionEscena(true)` + `onStart` + `actualizarInterfazNativa()` within the same frame.

---

## 4. Physics and Collision Pipeline (`Fisicas/` + `Colliders/` + `RigidBody/`)

Location: `src/Fisicas/{IPhysicsBackend,ContactoFisico}.h`, `src/Fisicas/{PhysicsEngine,BulletPhysicsAdapter,DetectorColisionesSinCuerpo,CascoConvexo,FormaFisicaTerreno}.{h,cpp}`, `src/Objetos/Componentes/{Colliders,RigidBody}/`.

```mermaid
sequenceDiagram
    participant GS as "GameScene::update"
    participant PE as "PhysicsEngine -> BulletPhysicsAdapter"
    participant BW as "btDiscreteDynamicsWorld + FiltroCapasFisica"
    participant DET as "DetectorColisionesSinCuerpo"
    participant EVT as "Scripts + EventosScript"

    GS->>PE: stepSimulation(dtJuego)
    Note over PE: 1. aplicarConfiguracion(): re-inserts bodies if firmaCapas (32 layers)<br/>   or the noChocan matrix changed, toggles pisoInvisible / sleeping<br/>2. sincronizarTodosEnMundo(): add/remove by active state, actualizarSubShapesCompuestas,<br/>   updateSingleAabb if aabbSucia_
    PE->>BW: stepSimulation(dtJuego, cap=subpasosMaximos, step=1/hz)
    loop Each internal Bullet substep
        BW->>EVT: alEmpezarSubpaso -> EventosScript::emitirPasoFijo(paso)
    end
    Note over BW: FiltroCapasFisica: (groupA & maskB) && (groupB & maskA)<br/>and discards static/kinematic vs static/kinematic pairs
    Note over PE: 3. Extracts manifolds (dist <= 0.01f), marks enSuelo (|normal.y|>0.5),<br/>   orders canonical pairs (min, max), picks highest impulse,<br/>   diffs against contactosAnteriores_ -> Inicio / Persistencia / Fin
    GS->>PE: tomarEventosContacto(eventosContactoCuadro_)
    GS->>DET: detectar(objetosFisica)
    Note over DET: X sweep-and-prune + layer mask + btCollisionWorld::contactPairTest<br/>for pairs where at least one Collider has no RigidBody (esSensor=true)
    GS->>EVT: notificarContacto() on both owners + EventosScript::emitirColision()
```

- **Collision shapes**:
  - `CubeCollider` (`btBoxShape`), `EsfereCollider` (`btSphereShape`), `CapsuleCollider` (`btCapsuleShape*` per X/Y/Z axis).
  - `MallaCollider`: convex (`Fisicas::crearCascoConvexo`: `optimizeConvexHull()` + `btShapeHull` simplification if `> 64` points) or concave (`btBvhTriangleMeshShape`, `soloEstatico() = true`).
  - `TilemapCollider`: `btCompoundShape` of merged boxes and extruded hulls rebuilt whenever `Tilemap::revision()` changes.
  - `TerrenoCollider` (`FormaFisicaTerreno`, `soloEstatico() = true`): block-based `btCompoundShape` (`btHeightfieldTerrainShape` for hole-free blocks, `btBvhTriangleMeshShape` for blocks with holes, incremental region updates via `reconstruirRegion`).
  - Compound `RigidBody`: when children of the object have a `Collider` without their own `RigidBody` (e.g., bone hitboxes), builds a `btCompoundShape` and `ClosestSubShapeCallback` maps `m_localShapeInfo->m_shapePart` to the exact child `Collider*` during raycasts.
- **Sensors**: `RigidBody` with `sensor == true` sets `btCollisionObject::CF_NO_CONTACT_RESPONSE`.
- **RTTI-free safety**: `TiposShapeBullet` inspects `btCollisionShape::getShapeType()` instead of using `dynamic_cast`.

---

## 5. Animation (`Animacion/`), Navigation (`Navegacion/`), and Particles (`Particulas/`)

### 5.1 Animation Evaluation and State Machine

Location: `src/Animacion/`, `src/Objetos/Componentes/Juego2D/Animador2D.*`, `src/Objetos/Componentes/Efectos/{AnimadorTransform,AnimadorEsqueletico,SocketHueso}.*`.

```mermaid
flowchart LR
    FSM["MaquinaEstadosAnimacion::evaluarTransiciones(clipFinalizado)<br/>1. Transitions from estadoActualId_<br/>2. Transitions from kIdCualquierEstado (-1)<br/>Checks esperarFinClip + AND of conditions -> consumes Trigger"]
    A2D["Animador2D::onUpdate()<br/>advances frame [primerFrame..ultimoFrame]<br/>writes uvRect and texture into SpriteRenderer"]
    ATR["AnimadorTransform::onUpdate()<br/>ClipAnimacion::evaluar() independent Pos/Rot(slerp)/Scale channels<br/>writes Transform + RigidBody::syncGameObjectToPhysics(false)"]
    ASK["AnimadorEsqueletico::evaluar()<br/>RitmoFueraDeCamara (Normal / Reducir 1:4 / Pausar)<br/>EvaluadorEsqueleto::evaluarPose / evaluarPoseConBlend (preorder)<br/>ignorarRootMotion -> transformsGlobalesHuesos_ (SocketHueso)<br/>-> matricesHuesosCompletas_ (shadows) -> collapse huesosOcultos_ (matricesHuesos_)"]

    FSM --> A2D
    FSM --> ATR
    FSM --> ASK
```

### 5.2 2.5D Navigation (`NavGrid2D`)

Location: `src/Navegacion/NavGrid2D.{h,cpp}`.

1. **Baking (`hornear`)**: grid with `tamCelda` in `[0.25, 4.0]` (max `256×256` cells). Per cell, casts a vertical ray from `alturaReferencia + 5.5` (length `12.0`, accepts normal `Y >= 0.55`, ignores dynamic tags such as `Jugador`/`Enemigo`) and 4 horizontal rays (`±X`, `±Z`, length `2 * radioAgente`) at `ySuelo + 0.52` and `+ 1.42`, classifying each cell as `Libre`, `Puerta`, or `Bloqueada`. `calcularCostesBorde()` applies `1.55×` to doors and `1.25×` adjacent to walls.
2. **Pathfinding (`buscarCamino`)**: snaps blocked origin/target outward in rings (`celdaLibreMasCercana`), runs **8-direction A\*** with octile heuristic, disallows diagonal corner-cutting and steps `|Δy| > 1.15f`, retains the `mejorCercano` node if the goal is unreachable, and smooths the path via **string-pulling** (Bresenham `lineaLibreEnGrid`).

### 5.3 Particle Simulation (`Particulas/`)

Location: `src/Particulas/{ParametrosEmisor,Particula}.h`, `src/Particulas/{ParticulasBuilder,SistemaParticulas}.{h,cpp}`, `src/Particulas/Perfil/`.

- `SistemaParticulas`: pure-CPU deterministic simulation with `std::mt19937` and a bounded FIFO queue (`kPresupuestoPorDefecto = 4000`; evicts the oldest when full).
- Each `actualizar(dt)` step integrates drag `v /= (1 + rozamiento * dt)`, gravity `v += g * dt`, position, and rotation, and evaluates the size and color curves from the profile of each particle, which the `SistemaParticulas` profile table keeps while one of its particles remains (the particle stores its `indicePerfil` and the id of its own texture) (supports `Vida`/`Azar`/`Bucle` atlas modes and alpha or additive blending).

---

## 6. 3D Audio and Crossfaded Music (`Audio/`)

Location: `src/Audio/{IAudioBackend,IMusicaBackend,NullAudioBackend,ExtensionesAudio}.h`, `src/Audio/{AudioEngine,MiniAudioBackend,GestorMusica}.{h,cpp}`.

```mermaid
sequenceDiagram
    participant MAIN as "Main Thread (GameScene / Scripts / GUI)"
    participant AE as "AudioEngine (mutex + cv queue)"
    participant THR as "Dedicated Thread bucleAudio"
    participant GM as "GestorMusica"
    participant MA as "MiniAudioBackend (ma_engine)"

    MAIN->>AE: reproducir() / setListenerOrientacion() / reproducirMusica() / actualizarMusica(dt)
    Note over AE: Validates path (archivosValidados cache), assigns monotonic handle,<br/>deduplicates listener (delta under 1e-4), enqueues Comando + cv.notify_one()
    AE-->>THR: wakes up (or 200 ms timeout)
    THR->>MA: SFX -> decodes once into cacheEfectos[ruta] -> ma_sound_init_copy(&busEfectos)<br/>3D: inverse attenuation (min=4, rolloff=0.5, max=150)
    THR->>GM: Music -> abrirPista (MA_SOUND_FLAG_STREAM on separate bus)<br/>Linear crossfade outgoing->0 and incoming->target, automatic playlist advance
    THR->>MA: despachar(0.2f) — frees finished SFX sounds
```

---

## 7. Native UI (`UI/`), 3D Canvas, and `InterfazGrafica` (`Scenes/Juego/`)

Location: `src/UI/{TiposUI,EntradaUI,EstiloWidgetUI,WidgetUI}.h`, `src/UI/{LienzoUI,SistemaUI,LayoutCanvas,EdicionRectUI}.{h,cpp}`, `src/UI/KotlinUI/MotorInterfazKotlin.{h,cpp}`, `src/Scenes/Juego/{CapaInterfazJuego,RecolectorCanvas,Canvas3D,PlanoCanvas,InterfacesJuego,OverlayInterfaces}.{h,cpp}`.

```mermaid
flowchart TD
    INP["CapaInterfazJuego::actualizarNativa()<br/>Builds EntradaUI (mouse + multi-touch pointers + safe area / SimuladorTelefono)"]
    S1["Step 1: InterfazGrafica (descending z)<br/>MotorInterfazKotlin::sincronizarCapa() if Kotlin layer<br/>lienzoNativo.layout() -> sistemaNativo.actualizar() -> filtrarNoTapados()<br/>Sync EstadoInterfazCompartido -> Web layers"]
    S2["Step 2: Screen Canvas (descending order)<br/>RecolectorCanvas::construir(): EscaladoCanvas::factor (logarithmic blend)<br/>+ resolverRectUI (min/max anchors + pivot) + GrupoUI (alpha/interactive)<br/>SistemaUI::actualizar() (active slider -> open dropdown -> reverse-z)<br/>RecolectorCanvas::sincronizarDesdeSistema() + filtrarNoTapados()"]
    S3["Step 3: 3D Canvas (Camera and World modes, if not captured in 2D)<br/>RayoPantalla::desdePixel() -> PlanoCanvasUtil::cortar()<br/>Discard if distanciaColisionador() &lt; impacto.t<br/>Sort (Camera before World, then ascending t) -> SistemaUI::actualizar()"]
    REND["Rendering:<br/>Web HUD (OverlayInterfaces) + 2D Canvas / InterfazGrafica (UIRenderer over ImDrawList)<br/>3D Canvas drawn inside SceneRenderer (CanvasRenderer3D + SDF ui3d)"]

    INP --> S1 --> S2 --> S3 --> REND
```
