# Сцена, физика, анимация, навигация, частицы, аудио и UI — FunshiEngineOpenGL

[Español](EscenaFisicaAudioAnimacion.md) · [English](EscenaFisicaAudioAnimacion.en.md) · [Português](EscenaFisicaAudioAnimacion.pt.md) · **Русский** · [Deutsch](EscenaFisicaAudioAnimacion.de.md) · [日本語](EscenaFisicaAudioAnimacion.ja.md)

Пошаговая техническая документация иерархии «сущность — компонент», сохранения сцен и префабов, цикла симуляции `GameScene::update`, физики Bullet + сенсоров + слоёв, анимации, навигации `NavGrid2D`, частиц, аудио/музыки и нативного/3D/Kotlin UI.

---

## 1. Модель «сущность — компонент», `SceneRegistry` и каталог компонентов

Расположение: `src/Entity/`, `src/Objetos/`, `src/Scenes/Registro/`, `src/Events/EventBus.{h,cpp}`.

```mermaid
graph TD
    REG["SceneRegistry<br/>std::vector из unique_ptr GameObject (ownedGameObjects)<br/>ArbolEnlazado entitys · ListaDE gameObjects<br/>Индексы O(1): ObjetoHandle, Posicion, ID, Тег (lazy) · idsLibres_"]
    ROOT["ObjetoEscena (id=0, 'Scene')<br/>PropiedadesEscena"]
    GO["GameObject : Comparable, Entity<br/>ObjetoHandle (атомарный) · id · inputName[256] · tag_ · state · dirty_"]
    ENT["Entity<br/>std::vector из unique_ptr Component (componentOwners)<br/>ListaDE components · cacheGlobal_"]
    CAT["CatalogoComponentes (singleton)<br/>38 DescriptorComponente + ComponentFactory"]
    BUS["EventBus (принадлежит GameScene)<br/>ObjetoHandle · макс. глубина 16"]

    REG -->|владеет| ROOT
    REG -->|владеет| GO
    GO -->|наследует| ENT
    ENT -->|проверяет уникальность и esCollider| CAT
    REG -.->|уведомляет через EditorController| BUS
```

### Технические правила `Entity`, `GameObject` и `SceneRegistry`
- **Владение и представления**: `SceneRegistry::ownedGameObjects` является единственным владельцем всех `GameObject`. `ArbolEnlazado<GameObject*>` и `ListaDE<GameObject*>` — невладеющие представления, перестраиваемые по требованию (`viewDirty`) и группируемые при пакетной загрузке (`iniciarCargaLote()`/`finalizarCargaLote()`).
- **Глобальный `Transform` (`Entity::getGlobalTransform()`)**:
  1. Если у сущности есть активный `SocketHueso`, а у её родителя — `AnimadorEsqueletico`, запрашивается `obtenerMatrizHueso()` и вычисляется композиция `mGlobal = mParent * mHueso * mLocal`.
  2. Если родитель имеет единичную трансформацию, применяется быстрый путь за O(1); иначе 10 локальных и родительских float сравниваются с `cacheGlobal_` (`memcmp`), и пересчёт с разложением `mParent * mLocal` выполняется только при изменении.
- **Уникальность компонентов (`Entity::addComponent`)**:
  - Не более одного наследника `Collider` на сущность (`esCollider == true`).
  - Несколько экземпляров допускаются только при `permiteMultiples == true`: `Script`, `EfectoPantalla`, `InterfaceComponent`, `InterfazGrafica`.
  - Остальные из 38 дескрипторов `CatalogoComponentes` уникальны в пределах сущности.
