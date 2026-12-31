# Конвейер рендеринга — FunshiEngineOpenGL

[Español](PipelineRenderizado.md) · [English](PipelineRenderizado.en.md) · [Português](PipelineRenderizado.pt.md) · **Русский** · [Deutsch](PipelineRenderizado.de.md) · [日本語](PipelineRenderizado.ja.md)

Подробная пошаговая техническая документация графической подсистемы (`Rendering/`, `Iluminacion/`): от бэкенда OpenGL 3.3/4.3 Core и OpenGL ES 3.0 до каждого прохода кадра, шейдеров, теней, видимости, `LoteEstatico`, кластеров, Hi-Z, ландшафта CDLOD, 2D, частиц, 3D SDF Canvas и постобработки.

---

## 1. Графический бэкенд (`Rendering/Backend/`)

Расположение: `CacheEstadoGL.{h,cpp}`, `IRenderBackend.h`, `OpenGL3Backend.{h,cpp}`, `OpenGL3Backend{Arreglos,Estado,Lectura,Targets,Texturas}.cpp`, `GLFuncs.h`, `CapacidadesGrafico.h`.

Обозначения связей: `<|--` наследование, `<|..` реализация интерфейса, `*--` композиция (владение), `o--` агрегация, `-->` ассоциация/использование, `..>` зависимость (использование без владения).

```mermaid
classDiagram
    class IRenderBackend {
        <<interface>>
        +init() bool
        +available() bool
        +capacidades() CapacidadesGrafico
    }
    class OpenGL3Backend {
        -meshes_: unordered_map~Handle, GpuMesh~
        -lineBatches_: unordered_map~Handle, GpuLineBatch~
        -particulasBatches_: unordered_map~Handle, GpuParticulasBatch~
        -targets_: unordered_map~Handle, GpuTarget~
        -depthTargets_: unordered_map~Handle, GpuDepthTarget~
        -depthCuboTargets_: unordered_map~Handle, GpuDepthCuboTarget~
        -lecturas_: LecturaColor[3]
        -vboInstancias_: unsigned int
        -vaoPantallaCompleta_: unsigned int
    }
    class GpuMesh {
        <<struct>>
        +vao: unsigned int
        +buffers: unsigned int[8]
    }
    class GpuLineBatch {
        <<struct>>
        +vao: unsigned int
        +vbo: unsigned int
    }
    class GpuParticulasBatch {
        <<struct>>
        +vao: unsigned int
        +vbo: unsigned int
    }
    class GpuTarget {
        <<struct>>
        +fbo: unsigned int
        +depthTex: unsigned int
        +colorTex: unsigned int
    }
    class GpuDepthTarget {
        <<struct>>
        +fbo: unsigned int
        +depthTex: unsigned int
        +size: int
    }
    class GpuDepthCuboTarget {
        <<struct>>
        +fbo: unsigned int
        +depthCuboTex: unsigned int
        +size: int
    }
    class LecturaColor {
        <<struct>>
        +pbo: unsigned int
        +fence: void*
        +ancho: int
        +alto: int
        +orden: uint64_t
    }
    class CapacidadesGrafico {
        <<struct>>
        +versionMayor: int
        +versionMenor: int
        +esGLES: bool
        +compute: bool
        +drawIndirect: bool
        +multiDraw: bool
        +lecturaAsincrona: bool
    }
    class GLFuncs {
        <<namespace>>
        +init() bool
        +available() bool
        +instanciadoDisponible() bool
        +lecturaAsincronaDisponible() bool
    }

    SceneRenderer --> IRenderBackend : backend_
    IRenderBackend <|.. OpenGL3Backend
    OpenGL3Backend *-- GpuMesh
    OpenGL3Backend *-- GpuLineBatch
    OpenGL3Backend *-- GpuParticulasBatch
    OpenGL3Backend *-- GpuTarget
    OpenGL3Backend *-- GpuDepthTarget
    OpenGL3Backend *-- GpuDepthCuboTarget
    OpenGL3Backend *-- LecturaColor
    OpenGL3Backend ..> GLFuncs
    OpenGL3Backend ..> CapacidadesGrafico
```

