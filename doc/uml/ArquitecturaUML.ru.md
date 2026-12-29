# Архитектура UML — FunshiEngineOpenGL

[Español](ArquitecturaUML.md) · [English](ArquitecturaUML.en.md) · [Português](ArquitecturaUML.pt.md) · **Русский** · [Deutsch](ArquitecturaUML.de.md) · [日本語](ArquitecturaUML.ja.md)

Комплексная техническая документация в формате UML (Mermaid) реальной архитектуры исходного кода `FunshiEngineGL` (`FunshiEngineGL/src/`).

---

## Оглавление документации UML

| Документ | Пошаговое техническое покрытие |
|---|---|
| [ArquitecturaUML.ru.md](ArquitecturaUML.ru.md) | Глобальные слои, точки входа, полная карта 41 модуля, зависимости и паттерны проектирования |
| [DiagramaClases.ru.md](DiagramaClases.ru.md) | Полные диаграммы классов UML по подсистемам (интерфейсы, наследование, композиция, владение) |
| [FlujoArranqueYBucle.ru.md](FlujoArranqueYBucle.ru.md) | Последовательность запуска и завершения (Редактор, Desktop Runtime и Android), покадровый цикл, конечный автомат состояний, ввод, GUI/MVP, `EditorEventBus`, локализация и `Comandos` |
| [PipelineRenderizado.ru.md](PipelineRenderizado.ru.md) | Графический бэкенд OpenGL 3.3/4.3/GLES3, шейдеры (18 программ и 3 фрагмента), точный порядок проходов кадра, тени, отсечение/LOD/кластеры/инстансинг/`LoteEstatico`/Hi-Z, ландшафт CDLOD, 2D, частицы, 3D SDF Canvas и постобработка |
| [EscenaFisicaAudioAnimacion.ru.md](EscenaFisicaAudioAnimacion.ru.md) | `Entity`/`GameObject`/`SceneRegistry`, каталог из 38 компонентов, бинарная сериализация v2 (`FOB2`), `SceneAssets.json`, `Prefab` v3, `GameScene::update`, Bullet + сенсоры + слои, 2D/Transform/скелетная анимация, `NavGrid2D`, частицы, аудио/музыка и нативный/3D/Kotlin UI |
| [ScriptingEventosYExtension.ru.md](ScriptingEventosYExtension.ru.md) | `ScriptRuntime`, ABI v0.0.44 (`ApiScriptGameObject` v18 и `ScriptServices` v32), рефлексия, бэкенды C++/Java/Kotlin/Rust, транзитивный кэш `#include`, `EventosScript`, `DatosPartida`, `Hilos`/`TareasScript`, моды `.fmod`, сеть UDP (`Red`) и `WebUI` (CEF/Android) |
| [PersistenciaHerramientasYExportacion.ru.md](PersistenciaHerramientasYExportacion.ru.md) | `AssetManager`/`TextureManager`, `FileManager`/`Proceso`/наблюдатели, `EditorConfig`/`ConfigPersistence`/`ConfigRendimiento`/`ProjectPaths`, `GestorDeProyectos`, `ControlVersiones` (Git), UDP-канал `Control`, `Inspeccion` (`IApiEscena`), PTY `Terminal`, `Exportador` Desktop/Android, `Toolchains` и `Diagnosticos` |

---

## 1. Многослойная архитектура и точки входа

Движок собирается в центральную библиотеку (`funshi_engine`), используемую тремя различными точками входа в зависимости от целевой сборки:

- **Настольный редактор**: `src/main.cpp` (`MainArranque.cpp`, `MainGUI.cpp`, `MainBucle.cpp`).
- **Экспортированная настольная игра**: `src/Runtime/main_juego.cpp` (`BUILD_RUNTIME=ON`, без `GUIManager` и панелей редактирования).
- **Экспортированная игра для Android**: `src/Runtime/Android/MainAndroid.cpp` (`FUNSHI_GLES3=ON`, поверх `GameActivity`, EGL и `NucleoRuntimeJuego`).

