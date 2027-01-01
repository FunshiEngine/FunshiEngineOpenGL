# Cena, Física, Animação, Navegação, Partículas, Áudio e UI — FunshiEngineOpenGL

[Español](EscenaFisicaAudioAnimacion.md) · [English](EscenaFisicaAudioAnimacion.en.md) · **Português** · [Русский](EscenaFisicaAudioAnimacion.ru.md) · [Deutsch](EscenaFisicaAudioAnimacion.de.md) · [日本語](EscenaFisicaAudioAnimacion.ja.md)

Documentação técnica passo a passo da hierarquia entidade-componente, persistência de cenas e prefabs, ciclo de simulação de `GameScene::update`, física Bullet + sensores + camadas, animação, navegação `NavGrid2D`, partículas, áudio/música e UI nativa/3D/Kotlin.

---

## 1. Modelo Entidade-Componente, `SceneRegistry` e Catálogo de Componentes

Localização: `src/Entity/`, `src/Objetos/`, `src/Scenes/Registro/`, `src/Events/EventBus.{h,cpp}`.

Convenções de relacionamentos: `<|--` herança, `<|..` implementação de interface, `*--` composição (propriedade), `o--` agregação, `-->` associação/uso, `..>` dependência (uso sem propriedade).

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
    SceneRegistry *-- ObjetoEscena : raiz
    ObjetoEscena *-- PropiedadesEscena
    Entity *-- Component : componentOwners
    Entity ..> CatalogoComponentes : valida unicidade e esCollider
    ComponentFactory ..> CatalogoComponentes
    GameScene *-- SceneRegistry
    GameScene *-- EventBus
    EditorController --> SceneRegistry
    EditorController --> EventBus : publica mudanças
