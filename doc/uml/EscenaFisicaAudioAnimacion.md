# Escena, Física, Animación, Navegación, Partículas, Audio y UI — FunshiEngineOpenGL

**Español** · [English](EscenaFisicaAudioAnimacion.en.md) · [Português](EscenaFisicaAudioAnimacion.pt.md) · [Русский](EscenaFisicaAudioAnimacion.ru.md) · [Deutsch](EscenaFisicaAudioAnimacion.de.md) · [日本語](EscenaFisicaAudioAnimacion.ja.md)

Documentación técnica paso a paso de la jerarquía entidad-componente, persistencia de escenas y prefabs, ciclo de simulación de `GameScene::update`, física Bullet + sensores + capas, animación, navegación `NavGrid2D`, partículas, audio/música y UI nativa/3D/Kotlin.

---

## 1. Modelo Entidad-Componente, `SceneRegistry` y Catálogo de Componentes

Ubicación: `src/Entity/`, `src/Objetos/`, `src/Scenes/Registro/`, `src/Events/EventBus.{h,cpp}`.

Convenciones de relaciones: `<|--` herencia, `<|..` implementación de interfaz, `*--` composición (propiedad), `o--` agregación, `-->` asociación/uso, `..>` dependencia (uso sin propiedad).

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
        -indicePorEtiqueta_: unordered_map (etiqueta → objetos)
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
    SceneRegistry *-- ObjetoEscena : raíz
    ObjetoEscena *-- PropiedadesEscena
    Entity *-- Component : componentOwners
    Entity ..> CatalogoComponentes : valida unicidad y esCollider
    ComponentFactory ..> CatalogoComponentes
    GameScene *-- SceneRegistry
    GameScene *-- EventBus
    EditorController --> SceneRegistry
    EditorController --> EventBus : publica cambios