```mermaid
graph TD
    subgraph ENTRADA ["Точки входа"]
        E_ED["Desktop Редактор: main.cpp + MainArranque / MainGUI / MainBucle"]
        E_RT["Desktop Runtime: Runtime/main_juego.cpp"]
        E_AN["Android Runtime: Runtime/Android/MainAndroid.cpp + NucleoRuntimeJuego"]
    end

    subgraph ORQ ["Оркестрация приложения и состояния"]
        ASM["States: ApplicationStateMachine + OrquestadorEstadoGUI"]
        GP["Proyectos: GestorDeProyectos + LayoutInterfazProyecto"]
        EC["Configuracion: EditorConfig + ConfigPersistence + ConfigRendimiento + ProjectPaths"]
        INP["Input: EditorInput + InputScripts + MapaAccionesJuego"]
        CTL["Control: PuenteControlEditor + AccionesControlEditor"]
        INS["Inspeccion: InspeccionEscena (IApiEscena)"]
    end

    subgraph INTERFAZ ["Слой представления редактора"]
        GM["GUIManager + EditorEventBus"]
        MENU["GUI/MenusGUI (MVP): MenuGUI + StartMenuPresenter + MenuModel + MenuView"]
        PAN["GUI/*: DockSpaceInterface, SceneSelectedInterface, SettingsObjectInterface, ContentFolderInterface, TerminalInterface, Workspaces"]
        LOC["Localizacion: Textos.inc + Localizacion"]
    end

    subgraph DOMINIO ["Домен сцены и симуляции"]
        GS["Scenes: GameScene + SceneRegistry + EditorController + SceneSerializer + EventBus"]
        ENT["Entity + Objetos: Entity, GameObject, CatalogoComponentes (38), Prefab"]
        CMD["Comandos: GestorComandos + 16 конкретных IComando"]
        ANI["Animacion: MaquinaEstadosAnimacion, EvaluadorEsqueleto, ClipAnimacion"]
        NAV["Navegacion: NavGrid2D"]
        PAR["Particulas: SistemaParticulas + PerfilParticula"]
        UI["UI: LienzoUI + SistemaUI + LayoutCanvas + MotorInterfazKotlin"]
    end

    subgraph SUBSISTEMAS ["Технические подсистемы и фасады"]
        REN["Rendering + Iluminacion: SceneRenderer, MeshRenderer, LoteEstatico, PasadaSombras, TerrenoRenderer, PasadaEfectos, GestorShaders"]
        FIS["Fisicas: PhysicsEngine + BulletPhysicsAdapter + DetectorColisionesSinCuerpo"]
        AUD["Audio: AudioEngine + GestorMusica"]
        SCR["Behaviour + Hilos: ScriptRuntime, EventosScript, DatosPartida, MotorHilos, TareasScript"]
        MOD["Mods: GestorMods + CargadorMods + RegistroPanelesMods"]
        WEB["WebUI: WebUIRuntime + VistasWebUI + EstadoInterfaces"]
        RED["Red: SocketUdp + SesionRed + RedScripts"]
        ASS["Assets: AssetManager + TextureManager + Tileset"]
        EXP["Exportador + Toolchains: GameExporter + ExportadorAndroid + GestorToolchains"]
        FS["FileManager + GestorDeArchivos + ControlVersiones + Terminal"]
    end

    subgraph DRIVERS ["Конкретные бэкенды (Strategy) и базовый слой"]
        OGL["OpenGL3Backend (GL 3.3/4.3 Core / GLES 3.0) + GLFuncs + Ventana"]
        BUL["Bullet Physics (btDiscreteDynamicsWorld)"]
        MA["MiniAudioBackend / NullAudioBackend"]
        SB["BackendCpp / BackendJava / BackendKotlin / BackendRust"]
        CEF["BackendCefWebUI / BackendAndroidWebView / BackendNullWebUI"]
        BASE["Estructuras + ExcepcionesCPP + Matematicas + Herramientas + Diagnosticos"]
    end

    E_ED --> ORQ
    E_ED --> INTERFAZ
    E_RT --> ORQ
    E_AN --> ORQ

    ORQ --> DOMINIO
    INTERFAZ --> DOMINIO
    CTL --> ORQ
    INS --> DOMINIO

    DOMINIO --> SUBSISTEMAS
    INTERFAZ --> FS
    INTERFAZ --> MOD
    INTERFAZ --> EXP

    REN --> OGL
    FIS --> BUL
    AUD --> MA
    SCR --> SB
    WEB --> CEF
    SUBSISTEMAS --> BASE
    DOMINIO --> BASE
```

---

## 2. Полная карта модулей (`FunshiEngineGL/src/`)