- **Полный каталог (38 дескрипторов в `CatalogoComponentes`)**:
  - Ядро: `Transform`, `Color`, `CameraComponent` (псевдоним `"Camera"`), `PropiedadesEscena` (`soloRaiz`).
  - 3D-рендеринг: `Material`, `Materiales`, `Light`, `Model`, `Grid`, `Skybox`, `Terreno`, `Sombras` (треб. `Light`).
  - 2D-рендеринг: `SpriteRenderer`, `Animador2D` (треб. `SpriteRenderer`), `Tilemap`.
  - Коллайдеры (`esCollider`): `EsfereCollider`, `CubeCollider`, `CapsuleCollider`, `MallaCollider`, `TilemapCollider` (треб. `Tilemap`), `TerrenoCollider` (треб. `Terreno`).
  - Физика: `RigidBody` (треб. `Collider`).
  - Скриптинг/Аудио/Эффекты: `Script`, `AudioSource`, `Musica`, `EmisorParticulas`, `EfectoPantalla`, `AnimadorTransform`, `AnimadorEsqueletico`, `SocketHueso`.
  - UI: `InterfaceComponent`, `InterfazGrafica`, `Canvas` и (внутри `Canvas`) `RectTransformUI`, `ImagenUI`, `PanelUI`, `TextoUI`, `BotonUI`, `GrupoUI`, `DeslizadorUI`, `CasillaUI`, `DesplegableUI`.

---

## 2. Бинарная сериализация v2 (`FOB2`), `SceneAssets.json`, `Prefab` v3 и мультисценовость

Расположение: `src/Entity/EntitySerializacion.cpp`, `src/Objetos/{GameObject,Prefab,PrefabLibrary,ClonadorObjetos}.{h,cpp}`, `src/Scenes/Serializacion/`, `src/Scenes/Indice/`.

```mermaid
flowchart TD
    SAVE["GameScene::saveScene(prefijo)"] --> CLEAN["SceneSerializer: limpiarBinariosHuerfanos()<br/>(удаляет устаревшие ObjectN#.db, но никогда ObjectN0.db)"]
    CLEAN --> IDX["Запись BBDDObjetos.txt<br/># FUNSHI_SCENE_VERSION 2 + прямой обход с => и <="]
    IDX --> BIN["Для каждого GameObject: ObjectN&lt;id&gt;.db (FOB2 v2)<br/>1. Magic FOB2 + version=2 + flags (kObjetoFlagNombreExtendido)<br/>2. TransformOrigin (с payloadLen)<br/>3. Локальные атрибуты (state, id, tam, nombreLegacy[25])<br/>4. Компоненты в 2 прохода (Проход 0: остальные; Проход 1: PropiedadesEscena и RigidBody)<br/>5. Блок TAG1 (tag_) + опциональный NAM1 (имя > 24 байт)"]
    BIN --> MAN["ManifiestoAssets::guardar(SceneAssets.json v2)<br/>пути относительно src&lt;Proyecto&gt;/ (меш, 4 текстуры, scripts[],<br/>6 граней skybox, interfazHtml, uiTexturas[], частицы, анимация)"]

    LOAD["GameScene::loadScene(pathTxt, semiPath)"] --> L1["Открыть BBDDObjetos.txt в std::ios::binary (точный look-ahead)<br/>GuardCargaLote + проверка ObjectN&lt;int&gt;.db"]
    L1 --> L2["loadEntity(): определение FOB2 v2 против legacy v1<br/>ComponentFactory::create(nombreSimpleTipo) + пропуск неизвестных по payloadLen<br/>Вызов onLoaded(owner) у всех компонентов после регистрации"]
    L2 --> L3["PropiedadesEscenaRaiz::garantizar() + ManifiestoAssets::cargar() (приоритет над .db)"]
    L3 --> L4["EditorController::registerSceneRigidBodies() + sanarRutasInexistentes() + очистка кэшей"]
```