```

- **Índices O(1) de `SceneRegistry`**: por `ObjetoHandle` (`slotPorHandle_`), por posição na árvore (`posicionPorObjeto_`), por ID (`indicePorId_`) e por etiqueta (`indicePorEtiqueta_`, construído sob demanda); `idsLibres_` guarda os IDs liberados para reutilizá-los do menor para o maior. `cambiarId()` muda o ID de um objeto registrado mantendo `indicePorId_`, `idsLibres_` e o maior visto atualizados, e rejeita IDs que outro objeto já usa. `indicePorIdCoincideConVista()` indica que a visão linear está atualizada e que nenhum ID está repetido (`idsRepetidos_`); então o `objetoPorId` dos scripts resolve com `getObjectByID` o mesmo objeto que o percurso da visão.
- **Slots densos e identidade**: cada objeto registrado ocupa um slot de `slots_` (objeto e `ObjetoHandle`); `slotPorHandle_` leva do handle ao slot e `slotsLibres_` guarda os slots deixados pelos objetos excluídos ou extraídos com `takeSubtree()`, que são reutilizados antes de aumentar o vetor. Como um `ObjetoHandle` nunca se repete, ele funciona como geração: `resolver()`/`contiene()` comparam o handle guardado no slot, de modo que um objeto novo no endereço de um excluído não passa com o handle do excluído, embora `contains()` (por endereço) o aceite. Um objeto restaurado com `restoreSubtree()` conserva seu handle e ocupa um slot livre. `slotDe()`, `objetoEnSlot()`, `handleEnSlot()` e `capacidadSlots()` expõem os slots. Quem guarda objetos entre quadros (pedidos diferidos de scripts, câmera solicitada, persistentes entre cenas, âncora e área de transferência da árvore) guarda também o handle e valida com ele.
- **Vistas por tipo de componente**: `VistasComponentes` (de propriedade de `SceneRegistry`) guarda, para cada tipo pedido com `vistaComponentes<T>()`, uma lista densa de `ParComponente` (objeto, componente) na ordem da vista linear e, dentro de um objeto, em ordem de inserção, sem a raiz. Cada objeto registrado recebe o endereço de `revisionComponentes_` (`Entity::fijarContadorCambiosComponentes`) e o incrementa a cada adição, remoção ou extração de componentes; junto com a revisão estrutural, decide quando as vistas são remontadas, todas em uma só passada. `recorrerConComponente<T>()` visita os objetos com um `T` pela vista quando recebe a vista linear do registro e pela lista nos outros casos; usam-na as luzes, os terrenos, os tilemaps, os sprites, os canvas, os scripts, os emissores e os corpos rígidos. A passada principal de render e `GameObject::update` continuam percorrendo todos os objetos.
- **`ObjetoEscena`**: raiz do registro (`id = 0`, nome `Scene`), criada com a sua `PropiedadesEscena`.
- **`GameObject`**: `ObjetoHandle` (`handleRuntime_`, atribuído a partir do contador atômico `gSiguienteHandleRuntime`), `id`, `inputName[256]` (`kMaxNombre`), `tag_`, `state` e `dirty_`.
- **`CatalogoComponentes`** (singleton): 42 `DescriptorComponente`; `ComponentFactory` cria cada componente pelo seu nome persistido.
- **`EventBus`** (propriedade de `GameScene`): eventos com `ObjetoHandle` e profundidade máxima de emissão 16 (`kMaxProfundidadEmision`).

### Regras técnicas de `Entity`, `GameObject` e `SceneRegistry`
- **Propriedade e visões**: `SceneRegistry::ownedGameObjects` é o único proprietário dos `GameObject`. `ArbolEnlazado<GameObject*>` e `ListaDE<GameObject*>` são visões não proprietárias reconstruídas sob demanda (`viewDirty`) e agrupadas em carregamento em lote (`iniciarCargaLote()`/`finalizarCargaLote()`). A visão linear é reconstruída com `ArbolEnlazado::recorrerDescendientesPreorden`, um percurso em pré-ordem que não valida cada posição entre seus irmãos.
- **Transform global (`Entity::getGlobalTransform()`)**:
  1. Se a entidade possui `SocketHueso` ativo e seu pai possui `AnimadorEsqueletico`, consulta `obtenerMatrizHueso()` e compõe `mGlobal = mParent * mHueso * mLocal`.
  2. Se o pai for identidade aplica caminho rápido O(1) e retorna o `Transform` local; caso contrário, compara o `Transform` local e o global do pai usados, com suas revisões (`Transform::getRevision()`), contra `cacheGlobal_` e só recalcula e decompõe `mParent * mLocal` quando algum deles mudou. O `Transform` só é escrito com seus setters ou pela leitura do binário, que tomam uma revisão nova quando algum valor muda; seus getters retornam `const float*`.
  3. `SceneRegistry::actualizarTransformsGlobales()` (em `GameScene::update` antes de emitir as partículas e em `GameScene::gameScene` antes de coletar as luzes) calcula os globais em pré-ordem sobre a visão linear, cada um com o global do pai já calculado, e os fixa. Enquanto nenhuma revisão de `Transform` nem a hierarquia (pai, transform de origem ou componentes) mudar, `getGlobalTransform()` retorna o resultado fixado sem subir pelos pais. Os objetos com `SocketHueso` e seus descendentes não são fixados.
- **Consultas por tipo (`Entity::getComponent<T>`)**: retornam o primeiro componente, em ordem de inserção, que é um `T` ou deriva de `T` (`getComponent<Collider>()` encontra qualquer collider). O resultado, também o ausente, fica em `consultasPorTipo_` e é descartado a cada inclusão, remoção ou extração de componentes e em `clearComponents`.
- **Unicidade de componentes (`Entity::addComponent`)**:
  - Apenas um derivado de `Collider` por entidade (`esCollider == true`).
  - Múltiplas instâncias permitidas somente quando `permiteMultiples == true`: `Script`, `EfectoPantalla`, `InterfaceComponent`, `InterfazGrafica`.
  - Demais dos 42 descritores de `CatalogoComponentes`: únicos por entidade.
- **Catálogo completo (42 descritores em `CatalogoComponentes`)**:
  - Núcleo: `Transform`, `Color`, `CameraComponent` (alias `"Camera"`), `PropiedadesEscena` (`soloRaiz`).
  - Render 3D: `Material`, `Materiales`, `Light`, `Model`, `Grid`, `Skybox`, `Terreno`, `Sombras` (req. `Light`).
  - Render 2D: `SpriteRenderer`, `Animador2D` (req. `SpriteRenderer`), `Tilemap`.
  - Colisores (`esCollider`): `EsfereCollider`, `CubeCollider`, `CapsuleCollider`, `MallaCollider`, `TilemapCollider` (req. `Tilemap`), `TerrenoCollider` (req. `Terreno`).
  - Física: `RigidBody` (req. `Collider`).
  - Scripting/Áudio/Efeitos: `Script`, `AudioSource`, `Musica`, `EmisorParticulas`, `EfectoPantalla`, `AnimadorTransform`, `AnimadorEsqueletico`, `SocketHueso`.
  - UI: `InterfaceComponent`, `InterfazGrafica`, `Canvas` e (sob um `Canvas`) `RectTransformUI`, `ImagenUI`, `PanelUI`, `TextoUI`, `BotonUI`, `GrupoUI`, `DeslizadorUI`, `CasillaUI`, `DesplegableUI`.

---

## 2. Serialização Binária v2 (`FOB2`), `SceneAssets.json`, `Prefab` v3 e Multicena

Localização: `src/Entity/EntitySerializacion.cpp`, `src/Objetos/{GameObject,Prefab,PrefabLibrary,ClonadorObjetos}.{h,cpp}`, `src/Scenes/Serializacion/`, `src/Scenes/Indice/`.

```mermaid
flowchart TD
    SAVE["GameScene::saveScene(prefijo)"] --> CLEAN["SceneSerializer: limpiarBinariosHuérfanos()<br/>(remove ObjectN#.db obsoletos, nunca ObjectN0.db)"]
    CLEAN --> IDX["Escrever BBDDObjetos.txt<br/># FUNSHI_SCENE_VERSION 2 + pre-ordem com => e <="]
    IDX --> BIN["Para cada GameObject: ObjectN&lt;id&gt;.db (FOB2 v2)<br/>1. Magic FOB2 + version=2 + flags (kObjetoFlagNombreExtendido)<br/>2. TransformOrigin (com payloadLen)<br/>3. Atributos locais (state, id, tam, nombreLegacy[25])<br/>4. Componentes em 2 passagens (Passagem 0: restante; Passagem 1: PropiedadesEscena e RigidBody)<br/>5. Bloco TAG1 (tag_) + opcional NAM1 (nome > 24 bytes)"]
    BIN --> MAN["ManifiestoAssets::guardar(SceneAssets.json v2)<br/>caminhos relativos a src&lt;Proyecto&gt;/ (malha, 4 texturas, scripts[],<br/>6 faces skybox, interfazHtml, uiTexturas[], particulasPerfil, particulasTextura, animacionClip, animacionGrafo)"]

    LOAD["GameScene::loadScene(pathTxt, semiPath)"] --> L1["Abrir BBDDObjetos.txt em std::ios::binary (look-ahead exato)<br/>GuardCargaLote + validar ObjectN&lt;int&gt;.db"]
    L1 --> L2["loadEntity(): detecta o formato FOB2 v2 ou o formato v1<br/>ComponentFactory::create(nombreSimpleTipo) + pular desconhecidos por payloadLen<br/>v2: leitura de cada componente limitada ao seu payloadLen (AdaptadorFlujo::LimitePayload)<br/>Invocar onLoaded(owner) em todos os componentes apos registra-los"]
    L2 --> L3["PropiedadesEscenaRaiz::garantizar() + ManifiestoAssets::cargar() (precedencia sobre .db)"]
    L3 --> L4["EditorController::registerSceneRigidBodies() + sanarRutasInexistentes() + limpar caches"]