Дерево исходного кода организовано в 41 функциональный каталог плюс корневые единицы приложения:

| Модуль | Путь в `FunshiEngineGL/src/` | Основная ответственность |
|---|---|---|
| Корень приложения | `main.cpp`, `MainArranque.cpp`, `MainGUI.cpp`, `MainBucle.cpp`, `MainDetalle.h`, `Ventana.*`, `EngineTime.*` | Корень композиции редактора, контекст GLFW/OpenGL 4.3→3.3 Core, часы `Time`, жизненный цикл и упорядоченное завершение |
| `Animacion` | `Animacion/` | Скелет (`DatosEsqueleto`), `EvaluadorEsqueleto`, `ClipAnimacion`, `GrafoAnimacion` и `MaquinaEstadosAnimacion` (чистый CPU) |
| `Assets` | `Assets/{Imagenes,Mallas,Tiles,Tipos}` | Кэши Flyweight (`AssetManager`, `TextureManager`), `Mesh`, `Image`, `AssimpMeshLoader`, `StbImageLoader`, `LienzoSprite`, `Tileset`, `TiposArchivo` |
| `Audio` | `Audio/` | Многопоточный фасад `AudioEngine` с очередью команд, `MiniAudioBackend` (декодированные SFX + 3D + потоковое воспроизведение), `NullAudioBackend`, `GestorMusica` |
| `Behaviour` | `Behaviour/{Backends,Reflection}` | `ScriptRuntime`, `IScriptBehaviour`, ABI `ApiScriptGameObject` v18 / `ScriptServices` v32 (`v0.0.44`), рефлексия, `EventosScript`, `DatosPartida`, `ManifiestoScriptsPrecompilados` и 4 бэкенда (C++/Java/Kotlin/Rust) |
| `Comandos` | `Comandos/{Componentes,Objetos,Terreno,Tilemap,Transform}` | Паттерн Command (`IComando`, `GestorComandos`, `ComandoAgrupado`) и 16 конкретных отменяемых команд |
| `Configuracion` | `Configuracion/{Proyecto}` | `EditorConfig`, `ConfigPersistence` (атомарная запись + трёхстороннее слияние), `ConfigRendimiento`, `ProjectPaths`, `ProjectManager`, `ArchivoProyecto` (`.fnep`), `RegistroProyectos`, `ImportarProyecto`, `Apariencia`, `AtajosTecladoEditor` |
| `Control` | `Control/` | Локальный UDP-канал (`127.0.0.1`) автоматизации (`PuenteControlEditor`, `ProtocoloControl` v1, `AccionesControlEditor`, `EstadisticasControl`) |
| `ControlVersiones` | `ControlVersiones/` | Интеграция Git/GitHub без вызова shell (`GitProyecto`, асинхронный `ServicioGit`) |
| `Diagnosticos` | `Diagnosticos/` | `RegistroDiagnosticos` (кольцевой буфер на 2000 событий, сохранение в JSONL по проекту/глобально, дедупликация по ключу) |
| `Entity` | `Entity/` | Базовый класс `Entity` (владение компонентами, иерархия, кэш глобального `Transform`, `SocketHueso`, сериализация v2 `FOB2`) |
| `Estructuras` | `Estructuras/{ListasEnlazadas,MetodosDeOrdenamiento,Nodos,Position,Trees}` | Обобщённые header-only контейнеры (`ListaDE`, `PriorityListaDE`, `ListMergeSort`, `ArbolEnlazado`, `ArbolBinarioEnlazado`, `MinHeap`, `MaxHeap`) |
| `Events` | `Events/` | Шины pub/sub с токенами и защитой от реентерабельности (`EventBus` сцены с `ObjetoHandle` и `EditorEventBus` для GUI с 15 событиями) |
| `ExcepcionesCPP` | `ExcepcionesCPP/{ExcepcionesEstructuras}` | `Throwable`, `RuntimeException` (с нативным backtrace), `InvalidOperationException`, `InvalidPositionException`, `EmptyTreeException`, `EmptyListException` |
| `Exportador` | `Exportador/` | Автономный экспорт для Linux/Windows (`GameExporter`, `ImportacionesPE`, `DescubrimientoScripts`, `ExportarEscenas`, `IconoYFirmaExportacion`, `EstadoExportacion`) и Android (`ExportadorAndroid`) |
| `FileManager` | `FileManager/{Drop,Portapapeles,Procesos}` | Фасад `FileManager`, `FileSelection`, `FileSystemWatcher` (`inotify`/опрос), `ReceptorDropGlfw`, `PortapapelesSistema`, `Proceso` (без shell) |
| `Fisicas` | `Fisicas/` | `PhysicsEngine` (Facade), `IPhysicsBackend`, `BulletPhysicsAdapter`, `FiltroCapasFisica`, `DetectorColisionesSinCuerpo`, `CascoConvexo`, `FormaFisicaTerreno` |
| `GestorDeArchivos` | `GestorDeArchivos/` | Модель дерева файлов (`File`, `Carpeta`, `GestorDeArchivos`) и бинарные потоки (`Binario`) |
| `GUI` | `GUI/*` (20 подкаталогов) | `GeneralUserInterface`, `WindowNames`, `DockSpaceInterface`, `MenusGUI` (MVP), `ObjetosGUI` (42 панели `Settings*`), `SceneGUI`, `FileManagerGUI`, `EditorTexto`, `Terminal`, `ModsGUI`, `EfectosGUI`, `Escenas`, `EspaciosTrabajo` (4 рабочих пространства), `Estadisticas`, `Estado`, `Export`, `Navegacion`, `SimuladorMovil`, `Tema`, `Widgets` |
| `GUIManager` | `GUIManager/` | Фабрика и центральный реестр окон редактора, владелец `EditorEventBus`, `FileManager` и сервисов перетаскивания/буфера обмена |
| `Herramientas` | `Herramientas/{IconosGUI,TreeGUI}` | `LimitesSerializacion`, `MaterialPresets`, `PathUtils`, `TypeUtils` (`nombreSimpleTipo`), `TreeIG`, `IconosGUI`, `CatalogoIconos` |
| `Hilos` | `Hilos/` | Привязка к главному потоку (`HiloActual`), пул рабочих потоков (`MotorHilos`) и задачи с привязкой к владельцу скрипта (`TareasScript`) |
| `Iluminacion` | `Iluminacion/` | Сбор источников света (`LightSystem`), выборка по влиянию (`SeleccionLuces`, топ-8 на вызов отрисовки) и матрицы теней (`MatrizLuz`) |
| `ImGui` | `ImGui/` | Встроенный Dear ImGui с бэкендами `imgui_impl_glfw` и `imgui_impl_opengl3` |
| `Input` | `Input/{Acciones}` | `EditorInput`, `IEstadoInterfaz`, `EstadoOrbita`, `AtajosEditor`, `InputScripts`, `MapaAccionesJuego` (`InputActions.json`) |
| `Inspeccion` | `Inspeccion/` | Headless API инспекции и отменяемых изменений (`IApiEscena` v1, `InspeccionEscena`, `CatalogoPropiedades` для 28 компонентов, `TextoValor`) |
| `Localizacion` | `Localizacion/` | Позиционная таблица `Textos.inc` (6 языков × 962 записи = 5772 строки) с поиском за O(1) и `static_assert` на этапе компиляции |
| `Matematicas` | `Matematicas/` | `StructVec3.h` (header-only `vec3` и `vec2`, совместимые с C++-скриптами) |
| `Mods` | `Mods/{Api,Carga,Formato}` | Система нативных модов `.fmod` (`ApiMod` v2, `ManifiestoMod`, `LectorZip` с защитой от zip-slip, `GestorMods` с топологической сортировкой Кана, `CargadorMods`, `RegistroPanelesMods`) |
| `Navegacion` | `Navegacion/` | `NavGrid2D` (запекание 2.5D-сетки рейкастами, стоимости границ, A* в 8 направлениях, сглаживание string-pulling) |
| `Objetos` | `Objetos/{Componentes/*}` | `GameObject`, `ObjetoHandle`, `SimpleObject`, `ObjetoEscena`, `GameObjectFactory`, `ClonadorObjetos`, `PortapapelesComponente`, `Prefab`, `PrefabLibrary`, `TagRegistry`, `CatalogoComponentes` (38 дескрипторов) и компоненты в 12 категориях |
| `Particulas` | `Particulas/{Perfil}` | Детерминированная `SistemaParticulas` (чистый CPU), `Particula`, `ParametrosEmisor`, `ParticulasBuilder`, `PerfilParticula`, `LectorPerfil`, `EscritorPerfil` |
| `Proyectos` | `Proyectos/` | `GestorDeProyectos` (жизненный цикл активного проекта и мультисценовость), `LayoutInterfazProyecto` (`imgui.ini`), `VigilanteArchivosMemory` |
| `Red` | `Red/` | Неблокирующий `SocketUdp`, `ProtocoloRed` v3 (`"FNSH"`, SipHash-2-4), `SesionRed` (двухшаговое рукопожатие + надёжная доставка + RTT/потери), `RedScripts` (фрагментация, асинхронный DNS, синхронизация сцен) |
| `Rendering` | `Rendering/*` (15 подкаталогов) | `Backend`, `Cielo`, `Efectos`, `Escena` (`SceneRenderer`, `LoteEstatico`, `OclusionHiZ`, `DescarteObjetos`, `OrdenDibujo`, `RenderTarget`), `Estadisticas`, `Lineas`, `LuzHorneada` (`xatlas`), `Mallas` (`MeshRenderer`, `Clusteres`, `NivelesDetalle`), `Preview`, `Render2D`, `Shaders`, `Sombras`, `Terreno` (CDLOD), `Texturas`, `UI` (`AtlasFuente`, `CanvasRenderer3D`) |
| `Runtime` | `Runtime/{Android}` | `NucleoRuntimeJuego`, автономные точки входа для настольных ОС (`main_juego.cpp`) и Android (`MainAndroid.cpp`, `GestorAssetsAndroid`) |
| `Scenes` | `Scenes/{Editor,Indice,Juego,Registro,Serializacion}` | `GameScene`, `SceneRegistry`, `EditorController`, `GizmoController`, `RastreadorCambiosEscena`, `VigilanteEscenaExterna`, `SceneSerializer`, `ManifiestoAssets`, `RutasReescritura`, `CatalogoEscenasJuego`, `CambioEscenaJuego`, `CompiladorScriptsEscena`, `GestorCamarasEscena`, `CapaInterfazJuego`, `Canvas3D`, `RecolectorCanvas` |
| `States` | `States/` | `ApplicationStateMachine` (`MainMenu`, `Editing`, `Debugging`, `Playing`, `Exiting`) и `OrquestadorEstadoGUI` |
| `Terminal` | `Terminal/` | `TerminalSession` (ConPTY в Windows / `openpty`+`fork` в POSIX) и `TerminalEmulator` (эмулятор VT/ANSI/256/RGB/DEC-2026) |
| `Toolchains` | `Toolchains/` | `CatalogoToolchains`, `GestorToolchains` (обнаружение, параллельная установка, ADB, эмулятор, scrcpy) |
| `UI` | `UI/{KotlinUI}` | Нативный UI-движок на чистом CPU (`LienzoUI`, `SistemaUI`, `LayoutCanvas`, `EdicionRectUI`) и JVM-связка `MotorInterfazKotlin` |
| `WebUI` | `WebUI/` | `WebUIRuntime`, `IWebUIBackend`, `BackendCefWebUI` (C++20 pimpl + OSR), `BackendAndroidWebView`, `BackendNullWebUI`, `VistasWebUI`, `EstadoInterfaces` |