```

- **Índices O(1) de `SceneRegistry`**: por `ObjetoHandle` (`slotPorHandle_`), por posición en el árbol (`posicionPorObjeto_`), por ID (`indicePorId_`) y por etiqueta (`indicePorEtiqueta_`, construido bajo demanda); `idsLibres_` guarda los IDs liberados para reutilizarlos de menor a mayor. `cambiarId()` cambia el ID de un objeto registrado manteniendo `indicePorId_`, `idsLibres_` y el máximo visto, y rechaza IDs que ya usa otro objeto. `indicePorIdCoincideConVista()` indica que la vista lineal está al día y que ningún ID está repetido (`idsRepetidos_`); entonces `objetoPorId` de los scripts resuelve con `getObjectByID` el mismo objeto que el recorrido de la vista.
- **Slots densos e identidad**: cada objeto registrado ocupa un slot de `slots_` (objeto y `ObjetoHandle`); `slotPorHandle_` lleva del handle al slot y `slotsLibres_` guarda los slots que dejaron los objetos borrados o extraídos con `takeSubtree()`, que se reutilizan antes de agrandar el vector. Como un `ObjetoHandle` nunca se repite, hace de generación: `resolver()`/`contiene()` comparan el handle guardado en el slot, así que un objeto nuevo en la dirección de uno borrado no pasa con el handle del borrado, aunque `contains()` (por dirección) lo acepte. Un objeto restaurado con `restoreSubtree()` conserva su handle y toma un slot libre. `slotDe()`, `objetoEnSlot()`, `handleEnSlot()` y `capacidadSlots()` exponen los slots. Quien guarda objetos entre cuadros (pedidos diferidos de scripts, cámara pedida, persistentes entre escenas, ancla y portapapeles del árbol) guarda también el handle y valida con él.
- **Vistas por tipo de componente**: `VistasComponentes` (propiedad de `SceneRegistry`) guarda por cada tipo pedido con `vistaComponentes<T>()` una lista densa de `ParComponente` (objeto, componente) en el orden de la vista lineal y, dentro de un objeto, en orden de inserción, sin la raíz. Cada objeto registrado recibe la dirección de `revisionComponentes_` (`Entity::fijarContadorCambiosComponentes`) y la incrementa en cada alta, baja o extracción de componentes; junto con la revisión estructural decide cuándo se rearman las vistas, todas en una sola pasada. `recorrerConComponente<T>()` visita los objetos con un `T` por la vista cuando recibe la vista lineal del registro y por la lista en otro caso; la usan las luces, los terrenos, los tilemaps, los sprites, los canvas, los scripts, los emisores y los cuerpos rígidos. La pasada principal de render y `GameObject::update` siguen recorriendo todos los objetos.
- **`ObjetoEscena`**: raíz del registro (`id = 0`, nombre `Scene`), creada con su `PropiedadesEscena`.
- **`GameObject`**: `ObjetoHandle` (`handleRuntime_`, asignado desde el contador atómico `gSiguienteHandleRuntime`), `id`, `inputName[256]` (`kMaxNombre`), `tag_`, `state` y `dirty_`.
- **`CatalogoComponentes`** (singleton): 42 `DescriptorComponente`; `ComponentFactory` crea cada componente por su nombre persistido.
- **`EventBus`** (propiedad de `GameScene`): eventos con `ObjetoHandle` y profundidad máxima de emisión 16 (`kMaxProfundidadEmision`).

### Reglas técnicas de `Entity`, `GameObject` y `SceneRegistry`
- **Propiedad y vistas**: `SceneRegistry::ownedGameObjects` es el único propietario de los `GameObject`. `ArbolEnlazado<GameObject*>` y `ListaDE<GameObject*>` son vistas no propietarias reconstruidas bajo demanda (`viewDirty`) y agrupadas en carga por lotes (`iniciarCargaLote()`/`finalizarCargaLote()`). La vista lineal se reconstruye con `ArbolEnlazado::recorrerDescendientesPreorden`, un recorrido en preorden que no valida cada posición entre sus hermanos.
- **Transform global (`Entity::getGlobalTransform()`)**:
  1. Si la entidad tiene `SocketHueso` activo y su padre tiene `AnimadorEsqueletico`, consulta `obtenerMatrizHueso()` y compone `mGlobal = mParent * mHueso * mLocal`.
  2. Si el padre es identidad aplica ruta rápida O(1) y devuelve el `Transform` local; si no, compara el `Transform` local y el global del padre usados, con sus revisiones (`Transform::getRevision()`), contra `cacheGlobal_` y solo recalcula y descompone `mParent * mLocal` cuando alguno cambió. El `Transform` solo se escribe con sus setters o con la lectura del binario, que toman una revisión nueva cuando cambia algún valor; sus getters devuelven `const float*`.
  3. `SceneRegistry::actualizarTransformsGlobales()` (en `GameScene::update` antes de emitir las partículas y en `GameScene::gameScene` antes de recoger las luces) calcula los globales en preorden sobre la vista lineal, cada uno con el global del padre ya calculado, y los fija. Mientras no cambie ninguna revisión de `Transform` ni la jerarquía (padre, transform de origen o componentes), `getGlobalTransform()` devuelve el resultado fijado sin subir por los padres. Los objetos con `SocketHueso` y sus descendientes no se fijan.
- **Consultas por tipo (`Entity::getComponent<T>`)**: devuelven el primer componente, en orden de inserción, que es un `T` o deriva de `T` (`getComponent<Collider>()` encuentra cualquier collider). El resultado, también el ausente, queda en `consultasPorTipo_` y se descarta en cada alta, baja o extracción de componentes y en `clearComponents`.
- **Unicidad de componentes (`Entity::addComponent`)**:
  - Solo un derivado de `Collider` por entidad (`esCollider == true`).
  - Múltiples instancias permitidas únicamente cuando `permiteMultiples == true`: `Script`, `EfectoPantalla`, `InterfaceComponent`, `InterfazGrafica`.
  - Resto de los 42 descriptores de `CatalogoComponentes`: únicos por entidad.
- **Catálogo completo (42 descriptores en `CatalogoComponentes`)**:
  - Núcleo: `Transform`, `Color`, `CameraComponent` (alias `"Camera"`), `PropiedadesEscena` (`soloRaiz`).
  - Render 3D: `Material`, `Materiales`, `Light`, `Model`, `Grid`, `Skybox`, `Terreno`, `Sombras` (req. `Light`).
  - Render 2D: `SpriteRenderer`, `Animador2D` (req. `SpriteRenderer`), `Tilemap`.
  - Colisionadores (`esCollider`): `EsfereCollider`, `CubeCollider`, `CapsuleCollider`, `MallaCollider`, `TilemapCollider` (req. `Tilemap`), `TerrenoCollider` (req. `Terreno`).
  - Física: `RigidBody` (req. `Collider`).
  - Scripting/Audio/Efectos: `Script`, `AudioSource`, `Musica`, `EmisorParticulas`, `EfectoPantalla`, `AnimadorTransform`, `AnimadorEsqueletico`, `SocketHueso`.
  - UI: `InterfaceComponent`, `InterfazGrafica`, `Canvas`, y (bajo un `Canvas`) `RectTransformUI`, `ImagenUI`, `PanelUI`, `TextoUI`, `BotonUI`, `GrupoUI`, `DeslizadorUI`, `CasillaUI`, `DesplegableUI`.

---

## 2. Serialización Binaria v2 (`FOB2`), `SceneAssets.json`, `Prefab` v3 y Multi-Escena

Ubicación: `src/Entity/EntitySerializacion.cpp`, `src/Objetos/{GameObject,Prefab,PrefabLibrary,ClonadorObjetos}.{h,cpp}`, `src/Scenes/Serializacion/`, `src/Scenes/Indice/`.

```mermaid
flowchart TD
    SAVE["GameScene::saveScene(prefijo)"] --> CLEAN["SceneSerializer: limpiarBinariosHuérfanos()<br/>(borra ObjectN#.db obsoletos, nunca ObjectN0.db)"]
    CLEAN --> IDX["Escribir BBDDObjetos.txt<br/># FUNSHI_SCENE_VERSION 2 + preorden con => y <="]
    IDX --> BIN["Por cada GameObject: ObjectN&lt;id&gt;.db (FOB2 v2)<br/>1. Magic FOB2 + version=2 + flags (kObjetoFlagNombreExtendido)<br/>2. TransformOrigin (con payloadLen)<br/>3. Atributos locales (state, id, tam, nombreLegacy[25])<br/>4. Componentes en 2 pasadas (Pasada 0: resto; Pasada 1: PropiedadesEscena y RigidBody)<br/>5. Bloque TAG1 (tag_) + opcional NAM1 (nombre > 24 bytes)"]
    BIN --> MAN["ManifiestoAssets::guardar(SceneAssets.json v2)<br/>rutas relativas a src&lt;Proyecto&gt;/ (malla, 4 texturas, scripts[],<br/>6 caras skybox, interfazHtml, uiTexturas[], particulasPerfil, particulasTextura, animacionClip, animacionGrafo)"]

    LOAD["GameScene::loadScene(pathTxt, semiPath)"] --> L1["Abrir BBDDObjetos.txt en std::ios::binary (look-ahead exacto)<br/>GuardCargaLote + validar ObjectN&lt;int&gt;.db"]
    L1 --> L2["loadEntity(): detecta el formato FOB2 v2 o el formato v1<br/>ComponentFactory::create(nombreSimpleTipo) + saltar desconocidos por payloadLen<br/>v2: lectura de cada componente acotada a su payloadLen (AdaptadorFlujo::LimitePayload)<br/>Invocar onLoaded(owner) en todos los componentes tras registrarlos"]
    L2 --> L3["PropiedadesEscenaRaiz::garantizar() + ManifiestoAssets::cargar() (precedencia sobre .db)"]
    L3 --> L4["EditorController::registerSceneRigidBodies() + sanarRutasInexistentes() + purgar cachés"]