- **Идентификаторы**: каждый ресурс GPU предоставляется рендерерам как `Handle` (`uint64_t`) — ключ в картах `OpenGL3Backend`.
- **`GpuMesh`**: VAO + 8 VBO/EBO; при инстансинге дополнительно используется `vboInstancias_`, общий для всех вызовов отрисовки.
- **`GpuLineBatch`** и **`GpuParticulasBatch`**: VAO + один чередующийся VBO без EBO (12 и 9 float на вершину); `CanvasRenderer3D` повторно использует формат `GpuParticulasBatch`.
- **`GpuTarget`**: FBO с цветом `RGBA8` и глубиной `GL_DEPTH_COMPONENT24`, читаемой как текстура. **`GpuDepthTarget`** (2D-карта с аппаратным PCF) и **`GpuDepthCuboTarget`** (кубическая карта из 6 граней с общим FBO) содержат только глубину.
- **`lecturas_`**: кольцо из 3 `LecturaColor` (PBO + барьер `GLsync`).
- **`vaoPantallaCompleta_`**: VAO без атрибутов, который привязывает `drawFullscreenTriangle()`.
- **`GLFuncs`**: динамическая загрузка указателей через `glfwGetProcAddress` на десктопе или прямая линковка с GLES3/EGL при `FUNSHI_GLES3`/Android.

### Точная раскладка атрибутов вершин (VAO)

| Ресурс | Атрибуты вершин | Формат / Назначение |
|---|---|---|
| `GpuMesh` (`createMesh`) | `0`: pos (`vec3`), `1`: normal (`vec3`), `2`: UV (`vec2`), `3`: tangent (`vec3`), `4`: bitangent (`vec3`), `5`: `boneIds` (`vec4` float), `6`: `boneWeights` (`vec4`), EBO `GL_UNSIGNED_INT` | 3D-меши (`MeshGPU`), скиннинг до 100 костей и LOD, объединённые в одном EBO |
| Инстансинг (`drawMeshInstanced`) | `7..10`: 4 столбца `vec4` матрицы `mat4` (`divisor = 1`) в `vboInstancias_` (`GL_STREAM_DRAW`) | Возвращаются к `divisor = 0` и отключаются после `glDrawElementsInstanced` |
| `GpuLineBatch` (`LineBuilder`) | `0`: начало (`vec3`), `1`: конец (`vec3`), `2`: сторона (`float`), `3`: длина (`float`), `4`: RGBA (`vec4`) | 12 float/вершина, 6 вершин/сегмент |
| `GpuParticulasBatch` (`ParticulasBuilder` / `CanvasRenderer3D`) | `0`: pos (`vec3`), `1`: UV (`vec2`), `2`: RGBA (`vec4`) | 9 float/вершина, квады без EBO |

### Управление состоянием, асинхронное чтение и GLES3
- **Раздельное смешивание (`aplicarBlend`)**: `Alpha` использует `glBlendFuncSeparate(SRC_ALPHA, ONE_MINUS_SRC_ALPHA, ONE, ONE_MINUS_SRC_ALPHA)`, а `Additive` — `(SRC_ALPHA, ONE, ZERO, ONE)`, чтобы сохранять альфа-канал `1.0` в FBO, отображаемых в ImGui.
- **Кэш состояния GL (`CacheEstadoGL`)**: бэкенд запоминает используемую программу, смешивание и его функцию, тест и маску глубины, смещение полигонов и текстуру каждой пары (блок, цель) и вызывает GL только при изменении значения. Создания и загрузки текстур, привязывающие к активному блоку, проходят через кэш; удаление текстуры или программы делает её имя неизвестным. Кэш инвалидируется в `init()`, в `applyBaseState()` и через `invalidarEstadoCacheado()` после отрисовки ImGui в редакторе, экспортированной игре и на Android. `drawMesh` заново привязывает EBO при каждой отрисовке.
- **Текстуры**: поддерживаются `RGBA8`, `R8` и `R16` (в GLES3/Android формат `R16` повышается до `GL_R32F`), `GL_TEXTURE_2D_ARRAY` и `GL_TEXTURE_CUBE_MAP`.
- **Асинхронное чтение (`OpenGL3BackendLectura.cpp`)**: кольцо из 3 слотов `GL_PIXEL_PACK_BUFFER` + `glFenceSync`, опрашиваемых без блокировки (`glClientWaitSync(..., 0, 0)`) для питания `OclusionHiZ` без простоя GPU.
- **Состояние и копирование глубины**: `clearScreenRgba(rgba)` очищает FBO с произвольным альфа-каналом (запекание импосторов), а `copyDepthTarget(origen, destino, cara)` копирует буфер глубины через `glBlitFramebuffer(..., GL_DEPTH_BUFFER_BIT, GL_NEAREST)` для повторного использования статических карт теней без дополнительных текстурных юнитов.
- **Доступность (`GLFuncs::available()`)**: возвращает `GLFuncs::inicializado`, которому `GLFuncs::init()` присваивает `true` только после разрешения всех обязательных указателей (шейдеры, программы, uniform-переменные, текстуры, VAO и VBO); `instanciadoDisponible()` и `lecturaAsincronaDisponible()` дополнительно требуют свои необязательные функции.
- **Телеметрия**: каждый вызов отрисовки обновляет `Rendering::Estadisticas::global().registrarDibujo(1, triangulos)` (и `registrarInstancias()` при инстансинге).