---

## 3. Граф зависимостей между подсистемами и контракты Strategy

```mermaid
classDiagram
    class IRenderBackend {
        <<interface>>
        +init() bool
        +createMesh(data) Handle
        +drawMesh(mesh, first, count)
        +drawMeshInstanced(mesh, models, count, first, idxCount)
        +createRenderTarget(w, h) Handle
        +createDepthTarget(res) Handle
        +drawFullscreenTriangle()
    }
    class IPhysicsBackend {
        <<interface>>
        +stepSimulation(dt)
        +addRigidBody(body)
        +removeRigidBody(body)
        +tomarEventosContacto() vector~EventoContacto~
        +raycast(ox, oy, oz, dx, dy, dz, alcance) ResultadoRaycast
    }
    class IAudioBackend {
        <<interface>>
        +iniciar() bool
        +reproducirArchivo(ruta, vol, bucle, pos) int
        +detener(id)
        +despachar(dt)
        +backendMusica() IMusicaBackend*
    }
    class IMusicaBackend {
        <<interface>>
        +abrirPista(ruta) int
        +reproducirPista(id, vol, bucle)
        +volumenPista(id, vol)
        +estadoPista(id) EstadoPista
    }
    class BackendScript {
        <<abstract>>
        +lenguaje() const char*
        +compilarYCargar(fuente, clase, salida, error) bool
        +descargar(c)
        +llamarInicio(c, owner)
        +llamarActualizar(c, owner, dt)
    }
    class IWebUIBackend {
        <<interface>>
        +ejecutarSubproceso(argc, argv) int
        +inicializar(argc, argv) bool
        +bombear()
        +cargar(vista, ruta, w, h) bool
        +render(vista) Handle
    }
    class IMeshLoader {
        <<interface>>
        +load(path) shared_ptr~Mesh~
    }
    class ITextureLoader {
        <<interface>>
        +load(path) shared_ptr~Image~
    }
    class IEstadoInterfaz {
        <<interface>>
        +capturaTeclado() bool
        +capturaMouse() bool
    }
    class IServicioDrop {
        <<interface>>
        +drenar() vector~string~
    }
    class IServicioPortapapeles {
        <<interface>>
        +leerArchivos() vector~string~
    }
    class IResolutorMateriales {
        <<interface>>
        +resolver(contexto, region) const IMaterial*
    }
    class IPreviewMaterial {
        <<interface>>
        +renderizar(clave, material)
        +descriptorTextura(clave) uint64_t
    }
    class IComando {
        <<interface>>
        +ejecutar()
        +deshacer()
        +descripcion() string
    }
    class IApiEscena {
        <<interface>>
        +listarObjetos(filtro) vector~VistaObjeto~
        +asignarVariable(id, comp, var, val, err) bool
    }

    IRenderBackend <|.. OpenGL3Backend
    IPhysicsBackend <|.. BulletPhysicsAdapter
    IAudioBackend <|.. MiniAudioBackend
    IAudioBackend <|.. NullAudioBackend
    IMusicaBackend <|.. MiniAudioBackend
    IMusicaBackend <|.. NullAudioBackend
    BackendScript <|-- BackendCpp
    BackendScript <|-- BackendJava
    BackendScript <|-- BackendKotlin
    BackendScript <|-- BackendRust
    IWebUIBackend <|.. BackendCefWebUI
    IWebUIBackend <|.. BackendAndroidWebView
    IWebUIBackend <|.. BackendNullWebUI
    IMeshLoader <|.. AssimpMeshLoader
    ITextureLoader <|.. StbImageLoader
    IEstadoInterfaz <|.. EstadoInterfazImGui
    IServicioDrop <|.. ReceptorDropGlfw
    IServicioPortapapeles <|.. PortapapelesSistema
    IResolutorMateriales <|.. ResolvedorMateriales
    IPreviewMaterial <|.. PreviewMaterial
    IApiEscena <|.. InspeccionEscena
```