- **Зачем нужны два прохода при сериализации компонентов**: запись `RigidBody` и `PropiedadesEscena` в проходе 1 гарантирует, что при загрузке соседний `Collider` уже будет создан до десериализации `RigidBody`.
- **Формат `Prefab` v3 (`Objetos/Prefab.cpp`)**: заголовок `PREFAB_MAGIC` (`"PREB"`) + версия `3`, рекурсивное дерево со свойствами (`TAG1` + `NAM1`), список компонентов с `payloadLen` и рекурсивные дочерние объекты. При инстанцировании (`id = 0`) `SceneRegistry` назначает новые ID. `PrefabLibrary` кэширует префабы по имени и каноническому пути.
- **Мультисценовость (`Scenes/Indice/`)**: `Memory/Escenas.json` (`IndiceEscenas`) питает `CatalogoEscenasJuego`; во время симуляции скрипты ставят переходы в очередь через `CambioEscenaJuego` (удовлетворяется только первый запрос в кадре).

---

## 3. Цикл симуляции `GameScene::update(float dt)`

Расположение: `src/Scenes/GameSceneUpdate.cpp`, `GameSceneSimulacion.cpp`, `GameSceneEscenasJuego.cpp`, `VigilanteEscenaExterna.{h,cpp}`.

```mermaid
flowchart TD
    U1["1. Вычислить dtJuego = dt * (enSimulacion && !pausada ? obtenerEscalaTiempo() : 1.0)"]
    U2["2. audioEngine->actualizarMusica(dt) (всегда с немасштабированным dt)"]
    U3["3. Редактор вне Play: VigilanteEscenaExterna::actualizarFrame() -> перезагрузка при изменении на диске без dirty"]
    U4["4. actualizarInterfazNativa() (ДО скриптов для обработки кликов в том же кадре)"]
    U5["5. sistemaParticulas.actualizar(dtPart) + emitirParticulas(dtPart)"]
    U6{"6. Фронт или Reset?"}
    R_RST["Reset: restaurarEstadoVentanaEditor -> reiniciarEstadoRuntimeV32 -> limpiarRuntimeSimulacion -> restaurarSnapshotSimulacion -> обрезка undo"]
    R_IN["Старт Play (start && !prev): capturarEstadoVentanaEditor -> сохранить снимок (/dev/shm или tmp) -> syncGameObjectToPhysics -> sincronizarAudioPlay -> inyectarServiciosScript -> encolarScriptsIniciales"]
    R_OUT["Остановка Play (prev && !start): restaurarEstadoVentanaEditor -> reiniciarEstadoRuntimeV32 -> limpiarRuntimeSimulacion(true) -> восстановить снимок -> обрезка undo -> удалить tmp"]
    U7["7. aplicarPropiedadesEscena() (фоновый свет + гравитация при изменении)"]
    U8["8. Если start && !gizmoInUse && !pausada:<br/>phisics->stepSimulation(dtJuego) + detectorColisionesSinCuerpo_->detectar()<br/>Отправка onCollision* и EventosScript::emitirColision()"]
    U9["9. procesarColaCompilacion() + RedScripts::global().actualizar(dt)"]
    U10["10. Если start && !gizmoInUse && !pausada:<br/>ScriptRuntime::tareas().procesar(dtJuego) -> sincronizarScriptsActivosEscena()<br/>-> GameObject::update(dtJuego) (syncPhysics + Script + Component::onUpdate)<br/>-> procesarPeticionesObjetos() -> avisarEscenaCargadaSiCorresponde()<br/>-> aplicarCambioEscenaPendiente()"]
    U11["11. Обновить экран загрузки, оверлей компиляции и inputScripts.avanzarFrame()"]

    U1 --> U2 --> U3 --> U4 --> U5 --> U6
    U6 -->|Reset| R_RST --> U11
    U6 -->|Старт| R_IN --> U7
    U6 -->|Стоп| R_OUT --> U7
    U6 -->|Стабильно| U7
    U7 --> U8 --> U9 --> U10 --> U11
```

- **Горячая смена сцены (`aplicarCambioEscenaPendiente`)**: генерирует событие `DescargarEscena`, извлекает сохраняемые поддеревья (`takeSubtree`), очищает уходящую сцену, загружает новую, удаляет дубликаты уникальных постоянных объектов, возвращает поддеревья (`restoreSubtree`), обновляет `RigidBody` и немедленно вызывает `inicializarSimulacionEscena(true)` + `onStart` + `actualizarInterfazNativa()` в том же кадре.