```

- **Ordem das passagens**: a passagem 1 escreve `RigidBody` e `PropiedadesEscena`; ao carregar, o `Collider` irmão já está registrado quando `RigidBody` é desserializado.
- **Leitura do índice**: `BBDDObjetos.txt` é aberto em `std::ios::binary` (os deslocamentos de `seekg`/`tellg` do look-ahead são bytes exatos) e cada linha é lida com `getlineLimpio()` (`SceneSerializerDetalle.h`), que remove o `\r` final.
- **Nome persistido de cada componente**: `TypeUtils::nombreSimpleTipo()` produz o nome que é escrito e normaliza o que é lido (sem prefixos `class`/`struct` nem namespaces, igual no Windows e no Linux); é usado por `Entity` (`EntitySerializacion.cpp`), `Prefab`, `ClonadorObjetos`, `PortapapelesComponente` e `CatalogoComponentes`.
- **Comprimentos limitados**: `EntitySerializacion.cpp` limita cada nome de tipo a 256 bytes, a quantidade de componentes a `kMaxComponentesV2` (4096) e cada `payloadLen` a `kMaxPayloadComponente` (16 MiB) antes de reservar memória; os payloads de `Script`, `AudioSource`, `Musica` e dos campos refletidos leem os seus comprimentos com `LimitesSerializacion::leerLongitud`/`longitudValida`, que aplicam um limite por tipo (`kRuta`, `kNombre`, `kTexto`, `kCantidad`, `kProfundidad`) e verificam com `hayContenidoSuficiente()` que o stream contém os bytes anunciados. Um dado fora do intervalo interrompe a leitura do objeto com um erro.
- **Formato `Prefab` v3 (`Objetos/Prefab.cpp`)**: cabeçalho `PREFAB_MAGIC` (`"PREB"`) + versão `3`, árvore recursiva com propriedades (`TAG1` + `NAM1`), lista de componentes com `payloadLen` e filhos recursivos. Ao instanciar (`id = 0`), `SceneRegistry` atribui novos IDs. `PrefabLibrary` mantém cache por nome e por caminho canônico.
- **Multicena (`Scenes/Indice/`)**: `Memory/Escenas.json` (`IndiceEscenas`) alimenta `CatalogoEscenasJuego`; durante a simulação os scripts enfileiram trocas via `CambioEscenaJuego` (apenas a primeira solicitação do quadro é efetivada).

---

## 3. Ciclo de Simulação de `GameScene::update(float dt)`

Localização: `src/Scenes/GameSceneUpdate.cpp`, `GameSceneSimulacion.cpp`, `GameSceneEscenasJuego.cpp`, `VigilanteEscenaExterna.{h,cpp}`, `Editor/RastreadorCambiosEscena.{h,cpp}`.

```mermaid
flowchart TD
    U1["1. Calcular dtJuego = dt * (start && !simulacionPausada ? obtenerEscalaTiempo() : 1.0)"]
    U2["2. audioEngine->actualizarMusica(dt) (sempre com dt sem escala)"]
    U3["3. Editor (managerGUI && !modoJuego): RastreadorCambiosEscena::actualizarFrame()<br/>-> recargarEscenaDesdeDisco() se a cena mudou em disco"]
    U4["4. actualizarInterfazNativa() (antes dos scripts: os cliques do quadro chegam aos scripts no mesmo quadro)"]
    U5["5. sistemaParticulas.actualizar(dtParticulas) + emitirParticulas(dtParticulas)<br/>dtParticulas = start ? dtJuego : dt"]
    U6{"6. Reset ou transição de start?"}
    R_RST["Reset (resetSimulacionPendiente && start): restaurarEstadoVentanaEditorSiModificada -> reiniciarEstadoRuntimeV32<br/>-> limpiarRuntimeSimulacion -> restaurarSnapshotSimulacionValidado -> descartarHastaMarca (apara undo)<br/>-> inputScripts.avanzarFrame() e retorno"]
    R_IN["Inicio Play (start && !previousStart): inicializarSimulacionEscena()<br/>capturarEstadoVentanaEditor -> reiniciarEstadoRuntimeV32 -> guardarSnapshotSimulacion (em memória)<br/>-> syncGameObjectToPhysics -> sincronizarAudioPlay -> inyectarServiciosScript -> encolarScriptsIniciales"]
    R_OUT["Fim Play (previousStart && !start): restaurarEstadoVentanaEditorSiModificada -> reiniciarEstadoRuntimeV32<br/>-> limpiarRuntimeSimulacion(true) -> restaurarSnapshotSimulacion -> descartarHastaMarca (apara undo)<br/>-> eliminarSnapshotSimulacion"]
    U7["7. aplicarPropiedadesEscena() (luz ambiente + gravidade se alterada)"]
    U8["8. Se start && !gizmoInUse && !simulacionPausada:<br/>phisics->stepSimulation(dtJuego) + detectorColisionesSinCuerpo_->detectar()<br/>Despachar onCollision* e EventosScript::emitirColision()"]
    U9["9. procesarColaCompilacion() + RedScripts::global().actualizar(dt) (se start)"]
    U10["10. Se start && !gizmoInUse && !simulacionPausada:<br/>ScriptRuntime::tareas().procesar(dtJuego) -> sincronizarScriptsActivosEscena()<br/>-> GameObject::update(dtJuego) (syncPhysicsToGameObject + Script + Component::onUpdate)<br/>-> procesarPeticionesObjetos() -> avisarEscenaCargadaSiCorresponde()<br/>-> aplicarCambioEscenaPendiente()"]
    U11["11. Atualizar tela de carregamento, overlay de compilação e inputScripts.avanzarFrame()"]

    U1 --> U2 --> U3 --> U4 --> U5 --> U6
    U6 -->|"Reset"| R_RST
    U6 -->|"Inicio"| R_IN --> U7
    U6 -->|"Fim"| R_OUT --> U7
    U6 -->|"Estável"| U7
    U7 --> U8 --> U9 --> U10 --> U11