---

## 2. Система шейдеров и карта текстурных юнитов (`Rendering/Shaders/`)

Расположение: `GestorShaders.{h,cpp}`, `PreprocesadorShaders.{h,cpp}`, `AdaptadorGlslEs3.h`, `ShaderProgram.{h,cpp}`, `Shader{Malla,Terreno,Impostor,Lineas,2D,UI3D,Cielo,Sombras,Resaltado,Oclusion,Efectos}.h`, `Rendering/Mallas/CacheShadersMaterial.{h,cpp}`.

```mermaid
flowchart LR
    SRC["Встроенный GLSL / .frag на диске"] --> PRE["PreprocesadorShaders::preprocesar()<br/>разрешает #include (макс. глубина 16,<br/>обнаруживает циклы, вставляет #line)"]
    PRE --> ES3["AdaptadorGlslEs3::adaptar()<br/>(в FUNSHI_GLES3 / Android:<br/>#version 300 es + precision highp)"]
    ES3 --> COMP["IRenderBackend::createProgram()"]
    COMP --> SP["ShaderProgram<br/>кэш uniformLocation без временных строк +<br/>таблицы индексных uniform +<br/>дедупликация значений (до 1024 локаций)"]
    SP --> GS["GestorShaders (кэш по имени)"]
```

### Полный каталог встроенных фрагментов и программ

- **3 переиспользуемых фрагмента (`#include`)**:
  1. `"iluminacion"`: модель Блинна — Фонга (`MAX_LIGHTS = 16`), тени (`MAX_SHADOWS = 4`, 2D PCF 3×3 + кубический PCF на 13 выборок + смещение по нормали + затухание у границ) и линейный туман.
  2. `"resaltado_mascara"`: сравнение линейной дистанции в пространстве вида (красный = видим, зелёный = перекрыт).
  3. `"efecto_comun"`: стандартные uniform-переменные постобработки и вспомогательные функции (`luminancia`, `azar`, `ruido`, `ruidoFractal`, `muestra`, `desenfoque`, `distanciaCentro`, `vineta`, `cuadroCine`).
- **21 встроенная программа**:
  `malla`, `terreno`, `terreno_profundidad`, `impostor_hornear_albedo`, `impostor_hornear_normal`, `impostor`, `linea`, `sprite`, `particulas`, `ui3d`, `cielo`, `cubemap`, `profundidad`, `profundidad_cubo`, `resaltado_silueta`, `resaltado_silueta2d`, `resaltado_distancia`, `resaltado_borde`, `copia_pantalla`, `hiz_reducir`, `efecto_paso`.
- **Прозрачность и пользовательские шейдеры на материал**: `"malla"` предоставляет `uTime`, `uUseTextureAlpha` и `uAlphaCutoff` (`IMaterial::ModoTransparencia`: `Opaco`, `RecorteAlfa` с `discard`, `Transparente` с альфа-смешиванием и `DepthMask = OFF`). `CacheShadersMaterial` компилирует пользовательские `.frag` и опциональные `.vert` по материалу с поддержкой `#include "iluminacion"`, горячей перезагрузкой раз в `500 ms`, кэшем ошибок и автоматическим откатом к `"malla"`.
- **Материалы за проход**: проход объектов один раз на объект разрешает материал каждой области (`MeshRenderer::resolverMateriales`) и использует его для сортировки, инстансинга, статического пакета и отрисовки; `MeshRenderer` хранит для материала GPU-текстуры его четырёх слотов, пока не изменятся `IMaterial::revision` (новая при каждом сеттере `Material` и при чтении с диска) и поколение текстур (очистка или смена `TextureManager`).