---

## 4. Конвейер физики и столкновений (`Fisicas/` + `Colliders/` + `RigidBody/`)

Расположение: `src/Fisicas/{IPhysicsBackend,PhysicsEngine,BulletPhysicsAdapter,ContactoFisico,DetectorColisionesSinCuerpo,CascoConvexo,FormaFisicaTerreno}.{h,cpp}`, `src/Objetos/Componentes/{Colliders,RigidBody}/`.

```mermaid
sequenceDiagram
    participant GS as "GameScene::update"
    participant PE as "PhysicsEngine -> BulletPhysicsAdapter"
    participant BW as "btDiscreteDynamicsWorld + FiltroCapasFisica"
    participant DET as "DetectorColisionesSinCuerpo"
    participant EVT as "Скрипты + EventosScript"

    GS->>PE: stepSimulation(dtJuego)
    Note over PE: 1. aplicarConfiguracion(): передобавляет тела при смене firmaCapas (32 слоя)<br/>   или матрицы noChocan; включает pisoInvisible / сон тел<br/>2. sincronizarTodosEnMundo(): добавление/удаление по активности, actualizarSubShapesCompuestas,<br/>   updateSingleAabb при aabbSucia_
    PE->>BW: stepSimulation(dtJuego, лимит=subpasosMaximos, шаг=1/hz)
    loop Каждый внутренний подшаг Bullet
        BW->>EVT: alEmpezarSubpaso -> EventosScript::emitirPasoFijo(paso)
    end
    Note over BW: FiltroCapasFisica: (groupA & maskB) && (groupB & maskA)<br/>и отбрасывает пары статическое/кинематическое против статического/кинематического
    Note over PE: 3. Извлекает манифолды (dist <= 0.01f), отмечает enSuelo (|normal.y|>0.5),<br/>   сортирует канонические пары (min, max), выбирает наибольший импульс,<br/>   сравнивает с contactosAnteriores_ -> Inicio / Persistencia / Fin
    GS->>PE: tomarEventosContacto()
    GS->>DET: detectar(objetosFisica)
    Note over DET: Развёртка по X (sweep-and-prune) + маска слоёв + btCollisionWorld::contactPairTest<br/>для пар, где хотя бы один Collider без RigidBody (esSensor=true)
    GS->>EVT: notificarContacto() для обоих владельцев + EventosScript::emitirColision()
```

- **Формы коллизий**:
  - `CubeCollider` (`btBoxShape`), `EsfereCollider` (`btSphereShape`), `CapsuleCollider` (`btCapsuleShape*` по осям X/Y/Z).
  - `MallaCollider`: выпуклая (`Fisicas::crearCascoConvexo`: `optimizeConvexHull()` + упрощение `btShapeHull`, если `> 64` точек) либо вогнутая (`btBvhTriangleMeshShape`, `soloEstatico() = true`).
  - `TilemapCollider`: `btCompoundShape` из объединённых боксов и выдавленных оболочек, перестраиваемый при изменении `Tilemap::revision()`.
  - `TerrenoCollider` (`FormaFisicaTerreno`, `soloEstatico() = true`): поблочный `btCompoundShape` (`btHeightfieldTerrainShape` для блоков без отверстий, `btBvhTriangleMeshShape` для блоков с отверстиями, инкрементальное обновление по области `reconstruirRegion`).
  - Составной `RigidBody`: когда у дочерних объектов есть `Collider` без собственного `RigidBody` (например, хитбоксы на костях), строится `btCompoundShape`, а `ClosestSubShapeCallback` сопоставляет `m_localShapeInfo->m_shapePart` с точным дочерним `Collider*` при рейкастах.
- **Сенсоры**: `RigidBody` с `sensor == true` выставляет флаг `btCollisionObject::CF_NO_CONTACT_RESPONSE`.
- **Безопасность без RTTI**: `TiposShapeBullet` проверяет `btCollisionShape::getShapeType()` вместо `dynamic_cast`.