```

- **Troca de cena em tempo de execução (`aplicarCambioEscenaPendiente`)**: emite `DescargarEscena`, extrai subárvores persistentes (`takeSubtree`), limpa a cena de saída, carrega a nova cena, remove duplicatas de persistentes únicos, reinjeta subárvores (`restoreSubtree`), atualiza os `RigidBody`s e invoca imediatamente `inicializarSimulacionEscena(true)` + `onStart` + `actualizarInterfazNativa()` no mesmo quadro.

---

## 4. Pipeline de Física e Colisões (`Fisicas/` + `Colliders/` + `RigidBody/`)

Localização: `src/Fisicas/{IPhysicsBackend,ContactoFisico}.h`, `src/Fisicas/{PhysicsEngine,BulletPhysicsAdapter,DetectorColisionesSinCuerpo,CascoConvexo,FormaFisicaTerreno}.{h,cpp}`, `src/Objetos/Componentes/{Colliders,RigidBody}/`.

```mermaid
sequenceDiagram
    participant GS as "GameScene::update"
    participant PE as "PhysicsEngine -> BulletPhysicsAdapter"
    participant BW as "btDiscreteDynamicsWorld + FiltroCapasFisica"
    participant DET as "DetectorColisionesSinCuerpo"
    participant EVT as "Scripts + EventosScript"

    GS->>PE: stepSimulation(dtJuego)
    Note over PE: 1. aplicarConfiguracion(): reinsere corpos se mudou firmaCapas (32 camadas)<br/>   ou a matriz noChocan, ativa pisoInvisible / dormir<br/>2. sincronizarTodosEnMundo(): inclusão/remoção por estado ativo, actualizarSubShapesCompuestas,<br/>   updateSingleAabb se aabbSucia_
    PE->>BW: stepSimulation(dtJuego, limite=subpasosMaximos, passo=1/hz)
    loop Cada subpasso interno do Bullet
        BW->>EVT: alEmpezarSubpaso -> EventosScript::emitirPasoFijo(paso)
    end
    Note over BW: FiltroCapasFisica: (groupA & maskB) && (groupB & maskA)<br/>e descarta pares estático/cinemático contra estático/cinemático
    Note over PE: 3. Extrai manifolds (dist <= 0.01f), marca enSuelo (|normal.y|>0.5),<br/>   ordena pares canônicos (min, max), escolhe maior impulso,<br/>   diferencia contra contactosAnteriores_ -> Inicio / Persistencia / Fin
    GS->>PE: tomarEventosContacto(eventosContactoCuadro_)
    GS->>DET: detectar(objetosFisica)
    Note over DET: Varredura X (sweep-and-prune) + máscara de camadas + btCollisionWorld::contactPairTest<br/>para pares em que ao menos um Collider não tem RigidBody (esSensor=true)
    GS->>EVT: notificarContacto() em ambos os donos + EventosScript::emitirColision()