### Карта текстурных юнитов по шейдерам

| Юнит | Шейдер `"malla"` | Шейдер `"terreno"` | Шейдер постобработки (`PasadaEfectos`) |
|---|---|---|---|
| `0` | `uDiffuseTex` | Карта высот (`R16`) | `uEscena` (FBO сцены) |
| `1` | `uSpecularTex` | Splatmap (`sampler2DArray` `RGBA8`, 4 слоя/срез) | Пользовательская текстура 1 |
| `2` | `uEmissionTex` | Карта отверстий (`R8`, `Nearest`) | Пользовательская текстура 2 |
| `3` | `uNormalTex` | — | Пользовательская текстура 3 |
| `4..7` | `uShadowMap0..3` (2D `sampler2DShadow`) | `uShadowMap0..3` | Пользовательские текстуры `4..7` |
| `8..11` | `uShadowCube0..3` (`samplerCube`) | `uShadowCube0..3` | Пользовательские текстуры `8..11` |
| `12` | — | Массив альбедо слоёв (`sampler2DArray`, макс. 2048 px) | Пользовательская текстура 12 |
| `13` | — | Таблица данных слоёв (`cantidad x 3`, `RGBA8`) | Пользовательская текстура 13 |
| `14` | — | Массив нормалей слоёв (`sampler2DArray`) | Пользовательская текстура 14 |
| `15` | — | — | Пользовательская текстура 15 |

---

## 3. Точная последовательность рендеринга кадра (`SceneRenderer`)

Расположение: `src/Scenes/GameSceneFrame.cpp`, `src/Rendering/Escena/SceneRenderer*.cpp`.

```mermaid
flowchart TD
    F1["1. GameScene::gameScene()<br/>LightSystem::collectLights() + синхронизация 3D-слушателя + FrameContext"]
    F2["2. SceneRenderer::render() — открывает CronometroEstadisticas и abrirPasadaEscena()"]
    F3["3. PasadaSombras::ejecutar() (1 раз за кадр)<br/>до 4 источников теней (напр. + ближ.) · статич./динам. CacheSombras (copyDepthTarget) · инстансинг + LOD теней + ландшафт"]
    F4["4. dibujarViewportsPrevios()<br/>FBO 400x250 для каждого CameraComponent с pintar==true (только при интерфейсе редактора)"]
    F5["5. recogerResaltado() + PasadaEfectos (revisarArchivos 500ms + resolverEfectosComponentes)"]
    F6["6. Маршрутизация главного таргета<br/>(FBO эффектов / FBO панели / destinoVentana_ для глубины / FBO окна)"]

    subgraph PASADA ["7. dibujarEscena(esPasadaPrincipal=true)"]
        P1["7.1 Настройка LineRenderer + Горизонт (Difuminado)"]
        P2["7.2 dibujarCielo() (3D): Skybox cubemap (LessEqual) или процедурное небо (uModoCielo 0..5)"]
        P3["7.3 dibujarGrillaEditor(): адаптивная 2D-сетка или GrillaRenderer (3 батча: 1px, 2px, оси 3px)"]
        P4["7.4 Настройка горизонта, тумана и prepararLucesFrame() в MeshRenderer"]
        P5["7.5 Включить wireframe при modoMalla"]
        P6["7.6 dibujarGameObjectsConOjo():<br/>старт Hi-Z -> DescarteObjetos -> ImpostorRenderer (опц.) -> ordenarDibujos -> agruparInstancias<br/>-> CacheLotesEstaticos -> отрисовка статических батчей -> непрозрачные -> импосторы<br/>-> захват Hi-Z (асинхронный PBO) -> прозрачные (DepthMask=OFF) -> маркеры<br/>-> clearDepth + слой PrimerPlano -> clearDepth + слой Overlay3D"]
        P7["7.7 dibujarTerrenos() (3D): QuadtreeTerreno CDLOD + TerrenoRenderer"]
        P8["7.8 dibujarTilemaps() (по возрастанию Z)"]
        P9["7.9 dibujarSprites() (по возрастанию Z)"]
        P10["7.10 Отключить wireframe"]
        P11["7.11 dibujarParticulas(): проход 0 альфа (сзади->вперёд) + проход 1 аддитивный"]
        P12["7.12 dibujarCanvas3D(): Canvas в режимах Камера и Мир (GeometriaCanvas + SDF ui3d)"]
        P13["7.13 dibujarGuiaEje() (24 сегмента до горизонта, 3px)"]
    end

    F8["8. dibujarResaltado() (если выделение видимо)<br/>силуэт -> горизонтальная дистанция -> вертикальный контур + ореол / штриховка"]
    F9["9. pasadaEfectos_->aplicar() (если эффекты активны)<br/>компоненты -> скрипты через пинг-понг intermedia_[0/1]"]
    F10["10. Закрытие: canvasRenderer3D_.finFrame() + cerrarPasadaEscena()"]
    F11["11. Редактор/HUD/Гизмо: GUI() + WebUI + UIRenderer + GizmoController + ImGui::Render + Swap"]

    F1 --> F2 --> F3 --> F4 --> F5 --> F6 --> P1
    P1 --> P2 --> P3 --> P4 --> P5 --> P6 --> P7 --> P8 --> P9 --> P10 --> P11 --> P12 --> P13
    P13 --> F8 --> F9 --> F10 --> F11
```