---

## 5. Анимация (`Animacion/`), навигация (`Navegacion/`) и частицы (`Particulas/`)

### 5.1 Вычисление анимации и конечный автомат состояний

Расположение: `src/Animacion/`, `src/Objetos/Componentes/Juego2D/Animador2D.*`, `src/Objetos/Componentes/Efectos/{AnimadorTransform,AnimadorEsqueletico,SocketHueso}.*`.

```mermaid
flowchart LR
    FSM["MaquinaEstadosAnimacion::evaluarTransiciones(clipFinalizado)<br/>1. Переходы из estadoActualId_<br/>2. Переходы из kIdCualquierEstado (-1)<br/>Проверяет esperarFinClip + И по условиям -> потребляет Trigger"]
    A2D["Animador2D::onUpdate()<br/>переключает кадр [primerFrame..ultimoFrame]<br/>записывает uvRect и текстуру в SpriteRenderer"]
    ATR["AnimadorTransform::onUpdate()<br/>ClipAnimacion::evaluar() независимые каналы Pos/Rot(slerp)/Escala<br/>записывает Transform + RigidBody::syncGameObjectToPhysics(false)"]
    ASK["AnimadorEsqueletico::evaluar()<br/>RitmoFueraDeCamara (Normal / Reducir 1:4 / Pausar)<br/>EvaluadorEsqueleto::evaluarPose / evaluarPoseConBlend (прямой обход)<br/>ignorarRootMotion -> transformsGlobalesHuesos_ (SocketHueso)<br/>-> matricesHuesosCompletas_ (тени) -> схлопывание huesosOcultos_ (matricesHuesos_)"]

    FSM --> A2D
    FSM --> ATR
    FSM --> ASK
```

### 5.2 Навигация 2.5D (`NavGrid2D`)

Расположение: `src/Navegacion/NavGrid2D.{h,cpp}`.

1. **Запекание (`hornear`)**: сетка с шагом `tamCelda` в диапазоне `[0.25, 4.0]` (макс. `256×256` ячеек). Для каждой ячейки выпускается вертикальный луч из `alturaRef + 5.5` (длина `12.0`, принимается нормаль `Y >= 0.55`, игнорируются динамические теги вроде `Jugador`/`Enemigo`) и 4 горизонтальных луча (`±X`, `±Z`, длина `2 * radioAgente`) на высотах `ySuelo + 0.52` и `+ 1.42`, классифицируя ячейку как `Libre`, `Puerta` или `Bloqueada`. `calcularCostesBorde()` применяет коэффициент `1.55×` для проёмов и `1.25×` рядом со стенами.
2. **Поиск пути (`buscarCamino`)**: корректирует заблокированные старт/цель по кольцам (`celdaLibreMasCercana`), выполняет **A\* в 8 направлениях** с октильной эвристикой, запрещает диагональное срезание углов и перепады `|Δy| > 1.15f`, сохраняет узел `mejorCercano` при недостижимой цели и сглаживает маршрут методом **string-pulling** (алгоритм Брезенхема `lineaLibreEnGrid`).

### 5.3 Симуляция частиц (`Particulas/`)

Расположение: `src/Particulas/{ParametrosEmisor,Particula,ParticulasBuilder,SistemaParticulas}.{h,cpp}`, `src/Particulas/Perfil/`.

- `SistemaParticulas`: детерминированная симуляция на чистом CPU с `std::mt19937` и ограниченной FIFO-очередью (`kPresupuestoPorDefecto = 4000`; при переполнении вытесняется самая старая частица).
- Каждый шаг `actualizar(dt)` интегрирует сопротивление среды `v /= (1 + rozamiento * dt)`, гравитацию `v += g * dt`, позицию и поворот, а также вычисляет кривые размера и цвета из `shared_ptr<const PerfilParticula>` (поддерживает атласы `Vida`/`Azar`/`Bucle` и альфа- или аддитивное смешивание).