```

- **Formas de colisão**:
  - `CubeCollider` (`btBoxShape`), `EsfereCollider` (`btSphereShape`), `CapsuleCollider` (`btCapsuleShape*` por eixo X/Y/Z).
  - `MallaCollider`: convexo (`Fisicas::crearCascoConvexo`: `optimizeConvexHull()` + simplificação `btShapeHull` se `> 64` pontos) ou côncavo (`btBvhTriangleMeshShape`, `soloEstatico() = true`).
  - `TilemapCollider`: `btCompoundShape` de caixas fundidas e cascos extrudados reconstruído quando `Tilemap::revision()` muda.
  - `TerrenoCollider` (`FormaFisicaTerreno`, `soloEstatico() = true`): `btCompoundShape` por blocos (`btHeightfieldTerrainShape` em blocos sem buracos, `btBvhTriangleMeshShape` em blocos com buracos, atualização incremental por região `reconstruirRegion`).
  - `RigidBody` composto: quando filhos do objeto possuem `Collider` sem `RigidBody` próprio (ex.: hitboxes em ossos), constrói um `btCompoundShape` e `ClosestSubShapeCallback` mapeia `m_localShapeInfo->m_shapePart` ao `Collider*` filho exato nos raycasts.
- **Sensores**: `RigidBody` com `sensor == true` atribui `btCollisionObject::CF_NO_CONTACT_RESPONSE`.
- **Segurança sem RTTI**: `TiposShapeBullet` inspeciona `btCollisionShape::getShapeType()` em vez de `dynamic_cast`.

---

## 5. Animação (`Animacion/`), Navegação (`Navegacion/`) e Partículas (`Particulas/`)

### 5.1 Avaliação de Animação e Máquina de Estados

Localização: `src/Animacion/`, `src/Objetos/Componentes/Juego2D/Animador2D.*`, `src/Objetos/Componentes/Efectos/{AnimadorTransform,AnimadorEsqueletico,SocketHueso}.*`.

```mermaid
flowchart LR
    FSM["MaquinaEstadosAnimacion::evaluarTransiciones(clipFinalizado)<br/>1. Transicoes a partir de estadoActualId_<br/>2. Transicoes a partir de kIdCualquierEstado (-1)<br/>Verifica esperarFinClip + AND de condicoes -> consome Trigger"]
    A2D["Animador2D::onUpdate()<br/>avanca quadro [primerFrame..ultimoFrame]<br/>escreve uvRect e textura em SpriteRenderer"]
    ATR["AnimadorTransform::onUpdate()<br/>ClipAnimacion::evaluar() canais Pos/Rot(slerp)/Escala independentes<br/>escreve Transform + RigidBody::syncGameObjectToPhysics(false)"]
    ASK["AnimadorEsqueletico::evaluar()<br/>RitmoFueraDeCamara (Normal / Reducir 1:4 / Pausar)<br/>EvaluadorEsqueleto::evaluarPose / evaluarPoseConBlend (pre-ordem)<br/>ignorarRootMotion -> transformsGlobalesHuesos_ (SocketHueso)<br/>-> matricesHuesosCompletas_ (sombras) -> colapsar huesosOcultos_ (matricesHuesos_)"]

    FSM --> A2D
    FSM --> ATR
    FSM --> ASK