---

## 4. Освещение, тени и карты UV2 (`Iluminacion/`, `Rendering/Sombras/`, `Rendering/LuzHorneada/`)

Расположение: `Iluminacion/{LightSystem,SeleccionLuces,MatrizLuz}.{h,cpp}`, `Rendering/Sombras/{PasadaSombras,MapaSombras,CacheSombras,UniformsSombras}.{h,cpp}`, `Rendering/LuzHorneada/UvLightmap.{h,cpp}`.

```mermaid
sequenceDiagram
    participant SR as "SceneRenderer"
    participant PS as "PasadaSombras"
    participant ML as "MatrizLuz"
    participant CS as "CacheSombras"
    participant MS as "MapaSombras"
    participant MR as "MeshRenderer"
    participant TR as "TerrenoRenderer"

    SR->>PS: ejecutar(luces, duenos, objetos, camara)
    PS->>ML: seleccionarProyectores() (макс. 4, лимит ConfigRendimiento::sombras)
    Note over ML: Направленный: matrizDireccionalEnvolvente (привязка к текселям)<br/>Прожектор: matrizLuzSpot (перспектива 2*cutoff+4 град.)<br/>Точечный: matricesCaraCubo (6 граней по 90 град.)

    loop Для каждого слота 0..N-1
        PS->>MS: preparar(slot, resolucion, esCubemap)
        PS->>CS: вычисление FirmaSombra (splitmix64) и проверка vigente()
        alt Сигнатура актуальна и нет мешей со скиннингом
            PS->>PS: registrarMapaSombraReutilizado(1 или 6)
        else Перерисовать карту(ы)
            loop 1 грань (2D) или 6 граней (Куб)
                PS->>MS: bindDepthTarget / bindDepthTargetCuboFace
                PS->>MR: intentarRenderSombraInstanciada / intentarRenderSombra (с LOD)
                PS->>TR: dibujarProfundidad(terreno, matrizLuz)
            end
            PS->>CS: recordar(slot, firma)
        end
    end
    PS->>MR: setSombras(proyectores, cantidad)
```

- **Отбор источников света на объект (`SeleccionLuces::seleccionar`)**: когда число источников в сцене превышает `LightSystem::kMaxLights (16)`, `MeshRendererLuces.cpp` суммирует глобальные фоновые составляющие в `ambienteTotal_` и без ограничения числа кандидатов выбирает для каждого меша или инстансированной группы 16 источников с наибольшей величиной `intensidadA(dist - radio) >= 1/256` (всегда включая направленные источники и проверяя пересечение конуса со сферой для прожекторов), переназначая `uShadowLightIndex[0..3]` на локальное подмножество.
- **Приоритет и статическо-динамический кэш теней (`PasadaSombras`)**: при более чем 4 источниках теней приоритет отдаётся `Direccional`, затем ближайшим к фокусу камеры `Spot`/`Puntual`; статическая геометрия и ландшафты кэшируются в `mapasEstaticos_` (`cacheEstaticas_`), глубина направленного света квантуется шагом `8.0f` м, а динамические объекты ограничиваются инвариантными к вращению сферами, после чего статическая глубина копируется через `copyDepthTarget` и поверх перерисовываются только динамические меши.
- **Карты UV2 (`UvLightmap`)**: выполняет упаковку без перекрытий на CPU через `xatlas`, вычисляет `firmaMalla` (64-битный FNV-1a) и сохраняет результат в бинарном кэше `"FUV2"` v1.

