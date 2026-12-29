# Escena, Física, Animación, Navegación, Partículas, Audio y UI — FunshiEngineOpenGL

**Español** · [English](EscenaFisicaAudioAnimacion.en.md) · [Português](EscenaFisicaAudioAnimacion.pt.md) · [Русский](EscenaFisicaAudioAnimacion.ru.md) · [Deutsch](EscenaFisicaAudioAnimacion.de.md) · [日本語](EscenaFisicaAudioAnimacion.ja.md)

Documentación técnica paso a paso de la jerarquía entidad-componente, persistencia de escenas y prefabs, ciclo de simulación de `GameScene::update`, física Bullet + sensores + capas, animación, navegación `NavGrid2D`, partículas, audio/música y UI nativa/3D/Kotlin.

---

## 1. Modelo Entidad-Componente, `SceneRegistry` y Catálogo de Componentes

Ubicación: `src/Entity/`, `src/Objetos/`, `src/Scenes/Registro/`, `src/Events/EventBus.{h,cpp}`.

```mermaid
graph TD
    REG["SceneRegistry<br/>std::vector de unique_ptr GameObject (ownedGameObjects)<br/>ArbolEnlazado entitys · ListaDE gameObjects<br/>Indices O(1): ObjetoHandle, Posicion, ID, Etiqueta (lazy) · idsLibres_"]
    ROOT["ObjetoEscena (id=0, 'Scene')<br/>PropiedadesEscena"]
    GO["GameObject : Comparable, Entity<br/>ObjetoHandle (atomico) · id · inputName[256] · tag_ · state · dirty_"]
    ENT["Entity<br/>std::vector de unique_ptr Component (componentOwners)<br/>ListaDE components · cacheGlobal_"]
    CAT["CatalogoComponentes (singleton)<br/>38 DescriptorComponente + ComponentFactory"]
    BUS["EventBus (propiedad de GameScene)<br/>ObjetoHandle · max profundidad 16"]

    REG -->|posee| ROOT
    REG -->|posee| GO
    GO -->|hereda| ENT
    ENT -->|valida unicidad y esCollider| CAT
    REG -.->|notificado via EditorController| BUS
```

### Reglas técnicas de `Entity`, `GameObject` y `SceneRegistry`
- **Propiedad y vistas**: `SceneRegistry::ownedGameObjects` es el único propietario de los `GameObject`. `ArbolEnlazado<GameObject*>` y `ListaDE<GameObject*>` son vistas no propietarias reconstruidas bajo demanda (`viewDirty`) y agrupadas en carga por lotes (`iniciarCargaLote()`/`finalizarCargaLote()`).
- **Transform global (`Entity::getGlobalTransform()`)**:
  1. Si la entidad tiene `SocketHueso` activo y su padre tiene `AnimadorEsqueletico`, consulta `obtenerMatrizHueso()` y compone `mGlobal = mParent * mHueso * mLocal`.
  2. Si el padre es identidad aplica ruta rápida O(1); si no, compara los 10 floats locales y del padre contra `cacheGlobal_` (`memcmp`) y solo recalcula y descompone `mParent * mLocal` cuando cambió.
- **Unicidad de componentes (`Entity::addComponent`)**:
  - Solo un derivado de `Collider` por entidad (`esCollider == true`).
  - Múltiples instancias permitidas únicamente cuando `permiteMultiples == true`: `Script`, `EfectoPantalla`, `InterfaceComponent`, `InterfazGrafica`.
  - Resto de los 38 descriptores de `CatalogoComponentes`: únicos por entidad.
