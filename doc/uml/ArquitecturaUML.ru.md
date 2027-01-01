# Архитектура UML — FunshiEngineOpenGL

[Español](ArquitecturaUML.md) · [English](ArquitecturaUML.en.md) · [Português](ArquitecturaUML.pt.md) · **Русский** · [Deutsch](ArquitecturaUML.de.md) · [日本語](ArquitecturaUML.ja.md)

Архитектура `FunshiEngineGL/src/` в диаграммах Mermaid.

---

## Оглавление документации UML

| Документ | Пошаговое техническое покрытие |
|---|---|
| [ArquitecturaUML.ru.md](ArquitecturaUML.ru.md) | Глобальные слои, точки входа, сборка, карта 41 модуля верхнего уровня (включая `ImGui/`, сторонний код), контракты Strategy, зависимости и паттерны проектирования |
| [DiagramaClases.ru.md](DiagramaClases.ru.md) | Полные диаграммы классов UML по подсистемам (интерфейсы, наследование, композиция, владение) |
| [FlujoArranqueYBucle.ru.md](FlujoArranqueYBucle.ru.md) | Последовательность запуска и завершения (Редактор, Desktop Runtime и Android), покадровый цикл, конечный автомат состояний, ввод, GUI/MVP, `EditorEventBus`, локализация и `Comandos` |
| [PipelineRenderizado.ru.md](PipelineRenderizado.ru.md) | Графический бэкенд OpenGL 3.3/4.3/GLES3, шейдеры (21 программа и 3 фрагмента), точный порядок проходов кадра, тени, отсечение/LOD/кластеры/инстансинг/`LoteEstatico`/Hi-Z, ландшафт CDLOD, 2D, частицы, 3D SDF Canvas и постобработка |
| [EscenaFisicaAudioAnimacion.ru.md](EscenaFisicaAudioAnimacion.ru.md) | `Entity`/`GameObject`/`SceneRegistry`, каталог из 42 компонентов, бинарная сериализация v2 (`FOB2`), `SceneAssets.json`, `Prefab` v3, `GameScene::update`, Bullet + сенсоры + слои, 2D/Transform/скелетная анимация, `NavGrid2D`, частицы, аудио/музыка и нативный/3D/Kotlin UI |
| [ScriptingEventosYExtension.ru.md](ScriptingEventosYExtension.ru.md) | `ScriptRuntime`, ABI v0.0.45 (`ApiScriptGameObject` v19 и `ScriptServices` v32), рефлексия, бэкенды C++/Java/Kotlin/Rust, транзитивный кэш `#include`, `EventosScript`, `DatosPartida`, `Hilos`/`TareasScript`, моды `.fmod`, сеть UDP (`Red`) и `WebUI` (CEF/Android) |
| [PersistenciaHerramientasYExportacion.ru.md](PersistenciaHerramientasYExportacion.ru.md) | `AssetManager`/`TextureManager`, `FileManager`/`Proceso`/наблюдатели, `EditorConfig`/`ConfigPersistence`/`ConfigRendimiento`/`ProjectPaths`, `GestorDeProyectos`, `ControlVersiones` (Git), UDP-канал `Control`, `Inspeccion` (`IApiEscena`), PTY `Terminal`, `Exportador` Desktop/Android, `Toolchains` и `Diagnosticos` |

Справочник API (каждый класс, struct, enum и функция из `FunshiEngineGL/src/`, по модулям): [doc/api/README.ru.md](../api/README.ru.md).

---

## 1. Многослойная архитектура и точки входа

Движок собирается в центральную библиотеку (`funshi_engine`), используемую тремя различными точками входа в зависимости от целевой сборки:

- **Настольный редактор**: `src/main.cpp` (`MainArranque.cpp`, `MainGUI.cpp`, `MainBucle.cpp`).
- **Экспортированная настольная игра**: `src/Runtime/main_juego.cpp` (`BUILD_RUNTIME=ON`, без `GUIManager` и панелей редактирования).
- **Экспортированная игра для Android**: `src/Runtime/Android/MainAndroid.cpp` (`FUNSHI_GLES3=ON`, поверх `GameActivity`, EGL и `NucleoRuntimeJuego`).