```

- **Orden de pasadas**: la pasada 1 escribe `RigidBody` y `PropiedadesEscena`; al cargar, el `Collider` hermano ya está registrado cuando se deserializa `RigidBody`.
- **Lectura del índice**: `BBDDObjetos.txt` se abre en `std::ios::binary` (los desplazamientos de `seekg`/`tellg` del look-ahead son bytes exactos) y cada línea se lee con `getlineLimpio()` (`SceneSerializerDetalle.h`), que recorta el `\r` final.
- **Nombre persistido de cada componente**: `TypeUtils::nombreSimpleTipo()` produce el nombre que se escribe y normaliza el que se lee (sin prefijos `class`/`struct` ni espacios de nombres, igual en Windows y Linux); lo usan `Entity` (`EntitySerializacion.cpp`), `Prefab`, `ClonadorObjetos`, `PortapapelesComponente` y `CatalogoComponentes`.
- **Longitudes acotadas**: `EntitySerializacion.cpp` acota cada nombre de tipo a 256 bytes, la cantidad de componentes a `kMaxComponentesV2` (4096) y cada `payloadLen` a `kMaxPayloadComponente` (16 MiB) antes de reservar memoria; los payloads de `Script`, `AudioSource`, `Musica` y de los campos reflejados leen sus longitudes con `LimitesSerializacion::leerLongitud`/`longitudValida`, que aplican una cota por tipo (`kRuta`, `kNombre`, `kTexto`, `kCantidad`, `kProfundidad`) y comprueban con `hayContenidoSuficiente()` que el stream contiene los bytes anunciados. Un dato fuera de rango corta la lectura del objeto con un error.
- **Formato `Prefab` v3 (`Objetos/Prefab.cpp`)**: cabecera `PREFAB_MAGIC` (`"PREB"`) + versión `3`, árbol recursivo con propiedades (`TAG1` + `NAM1`), lista de componentes con `payloadLen` e hijos recursivos. Al instanciar (`id = 0`), `SceneRegistry` asigna IDs nuevos. `PrefabLibrary` cachea por nombre y por ruta canónica.
- **Multi-escena (`Scenes/Indice/`)**: `Memory/Escenas.json` (`IndiceEscenas`) alimenta `CatalogoEscenasJuego`; durante la simulación los scripts encolan cambios vía `CambioEscenaJuego` (solo prospera la primera petición del cuadro).

---

## 3. Ciclo de Simulación de `GameScene::update(float dt)`

Ubicación: `src/Scenes/GameSceneUpdate.cpp`, `GameSceneSimulacion.cpp`, `GameSceneEscenasJuego.cpp`, `VigilanteEscenaExterna.{h,cpp}`, `Editor/RastreadorCambiosEscena.{h,cpp}`.

```mermaid
flowchart TD
    U1["1. Calcular dtJuego = dt * (start && !simulacionPausada ? obtenerEscalaTiempo() : 1.0)"]
    U2["2. audioEngine->actualizarMusica(dt) (siempre con dt sin escala)"]
    U3["3. Editor (managerGUI && !modoJuego): RastreadorCambiosEscena::actualizarFrame()<br/>-> recargarEscenaDesdeDisco() si la escena cambió en disco"]
    U4["4. actualizarInterfazNativa() (antes de los scripts: los clics del cuadro llegan a los scripts en el mismo cuadro)"]
    U5["5. sistemaParticulas.actualizar(dtParticulas) + emitirParticulas(dtParticulas)<br/>dtParticulas = start ? dtJuego : dt"]
    U6{"6. ¿Reset o flanco de start?"}
    R_RST["Reset (resetSimulacionPendiente && start): restaurarEstadoVentanaEditorSiModificada -> reiniciarEstadoRuntimeV32<br/>-> limpiarRuntimeSimulacion -> restaurarSnapshotSimulacionValidado -> descartarHastaMarca (recorta undo)<br/>-> inputScripts.avanzarFrame() y retorno"]
    R_IN["Inicio Play (start && !previousStart): inicializarSimulacionEscena()<br/>capturarEstadoVentanaEditor -> reiniciarEstadoRuntimeV32 -> guardarSnapshotSimulacion (en memoria)<br/>-> syncGameObjectToPhysics -> sincronizarAudioPlay -> inyectarServiciosScript -> encolarScriptsIniciales"]
    R_OUT["Fin Play (previousStart && !start): restaurarEstadoVentanaEditorSiModificada -> reiniciarEstadoRuntimeV32<br/>-> limpiarRuntimeSimulacion(true) -> restaurarSnapshotSimulacion -> descartarHastaMarca (recorta undo)<br/>-> eliminarSnapshotSimulacion"]
    U7["7. aplicarPropiedadesEscena() (luz ambiente + gravedad si cambió)"]
    U8["8. Si start && !gizmoInUse && !simulacionPausada:<br/>phisics->stepSimulation(dtJuego) + detectorColisionesSinCuerpo_->detectar()<br/>Despachar onCollision* y EventosScript::emitirColision()"]
    U9["9. procesarColaCompilacion() + RedScripts::global().actualizar(dt) (si start)"]
    U10["10. Si start && !gizmoInUse && !simulacionPausada:<br/>ScriptRuntime::tareas().procesar(dtJuego) -> sincronizarScriptsActivosEscena()<br/>-> GameObject::update(dtJuego) (syncPhysicsToGameObject + Script + Component::onUpdate)<br/>-> procesarPeticionesObjetos() -> avisarEscenaCargadaSiCorresponde()<br/>-> aplicarCambioEscenaPendiente()"]
    U11["11. Actualizar pantalla de carga, overlay de compilación e inputScripts.avanzarFrame()"]

    U1 --> U2 --> U3 --> U4 --> U5 --> U6
    U6 -->|"Reset"| R_RST
    U6 -->|"Inicio"| R_IN --> U7
    U6 -->|"Fin"| R_OUT --> U7
    U6 -->|"Estable"| U7
    U7 --> U8 --> U9 --> U10 --> U11