---

## 5. Видимость, LOD, кластеры, инстансинг, `LoteEstatico` и окклюзия Hi-Z

Расположение: `Rendering/Escena/{DescarteObjetos,OrdenDibujo,LoteEstatico,OclusionHiZ,PiramideProfundidad}.{h,cpp}`, `Rendering/Mallas/{NivelesDetalle,Clusteres,MeshRenderer*}.{h,cpp}`.

```mermaid
flowchart TD
    OBJ["Объект с Model (capaDibujo == 0)"]
    C1{"1. DescarteObjetos<br/>Frustum (6 плоскостей) -> Дистанция -> Мин. размер в px"}
    C2{"2. OclusionHiZ::tapada(AABB)<br/>PiramideProfundidad (прошлый кадр,<br/>дельта поз. <= 1м и угол <= 10 град.)"}
    LOD["3. NivelesDetalle::elegirNivelDetalle()<br/>meshoptimizer: >=0.25 LOD0, >=0.12 LOD1, >=0.06 LOD2, иначе LOD3"]
    SORT["4. ordenarDibujos()<br/>Непрозрачные (корзина log2 дист. -> материал -> спереди->назад)<br/>Прозрачные в конце (сзади->вперёд)"]
    INST{"5. agruparInstancias()<br/>(меш, firmaMateriales, зеркальный, LOD)<br/>grupo.size() >= 2?"}
    DRAW_I["renderMeshInstanciada()<br/>glDrawElementsInstanced (атрибуты 7..10)"]
    BATCH{"6. LoteEstatico (cfg.loteEstatico)<br/>непрозрачный, LOD 0, <=8192 треуг., без скиннинга,<br/>без аниматора/скрипта/динамического RigidBody,<br/>бакет (ячейка 24м XZ, firmaMaterial, приоритет, флаги) >= 2"}
    DRAW_B["CacheLotesEstaticos::construir()<br/>hornearLoteEstatico (макс. 65535 вершин) + кэш FNV-1a<br/>отрисовка с uModel = Единичная"]
    CLUST{"7. Кластеры (cfg.clusteres)<br/>LOD 0 и треуг. >= clusteresMinTriangulos?"}
    DRAW_C["dibujarRecortado()<br/>отсечение по мешлетам (frustum+запас, конус нормалей, Hi-Z)<br/>juntarRangosAcotados(<=32) + glMultiDrawElements"]
    DRAW_S["intentarRenderMesh()<br/>прямая отрисовка по сабмешам"]
    HIZ_CAP["8. Перед первым прозрачным:<br/>OclusionHiZ::capturar() -> шейдер hiz_reducir (256px)<br/>-> упаковка 24-bit RGB -> асинхронное чтение PBO"]

    OBJ --> C1
    C1 -->|"Отсечён"| DROP["registrarDescarte(Frustum/Distancia/Tamano)"]
    C1 -->|"Видим"| C2
    C2 -->|"Перекрыт и не выделен"| DROP2["registrarDescarte(Oclusion)"]
    C2 -->|"Видим"| LOD --> SORT --> INST
    INST -->|"Да"| DRAW_I
    INST -->|"Нет"| BATCH
    BATCH -->|"Подходит и >= 2"| DRAW_B
    BATCH -->|"Нет"| CLUST
    CLUST -->|"Да"| DRAW_C
    CLUST -->|"Нет"| DRAW_S
    DRAW_B --> HIZ_CAP
    DRAW_I --> HIZ_CAP
    DRAW_C --> HIZ_CAP
    DRAW_S --> HIZ_CAP
```

