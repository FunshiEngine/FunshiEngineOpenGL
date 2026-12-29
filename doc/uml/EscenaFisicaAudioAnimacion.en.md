# Scene, Physics, Animation, Navigation, Particles, Audio, and UI — FunshiEngineOpenGL

[Español](EscenaFisicaAudioAnimacion.md) · **English** · [Português](EscenaFisicaAudioAnimacion.pt.md) · [Русский](EscenaFisicaAudioAnimacion.ru.md) · [Deutsch](EscenaFisicaAudioAnimacion.de.md) · [日本語](EscenaFisicaAudioAnimacion.ja.md)

Step-by-step technical documentation of the entity-component hierarchy, scene and prefab persistence, `GameScene::update` simulation loop, Bullet physics + sensors + layers, animation, `NavGrid2D` navigation, particles, audio/music, and native/3D/Kotlin UI.

---

## 1. Entity-Component Model, `SceneRegistry`, and Component Catalog

Location: `src/Entity/`, `src/Objetos/`, `src/Scenes/Registro/`, `src/Events/EventBus.{h,cpp}`.

```mermaid
graph TD
    REG["SceneRegistry<br/>std::vector of unique_ptr GameObject (ownedGameObjects)<br/>ArbolEnlazado entitys · ListaDE gameObjects<br/>O(1) indices: ObjetoHandle, Position, ID, Tag (lazy) · idsLibres_"]
    ROOT["ObjetoEscena (id=0, 'Scene')<br/>PropiedadesEscena"]
    GO["GameObject : Comparable, Entity<br/>ObjetoHandle (atomic) · id · inputName[256] · tag_ · state · dirty_"]
    ENT["Entity<br/>std::vector of unique_ptr Component (componentOwners)<br/>ListaDE components · cacheGlobal_"]
    CAT["CatalogoComponentes (singleton)<br/>38 DescriptorComponente + ComponentFactory"]
    BUS["EventBus (owned by GameScene)<br/>ObjetoHandle · max depth 16"]

    REG -->|owns| ROOT
    REG -->|owns| GO
    GO -->|inherits| ENT
    ENT -->|validates uniqueness and esCollider| CAT
    REG -.->|notified via EditorController| BUS
```

### Technical rules of `Entity`, `GameObject`, and `SceneRegistry`
- **Ownership and views**: `SceneRegistry::ownedGameObjects` is the sole owner of `GameObject` instances. `ArbolEnlazado<GameObject*>` and `ListaDE<GameObject*>` are non-owning views rebuilt on demand (`viewDirty`) and batched during bulk loading (`iniciarCargaLote()`/`finalizarCargaLote()`).
- **Global Transform (`Entity::getGlobalTransform()`)**:
  1. If the entity has an active `SocketHueso` and its parent has `AnimadorEsqueletico`, it queries `obtenerMatrizHueso()` and composes `mGlobal = mParent * mHueso * mLocal`.
  2. If the parent is identity, it takes an O(1) fast path; otherwise, it compares the 10 local and parent floats against `cacheGlobal_` (`memcmp`) and only recomputes and decomposes `mParent * mLocal` when changed.
- **Component uniqueness (`Entity::addComponent`)**:
  - Only one `Collider` subclass per entity (`esCollider == true`).
  - Multiple instances allowed only when `permiteMultiples == true`: `Script`, `EfectoPantalla`, `InterfaceComponent`, `InterfazGrafica`.
  - Remaining 38 descriptors in `CatalogoComponentes`: unique per entity.