```

- **Cambio de escena en caliente (`aplicarCambioEscenaPendiente`)**: emite `DescargarEscena`, extrae subárboles persistentes (`takeSubtree`), limpia la escena saliente, carga la nueva escena, elimina duplicados de persistentes únicos, reinyecta subárboles (`restoreSubtree`), refresca `RigidBody`s e invoca inmediatamente `inicializarSimulacionEscena(true)` + `onStart` + `actualizarInterfazNativa()` en el mismo cuadro.

---

## 4. Pipeline de Física y Colisiones (`Fisicas/` + `Colliders/` + `RigidBody/`)

Ubicación: `src/Fisicas/{IPhysicsBackend,ContactoFisico}.h`, `src/Fisicas/{PhysicsEngine,BulletPhysicsAdapter,DetectorColisionesSinCuerpo,CascoConvexo,FormaFisicaTerreno}.{h,cpp}`, `src/Objetos/Componentes/{Colliders,RigidBody}/`.

```mermaid
sequenceDiagram
    participant GS as "GameScene::update"
    participant PE as "PhysicsEngine -> BulletPhysicsAdapter"
    participant BW as "btDiscreteDynamicsWorld + FiltroCapasFisica"
    participant DET as "DetectorColisionesSinCuerpo"
    participant EVT as "Scripts + EventosScript"

    GS->>PE: stepSimulation(dtJuego)
    Note over PE: 1. aplicarConfiguracion(): reinserta cuerpos si cambió firmaCapas (32 capas)<br/>   o la matriz noChocan, activa pisoInvisible / dormir<br/>2. sincronizarTodosEnMundo(): alta/baja por estado activo, actualizarSubShapesCompuestas,<br/>   updateSingleAabb si aabbSucia_
    PE->>BW: stepSimulation(dtJuego, tope=subpasosMaximos, paso=1/hz)
    loop Cada subpaso interno de Bullet
        BW->>EVT: alEmpezarSubpaso -> EventosScript::emitirPasoFijo(paso)
    end
    Note over BW: FiltroCapasFisica: (groupA & maskB) && (groupB & maskA)<br/>y descarta pares estático/cinemático contra estático/cinemático
    Note over PE: 3. Extrae manifolds (dist <= 0.01f), marca enSuelo (|normal.y|>0.5),<br/>   ordena pares canónicos (min, max), elige mayor impulso,<br/>   diferencia contra contactosAnteriores_ -> Inicio / Persistencia / Fin
    GS->>PE: tomarEventosContacto(eventosContactoCuadro_)
    GS->>DET: detectar(objetosFisica)
    Note over DET: Barrido X (sweep-and-prune) + máscara de capas + btCollisionWorld::contactPairTest<br/>para pares donde al menos un Collider no tiene RigidBody (esSensor=true)
    GS->>EVT: notificarContacto() en ambos dueños + EventosScript::emitirColision()