```mermaid
flowchart TD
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
        ENT["Entity + Objetos: Entity, GameObject, CatalogoComponentes (42), Prefab"]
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

### Сборка (`FunshiEngineGL/CMakeLists.txt`)

- **Согласованный class-key**: если компилятор это поддерживает, добавляется `-Werror=mismatched-tags` (GCC/Clang) или `/we4099` (MSVC); предварительное объявление с class-key (`class`/`struct`), отличным от class-key определения, является ошибкой компиляции.
- **`runtime-compile-check`**: библиотека `OBJECT` с `src/Runtime/main_juego.cpp`, связанная с `funshi_engine` и `glfw` (только при `NOT BUILD_RUNTIME AND NOT ANDROID`); при каждой сборке редактора компилирует точку входа экспортируемой игры без её компоновки.
- **Заголовки, генерируемые для каждой конфигурации**: `file(GENERATE)` записывает `generated/$<CONFIG>/RutasPluginsMods.h` с путями `$<TARGET_FILE:...>` плагинов `mods-test-plugin-*` по одному разу для каждой конфигурации генератора, а `mods-tests` добавляет в свои пути включения каталог своей конфигурации.

---

## 2. Полная карта модулей (`FunshiEngineGL/src/`)

Дерево исходного кода организовано в 41 функциональный каталог плюс корневые единицы приложения:

| Модуль | Путь в `FunshiEngineGL/src/` | Основная ответственность |
|---|---|---|
| Корень приложения | `main.cpp`, `MainArranque.cpp`, `MainGUI.cpp`, `MainBucle.cpp`, `MainDetalle.h`, `Ventana.*`, `EngineTime.*` | Корень композиции редактора, контекст GLFW/OpenGL 4.3→3.3 Core, часы `Time`, жизненный цикл и упорядоченное завершение |
| `Animacion` | `Animacion/` | Скелет (`DatosEsqueleto` с `Hueso`, `NodoEsqueleto`, `ClipEsqueletico` и `CanalHueso`), `EvaluadorEsqueleto`, `ClipAnimacion`, `GrafoAnimacion` (`ParametroAnimacion`, `EstadoAnimacion`, `TransicionAnimacion`, `CondicionTransicionAnim`) и `MaquinaEstadosAnimacion` (чистый CPU) |
| `Assets` | `Assets/{Imagenes,Mallas,Tiles,Tipos}` | Кэши Flyweight (`AssetManager`, `TextureManager`), `Mesh`, `Image`, `AssimpMeshLoader`, `StbImageLoader`, `LienzoSprite`, `Tileset`, `TiposArchivo` |
| `Audio` | `Audio/` | Многопоточный фасад `AudioEngine` с очередью команд, `MiniAudioBackend` (декодированные SFX + 3D + потоковое воспроизведение), `NullAudioBackend`, `GestorMusica` |
| `Behaviour` | `Behaviour/{Backends,Reflection}` | `ScriptRuntime`, `IScriptBehaviour`, ABI `ApiScriptGameObject` v19 / `ScriptServices` v32 (`v0.0.45`), рефлексия, `EventosScript`, `DatosPartida`, `ManifiestoScriptsPrecompilados` и 4 бэкенда (C++/Java/Kotlin/Rust) |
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
| `GUI` | `GUI/*` (18 подкаталогов, а также `GeneralUserInterface.{h,cpp}` и `WindowNames.{h,cpp}`) | Базовый класс `GeneralUserInterface`, заголовки `WindowNames` и подкаталоги `DockSpaceGUI` (`DockSpaceInterface`), `MenusGUI` (MVP), `ObjetosGUI` (42 панели `Settings*`), `SceneGUI`, `FileManagerGUI`, `EditorTexto`, `Terminal`, `ModsGUI`, `EfectosGUI`, `Escenas`, `EspaciosTrabajo` (4 рабочих пространства), `Estadisticas`, `Estado`, `Export`, `Navegacion`, `SimuladorMovil`, `Tema`, `Widgets` |
| `GUIManager` | `GUIManager/` | Фабрика и центральный реестр окон редактора, владелец `EditorEventBus`, `FileManager` и сервисов перетаскивания/буфера обмена |
| `Herramientas` | `Herramientas/{IconosGUI,TreeGUI}` | `LimitesSerializacion`, `MaterialPresets`, `PathUtils`, `TypeUtils` (`nombreSimpleTipo`), `TreeIG`, `IconosGUI`, `CatalogoIconos` |
| `Hilos` | `Hilos/` | Привязка к главному потоку (`HiloActual`), пул рабочих потоков (`MotorHilos`) и задачи с привязкой к владельцу скрипта (`TareasScript`) |
| `Iluminacion` | `Iluminacion/` | Сбор источников света (`LightSystem`), выборка по влиянию (`SeleccionLuces`, до 16 источников на вызов отрисовки, `LightSystem::kMaxLights`) и матрицы теней (`MatrizLuz`) |
| `ImGui` | `ImGui/` | Встроенный Dear ImGui с бэкендами `imgui_impl_glfw` и `imgui_impl_opengl3` |
| `Input` | `Input/{Acciones}` | `EditorInput`, `IEstadoInterfaz`, `EstadoOrbita`, `AtajosEditor`, `InputScripts`, `MapaAccionesJuego` (`InputActions.json`) |
| `Inspeccion` | `Inspeccion/` | Headless API инспекции и отменяемых изменений (`IApiEscena` v1, `InspeccionEscena`, `CatalogoPropiedades` для 31 компонента, `TextoValor`) |
| `Localizacion` | `Localizacion/` | Позиционная таблица `Textos.inc` (6 языков × `Localizacion::kCantidadTextos` записей; при 968 записях на язык — 5808 строки) с поиском за O(1) и `static_assert` на этапе компиляции |
| `Matematicas` | `Matematicas/` | `StructVec3.h` (header-only `vec3` и `vec2`, совместимые с C++-скриптами) |
| `Mods` | `Mods/{Api,Carga,Formato}` | Система нативных модов `.fmod` (`ApiMod` v2, `ManifiestoMod`, `LectorZip` с защитой от zip-slip, `GestorMods` с топологической сортировкой Кана, `CargadorMods`, `RegistroPanelesMods`) |
| `Navegacion` | `Navegacion/` | `NavGrid2D` (запекание 2.5D-сетки рейкастами, стоимости границ, A* в 8 направлениях, сглаживание string-pulling) |
| `Objetos` | `Objetos/{Componentes/*}` | `GameObject`, `ObjetoHandle`, `SimpleObject`, `ObjetoEscena`, `GameObjectFactory`, `ClonadorObjetos`, `PortapapelesComponente`, `Prefab`, `PrefabLibrary`, `TagRegistry`, `CatalogoComponentes` (42 дескриптора) и компоненты в 12 категориях |
| `Particulas` | `Particulas/{Perfil}` | Детерминированная `SistemaParticulas` (чистый CPU), `Particula`, `ParametrosEmisor`, `ParticulasBuilder`, `PerfilParticula`, `LectorPerfil`, `EscritorPerfil` |
| `Proyectos` | `Proyectos/` | `GestorDeProyectos` (жизненный цикл активного проекта и мультисценовость), `LayoutInterfazProyecto` (`imgui.ini`), `VigilanteArchivosMemory` |
| `Red` | `Red/` | Неблокирующий `SocketUdp`, `ProtocoloRed` v3 (`"FNSH"`, SipHash-2-4), `SesionRed` (двухшаговое рукопожатие + надёжная доставка + RTT/потери), `RedScripts` (фрагментация, асинхронный DNS, синхронизация сцен) |
| `Rendering` | `Rendering/*` (15 подкаталогов) | `Backend`, `Cielo`, `Efectos`, `Escena` (`SceneRenderer`, `LoteEstatico`, `OclusionHiZ`, `DescarteObjetos`, `OrdenDibujo`, `RenderTarget`), `Estadisticas`, `Lineas`, `LuzHorneada` (`xatlas`), `Mallas` (`MeshRenderer`, `Clusteres`, `NivelesDetalle`), `Preview`, `Render2D`, `Shaders`, `Sombras`, `Terreno` (CDLOD), `Texturas`, `UI` (`AtlasFuente`, `CanvasRenderer3D`) |
| `Runtime` | `Runtime/{Android}` | `NucleoRuntimeJuego`, автономные точки входа для настольных ОС (`main_juego.cpp`) и Android (`MainAndroid.cpp`, `GestorAssetsAndroid`) |
| `Scenes` | `Scenes/{Editor,Indice,Juego,Registro,Serializacion}` | `GameScene`, `SceneRegistry`, `VistasComponentes`, `EditorController`, `GizmoController`, инструменты редактирования во вьюпорте (`HerramientaCanvas`, `HerramientaCanvas3D`, `HerramientaTerreno`, `HerramientaTilemap`), `AplicadorPropiedadesEscena`, `RastreadorCambiosEscena`, `VigilanteEscenaExterna`, `SceneSerializer`, `ManifiestoAssets`, `RutasReescritura`, `CatalogoEscenasJuego`, `CambioEscenaJuego`, `CompiladorScriptsEscena`, `GestorCamarasEscena`, `CapaInterfazJuego`, `Canvas3D`, `RecolectorCanvas` |
| `States` | `States/` | `ApplicationStateMachine` (`MainMenu`, `Editing`, `Debugging`, `Playing`, `Exiting`) и `OrquestadorEstadoGUI` |
| `Terminal` | `Terminal/` | `TerminalSession` (ConPTY в Windows / `openpty`+`fork` в POSIX) и `TerminalEmulator` (эмулятор VT/ANSI/256/RGB/DEC-2026) |
| `Toolchains` | `Toolchains/` | `CatalogoToolchains`, `GestorToolchains` (обнаружение, параллельная установка, ADB, эмулятор, scrcpy) |
| `UI` | `UI/{KotlinUI}` | Нативный UI-движок на чистом CPU (`LienzoUI`, `SistemaUI`, `LayoutCanvas`, `EdicionRectUI`) и JVM-связка `MotorInterfazKotlin` |
| `WebUI` | `WebUI/` | `WebUIRuntime`, `IWebUIBackend`, `BackendCefWebUI` (C++20 pimpl + OSR), `BackendAndroidWebView`, `BackendNullWebUI`, `VistasWebUI`, `EstadoInterfaces` |

---

## 3. Контракты Strategy: интерфейсы и реализации

Обозначения связей: `<|--` наследование, `<|..` реализация интерфейса, `*--` композиция (владение), `o--` агрегация, `-->` ассоциация/использование, `..>` зависимость (использование без владения).

Члены `IRenderBackend`, `IPhysicsBackend`, `IAudioBackend`, `IMusicaBackend`, `BackendScript`, `IWebUIBackend`, `IMeshLoader`, `ITextureLoader`, `IEstadoInterfaz`, `IResolutorMateriales`, `IComando` и `IApiEscena` приведены в [DiagramaClases.ru.md](DiagramaClases.ru.md); на этой диаграмме показаны члены интерфейсов, которые встречаются только здесь.

```mermaid
classDiagram
    class IRenderBackend {
        <<interface>>
    }
    class IPhysicsBackend {
        <<interface>>
    }
    class IAudioBackend {
        <<interface>>
    }
    class IMusicaBackend {
        <<interface>>
    }
    class BackendScript {
        <<abstract>>
    }
    class IWebUIBackend {
        <<interface>>
    }
    class IMeshLoader {
        <<interface>>
    }
    class ITextureLoader {
        <<interface>>
    }
    class IEstadoInterfaz {
        <<interface>>
    }
    class IResolutorMateriales {
        <<interface>>
    }
    class IComando {
        <<interface>>
    }
    class IApiEscena {
        <<interface>>
    }
    class IServicioDrop {
        <<interface>>
        +registrar(ventana)
        +drenar() vector~string~
        +desregistrar()
    }
    class IServicioPortapapeles {
        <<interface>>
        +archivosEnPortapapeles() vector~string~
        +disponible(motivo) bool
    }
    class IPreviewMaterial {
        <<interface>>
        +disponible() bool
        +lado() int
        +descriptorTextura(clave) const void*
        +renderizar(clave, material) bool
        +sucia(clave) bool
        +invalidar(clave)
    }
    class IResolutorIconos {
        <<interface>>
        +iconoPara(tipo) ImTextureID
    }
    class IReglaIcono {
        <<interface>>
        +rutaIconoPara(tipo) string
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
    IResolutorIconos <|.. CatalogoIconos
    IReglaIcono <|.. ReglaIconoCatalogo
    CatalogoIconos --> IReglaIcono : regla_
```

---

## 4. Внешние зависимости и встроенные библиотеки

```mermaid
flowchart LR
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
        MESHOPT["meshoptimizer (LOD + кластеры)"]
        XATLAS["xatlas (UvLightmap UV2)"]
        STB["stb_image + stb_truetype"]
    end

    subgraph SIM ["Симуляция, аудио и утилиты"]
        BULLET["Bullet Physics (Dynamics, Collision, LinearMath)"]
        MINIAUDIO["miniaudio (SFX + Streaming + 3D + AAudio)"]
        JSON["nlohmann/json"]
        MINIZ["miniz (External/miniz: ZIP .fmod + кодировщик PNG)"]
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
| **Strategy** | `IRenderBackend`, `IPhysicsBackend`, `IAudioBackend`, `IMusicaBackend`, `BackendScript`, `IWebUIBackend`, `IMeshLoader`, `ITextureLoader`, `IEstadoInterfaz`, `IServicioDrop`, `IServicioPortapapeles`, `IResolutorMateriales`, `IPreviewMaterial`, `IApiEscena`, `IResolutorIconos`, `IReglaIcono` | Замена реальных реализаций headless-дублями в тестах и изоляция платформенных API |
| **Facade** | `GameScene`, `PhysicsEngine`, `AudioEngine`, `GUIManager`, `MenuGUI`, `FileManager`, `EditorConfig`, `GestorDeProyectos`, `WebUIRuntime`, `ScriptRuntime` | Стабильная точка входа, скрывающая внутреннюю композицию, потоки и сторонние зависимости |
| **Command** | `IComando`, `GestorComandos` (лимит 50), `ComandoAgrupado`, 16 конкретных команд в `Comandos/`, `CambioPanel::ComandoFuncion` и `ComandoReplica` (`Scenes/Editor/EdicionMultiple.cpp`) | Сквозная отмена/повтор (Undo/Redo), безопасное разрешение объектов по ID и паритет GUI ↔ `IApiEscena` |
| **Observer / Pub-Sub** | `EventBus` (сцена, `ObjetoHandle`), `EditorEventBus` (GUI, 15 типов), `EventosScript` (скрипты), `AvisosEscenaScript`, `DatosPartida::suscribirCambio` | Слабосвязанный обмен сообщениями с копированием снимка подписчиков и лимитом рекурсии (`16`) |
| **State** | `ApplicationStateMachine` + `OrquestadorEstadoGUI`, `EstadoExportacion`, `MaquinaEstadosAnimacion`, `TerminalEmulator::Estado` | Явные переходы, не зависящие от GUI и проверяемые в модульных тестах |
| **MVP** | `GUI/MenusGUI/`: `MenuModel` (чистая) ← `StartMenuPresenter` / `MenuView` ← `MenuGUI` | Логика стартового меню, отделённая от ImGui/GLFW |
| **Flyweight / Cache** | `AssetManager`, `TextureManager`, `GestorShaders`, `PrefabLibrary`, `CacheLotesEstaticos`, `CacheSombras`, `CacheArtefactosCpp` | Повторное использование тяжёлых ресурсов в CPU/GPU/на диске с инвалидацией по сигнатуре или `revision` |
| **Factory + Registry** | `CatalogoComponentes` (42 дескриптора), `ComponentFactory`, `GameObjectFactory`, `CatalogoPropiedades` (31 компонент) | Создание, проверка предусловий, иконки и панели, управляемые единой таблицей |
| **Pimpl** | `AudioEngine::Impl`, `MiniAudioBackend::Impl`, `TerminalSession::Impl`, `EstadoInterfaces::Impl`, `BackendCefImpl` | Изоляция тяжёлых заголовков или C++20 (`miniaudio`, `CEF`, `Win32`/`ConPTY`) |
| **RAII** | `MeshGPU`, `TextureGL`, `LineBatch`, `RenderTarget`, `ShaderProgram`, `LectorZip`, `GuardCargaLote`, `TareasScript::DuenoEnCurso`, `CronometroEstadisticas` | Детерминированное освобождение GPU-ресурсов, дескрипторов и временных состояний |
| **POD C-ABI Append-Only** | `MotorScript::ApiScriptGameObject` (v19), `MotorScript::ScriptServices` (v32), `FunshiMods::ApiModServicios` (v2, `version` по смещению 0) | Стабильная бинарная граница между движком и динамическими библиотеками скриптов или модов |
| **Template Method** | `Entity::serializeEntity`/`deserializeEntity` → `serializeLocalAtributes`/`deserializeLocalAtributes`; `Component::saveComponent`/`loadComponent` → `serializeComponent`/`deserializeComponent` | Единый бинарный формат с делегированием только специфической полезной нагрузки каждого подкласса |