---

## 6. 3D-аудио и музыка с кроссфейдом (`Audio/`)

Расположение: `src/Audio/{AudioEngine,IAudioBackend,IMusicaBackend,MiniAudioBackend,NullAudioBackend,GestorMusica,ExtensionesAudio}.{h,cpp}`.

```mermaid
sequenceDiagram
    participant MAIN as "Главный поток (GameScene / Скрипты / GUI)"
    participant AE as "AudioEngine (очередь mutex + cv)"
    participant THR as "Выделенный поток bucleAudio"
    participant GM as "GestorMusica"
    participant MA as "MiniAudioBackend (ma_engine)"

    MAIN->>AE: reproducir() / setListenerOrientacion() / reproducirMusica() / actualizarMusica(dt)
    Note over AE: Проверяет путь (кэш archivosValidados), выдаёт монотонный handle,<br/>дедуплицирует слушателя (дельта меньше 1e-4), ставит Comando в очередь + cv.notify_one()
    AE-->>THR: пробуждение (или таймаут 200 мс)
    THR->>MA: SFX -> декодируется 1 раз в cacheEfectos[ruta] -> ma_sound_init_copy(&busEfectos)<br/>3D: обратное затухание (min=4, rolloff=0.5, max=150)
    THR->>GM: Музыка -> abrirPista (MA_SOUND_FLAG_STREAM на отдельной шине)<br/>Линейный кроссфейд уходящего трека->0 и входящего->цели; автопереход по плейлисту
    THR->>MA: despachar(0.2f) — освобождает завершённые SFX-звуки
```

---

## 7. Нативный UI (`UI/`), 3D Canvas и `InterfazGrafica` (`Scenes/Juego/`)

Расположение: `src/UI/{TiposUI,EntradaUI,EstiloWidgetUI,WidgetUI,LienzoUI,SistemaUI,LayoutCanvas,EdicionRectUI}.{h,cpp}`, `src/UI/KotlinUI/MotorInterfazKotlin.{h,cpp}`, `src/Scenes/Juego/{CapaInterfazJuego,RecolectorCanvas,Canvas3D,PlanoCanvas,InterfacesJuego,OverlayInterfaces}.{h,cpp}`.

```mermaid
flowchart TD
    INP["CapaInterfazJuego::actualizarNativa()<br/>Формирует EntradaUI (мышь + мультитач-указатели + safe area / SimuladorTelefono)"]
    S1["Шаг 1: InterfazGrafica (по убыванию z)<br/>MotorInterfazKotlin::sincronizarCapa() для Kotlin-слоя<br/>lienzoNativo.layout() -> sistemaNativo.actualizar() -> filtrarNoTapados()<br/>Синхронизация EstadoInterfazCompartido -> Web-слои"]
    S2["Шаг 2: Canvas Pantalla (по убыванию порядка)<br/>RecolectorCanvas::construir(): EscaladoCanvas::factor (логарифмическое смешивание)<br/>+ resolverRectUI (якоря min/max + пивот) + GrupoUI (альфа/интерактивность)<br/>SistemaUI::actualizar() (активный слайдер -> открытый список -> обратный z)<br/>RecolectorCanvas::sincronizarDesdeSistema() + filtrarNoTapados()"]
    S3["Шаг 3: Canvas 3D (Camara и Mundo, если не перехвачено в 2D)<br/>RayoPantalla::desdePixel() -> PlanoCanvasUtil::cortar()<br/>Отбросить, если distanciaColisionador() &lt; impacto.t<br/>Сортировка (Camara перед Mundo, затем t по возрастанию) -> SistemaUI::actualizar()"]
    REND["Рендеринг:<br/>Web HUD (OverlayInterfaces) + 2D Canvas / InterfazGrafica (UIRenderer поверх ImDrawList)<br/>3D Canvas отрисовывается внутри SceneRenderer (CanvasRenderer3D + SDF ui3d)"]

    INP --> S1 --> S2 --> S3 --> REND
```