```

- **Formas de colisión**:
  - `CubeCollider` (`btBoxShape`), `EsfereCollider` (`btSphereShape`), `CapsuleCollider` (`btCapsuleShape*` por eje X/Y/Z).
  - `MallaCollider`: convexo (`Fisicas::crearCascoConvexo`: `optimizeConvexHull()` + simplificación `btShapeHull` si `> 64` puntos) o cóncavo (`btBvhTriangleMeshShape`, `soloEstatico() = true`).
  - `TilemapCollider`: `btCompoundShape` de cajas fusionadas y cascos extruidos reconstruido cuando cambia `Tilemap::revision()`.
  - `TerrenoCollider` (`FormaFisicaTerreno`, `soloEstatico() = true`): `btCompoundShape` por bloques (`btHeightfieldTerrainShape` en bloques sin huecos, `btBvhTriangleMeshShape` en bloques con huecos, actualización incremental por región `reconstruirRegion`).
  - `RigidBody` compuesto: cuando hijos del objeto tienen `Collider` sin `RigidBody` propio (p. ej. hitboxes en huesos), construye un `btCompoundShape` y `ClosestSubShapeCallback` mapea `m_localShapeInfo->m_shapePart` al `Collider*` hijo exacto en los raycasts.
- **Sensores**: `RigidBody` con `sensor == true` asigna `btCollisionObject::CF_NO_CONTACT_RESPONSE`.
- **Seguridad sin RTTI**: `TiposShapeBullet` inspecciona `btCollisionShape::getShapeType()` en lugar de `dynamic_cast`.

---

## 5. Animación (`Animacion/`), Navegación (`Navegacion/`) y Partículas (`Particulas/`)

### 5.1 Evaluación de Animación y Máquina de Estados

Ubicación: `src/Animacion/`, `src/Objetos/Componentes/Juego2D/Animador2D.*`, `src/Objetos/Componentes/Efectos/{AnimadorTransform,AnimadorEsqueletico,SocketHueso}.*`.

```mermaid
flowchart LR
    FSM["MaquinaEstadosAnimacion::evaluarTransiciones(clipFinalizado)<br/>1. Transiciones desde estadoActualId_<br/>2. Transiciones desde kIdCualquierEstado (-1)<br/>Verifica esperarFinClip + AND de condiciones -> consume Trigger"]
    A2D["Animador2D::onUpdate()<br/>avanza frame [primerFrame..ultimoFrame]<br/>escribe uvRect y textura en SpriteRenderer"]
    ATR["AnimadorTransform::onUpdate()<br/>ClipAnimacion::evaluar() canales Pos/Rot(slerp)/Escala independientes<br/>escribe Transform + RigidBody::syncGameObjectToPhysics(false)"]
    ASK["AnimadorEsqueletico::evaluar()<br/>RitmoFueraDeCamara (Normal / Reducir 1:4 / Pausar)<br/>EvaluadorEsqueleto::evaluarPose / evaluarPoseConBlend (preorden)<br/>ignorarRootMotion -> transformsGlobalesHuesos_ (SocketHueso)<br/>-> matricesHuesosCompletas_ (sombras) -> colapsar huesosOcultos_ (matricesHuesos_)"]

    FSM --> A2D
    FSM --> ATR
    FSM --> ASK