```

### 5.2 Navegação 2.5D (`NavGrid2D`)

Localização: `src/Navegacion/NavGrid2D.{h,cpp}`.

1. **Baking (`hornear`)**: grade de `tamCelda` em `[0.25, 4.0]` (máx. `256×256` células). Por célula lança um raio vertical a partir de `alturaReferencia + 5.5` (comprimento `12.0`, aceita normal `Y >= 0.55`, ignora etiquetas dinâmicas como `Jugador`/`Enemigo`) e 4 raios horizontais (`±X`, `±Z`, comprimento `2 * radioAgente`) em `ySuelo + 0.52` e `+ 1.42`, classificando `Libre`, `Puerta` ou `Bloqueada`. `calcularCostesBorde()` aplica `1.55×` a portas e `1.25×` junto a paredes.
2. **Busca (`buscarCamino`)**: ajusta origem/destino bloqueados por anéis (`celdaLibreMasCercana`), executa **A\* em 8 direções** com heurística octil, proíbe corte diagonal de quinas e degraus `|Δy| > 1.15f`, guarda o nó `mejorCercano` se o destino for inalcançável e suaviza a rota por meio de **string-pulling** (Bresenham `lineaLibreEnGrid`).

### 5.3 Simulação de Partículas (`Particulas/`)

Localização: `src/Particulas/{ParametrosEmisor,Particula}.h`, `src/Particulas/{ParticulasBuilder,SistemaParticulas}.{h,cpp}`, `src/Particulas/Perfil/`.

- `SistemaParticulas`: simulação determinística em CPU puro com `std::mt19937` e fila FIFO limitada (`kPresupuestoPorDefecto = 4000`; ao encher, descarta a mais antiga).
- Cada passo `actualizar(dt)` integra atrito `v /= (1 + rozamiento * dt)`, gravidade `v += g * dt`, posição e rotação, e avalia as curvas de tamanho e cor do perfil de cada partícula, que a tabela de perfis de `SistemaParticulas` guarda enquanto restar uma partícula sua (a partícula guarda seu `indicePerfil` e o id de sua textura própria) (suporta atlas `Vida`/`Azar`/`Bucle` e mesclagem alfa ou aditiva).

---

## 6. Áudio 3D e Música com Crossfade (`Audio/`)

Localização: `src/Audio/{IAudioBackend,IMusicaBackend,NullAudioBackend,ExtensionesAudio}.h`, `src/Audio/{AudioEngine,MiniAudioBackend,GestorMusica}.{h,cpp}`.

```mermaid
sequenceDiagram
    participant MAIN as "Thread Principal (GameScene / Scripts / GUI)"
    participant AE as "AudioEngine (fila mutex + cv)"
    participant THR as "Thread Dedicada bucleAudio"
    participant GM as "GestorMusica"
    participant MA as "MiniAudioBackend (ma_engine)"

    MAIN->>AE: reproducir() / setListenerOrientacion() / reproducirMusica() / actualizarMusica(dt)
    Note over AE: Valida caminho (cache archivosValidados), atribui handle monotônico,<br/>deduplica listener (delta menor que 1e-4), enfileira Comando + cv.notify_one()
    AE-->>THR: acorda (ou timeout 200 ms)
    THR->>MA: SFX -> decodifica 1 vez em cacheEfectos[ruta] -> ma_sound_init_copy(&busEfectos)<br/>3D: atenuação inversa (min=4, rolloff=0.5, max=150)
    THR->>GM: Musica -> abrirPista (MA_SOUND_FLAG_STREAM em barramento separado)<br/>Crossfade linear saindo->0 e entrando->alvo, avanço automático de playlist
    THR->>MA: despachar(0.2f) — libera sons SFX finalizados