- **Catálogo completo (38 descriptores en `CatalogoComponentes`)**:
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
    SAVE["GameScene::saveScene(prefijo)"] --> CLEAN["SceneSerializer: limpiarBinariosHuerfanos()<br/>(borra ObjectN#.db obsoletos, nunca ObjectN0.db)"]
    CLEAN --> IDX["Escribir BBDDObjetos.txt<br/># FUNSHI_SCENE_VERSION 2 + preorden con => y <="]
    IDX --> BIN["Por cada GameObject: ObjectN&lt;id&gt;.db (FOB2 v2)<br/>1. Magic FOB2 + version=2 + flags (kObjetoFlagNombreExtendido)<br/>2. TransformOrigin (con payloadLen)<br/>3. Atributos locales (state, id, tam, nombreLegacy[25])<br/>4. Componentes en 2 pasadas (Pasada 0: resto; Pasada 1: PropiedadesEscena y RigidBody)<br/>5. Bloque TAG1 (tag_) + opcional NAM1 (nombre > 24 bytes)"]
    BIN --> MAN["ManifiestoAssets::guardar(SceneAssets.json v2)<br/>rutas relativas a src&lt;Proyecto&gt;/ (malla, 4 texturas, scripts[],<br/>6 caras skybox, interfazHtml, uiTexturas[], particulas, animacion)"]

    LOAD["GameScene::loadScene(pathTxt, semiPath)"] --> L1["Abrir BBDDObjetos.txt en std::ios::binary (look-ahead exacto)<br/>GuardCargaLote + validar ObjectN&lt;int&gt;.db"]
    L1 --> L2["loadEntity(): detectar FOB2 v2 vs v1 legacy<br/>ComponentFactory::create(nombreSimpleTipo) + saltar desconocidos por payloadLen<br/>Invocar onLoaded(owner) en todos los componentes tras registrarlos"]
    L2 --> L3["PropiedadesEscenaRaiz::garantizar() + ManifiestoAssets::cargar() (precedencia sobre .db)"]
    L3 --> L4["EditorController::registerSceneRigidBodies() + sanarRutasInexistentes() + purgar caches"]
```

- **Por qué dos pasadas al serializar componentes**: escribir `RigidBody` y `PropiedadesEscena` en la pasada 1 garantiza que durante la carga el `Collider` hermano ya exista antes de deserializar `RigidBody`.
- **Formato `Prefab` v3 (`Objetos/Prefab.cpp`)**: cabecera `PREFAB_MAGIC` (`"PREB"`) + versión `3`, árbol recursivo con propiedades (`TAG1` + `NAM1`), lista de componentes con `payloadLen` e hijos recursivos. Al instanciar (`id = 0`), `SceneRegistry` asigna IDs nuevos. `PrefabLibrary` cachea por nombre y por ruta canónica.
- **Multi-escena (`Scenes/Indice/`)**: `Memory/Escenas.json` (`IndiceEscenas`) alimenta `CatalogoEscenasJuego`; durante la simulación los scripts encolan cambios vía `CambioEscenaJuego` (solo prospera la primera petición del cuadro).

---

## 3. Ciclo de Simulación de `GameScene::update(float dt)`

Ubicación: `src/Scenes/GameSceneUpdate.cpp`, `GameSceneSimulacion.cpp`, `GameSceneEscenasJuego.cpp`, `VigilanteEscenaExterna.{h,cpp}`.

```mermaid
flowchart TD
    U1["1. Calcular dtJuego = dt * (enSimulacion && !pausada ? obtenerEscalaTiempo() : 1.0)"]
    U2["2. audioEngine->actualizarMusica(dt) (siempre con dt sin escala)"]
    U3["3. Editor sin Play: VigilanteEscenaExterna::actualizarFrame() -> recargar si cambio disco sin dirty"]
    U4["4. actualizarInterfazNativa() (ANTES de scripts para detectar clics en el mismo cuadro)"]
    U5["5. sistemaParticulas.actualizar(dtPart) + emitirParticulas(dtPart)"]
    U6{"6. Flanco o Reset?"}
    R_RST["Reset: restaurarEstadoVentanaEditor -> reiniciarEstadoRuntimeV32 -> limpiarRuntimeSimulacion -> restaurarSnapshotSimulacion -> recortar undo"]
    R_IN["Inicio Play (start && !prev): capturarEstadoVentanaEditor -> guardarSnapshot (/dev/shm o tmp) -> syncGameObjectToPhysics -> sincronizarAudioPlay -> inyectarServiciosScript -> encolarScriptsIniciales"]
    R_OUT["Fin Play (prev && !start): restaurarEstadoVentanaEditor -> reiniciarEstadoRuntimeV32 -> limpiarRuntimeSimulacion(true) -> restaurarSnapshot -> recortar undo -> borrar tmp"]
    U7["7. aplicarPropiedadesEscena() (luz ambiente + gravedad si cambio)"]
    U8["8. Si start && !gizmoInUse && !pausada:<br/>phisics->stepSimulation(dtJuego) + detectorColisionesSinCuerpo_->detectar()<br/>Despachar onCollision* y EventosScript::emitirColision()"]
    U9["9. procesarColaCompilacion() + RedScripts::global().actualizar(dt)"]
    U10["10. Si start && !gizmoInUse && !pausada:<br/>ScriptRuntime::tareas().procesar(dtJuego) -> sincronizarScriptsActivosEscena()<br/>-> GameObject::update(dtJuego) (syncPhysics + Script + Component::onUpdate)<br/>-> procesarPeticionesObjetos() -> avisarEscenaCargadaSiCorresponde()<br/>-> aplicarCambioEscenaPendiente()"]
    U11["11. Actualizar pantalla de carga, overlay de compilacion e inputScripts.avanzarFrame()"]

    U1 --> U2 --> U3 --> U4 --> U5 --> U6
    U6 -->|Reset| R_RST --> U11
    U6 -->|Inicio| R_IN --> U7
    U6 -->|Fin| R_OUT --> U7
    U6 -->|Estable| U7
    U7 --> U8 --> U9 --> U10 --> U11
