# Cena, Física, Animação, Navegação, Partículas, Áudio e UI — FunshiEngineOpenGL

[Español](EscenaFisicaAudioAnimacion.md) · [English](EscenaFisicaAudioAnimacion.en.md) · **Português** · [Русский](EscenaFisicaAudioAnimacion.ru.md) · [Deutsch](EscenaFisicaAudioAnimacion.de.md) · [日本語](EscenaFisicaAudioAnimacion.ja.md)

Documentação técnica passo a passo da hierarquia entidade-componente, persistência de cenas e prefabs, ciclo de simulação de `GameScene::update`, física Bullet + sensores + camadas, animação, navegação `NavGrid2D`, partículas, áudio/música e UI nativa/3D/Kotlin.

---

## 1. Modelo Entidade-Componente, `SceneRegistry` e Catálogo de Componentes

Localização: `src/Entity/`, `src/Objetos/`, `src/Scenes/Registro/`, `src/Events/EventBus.{h,cpp}`.

```mermaid
graph TD
    REG["SceneRegistry<br/>std::vector de unique_ptr GameObject (ownedGameObjects)<br/>ArbolEnlazado entitys · ListaDE gameObjects<br/>Indices O(1): ObjetoHandle, Posicion, ID, Etiqueta (lazy) · idsLibres_"]
    ROOT["ObjetoEscena (id=0, 'Scene')<br/>PropiedadesEscena"]
    GO["GameObject : Comparable, Entity<br/>ObjetoHandle (atomico) · id · inputName[256] · tag_ · state · dirty_"]
    ENT["Entity<br/>std::vector de unique_ptr Component (componentOwners)<br/>ListaDE components · cacheGlobal_"]
    CAT["CatalogoComponentes (singleton)<br/>38 DescriptorComponente + ComponentFactory"]
    BUS["EventBus (propriedade de GameScene)<br/>ObjetoHandle · max profundidade 16"]

    REG -->|possui| ROOT
    REG -->|possui| GO
    GO -->|herda| ENT
    ENT -->|valida unicidade e esCollider| CAT
    REG -.->|notificado via EditorController| BUS
```

### Regras técnicas de `Entity`, `GameObject` e `SceneRegistry`
- **Propriedade e visões**: `SceneRegistry::ownedGameObjects` é o único proprietário dos `GameObject`. `ArbolEnlazado<GameObject*>` e `ListaDE<GameObject*>` são visões não proprietárias reconstruídas sob demanda (`viewDirty`) e agrupadas em carregamento em lote (`iniciarCargaLote()`/`finalizarCargaLote()`).
- **Transform global (`Entity::getGlobalTransform()`)**:
  1. Se a entidade possui `SocketHueso` ativo e seu pai possui `AnimadorEsqueletico`, consulta `obtenerMatrizHueso()` e compõe `mGlobal = mParent * mHueso * mLocal`.
  2. Se o pai for identidade aplica caminho rápido O(1); caso contrário, compara os 10 floats locais e do pai contra `cacheGlobal_` (`memcmp`) e só recalcula e decompõe `mParent * mLocal` quando houver mudança.
- **Unicidade de componentes (`Entity::addComponent`)**:
  - Apenas um derivado de `Collider` por entidade (`esCollider == true`).
  - Múltiplas instâncias permitidas somente quando `permiteMultiples == true`: `Script`, `EfectoPantalla`, `InterfaceComponent`, `InterfazGrafica`.
  - Demais dos 38 descritores de `CatalogoComponentes`: únicos por entidade.