```

---

## 7. UI Nativa (`UI/`), Canvas 3D e `InterfazGrafica` (`Scenes/Juego/`)

Localização: `src/UI/{TiposUI,EntradaUI,EstiloWidgetUI,WidgetUI}.h`, `src/UI/{LienzoUI,SistemaUI,LayoutCanvas,EdicionRectUI}.{h,cpp}`, `src/UI/KotlinUI/MotorInterfazKotlin.{h,cpp}`, `src/Scenes/Juego/{CapaInterfazJuego,RecolectorCanvas,Canvas3D,PlanoCanvas,InterfacesJuego,OverlayInterfaces}.{h,cpp}`.

```mermaid
flowchart TD
    INP["CapaInterfazJuego::actualizarNativa()<br/>Constrói EntradaUI (mouse + ponteiros multitoque + safe area / SimuladorTelefono)"]
    S1["Passo 1: InterfazGrafica (z decrescente)<br/>MotorInterfazKotlin::sincronizarCapa() se camada Kotlin<br/>lienzoNativo.layout() -> sistemaNativo.actualizar() -> filtrarNoTapados()<br/>Sincronizar EstadoInterfazCompartido -> camadas Web"]
    S2["Passo 2: Canvas Pantalla (ordem decrescente)<br/>RecolectorCanvas::construir(): EscaladoCanvas::factor (mistura logarítmica)<br/>+ resolverRectUI (ancoras min/max + pivo) + GrupoUI (alfa/interativo)<br/>SistemaUI::actualizar() (slider ativo -> dropdown aberto -> z-inverso)<br/>RecolectorCanvas::sincronizarDesdeSistema() + filtrarNoTapados()"]
    S3["Passo 3: Canvas 3D (modos Câmera e Mundo, se não foi capturado em 2D)<br/>RayoPantalla::desdePixel() -> PlanoCanvasUtil::cortar()<br/>Descartar se distanciaColisionador() &lt; impacto.t<br/>Ordenar (Câmera antes de Mundo, depois t crescente) -> SistemaUI::actualizar()"]
    REND["Renderizacao:<br/>Web HUD (OverlayInterfaces) + 2D Canvas / InterfazGrafica (UIRenderer sobre ImDrawList)<br/>3D Canvas desenhados dentro de SceneRenderer (CanvasRenderer3D + SDF ui3d)"]

    INP --> S1 --> S2 --> S3 --> REND
```