```

- **Cambio de escena en caliente (`aplicarCambioEscenaPendiente`)**: emite `DescargarEscena`, extrae subárboles persistentes (`takeSubtree`), limpia la escena saliente, carga la nueva escena, elimina duplicados de persistentes únicos, reinyecta subárboles (`restoreSubtree`), refresca `RigidBody`s e invoca inmediatamente `inicializarSimulacionEscena(true)` + `onStart` + `actualizarInterfazNativa()` en el mismo cuadro.

---

## 4. Pipeline de Física y Colisiones (`Fisicas/` + `Colliders/` + `RigidBody/`)

Ubicación: `src/Fisicas/{IPhysicsBackend,PhysicsEngine,BulletPhysicsAdapter,ContactoFisico,DetectorColisionesSinCuerpo,CascoConvexo,FormaFisicaTerreno}.{h,cpp}`, `src/Objetos/Componentes/{Colliders,RigidBody}/`.

```mermaid
sequenceDiagram
    participant GS as "GameScene::update"
    participant PE as "PhysicsEngine -> BulletPhysicsAdapter"
    participant BW as "btDiscreteDynamicsWorld + FiltroCapasFisica"
    participant DET as "DetectorColisionesSinCuerpo"
    participant EVT as "Scripts + EventosScript"

    GS->>PE: stepSimulation(dtJuego)
    Note over PE: 1. aplicarConfiguracion(): re-inserta cuerpos si cambio firmaCapas (32 capas)<br/>   o matriz noChocan; activa pisoInvisible / dormir<br/>2. sincronizarTodosEnMundo(): alta/baja por estado activo, actualizarSubShapesCompuestas,<br/>   updateSingleAabb si aabbSucia_
    PE->>BW: stepSimulation(dtJuego, tope=subpasosMaximos, paso=1/hz)
    loop Cada subpaso interno de Bullet
        BW->>EVT: alEmpezarSubpaso -> EventosScript::emitirPasoFijo(paso)
    end
    Note over BW: FiltroCapasFisica: (groupA & maskB) && (groupB & maskA)<br/>y descarta pares estatico/cinematico vs estatico/cinematico
    Note over PE: 3. Extrae manifolds (dist <= 0.01f), marca enSuelo (|normal.y|>0.5),<br/>   ordena pares canonicos (min, max), elige mayor impulso,<br/>   diferencia contra contactosAnteriores_ -> Inicio / Persistencia / Fin
    GS->>PE: tomarEventosContacto()
    GS->>DET: detectar(objetosFisica)
    Note over DET: Barrido X (sweep-and-prune) + mascara de capas + btCollisionWorld::contactPairTest<br/>para pares donde al menos un Collider no tiene RigidBody (esSensor=true)
    GS->>EVT: notificarContacto() en ambos duenos + EventosScript::emitirColision()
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

1. **Horneado (`hornear`)**: grilla de `tamCelda` en `[0.25, 4.0]` (máx. `256×256` celdas). Por celda lanza un rayo vertical desde `alturaRef + 5.5` (longitud `12.0`, acepta normal `Y >= 0.55`, ignora etiquetas dinámicas como `Jugador`/`Enemigo`) y 4 rayos horizontales (`±X`, `±Z`, longitud `2 * radioAgente`) a `ySuelo + 0.52` y `+ 1.42` clasificando `Libre`, `Puerta` o `Bloqueada`. `calcularCostesBorde()` aplica `1.55×` a puertas y `1.25×` junto a paredes.
2. **Búsqueda (`buscarCamino`)**: ajusta origen/destino bloqueados por anillos (`celdaLibreMasCercana`), ejecuta **A\* en 8 direcciones** con heurística octil, prohíbe corte diagonal de esquinas y escalones `|Δy| > 1.15f`, guarda el nodo `mejorCercano` si la meta es inalcanzable y suaviza la ruta mediante **string-pulling** (Bresenham `lineaLibreEnGrid`).

### 5.3 Simulación de Partículas (`Particulas/`)