- **Complete catalog (38 descriptors in `CatalogoComponentes`)**:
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
    SAVE["GameScene::saveScene(prefijo)"] --> CLEAN["SceneSerializer: limpiarBinariosHuerfanos()<br/>(deletes obsolete ObjectN#.db, never ObjectN0.db)"]
    CLEAN --> IDX["Write BBDDObjetos.txt<br/># FUNSHI_SCENE_VERSION 2 + preorder with => and <="]
    IDX --> BIN["For each GameObject: ObjectN&lt;id&gt;.db (FOB2 v2)<br/>1. Magic FOB2 + version=2 + flags (kObjetoFlagNombreExtendido)<br/>2. TransformOrigin (with payloadLen)<br/>3. Local attributes (state, id, tam, nombreLegacy[25])<br/>4. Components in 2 passes (Pass 0: rest; Pass 1: PropiedadesEscena and RigidBody)<br/>5. TAG1 block (tag_) + optional NAM1 (name > 24 bytes)"]
    BIN --> MAN["ManifiestoAssets::guardar(SceneAssets.json v2)<br/>paths relative to src&lt;Proyecto&gt;/ (malla, 4 textures, scripts[],<br/>6 skybox faces, interfazHtml, uiTexturas[], particulas, animacion)"]

    LOAD["GameScene::loadScene(pathTxt, semiPath)"] --> L1["Open BBDDObjetos.txt in std::ios::binary (exact look-ahead)<br/>GuardCargaLote + validate ObjectN&lt;int&gt;.db"]
    L1 --> L2["loadEntity(): detect FOB2 v2 vs legacy v1<br/>ComponentFactory::create(nombreSimpleTipo) + skip unknowns via payloadLen<br/>Invoke onLoaded(owner) on all components after registration"]
    L2 --> L3["PropiedadesEscenaRaiz::garantizar() + ManifiestoAssets::cargar() (precedence over .db)"]
    L3 --> L4["EditorController::registerSceneRigidBodies() + sanarRutasInexistentes() + purge caches"]
```

- **Why two passes when serializing components**: writing `RigidBody` and `PropiedadesEscena` in pass 1 ensures that during loading the sibling `Collider` already exists before deserializing `RigidBody`.
- **`Prefab` v3 format (`Objetos/Prefab.cpp`)**: `PREFAB_MAGIC` (`"PREB"`) header + version `3`, recursive tree with properties (`TAG1` + `NAM1`), component list with `payloadLen`, and recursive children. When instantiated (`id = 0`), `SceneRegistry` assigns fresh IDs. `PrefabLibrary` caches by name and by canonical path.
- **Multi-scene (`Scenes/Indice/`)**: `Memory/Escenas.json` (`IndiceEscenas`) feeds `CatalogoEscenasJuego`; during simulation scripts queue switches via `CambioEscenaJuego` (only the first request of the frame succeeds).

---

## 3. Simulation Loop of `GameScene::update(float dt)`

Location: `src/Scenes/GameSceneUpdate.cpp`, `GameSceneSimulacion.cpp`, `GameSceneEscenasJuego.cpp`, `VigilanteEscenaExterna.{h,cpp}`.

```mermaid
flowchart TD
    U1["1. Compute dtJuego = dt * (enSimulacion && !pausada ? obtenerEscalaTiempo() : 1.0)"]
    U2["2. audioEngine->actualizarMusica(dt) (always with unscaled dt)"]
    U3["3. Editor outside Play: VigilanteEscenaExterna::actualizarFrame() -> reload if disk changed without dirty"]
    U4["4. actualizarInterfazNativa() (BEFORE scripts to detect clicks in the same frame)"]
    U5["5. sistemaParticulas.actualizar(dtPart) + emitirParticulas(dtPart)"]
    U6{"6. Edge or Reset?"}
    R_RST["Reset: restaurarEstadoVentanaEditor -> reiniciarEstadoRuntimeV32 -> limpiarRuntimeSimulacion -> restaurarSnapshotSimulacion -> trim undo"]
    R_IN["Play Start (start && !prev): capturarEstadoVentanaEditor -> save snapshot (/dev/shm or tmp) -> syncGameObjectToPhysics -> sincronizarAudioPlay -> inject script services -> queue initial scripts"]
    R_OUT["Play End (prev && !start): restaurarEstadoVentanaEditor -> reiniciarEstadoRuntimeV32 -> limpiarRuntimeSimulacion(true) -> restore snapshot -> trim undo -> delete tmp"]
    U7["7. aplicarPropiedadesEscena() (ambient light + gravity if changed)"]
    U8["8. If start && !gizmoInUse && !pausada:<br/>phisics->stepSimulation(dtJuego) + detectorColisionesSinCuerpo_->detectar()<br/>Dispatch onCollision* and EventosScript::emitirColision()"]
    U9["9. procesarColaCompilacion() + RedScripts::global().actualizar(dt)"]
    U10["10. If start && !gizmoInUse && !pausada:<br/>ScriptRuntime::tareas().procesar(dtJuego) -> sincronizarScriptsActivosEscena()<br/>-> GameObject::update(dtJuego) (syncPhysics + Script + Component::onUpdate)<br/>-> procesarPeticionesObjetos() -> avisarEscenaCargadaSiCorresponde()<br/>-> aplicarCambioEscenaPendiente()"]
    U11["11. Update loading screen, compilation overlay, and inputScripts.avanzarFrame()"]

    U1 --> U2 --> U3 --> U4 --> U5 --> U6
    U6 -->|Reset| R_RST --> U11
    U6 -->|Start| R_IN --> U7
    U6 -->|End| R_OUT --> U7
    U6 -->|Steady| U7
    U7 --> U8 --> U9 --> U10 --> U11