---

## 4. Внешние зависимости и встроенные библиотеки

```mermaid
graph LR
    MOTOR["libfunshi_engine (C++17)"]

    subgraph INTERNAS ["Внутренние библиотеки проекта"]
        DIAG["funshi_diagnostics_core"]
        PROJ["funshi_project_core"]
        LOC["funshi_localizacion"]
        FASS["External/FunshiEngineAssets"]
        FESC["External/FunshiEngineSceneSerialization"]
    end

    subgraph GRAFICOS ["Графика, окна и геометрия"]
        GL["OpenGL 3.3 / 4.3 Core (Desktop) · OpenGL ES 3.0 (Android)"]
        GLFW["GLFW 3 (Desktop) / GameActivity + EGL (Android)"]
        IMGUI["Dear ImGui + ImGuizmo + ImGuiColorTextEdit"]
        GLM["GLM"]
        ASSIMP["Assimp (USE_ASSIMP)"]
        MESHOPT["meshoptimizer (LOD + Clusteres)"]
        XATLAS["xatlas (UvLightmap UV2)"]
        STB["stb_image + stb_truetype"]
    end

    subgraph SIM ["Симуляция, аудио и утилиты"]
        BULLET["Bullet Physics (Dynamics, Collision, LinearMath)"]
        MINIAUDIO["miniaudio (SFX + Streaming + 3D + AAudio)"]
        JSON["nlohmann/json"]
        MINIZ["miniz 3.0.2 (ZIP .fmod + PNG encoder)"]
    end

    subgraph OPC ["Опции компиляции"]
        JDK["JDK 17+ / JNI (FUNSHI_JAVA)"]
        KOT["kotlinc + kotlin-stdlib.jar"]
        RUST["rustc (cdylib + rlib)"]
        CEF["CEF 154 Chromium OSR (FUNSHI_WEBUI + FUNSHI_CEF, C++20)"]
    end

    MOTOR --> INTERNAS
    MOTOR --> GRAFICOS
    MOTOR --> SIM
    MOTOR -.-> OPC
```