- **Catálogo completo (38 descritores em `CatalogoComponentes`)**:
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
    SAVE["GameScene::saveScene(prefijo)"] --> CLEAN["SceneSerializer: limpiarBinariosHuerfanos()<br/>(remove ObjectN#.db obsoletos, nunca ObjectN0.db)"]
    CLEAN --> IDX["Escrever BBDDObjetos.txt<br/># FUNSHI_SCENE_VERSION 2 + pre-ordem com => e <="]
    IDX --> BIN["Para cada GameObject: ObjectN&lt;id&gt;.db (FOB2 v2)<br/>1. Magic FOB2 + version=2 + flags (kObjetoFlagNombreExtendido)<br/>2. TransformOrigin (com payloadLen)<br/>3. Atributos locais (state, id, tam, nombreLegacy[25])<br/>4. Componentes em 2 passagens (Passagem 0: restante; Passagem 1: PropiedadesEscena e RigidBody)<br/>5. Bloco TAG1 (tag_) + opcional NAM1 (nome > 24 bytes)"]
    BIN --> MAN["ManifiestoAssets::guardar(SceneAssets.json v2)<br/>caminhos relativos a src&lt;Proyecto&gt;/ (malha, 4 texturas, scripts[],<br/>6 faces skybox, interfazHtml, uiTexturas[], particulas, animacao)"]

    LOAD["GameScene::loadScene(pathTxt, semiPath)"] --> L1["Abrir BBDDObjetos.txt em std::ios::binary (look-ahead exato)<br/>GuardCargaLote + validar ObjectN&lt;int&gt;.db"]
    L1 --> L2["loadEntity(): detectar FOB2 v2 vs v1 legado<br/>ComponentFactory::create(nombreSimpleTipo) + pular desconhecidos por payloadLen<br/>Invocar onLoaded(owner) em todos os componentes apos registra-los"]
    L2 --> L3["PropiedadesEscenaRaiz::garantizar() + ManifiestoAssets::cargar() (precedencia sobre .db)"]
    L3 --> L4["EditorController::registerSceneRigidBodies() + sanarRutasInexistentes() + limpar caches"]
```

- **Por que duas passagens ao serializar componentes**: escrever `RigidBody` e `PropiedadesEscena` na passagem 1 garante que, durante o carregamento, o `Collider` irmão já exista antes de desserializar `RigidBody`.
- **Formato `Prefab` v3 (`Objetos/Prefab.cpp`)**: cabeçalho `PREFAB_MAGIC` (`"PREB"`) + versão `3`, árvore recursiva com propriedades (`TAG1` + `NAM1`), lista de componentes com `payloadLen` e filhos recursivos. Ao instanciar (`id = 0`), `SceneRegistry` atribui novos IDs. `PrefabLibrary` mantém cache por nome e por caminho canônico.
- **Multicena (`Scenes/Indice/`)**: `Memory/Escenas.json` (`IndiceEscenas`) alimenta `CatalogoEscenasJuego`; durante a simulação os scripts enfileiram trocas via `CambioEscenaJuego` (apenas a primeira solicitação do quadro é efetivada).

---

## 3. Ciclo de Simulação de `GameScene::update(float dt)`

Localização: `src/Scenes/GameSceneUpdate.cpp`, `GameSceneSimulacion.cpp`, `GameSceneEscenasJuego.cpp`, `VigilanteEscenaExterna.{h,cpp}`.

```mermaid
flowchart TD
    U1["1. Calcular dtJuego = dt * (enSimulacion && !pausada ? obtenerEscalaTiempo() : 1.0)"]
    U2["2. audioEngine->actualizarMusica(dt) (sempre com dt sem escala)"]
    U3["3. Editor sem Play: VigilanteEscenaExterna::actualizarFrame() -> recarregar se mudou em disco sem dirty"]
    U4["4. actualizarInterfazNativa() (ANTES dos scripts para detectar cliques no mesmo quadro)"]
    U5["5. sistemaParticulas.actualizar(dtPart) + emitirParticulas(dtPart)"]
    U6{"6. Transicao ou Reset?"}
    R_RST["Reset: restaurarEstadoVentanaEditor -> reiniciarEstadoRuntimeV32 -> limpiarRuntimeSimulacion -> restaurarSnapshotSimulacion -> aparar undo"]
    R_IN["Inicio Play (start && !prev): capturarEstadoVentanaEditor -> guardarSnapshot (/dev/shm ou tmp) -> syncGameObjectToPhysics -> sincronizarAudioPlay -> inyectarServiciosScript -> encolarScriptsIniciales"]
    R_OUT["Fim Play (prev && !start): restaurarEstadoVentanaEditor -> reiniciarEstadoRuntimeV32 -> limpiarRuntimeSimulacion(true) -> restaurarSnapshot -> aparar undo -> apagar tmp"]
    U7["7. aplicarPropiedadesEscena() (luz ambiente + gravidade se alterada)"]
    U8["8. Se start && !gizmoInUse && !pausada:<br/>phisics->stepSimulation(dtJuego) + detectorColisionesSinCuerpo_->detectar()<br/>Despachar onCollision* e EventosScript::emitirColision()"]
    U9["9. procesarColaCompilacion() + RedScripts::global().actualizar(dt)"]
    U10["10. Se start && !gizmoInUse && !pausada:<br/>ScriptRuntime::tareas().procesar(dtJuego) -> sincronizarScriptsActivosEscena()<br/>-> GameObject::update(dtJuego) (syncPhysics + Script + Component::onUpdate)<br/>-> procesarPeticionesObjetos() -> avisarEscenaCargadaSiCorresponde()<br/>-> aplicarCambioEscenaPendiente()"]
    U11["11. Atualizar tela de carregamento, overlay de compilacao e inputScripts.avanzarFrame()"]

    U1 --> U2 --> U3 --> U4 --> U5 --> U6
    U6 -->|Reset| R_RST --> U11
    U6 -->|Inicio| R_IN --> U7
    U6 -->|Fim| R_OUT --> U7
    U6 -->|Estavel| U7
    U7 --> U8 --> U9 --> U10 --> U11