```

- **Hot scene switching (`aplicarCambioEscenaPendiente`)**: emits `DescargarEscena`, extracts persistent subtrees (`takeSubtree`), clears the outgoing scene, loads the new scene, removes duplicates of unique persistent objects, reinjects subtrees (`restoreSubtree`), refreshes `RigidBody` instances, and immediately invokes `inicializarSimulacionEscena(true)` + `onStart` + `actualizarInterfazNativa()` within the same frame.

---

## 4. Physics and Collision Pipeline (`Fisicas/` + `Colliders/` + `RigidBody/`)

Location: `src/Fisicas/{IPhysicsBackend,PhysicsEngine,BulletPhysicsAdapter,ContactoFisico,DetectorColisionesSinCuerpo,CascoConvexo,FormaFisicaTerreno}.{h,cpp}`, `src/Objetos/Componentes/{Colliders,RigidBody}/`.

```mermaid
sequenceDiagram
    participant GS as "GameScene::update"
    participant PE as "PhysicsEngine -> BulletPhysicsAdapter"
    participant BW as "btDiscreteDynamicsWorld + FiltroCapasFisica"
    participant DET as "DetectorColisionesSinCuerpo"
    participant EVT as "Scripts + EventosScript"

    GS->>PE: stepSimulation(dtJuego)
    Note over PE: 1. aplicarConfiguracion(): re-inserts bodies if firmaCapas (32 layers)<br/>   or noChocan matrix changed; toggles pisoInvisible / sleeping<br/>2. sincronizarTodosEnMundo(): add/remove by active state, actualizarSubShapesCompuestas,<br/>   updateSingleAabb if aabbSucia_
    PE->>BW: stepSimulation(dtJuego, cap=subpasosMaximos, step=1/hz)
    loop Each internal Bullet substep
        BW->>EVT: alEmpezarSubpaso -> EventosScript::emitirPasoFijo(paso)
    end
    Note over BW: FiltroCapasFisica: (groupA & maskB) && (groupB & maskA)<br/>and discards static/kinematic vs static/kinematic pairs
    Note over PE: 3. Extracts manifolds (dist <= 0.01f), marks enSuelo (|normal.y|>0.5),<br/>   orders canonical pairs (min, max), picks highest impulse,<br/>   diffs against contactosAnteriores_ -> Inicio / Persistencia / Fin
    GS->>PE: tomarEventosContacto()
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

1. **Baking (`hornear`)**: grid with `tamCelda` in `[0.25, 4.0]` (max `256×256` cells). Per cell, casts a vertical ray from `alturaRef + 5.5` (length `12.0`, accepts normal `Y >= 0.55`, ignores dynamic tags such as `Jugador`/`Enemigo`) and 4 horizontal rays (`±X`, `±Z`, length `2 * radioAgente`) at `ySuelo + 0.52` and `+ 1.42`, classifying each cell as `Libre`, `Puerta`, or `Bloqueada`. `calcularCostesBorde()` applies `1.55×` to doors and `1.25×` adjacent to walls.
2. **Pathfinding (`buscarCamino`)**: snaps blocked origin/target outward in rings (`celdaLibreMasCercana`), runs **8-direction A\*** with octile heuristic, disallows diagonal corner-cutting and steps `|Δy| > 1.15f`, retains the `mejorCercano` node if the goal is unreachable, and smooths the path via **string-pulling** (Bresenham `lineaLibreEnGrid`).