### Ключевые технические детали каждой оптимизации
- **`LoteEstatico` (`Rendering/Escena/LoteEstatico.{h,cpp}`)**:
  - Объединяет статические сабмеши разных мешей с одинаковыми `(celdaX, celdaZ)` (ячейка `24.0f` м), `firmaMaterial`, `prioridadRender`, `flagsAtributos` (UV, касательные, UV2) и `particion` (предел `65535` вершин на батч).
  - Преобразует вершины (`M * p`), нормали (`transpose(inverse(M3)) * n`) и касательные/битангенсы (`M3 * t/b`) в мировое пространство; при `det(M3) < 0` меняет порядок обхода `(tri[1], tri[2])` для сохранения лицевой стороны при `uModel = Единичная`.
  - Вычисляет `huellaPiezasLote` (64-битный FNV-1a по ID, `mesh->idInstancia`, диапазонам, сигнатуре и матрице). Пока отпечаток неизменен, повторно использует `Mesh` и его `MeshGPU` без пересборки и повторной загрузки VBO; удаляет неиспользуемые записи через `120` кадров, уведомляя `MeshRenderer::descartarMallaGpu()`.
  - У каждого вида свой кэш (`CacheLotesPorVista`): у основного прохода и у превью каждой камеры, потому что каждый вид отсекает своей камерой и видит другие части, поэтому два вида одной ячейки и материала не запекают пакет заново каждый кадр. Кэш превью, которое не рисовалось в кадре, вытесняется вместе с его `MeshGPU`.
- **`Clusteres` (`Rendering/Mallas/Clusteres.{h,cpp}`)**:
  - Строит мешлеты через `meshoptimizer` (`64` вершины / `124` треугольника либо мелкий режим `32`/`32`), оценивает видимость с защитной полосой (`margenFrustum = 0.15f`) + ближней предзагрузкой (`radioCercano = 2.5f`), конусом нормалей и Hi-Z; если видимые индексы покрывают `>= 95%` региона, отрисовывает регион целиком одним вызовом.
- **`OclusionHiZ` (`OclusionHiZ.{h,cpp}` + `PiramideProfundidad.{h,cpp}`)**:
  - Уменьшает текстуру глубины до ширины `256 px` шейдером `hiz_reducir`, упаковывая 24-битную глубину с консервативным округлением вверх (`+1`), строит на CPU пирамиду максимумов (mip-пирамиду) и проверяет каждый AABB на mip-уровне, покрывающем не более `4×4` текселей.
- **Опциональные 3D-импосторы (`Impostor.{h,cpp}` + `ImpostorRenderer.{h,cpp}` + `ShaderImpostor.h`)**:
  - Управляются глобально в `ConfigRendimiento::Calidad` (`impostores`, `fraccionImpostor`, `resolucionImpostor`, `vistasImpostor`) и пообъектно через `Model::ModoImpostor` (`Automatico`, `Siempre`, `Nunca`).
  - Запекает ортографические проекции на GPU с прозрачным фоном в два FBO `RGBA8` (альбедо с альфа-каналом + карта нормалей в касательном пространстве), кэширует до `64` атласов LRU по `(malla, firmaMaterial, resolucion, vistas)` и отрисовывает инстансированные цилиндрические билборды из 2 треугольников с динамическим освещением и тенями; при ошибке FBO или зенитных углах автоматически возвращается к исходному 3D-мешу.
- **Динамические меши (`Mesh::revisionGeometria > 0`)**:
  - `Model::habilitarMallaDinamica()` клонирует общий меш с новым `idInstancia` и `revisionGeometria >= 1` без изменения `AssetManager`; динамические меши исключаются из `LoteEstatico`, инстансинга, LOD, кластеров и импосторов, а `MeshRenderer::obtenerGpu` повторно загружает `MeshGPU` и сбрасывает локальные границы при каждом увеличении `revisionGeometria`.

---

## 6. Ландшафт CDLOD, 2D, частицы, 3D SDF Canvas, подсветка, постобработка и телеметрия