---

## 5. Каталог паттернов проектирования и технических контрактов

| Паттерн | Классы и интерфейсы в коде | Техническое назначение |
|---|---|---|
| **Strategy** | `IRenderBackend`, `IPhysicsBackend`, `IAudioBackend`, `IMusicaBackend`, `BackendScript`, `IWebUIBackend`, `IMeshLoader`, `ITextureLoader`, `IEstadoInterfaz`, `IServicioDrop`, `IServicioPortapapeles`, `IResolutorMateriales` | Замена реальных реализаций headless-дублями в тестах и изоляция платформенных API |
| **Facade** | `GameScene`, `PhysicsEngine`, `AudioEngine`, `GUIManager`, `MenuGUI`, `FileManager`, `EditorConfig`, `GestorDeProyectos`, `WebUIRuntime`, `ScriptRuntime` | Стабильная точка входа, скрывающая внутреннюю композицию, потоки и сторонние зависимости |
| **Command** | `IComando`, `GestorComandos` (лимит 50), `ComandoAgrupado`, 16 конкретных команд в `Comandos/` и `CambioPanel::ComandoFuncion` | Сквозная отмена/повтор (Undo/Redo), безопасное разрешение объектов по ID и паритет GUI ↔ `IApiEscena` |
| **Observer / Pub-Sub** | `EventBus` (сцена, `ObjetoHandle`), `EditorEventBus` (GUI, 15 типов), `EventosScript` (скрипты), `AvisosEscenaScript`, `DatosPartida::suscribirCambio` | Слабосвязанный обмен сообщениями с копированием снимка подписчиков и лимитом рекурсии (`16`) |
| **State** | `ApplicationStateMachine` + `OrquestadorEstadoGUI`, `EstadoExportacion`, `MaquinaEstadosAnimacion`, `TerminalEmulator::Estado` | Явные переходы, не зависящие от GUI и проверяемые в модульных тестах |
| **MVP** | `GUI/MenusGUI/`: `MenuModel` (чистая) ← `StartMenuPresenter` / `MenuView` ← `MenuGUI` | Логика стартового меню, отделённая от ImGui/GLFW |
| **Flyweight / Cache** | `AssetManager`, `TextureManager`, `GestorShaders`, `PrefabLibrary`, `CacheLotesEstaticos`, `CacheSombras`, `CacheArtefactosCpp` | Повторное использование тяжёлых ресурсов в CPU/GPU/на диске с инвалидацией по сигнатуре или `revision` |
| **Factory + Registry** | `CatalogoComponentes` (38 дескрипторов), `ComponentFactory`, `GameObjectFactory`, `CatalogoPropiedades` (28 компонентов) | Создание, проверка предусловий, иконки и панели, управляемые единой таблицей |
| **Pimpl** | `AudioEngine::Impl`, `MiniAudioBackend::Impl`, `TerminalSession::Impl`, `EstadoInterfaces::Impl`, `BackendCefImpl` | Изоляция тяжёлых заголовков или C++20 (`miniaudio`, `CEF`, `Win32`/`ConPTY`) |
| **RAII** | `MeshGPU`, `TextureGL`, `LineBatch`, `RenderTarget`, `ShaderProgram`, `LectorZip`, `GuardCargaLote`, `TareasScript::DuenoEnCurso`, `CronometroEstadisticas` | Детерминированное освобождение GPU-ресурсов, дескрипторов и временных состояний |
| **POD C-ABI Append-Only** | `MotorScript::ApiScriptGameObject` (v18), `MotorScript::ScriptServices` (v32), `FunshiMods::ApiModServicios` (v2, `version` по смещению 0) | Стабильная бинарная граница между движком и динамическими библиотеками скриптов или модов |
| **Template Method** | `Entity::serializeEntity`/`deserializeEntity` → `serializeLocalAtributes`/`deserializeLocalAtributes`; `Component::saveComponent`/`loadComponent` → `serializeComponent`/`deserializeComponent` | Единый бинарный формат с делегированием только специфической полезной нагрузки каждого подкласса |