```

- **Troca de cena em tempo de execução (`aplicarCambioEscenaPendiente`)**: emite `DescargarEscena`, extrai subárvores persistentes (`takeSubtree`), limpa a cena de saída, carrega a nova cena, remove duplicatas de persistentes únicos, reinjeta subárvores (`restoreSubtree`), atualiza os `RigidBody`s e invoca imediatamente `inicializarSimulacionEscena(true)` + `onStart` + `actualizarInterfazNativa()` no mesmo quadro.

---

## 4. Pipeline de Física e Colisões (`Fisicas/` + `Colliders/` + `RigidBody/`)

Localização: `src/Fisicas/{IPhysicsBackend,PhysicsEngine,BulletPhysicsAdapter,ContactoFisico,DetectorColisionesSinCuerpo,CascoConvexo,FormaFisicaTerreno}.{h,cpp}`, `src/Objetos/Componentes/{Colliders,RigidBody}/`.

```mermaid
sequenceDiagram
    participant GS as "GameScene::update"
    participant PE as "PhysicsEngine -> BulletPhysicsAdapter"
    participant BW as "btDiscreteDynamicsWorld + FiltroCapasFisica"
    participant DET as "DetectorColisionesSinCuerpo"
    participant EVT as "Scripts + EventosScript"

    GS->>PE: stepSimulation(dtJuego)
    Note over PE: 1. aplicarConfiguracion(): reinsere corpos se mudou firmaCapas (32 camadas)<br/>   ou matriz noChocan; ativa pisoInvisible / dormir<br/>2. sincronizarTodosEnMundo(): inclusao/remocao por estado ativo, actualizarSubShapesCompuestas,<br/>   updateSingleAabb se aabbSucia_
    PE->>BW: stepSimulation(dtJuego, limite=subpasosMaximos, passo=1/hz)
    loop Cada subpasso interno do Bullet
        BW->>EVT: alEmpezarSubpaso -> EventosScript::emitirPasoFijo(paso)
    end
    Note over BW: FiltroCapasFisica: (groupA & maskB) && (groupB & maskA)<br/>e descarta pares estatico/cinematico vs estatico/cinematico
    Note over PE: 3. Extrai manifolds (dist <= 0.01f), marca enSuelo (|normal.y|>0.5),<br/>   ordena pares canonicos (min, max), escolhe maior impulso,<br/>   diferencia contra contactosAnteriores_ -> Inicio / Persistencia / Fin
    GS->>PE: tomarEventosContacto()
    GS->>DET: detectar(objetosFisica)
    Note over DET: Varredura X (sweep-and-prune) + mascara de camadas + btCollisionWorld::contactPairTest<br/>para pares em que ao menos um Collider nao tem RigidBody (esSensor=true)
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

1. **Baking (`hornear`)**: grade de `tamCelda` em `[0.25, 4.0]` (máx. `256×256` células). Por célula lança um raio vertical a partir de `alturaRef + 5.5` (comprimento `12.0`, aceita normal `Y >= 0.55`, ignora etiquetas dinâmicas como `Jugador`/`Enemigo`) e 4 raios horizontais (`±X`, `±Z`, comprimento `2 * radioAgente`) em `ySuelo + 0.52` e `+ 1.42`, classificando `Libre`, `Puerta` ou `Bloqueada`. `calcularCostesBorde()` aplica `1.55×` a portas e `1.25×` junto a paredes.
2. **Busca (`buscarCamino`)**: ajusta origem/destino bloqueados por anéis (`celdaLibreMasCercana`), executa **A\* em 8 direções** com heurística octil, proíbe corte diagonal de quinas e degraus `|Δy| > 1.15f`, guarda o nó `mejorCercano` se o destino for inalcançável e suaviza a rota por meio de **string-pulling** (Bresenham `lineaLibreEnGrid`).

### 5.3 Simulação de Partículas (`Particulas/`)