- **Ландшафт CDLOD (`Rendering/Terreno/`)**:
  - `QuadtreeTerreno` выбирает видимые узлы на сетке `(2^n + 1)` с `kCeldasGrilla = 32` и геоморфингом Стругара (`kInicioMorph = 0.66f`), отрисовывая отдельные квадранты через диапазоны индексов на одном общем меше `33×33`.
  - `TerrenoRenderer` применяет частичные обновления (`subirRegion`, `subirPinturaRegion`) при редактировании кистями, использует трипланарное текстурирование со стохастическим антитайлингом (`textureGrad`) и освобождает кэши после `120` неиспользуемых кадров.
  - При инстансинге в бэкенде и без освещения по узлам подряд идущие узлы с одинаковым диапазоном индексов (весь узел или тот же квадрант) идут одним инстанцированным вызовом, где `uNodo` и `uMorph` каждой копии лежат в столбцах 0 и 1 атрибутов `7..10`; объединяются только подряд идущие узлы, поэтому порядок растеризации совпадает с порядком выборки. Проход глубины делает то же; без инстансинга узлы рисуются по одному.
- **2D (`SpriteRenderer`, `TilemapRenderer`)**: разделяют шейдер `"sprite"`, сортируются по возрастанию мирового `Z` с включённым альфа-смешиванием и `DepthMask = OFF`. `TilemapRenderer` запекает единый GPU-меш на каждый `id` тайлмапа и перестраивает его только при изменении `revision`. Подряд идущие спрайты с одинаковыми текстурой, фильтром, областью и оттенком (`agruparSpritesContiguos`) рисуются одним инстанцированным вызовом (атрибуты `7..10`, `uInstanciado = 1`), сохраняющим порядок растеризации; без инстансинга — по одному.
- **Частицы (`ParticulasRenderer`)**: один `GpuParticulasBatch` на каждый `const PerfilParticula*`; проход 0 с альфа-смешиванием и сортировкой сзади вперёд по Z в пространстве вида, проход 1 с аддитивным смешиванием (`BlendMode::Additive`) на ориентированных к камере билбордах. Группы строятся по индексам профиля и собственного пути, которые каждая частица хранит в таблицах `SistemaParticulas`, и рисуются в порядке адреса профиля и пути.
- **3D SDF Canvas (`CanvasRenderer3D`, `AtlasFuente`, `GeometriaCanvas`)**: `AtlasFuente` генерирует одноканальный SDF-атлас (ширина `1024 px`, контур `128`) через `stb_truetype` из `NotoSans-Regular.ttf`; `GeometriaCanvas` объединяет смежные фрагменты (`Color`, `Imagen`, `Texto`) в квады на `PlanoCanvas`, отрисовываемые шейдером `"ui3d"` (`fwidth` smoothstep в точке `0.5`).
- **Подсветка выделения (`ResaltadoSeleccion` + `SceneRendererResaltado.cpp`)**: 3 прохода во вспомогательных буферах (`resaltado_silueta`/`resaltado_silueta2d` → горизонтальный `resaltado_distancia` → вертикальный `resaltado_borde` с видимым внешним ореолом и диагональной штриховкой для перекрытых частей объекта).
- **Постобработка (`PasadaEfectos` + `EfectosPantalla` + `ResolucionEfectos` + `ReflexionUniforms`)**:
  - Разрешает компоненты `EfectoPantalla` (по объёму `Zona` с `distanciaMezcla` или по `Camara`, с дедупликацией по приоритету/интенсивности) и добавляет динамические эффекты из скриптов (`EfectosPantalla::global()`).
  - Проверяет изменения файлов `.frag`/`.glsl` каждые `500 ms` и автоматически рефлексирует пользовательские `uniform`-переменные (`float`, `vec2`, `vec3`, `vec4`, `ColorRGBA`, `sampler2D`).
  - Выполняет цепочку в режиме пинг-понг через `intermedia_[0/1]` в итоговый буфер назначения.
- **Предпросмотр материалов (`PreviewMaterial`)**: до `16` render target размером `128×128` с собственным `MeshRenderer` и сферой `Primitivas3D::esferaUV(24, 32, 1.0f)`.
- **Телеметрия (`EstadisticasCuadro`)**: скользящее окно на `60` кадров в `Rendering::Estadisticas::global()`, разделяющее проходы сцены (`abrirPasadaEscena`) от предпросмотров/мастерских (`llamadasDibujoOtros`), включая `lotesEstaticos`, `objetosEnLoteEstatico`, `impostoresDibujados`, `impostoresHorneados`, `instancias`, `clusteres`, `descartados[4]`, `mapasSombra`, `mapasSombraReutilizados`, `mapasSombraEstaticosReutilizados`, `msDibujo`, `msFisica` и `msCuadro`.