### 5.3 Particle Simulation (`Particulas/`)

Location: `src/Particulas/{ParametrosEmisor,Particula,ParticulasBuilder,SistemaParticulas}.{h,cpp}`, `src/Particulas/Perfil/`.

- `SistemaParticulas`: pure-CPU deterministic simulation with `std::mt19937` and a bounded FIFO queue (`kPresupuestoPorDefecto = 4000`; evicts the oldest when full).
- Each `actualizar(dt)` step integrates drag `v /= (1 + rozamiento * dt)`, gravity `v += g * dt`, position, and rotation, and evaluates the size and color curves from `shared_ptr<const PerfilParticula>` (supports `Vida`/`Azar`/`Bucle` atlas modes and alpha or additive blending).

---

## 6. 3D Audio and Crossfaded Music (`Audio/`)

Location: `src/Audio/{AudioEngine,IAudioBackend,IMusicaBackend,MiniAudioBackend,NullAudioBackend,GestorMusica,ExtensionesAudio}.{h,cpp}`.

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
    THR->>GM: Music -> abrirPista (MA_SOUND_FLAG_STREAM on separate bus)<br/>Linear crossfade outgoing->0 and incoming->target; automatic playlist advance
    THR->>MA: despachar(0.2f) — frees finished SFX sounds
```

---

## 7. Native UI (`UI/`), 3D Canvas, and `InterfazGrafica` (`Scenes/Juego/`)

Location: `src/UI/{TiposUI,EntradaUI,EstiloWidgetUI,WidgetUI,LienzoUI,SistemaUI,LayoutCanvas,EdicionRectUI}.{h,cpp}`, `src/UI/KotlinUI/MotorInterfazKotlin.{h,cpp}`, `src/Scenes/Juego/{CapaInterfazJuego,RecolectorCanvas,Canvas3D,PlanoCanvas,InterfacesJuego,OverlayInterfaces}.{h,cpp}`.

```mermaid
flowchart TD
    INP["CapaInterfazJuego::actualizarNativa()<br/>Builds EntradaUI (mouse + multi-touch pointers + safe area / SimuladorTelefono)"]
    S1["Step 1: InterfazGrafica (descending z)<br/>MotorInterfazKotlin::sincronizarCapa() if Kotlin layer<br/>lienzoNativo.layout() -> sistemaNativo.actualizar() -> filtrarNoTapados()<br/>Sync EstadoInterfazCompartido -> Web layers"]
    S2["Step 2: Screen Canvas (descending order)<br/>RecolectorCanvas::construir(): EscaladoCanvas::factor (logarithmic blend)<br/>+ resolverRectUI (min/max anchors + pivot) + GrupoUI (alpha/interactive)<br/>SistemaUI::actualizar() (active slider -> open dropdown -> reverse-z)<br/>RecolectorCanvas::sincronizarDesdeSistema() + filtrarNoTapados()"]
    S3["Step 3: 3D Canvas (Camara and Mundo, if not captured in 2D)<br/>RayoPantalla::desdePixel() -> PlanoCanvasUtil::cortar()<br/>Discard if distanciaColisionador() &lt; impacto.t<br/>Sort (Camara before Mundo, then ascending t) -> SistemaUI::actualizar()"]
    REND["Rendering:<br/>Web HUD (OverlayInterfaces) + 2D Canvas / InterfazGrafica (UIRenderer over ImDrawList)<br/>3D Canvas drawn inside SceneRenderer (CanvasRenderer3D + SDF ui3d)"]

    INP --> S1 --> S2 --> S3 --> REND
```