Localização: `src/Particulas/{ParametrosEmisor,Particula,ParticulasBuilder,SistemaParticulas}.{h,cpp}`, `src/Particulas/Perfil/`.

- `SistemaParticulas`: simulação determinística em CPU puro com `std::mt19937` e fila FIFO limitada (`kPresupuestoPorDefecto = 4000`; ao encher, descarta a mais antiga).
- Cada passo `actualizar(dt)` integra atrito `v /= (1 + rozamiento * dt)`, gravidade `v += g * dt`, posição e rotação, e avalia as curvas de tamanho e cor de `shared_ptr<const PerfilParticula>` (suporta atlas `Vida`/`Azar`/`Bucle` e mesclagem alfa ou aditiva).

---

## 6. Áudio 3D e Música com Crossfade (`Audio/`)

Localização: `src/Audio/{AudioEngine,IAudioBackend,IMusicaBackend,MiniAudioBackend,NullAudioBackend,GestorMusica,ExtensionesAudio}.{h,cpp}`.

```mermaid
sequenceDiagram
    participant MAIN as "Thread Principal (GameScene / Scripts / GUI)"
    participant AE as "AudioEngine (fila mutex + cv)"
    participant THR as "Thread Dedicada bucleAudio"
    participant GM as "GestorMusica"
    participant MA as "MiniAudioBackend (ma_engine)"

    MAIN->>AE: reproducir() / setListenerOrientacion() / reproducirMusica() / actualizarMusica(dt)
    Note over AE: Valida caminho (cache archivosValidados), atribui handle monotonico,<br/>deduplica listener (delta menor que 1e-4), enfileira Comando + cv.notify_one()
    AE-->>THR: acorda (ou timeout 200 ms)
    THR->>MA: SFX -> decodifica 1 vez em cacheEfectos[ruta] -> ma_sound_init_copy(&busEfectos)<br/>3D: atenuacao inversa (min=4, rolloff=0.5, max=150)
    THR->>GM: Musica -> abrirPista (MA_SOUND_FLAG_STREAM em barramento separado)<br/>Crossfade linear saindo->0 e entrando->alvo; avanco automatico de playlist
    THR->>MA: despachar(0.2f) — libera sons SFX finalizados
```

---

## 7. UI Nativa (`UI/`), Canvas 3D e `InterfazGrafica` (`Scenes/Juego/`)

Localização: `src/UI/{TiposUI,EntradaUI,EstiloWidgetUI,WidgetUI,LienzoUI,SistemaUI,LayoutCanvas,EdicionRectUI}.{h,cpp}`, `src/UI/KotlinUI/MotorInterfazKotlin.{h,cpp}`, `src/Scenes/Juego/{CapaInterfazJuego,RecolectorCanvas,Canvas3D,PlanoCanvas,InterfacesJuego,OverlayInterfaces}.{h,cpp}`.

```mermaid
flowchart TD
    INP["CapaInterfazJuego::actualizarNativa()<br/>Constroi EntradaUI (mouse + ponteiros multitoque + safe area / SimuladorTelefono)"]
    S1["Passo 1: InterfazGrafica (z decrescente)<br/>MotorInterfazKotlin::sincronizarCapa() se camada Kotlin<br/>lienzoNativo.layout() -> sistemaNativo.actualizar() -> filtrarNoTapados()<br/>Sincronizar EstadoInterfazCompartido -> camadas Web"]
    S2["Passo 2: Canvas Pantalla (ordem decrescente)<br/>RecolectorCanvas::construir(): EscaladoCanvas::factor (mistura logaritmica)<br/>+ resolverRectUI (ancoras min/max + pivo) + GrupoUI (alfa/interativo)<br/>SistemaUI::actualizar() (slider ativo -> dropdown aberto -> z-inverso)<br/>RecolectorCanvas::sincronizarDesdeSistema() + filtrarNoTapados()"]
    S3["Passo 3: Canvas 3D (Camara e Mundo, se nao capturado em 2D)<br/>RayoPantalla::desdePixel() -> PlanoCanvasUtil::cortar()<br/>Descartar se distanciaColisionador() &lt; impacto.t<br/>Ordenar (Camara antes de Mundo, depois t crescente) -> SistemaUI::actualizar()"]
    REND["Renderizacao:<br/>Web HUD (OverlayInterfaces) + 2D Canvas / InterfazGrafica (UIRenderer sobre ImDrawList)<br/>3D Canvas desenhados dentro de SceneRenderer (CanvasRenderer3D + SDF ui3d)"]

    INP --> S1 --> S2 --> S3 --> REND
```