Ubicación: `src/Particulas/{ParametrosEmisor,Particula,ParticulasBuilder,SistemaParticulas}.{h,cpp}`, `src/Particulas/Perfil/`.

- `SistemaParticulas`: simulación determinista CPU pura con `std::mt19937` y cola FIFO acotada (`kPresupuestoPorDefecto = 4000`; al llenarse expulsa la más vieja).
- Cada paso `actualizar(dt)` integra rozamiento `v /= (1 + rozamiento * dt)`, gravedad `v += g * dt`, posición y rotación, y evalúa las curvas de tamaño y color del `shared_ptr<const PerfilParticula>` (soporta atlas `Vida`/`Azar`/`Bucle` y mezcla alfa o aditiva).

---

## 6. Audio 3D y Música con Fundido Cruzado (`Audio/`)

Ubicación: `src/Audio/{AudioEngine,IAudioBackend,IMusicaBackend,MiniAudioBackend,NullAudioBackend,GestorMusica,ExtensionesAudio}.{h,cpp}`.

```mermaid
sequenceDiagram
    participant MAIN as "Hilo Principal (GameScene / Scripts / GUI)"
    participant AE as "AudioEngine (cola mutex + cv)"
    participant THR as "Hilo Dedicado bucleAudio"
    participant GM as "GestorMusica"
    participant MA as "MiniAudioBackend (ma_engine)"

    MAIN->>AE: reproducir() / setListenerOrientacion() / reproducirMusica() / actualizarMusica(dt)
    Note over AE: Valida ruta (cache archivosValidados), asigna handle monotono,<br/>deduplica listener (delta menor a 1e-4), encola Comando + cv.notify_one()
    AE-->>THR: despierta (o timeout 200 ms)
    THR->>MA: SFX -> decodifica 1 vez en cacheEfectos[ruta] -> ma_sound_init_copy(&busEfectos)<br/>3D: atenuacion inversa (min=4, rolloff=0.5, max=150)
    THR->>GM: Musica -> abrirPista (MA_SOUND_FLAG_STREAM en bus separado)<br/>Crossfade lineal saliente->0 y entrante->objetivo; avance automatico de playlist
    THR->>MA: despachar(0.2f) — libera sonidos SFX terminados
```

---

## 7. UI Nativa (`UI/`), Canvas 3D y `InterfazGrafica` (`Scenes/Juego/`)

Ubicación: `src/UI/{TiposUI,EntradaUI,EstiloWidgetUI,WidgetUI,LienzoUI,SistemaUI,LayoutCanvas,EdicionRectUI}.{h,cpp}`, `src/UI/KotlinUI/MotorInterfazKotlin.{h,cpp}`, `src/Scenes/Juego/{CapaInterfazJuego,RecolectorCanvas,Canvas3D,PlanoCanvas,InterfacesJuego,OverlayInterfaces}.{h,cpp}`.

```mermaid
flowchart TD
    INP["CapaInterfazJuego::actualizarNativa()<br/>Construye EntradaUI (mouse + multi-tactil punteros + safe area / SimuladorTelefono)"]
    S1["Paso 1: InterfazGrafica (z descendente)<br/>MotorInterfazKotlin::sincronizarCapa() si capa Kotlin<br/>lienzoNativo.layout() -> sistemaNativo.actualizar() -> filtrarNoTapados()<br/>Sincronizar EstadoInterfazCompartido -> capas Web"]
    S2["Paso 2: Canvas Pantalla (orden descendente)<br/>RecolectorCanvas::construir(): EscaladoCanvas::factor (mezcla logaritmica)<br/>+ resolverRectUI (anclas min/max + pivote) + GrupoUI (alfa/interactivo)<br/>SistemaUI::actualizar() (slider activo -> desplegable abierto -> z-inverso)<br/>RecolectorCanvas::sincronizarDesdeSistema() + filtrarNoTapados()"]
    S3["Paso 3: Canvas 3D (Camara y Mundo, si no capturado en 2D)<br/>RayoPantalla::desdePixel() -> PlanoCanvasUtil::cortar()<br/>Descartar si distanciaColisionador() &lt; impacto.t<br/>Ordenar (Camara antes que Mundo, luego t ascendente) -> SistemaUI::actualizar()"]
    REND["Renderizado:<br/>Web HUD (OverlayInterfaces) + 2D Canvas / InterfazGrafica (UIRenderer sobre ImDrawList)<br/>3D Canvas dibujados dentro de SceneRenderer (CanvasRenderer3D + SDF ui3d)"]

    INP --> S1 --> S2 --> S3 --> REND
```