```

### 5.2 Navegación 2.5D (`NavGrid2D`)

Ubicación: `src/Navegacion/NavGrid2D.{h,cpp}`.

1. **Horneado (`hornear`)**: grilla de `tamCelda` en `[0.25, 4.0]` (máx. `256×256` celdas). Por celda lanza un rayo vertical desde `alturaReferencia + 5.5` (longitud `12.0`, acepta normal `Y >= 0.55`, ignora etiquetas dinámicas como `Jugador`/`Enemigo`) y 4 rayos horizontales (`±X`, `±Z`, longitud `2 * radioAgente`) a `ySuelo + 0.52` y `+ 1.42` clasificando `Libre`, `Puerta` o `Bloqueada`. `calcularCostesBorde()` aplica `1.55×` a puertas y `1.25×` junto a paredes.
2. **Búsqueda (`buscarCamino`)**: ajusta origen/destino bloqueados por anillos (`celdaLibreMasCercana`), ejecuta **A\* en 8 direcciones** con heurística octil, prohíbe corte diagonal de esquinas y escalones `|Δy| > 1.15f`, guarda el nodo `mejorCercano` si la meta es inalcanzable y suaviza la ruta mediante **string-pulling** (Bresenham `lineaLibreEnGrid`).

### 5.3 Simulación de Partículas (`Particulas/`)

Ubicación: `src/Particulas/{ParametrosEmisor,Particula}.h`, `src/Particulas/{ParticulasBuilder,SistemaParticulas}.{h,cpp}`, `src/Particulas/Perfil/`.

- `SistemaParticulas`: simulación determinista CPU pura con `std::mt19937` y cola FIFO acotada (`kPresupuestoPorDefecto = 4000`; al llenarse expulsa la más vieja).
- Cada paso `actualizar(dt)` integra rozamiento `v /= (1 + rozamiento * dt)`, gravedad `v += g * dt`, posición y rotación, y evalúa las curvas de tamaño y color del perfil de cada partícula, que la tabla de perfiles de `SistemaParticulas` guarda mientras quede una partícula suya (la partícula guarda su `indicePerfil` y el id de su textura propia) (soporta atlas `Vida`/`Azar`/`Bucle` y mezcla alfa o aditiva).

---

## 6. Audio 3D y Música con Fundido Cruzado (`Audio/`)

Ubicación: `src/Audio/{IAudioBackend,IMusicaBackend,NullAudioBackend,ExtensionesAudio}.h`, `src/Audio/{AudioEngine,MiniAudioBackend,GestorMusica}.{h,cpp}`.

```mermaid
sequenceDiagram
    participant MAIN as "Hilo Principal (GameScene / Scripts / GUI)"
    participant AE as "AudioEngine (cola mutex + cv)"
    participant THR as "Hilo Dedicado bucleAudio"
    participant GM as "GestorMusica"
    participant MA as "MiniAudioBackend (ma_engine)"

    MAIN->>AE: reproducir() / setListenerOrientacion() / reproducirMusica() / actualizarMusica(dt)
    Note over AE: Valida ruta (caché archivosValidados), asigna handle monótono,<br/>deduplica listener (delta menor a 1e-4), encola Comando + cv.notify_one()
    AE-->>THR: despierta (o timeout 200 ms)
    THR->>MA: SFX -> decodifica 1 vez en cacheEfectos[ruta] -> ma_sound_init_copy(&busEfectos)<br/>3D: atenuación inversa (min=4, rolloff=0.5, max=150)
    THR->>GM: Musica -> abrirPista (MA_SOUND_FLAG_STREAM en bus separado)<br/>Crossfade lineal saliente->0 y entrante->objetivo, avance automático de playlist
    THR->>MA: despachar(0.2f) — libera sonidos SFX terminados
```

---

## 7. UI Nativa (`UI/`), Canvas 3D y `InterfazGrafica` (`Scenes/Juego/`)

Ubicación: `src/UI/{TiposUI,EntradaUI,EstiloWidgetUI,WidgetUI}.h`, `src/UI/{LienzoUI,SistemaUI,LayoutCanvas,EdicionRectUI}.{h,cpp}`, `src/UI/KotlinUI/MotorInterfazKotlin.{h,cpp}`, `src/Scenes/Juego/{CapaInterfazJuego,RecolectorCanvas,Canvas3D,PlanoCanvas,InterfacesJuego,OverlayInterfaces}.{h,cpp}`.

```mermaid
flowchart TD
    INP["CapaInterfazJuego::actualizarNativa()<br/>Construye EntradaUI (mouse + punteros multitáctiles + safe area / SimuladorTelefono)"]
    S1["Paso 1: InterfazGrafica (z descendente)<br/>MotorInterfazKotlin::sincronizarCapa() si capa Kotlin<br/>lienzoNativo.layout() -> sistemaNativo.actualizar() -> filtrarNoTapados()<br/>Sincronizar EstadoInterfazCompartido -> capas Web"]
    S2["Paso 2: Canvas Pantalla (orden descendente)<br/>RecolectorCanvas::construir(): EscaladoCanvas::factor (mezcla logarítmica)<br/>+ resolverRectUI (anclas min/max + pivote) + GrupoUI (alfa/interactivo)<br/>SistemaUI::actualizar() (slider activo -> desplegable abierto -> z-inverso)<br/>RecolectorCanvas::sincronizarDesdeSistema() + filtrarNoTapados()"]
    S3["Paso 3: Canvas 3D (modos Cámara y Mundo, si no se capturó en 2D)<br/>RayoPantalla::desdePixel() -> PlanoCanvasUtil::cortar()<br/>Descartar si distanciaColisionador() &lt; impacto.t<br/>Ordenar (Cámara antes que Mundo, luego t ascendente) -> SistemaUI::actualizar()"]
    REND["Renderizado:<br/>Web HUD (OverlayInterfaces) + 2D Canvas / InterfazGrafica (UIRenderer sobre ImDrawList)<br/>3D Canvas dibujados dentro de SceneRenderer (CanvasRenderer3D + SDF ui3d)"]

    INP --> S1 --> S2 --> S3 --> REND
```
