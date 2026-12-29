# UML Architecture — FunshiEngineOpenGL

[Español](ArquitecturaUML.md) · **English** · [Português](ArquitecturaUML.pt.md) · [Русский](ArquitecturaUML.ru.md) · [Deutsch](ArquitecturaUML.de.md) · [日本語](ArquitecturaUML.ja.md)

Comprehensive technical documentation in UML (Mermaid) format of the actual source code architecture of `FunshiEngineGL` (`FunshiEngineGL/src/`).

---

## UML Documentation Index

| Document | Step-by-step technical coverage |
|---|---|
| [ArquitecturaUML.en.md](ArquitecturaUML.en.md) | Global layers, entry points, complete map of the 41 modules, dependencies, and design patterns |
| [DiagramaClases.en.md](DiagramaClases.en.md) | Complete UML class diagrams per subsystem (interfaces, inheritance, composition, ownership) |
| [FlujoArranqueYBucle.en.md](FlujoArranqueYBucle.en.md) | Startup/shutdown sequence (Editor, Desktop Runtime, and Android), per-frame loop, state FSM, input, GUI/MVP, `EditorEventBus`, localization, and `Comandos` |
| [PipelineRenderizado.en.md](PipelineRenderizado.en.md) | OpenGL 3.3/4.3/GLES3 backend, shaders (18 programs and 3 fragments), exact per-frame order, shadows, culling/LOD/clusters/instancing/`LoteEstatico`/Hi-Z, CDLOD terrain, 2D, particles, 3D SDF Canvas, and post-processing |
| [EscenaFisicaAudioAnimacion.en.md](EscenaFisicaAudioAnimacion.en.md) | `Entity`/`GameObject`/`SceneRegistry`, catalog of 38 components, v2 binary serialization (`FOB2`), `SceneAssets.json`, `Prefab` v3, `GameScene::update`, Bullet + sensors + layers, 2D/Transform/skeletal animation, `NavGrid2D`, particles, audio/music, and native/3D/Kotlin UI |
| [ScriptingEventosYExtension.en.md](ScriptingEventosYExtension.en.md) | `ScriptRuntime`, ABI v0.0.44 (`ApiScriptGameObject` v18 and `ScriptServices` v32), reflection, C++/Java/Kotlin/Rust backends, transitive `#include` cache, `EventosScript`, `DatosPartida`, `Hilos`/`TareasScript`, `.fmod` mods, UDP networking (`Red`), and `WebUI` (CEF/Android) |
| [PersistenciaHerramientasYExportacion.en.md](PersistenciaHerramientasYExportacion.en.md) | `AssetManager`/`TextureManager`, `FileManager`/`Proceso`/watchers, `EditorConfig`/`ConfigPersistence`/`ConfigRendimiento`/`ProjectPaths`, `GestorDeProyectos`, `ControlVersiones` (Git), UDP `Control` channel, `Inspeccion` (`IApiEscena`), PTY `Terminal`, Desktop/Android `Exportador`, `Toolchains`, and `Diagnosticos` |

---

## 1. Layered Architecture and Entry Points

The engine compiles into a core library (`funshi_engine`) consumed by three different entry points depending on the build target:

- **Desktop editor**: `src/main.cpp` (`MainArranque.cpp`, `MainGUI.cpp`, `MainBucle.cpp`).
- **Exported desktop game**: `src/Runtime/main_juego.cpp` (`BUILD_RUNTIME=ON`, without `GUIManager` or editing panels).
- **Exported Android game**: `src/Runtime/Android/MainAndroid.cpp` (`FUNSHI_GLES3=ON`, on top of `GameActivity`, EGL, and `NucleoRuntimeJuego`).

```mermaid
graph TD
    subgraph ENTRADA ["Entry Points"]
        E_ED["Desktop Editor: main.cpp + MainArranque / MainGUI / MainBucle"]
        E_RT["Desktop Runtime: Runtime/main_juego.cpp"]
        E_AN["Android Runtime: Runtime/Android/MainAndroid.cpp + NucleoRuntimeJuego"]
    end

    subgraph ORQ ["Application and State Orchestration"]
        ASM["States: ApplicationStateMachine + OrquestadorEstadoGUI"]
        GP["Proyectos: GestorDeProyectos + LayoutInterfazProyecto"]
        EC["Configuracion: EditorConfig + ConfigPersistence + ConfigRendimiento + ProjectPaths"]
        INP["Input: EditorInput + InputScripts + MapaAccionesJuego"]
        CTL["Control: PuenteControlEditor + AccionesControlEditor"]
        INS["Inspeccion: InspeccionEscena (IApiEscena)"]
    end

    subgraph INTERFAZ ["Editor Presentation Layer"]
        GM["GUIManager + EditorEventBus"]
        MENU["GUI/MenusGUI (MVP): MenuGUI + StartMenuPresenter + MenuModel + MenuView"]
        PAN["GUI/*: DockSpaceInterface, SceneSelectedInterface, SettingsObjectInterface, ContentFolderInterface, TerminalInterface, Workspaces"]
        LOC["Localizacion: Textos.inc + Localizacion"]
    end

    subgraph DOMINIO ["Scene and Simulation Domain"]
        GS["Scenes: GameScene + SceneRegistry + EditorController + SceneSerializer + EventBus"]
        ENT["Entity + Objetos: Entity, GameObject, CatalogoComponentes (38), Prefab"]
        CMD["Comandos: GestorComandos + 16 concrete IComando implementations"]
        ANI["Animacion: MaquinaEstadosAnimacion, EvaluadorEsqueleto, ClipAnimacion"]
        NAV["Navegacion: NavGrid2D"]
        PAR["Particulas: SistemaParticulas + PerfilParticula"]
        UI["UI: LienzoUI + SistemaUI + LayoutCanvas + MotorInterfazKotlin"]
    end

    subgraph SUBSISTEMAS ["Technical Subsystems and Facades"]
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

    subgraph DRIVERS ["Concrete Backends (Strategy) and Base"]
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

## 2. Complete Module Map (`FunshiEngineGL/src/`)

The source tree is organized into 41 functional directories plus the application root units:

| Module | Path in `FunshiEngineGL/src/` | Primary responsibility |
|---|---|---|
| Application root | `main.cpp`, `MainArranque.cpp`, `MainGUI.cpp`, `MainBucle.cpp`, `MainDetalle.h`, `Ventana.*`, `EngineTime.*` | Editor composition root, GLFW/OpenGL 4.3→3.3 Core context, `Time` clock, lifecycle, and orderly shutdown |
| `Animacion` | `Animacion/` | Skeleton (`DatosEsqueleto`), `EvaluadorEsqueleto`, `ClipAnimacion`, `GrafoAnimacion`, and `MaquinaEstadosAnimacion` (pure CPU) |
| `Assets` | `Assets/{Imagenes,Mallas,Tiles,Tipos}` | Flyweight caches (`AssetManager`, `TextureManager`), `Mesh`, `Image`, `AssimpMeshLoader`, `StbImageLoader`, `LienzoSprite`, `Tileset`, `TiposArchivo` |
| `Audio` | `Audio/` | Concurrent `AudioEngine` facade with command queue, `MiniAudioBackend` (decoded SFX + 3D + streaming), `NullAudioBackend`, `GestorMusica` |
| `Behaviour` | `Behaviour/{Backends,Reflection}` | `ScriptRuntime`, `IScriptBehaviour`, ABI `ApiScriptGameObject` v18 / `ScriptServices` v32 (`v0.0.44`), reflection, `EventosScript`, `DatosPartida`, `ManifiestoScriptsPrecompilados`, and 4 backends (C++/Java/Kotlin/Rust) |
| `Comandos` | `Comandos/{Componentes,Objetos,Terreno,Tilemap,Transform}` | Command pattern (`IComando`, `GestorComandos`, `ComandoAgrupado`) and 16 concrete undoable commands |
| `Configuracion` | `Configuracion/{Proyecto}` | `EditorConfig`, `ConfigPersistence` (atomic write + 3-way merge), `ConfigRendimiento`, `ProjectPaths`, `ProjectManager`, `ArchivoProyecto` (`.fnep`), `RegistroProyectos`, `ImportarProyecto`, `Apariencia`, `AtajosTecladoEditor` |
| `Control` | `Control/` | Local UDP automation channel (`127.0.0.1`) (`PuenteControlEditor`, `ProtocoloControl` v1, `AccionesControlEditor`, `EstadisticasControl`) |
| `ControlVersiones` | `ControlVersiones/` | Shell-free Git/GitHub integration (`GitProyecto`, asynchronous `ServicioGit`) |
| `Diagnosticos` | `Diagnosticos/` | `RegistroDiagnosticos` (2000-event ring buffer, per-project/global JSONL persistence, key-based deduplication) |
| `Entity` | `Entity/` | Base class `Entity` (component ownership, hierarchy, global `Transform` cache, `SocketHueso`, v2 `FOB2` serialization) |
| `Estructuras` | `Estructuras/{ListasEnlazadas,MetodosDeOrdenamiento,Nodos,Position,Trees}` | Generic header-only containers (`ListaDE`, `PriorityListaDE`, `ListMergeSort`, `ArbolEnlazado`, `ArbolBinarioEnlazado`, `MinHeap`, `MaxHeap`) |
| `Events` | `Events/` | Token-based pub/sub buses with reentrancy protection (scene `EventBus` with `ObjetoHandle` and GUI `EditorEventBus` with 15 events) |
| `ExcepcionesCPP` | `ExcepcionesCPP/{ExcepcionesEstructuras}` | `Throwable`, `RuntimeException` (with native backtrace), `InvalidOperationException`, `InvalidPositionException`, `EmptyTreeException`, `EmptyListException` |
| `Exportador` | `Exportador/` | Standalone Linux/Windows export (`GameExporter`, `ImportacionesPE`, `DescubrimientoScripts`, `ExportarEscenas`, `IconoYFirmaExportacion`, `EstadoExportacion`) and Android (`ExportadorAndroid`) |
| `FileManager` | `FileManager/{Drop,Portapapeles,Procesos}` | `FileManager` facade, `FileSelection`, `FileSystemWatcher` (`inotify`/polling), `ReceptorDropGlfw`, `PortapapelesSistema`, `Proceso` (shell-free) |
| `Fisicas` | `Fisicas/` | `PhysicsEngine` (Facade), `IPhysicsBackend`, `BulletPhysicsAdapter`, `FiltroCapasFisica`, `DetectorColisionesSinCuerpo`, `CascoConvexo`, `FormaFisicaTerreno` |
| `GestorDeArchivos` | `GestorDeArchivos/` | File tree model (`File`, `Carpeta`, `GestorDeArchivos`) and binary streams (`Binario`) |
| `GUI` | `GUI/*` (20 subdirectories) | `GeneralUserInterface`, `WindowNames`, `DockSpaceInterface`, `MenusGUI` (MVP), `ObjetosGUI` (42 `Settings*` panels), `SceneGUI`, `FileManagerGUI`, `EditorTexto`, `Terminal`, `ModsGUI`, `EfectosGUI`, `Escenas`, `EspaciosTrabajo` (4 workspaces), `Estadisticas`, `Estado`, `Export`, `Navegacion`, `SimuladorMovil`, `Tema`, `Widgets` |
| `GUIManager` | `GUIManager/` | Central editor window factory and registry, owner of `EditorEventBus`, `FileManager`, and drop/clipboard services |
| `Herramientas` | `Herramientas/{IconosGUI,TreeGUI}` | `LimitesSerializacion`, `MaterialPresets`, `PathUtils`, `TypeUtils` (`nombreSimpleTipo`), `TreeIG`, `IconosGUI`, `CatalogoIconos` |
| `Hilos` | `Hilos/` | Main-thread affinity (`HiloActual`), worker pool (`MotorHilos`), and per-script-owner tasks (`TareasScript`) |
| `Iluminacion` | `Iluminacion/` | Light collection (`LightSystem`), influence-based selection (`SeleccionLuces`, top 8 per draw), and shadow matrices (`MatrizLuz`) |
| `ImGui` | `ImGui/` | Embedded Dear ImGui with `imgui_impl_glfw` and `imgui_impl_opengl3` backends |
| `Input` | `Input/{Acciones}` | `EditorInput`, `IEstadoInterfaz`, `EstadoOrbita`, `AtajosEditor`, `InputScripts`, `MapaAccionesJuego` (`InputActions.json`) |
| `Inspeccion` | `Inspeccion/` | Headless inspection and undoable mutation API (`IApiEscena` v1, `InspeccionEscena`, `CatalogoPropiedades` of 28 components, `TextoValor`) |
| `Localizacion` | `Localizacion/` | Positional table `Textos.inc` (6 languages × 962 entries = 5772 strings) with O(1) lookup and compile-time `static_assert` |
| `Matematicas` | `Matematicas/` | `StructVec3.h` (header-only `vec3` and `vec2` compatible with C++ scripts) |
| `Mods` | `Mods/{Api,Carga,Formato}` | Native `.fmod` mod system (`ApiMod` v2, `ManifiestoMod`, anti-zip-slip `LectorZip`, `GestorMods` Kahn topological sort, `CargadorMods`, `RegistroPanelesMods`) |
| `Navegacion` | `Navegacion/` | `NavGrid2D` (2.5D baking via raycasts, border costs, 8-direction A*, string-pulling smoothing) |
| `Objetos` | `Objetos/{Componentes/*}` | `GameObject`, `ObjetoHandle`, `SimpleObject`, `ObjetoEscena`, `GameObjectFactory`, `ClonadorObjetos`, `PortapapelesComponente`, `Prefab`, `PrefabLibrary`, `TagRegistry`, `CatalogoComponentes` (38 descriptors), and components across 12 categories |
| `Particulas` | `Particulas/{Perfil}` | Deterministic `SistemaParticulas` (pure CPU), `Particula`, `ParametrosEmisor`, `ParticulasBuilder`, `PerfilParticula`, `LectorPerfil`, `EscritorPerfil` |
| `Proyectos` | `Proyectos/` | `GestorDeProyectos` (active project and multi-scene lifecycle), `LayoutInterfazProyecto` (`imgui.ini`), `VigilanteArchivosMemory` |
| `Red` | `Red/` | Non-blocking `SocketUdp`, `ProtocoloRed` v3 (`"FNSH"`, SipHash-2-4), `SesionRed` (2-step handshake + reliable delivery + RTT/loss), `RedScripts` (fragmentation, async DNS, scene synchronization) |
| `Rendering` | `Rendering/*` (15 subdirectories) | `Backend`, `Cielo`, `Efectos`, `Escena` (`SceneRenderer`, `LoteEstatico`, `OclusionHiZ`, `DescarteObjetos`, `OrdenDibujo`, `RenderTarget`), `Estadisticas`, `Lineas`, `LuzHorneada` (`xatlas`), `Mallas` (`MeshRenderer`, `Clusteres`, `NivelesDetalle`), `Preview`, `Render2D`, `Shaders`, `Sombras`, `Terreno` (CDLOD), `Texturas`, `UI` (`AtlasFuente`, `CanvasRenderer3D`) |
| `Runtime` | `Runtime/{Android}` | `NucleoRuntimeJuego`, standalone desktop entry point (`main_juego.cpp`), and Android (`MainAndroid.cpp`, `GestorAssetsAndroid`) |
| `Scenes` | `Scenes/{Editor,Indice,Juego,Registro,Serializacion}` | `GameScene`, `SceneRegistry`, `EditorController`, `GizmoController`, `RastreadorCambiosEscena`, `VigilanteEscenaExterna`, `SceneSerializer`, `ManifiestoAssets`, `RutasReescritura`, `CatalogoEscenasJuego`, `CambioEscenaJuego`, `CompiladorScriptsEscena`, `GestorCamarasEscena`, `CapaInterfazJuego`, `Canvas3D`, `RecolectorCanvas` |
| `States` | `States/` | `ApplicationStateMachine` (`MainMenu`, `Editing`, `Debugging`, `Playing`, `Exiting`) and `OrquestadorEstadoGUI` |
| `Terminal` | `Terminal/` | `TerminalSession` (ConPTY on Windows / `openpty`+`fork` on POSIX) and `TerminalEmulator` (VT/ANSI/256/RGB/DEC-2026 emulator) |
| `Toolchains` | `Toolchains/` | `CatalogoToolchains`, `GestorToolchains` (detection, concurrent installation, ADB, emulator, scrcpy) |
| `UI` | `UI/{KotlinUI}` | Pure-CPU native UI engine (`LienzoUI`, `SistemaUI`, `LayoutCanvas`, `EdicionRectUI`) and `MotorInterfazKotlin` JVM binding |
| `WebUI` | `WebUI/` | `WebUIRuntime`, `IWebUIBackend`, `BackendCefWebUI` (C++20 pimpl + OSR), `BackendAndroidWebView`, `BackendNullWebUI`, `VistasWebUI`, `EstadoInterfaces` |

---

## 3. Subsystem Dependency Graph and Strategy Contracts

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

## 4. External Dependencies and Integrated Libraries

```mermaid
graph LR
    MOTOR["libfunshi_engine (C++17)"]

    subgraph INTERNAS ["Internal Project Libraries"]
        DIAG["funshi_diagnostics_core"]
        PROJ["funshi_project_core"]
        LOC["funshi_localizacion"]
        FASS["External/FunshiEngineAssets"]
        FESC["External/FunshiEngineSceneSerialization"]
    end

    subgraph GRAFICOS ["Graphics, Windowing, and Geometry"]
        GL["OpenGL 3.3 / 4.3 Core (Desktop) · OpenGL ES 3.0 (Android)"]
        GLFW["GLFW 3 (Desktop) / GameActivity + EGL (Android)"]
        IMGUI["Dear ImGui + ImGuizmo + ImGuiColorTextEdit"]
        GLM["GLM"]
        ASSIMP["Assimp (USE_ASSIMP)"]
        MESHOPT["meshoptimizer (LOD + Clusteres)"]
        XATLAS["xatlas (UvLightmap UV2)"]
        STB["stb_image + stb_truetype"]
    end

    subgraph SIM ["Simulation, Audio, and Utilities"]
        BULLET["Bullet Physics (Dynamics, Collision, LinearMath)"]
        MINIAUDIO["miniaudio (SFX + Streaming + 3D + AAudio)"]
        JSON["nlohmann/json"]
        MINIZ["miniz 3.0.2 (ZIP .fmod + PNG encoder)"]
    end

    subgraph OPC ["Build Options"]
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

## 5. Catalog of Design Patterns and Technical Contracts

| Pattern | Classes and interfaces in the codebase | Technical purpose |
|---|---|---|
| **Strategy** | `IRenderBackend`, `IPhysicsBackend`, `IAudioBackend`, `IMusicaBackend`, `BackendScript`, `IWebUIBackend`, `IMeshLoader`, `ITextureLoader`, `IEstadoInterfaz`, `IServicioDrop`, `IServicioPortapapeles`, `IResolutorMateriales` | Swapping real implementations for headless doubles in tests and isolating platform APIs |
| **Facade** | `GameScene`, `PhysicsEngine`, `AudioEngine`, `GUIManager`, `MenuGUI`, `FileManager`, `EditorConfig`, `GestorDeProyectos`, `WebUIRuntime`, `ScriptRuntime` | Stable entry point hiding internal composition, threads, and third-party dependencies |
| **Command** | `IComando`, `GestorComandos` (cap of 50), `ComandoAgrupado`, 16 concrete commands in `Comandos/`, and `CambioPanel::ComandoFuncion` | Cross-cutting undo/redo, safe lookup by object ID, and GUI ↔ `IApiEscena` parity |
| **Observer / Pub-Sub** | `EventBus` (scene, `ObjetoHandle`), `EditorEventBus` (GUI, 15 types), `EventosScript` (scripts), `AvisosEscenaScript`, `DatosPartida::suscribirCambio` | Decoupled communication with snapshot copies and recursion limit (`16`) |
| **State** | `ApplicationStateMachine` + `OrquestadorEstadoGUI`, `EstadoExportacion`, `MaquinaEstadosAnimacion`, `TerminalEmulator::Estado` | Explicit GUI-free transitions verifiable in unit tests |
| **MVP** | `GUI/MenusGUI/`: `MenuModel` (pure) ← `StartMenuPresenter` / `MenuView` ← `MenuGUI` | Start menu logic decoupled from ImGui/GLFW |
| **Flyweight / Cache** | `AssetManager`, `TextureManager`, `GestorShaders`, `PrefabLibrary`, `CacheLotesEstaticos`, `CacheSombras`, `CacheArtefactosCpp` | Reuse of heavy CPU/GPU/disk resources with invalidation by signature or `revision` |
| **Factory + Registry** | `CatalogoComponentes` (38 descriptors), `ComponentFactory`, `GameObjectFactory`, `CatalogoPropiedades` (28 components) | Single-table-driven creation, prerequisite validation, icons, and panels |
| **Pimpl** | `AudioEngine::Impl`, `MiniAudioBackend::Impl`, `TerminalSession::Impl`, `EstadoInterfaces::Impl`, `BackendCefImpl` | Isolation of heavy or C++20 headers (`miniaudio`, `CEF`, `Win32`/`ConPTY`) |
| **RAII** | `MeshGPU`, `TextureGL`, `LineBatch`, `RenderTarget`, `ShaderProgram`, `LectorZip`, `GuardCargaLote`, `TareasScript::DuenoEnCurso`, `CronometroEstadisticas` | Deterministic release of GPU resources, descriptors, and temporary states |
| **POD C-ABI Append-Only** | `MotorScript::ApiScriptGameObject` (v18), `MotorScript::ScriptServices` (v32), `FunshiMods::ApiModServicios` (v2, `version` at offset 0) | Stable binary boundary between the engine and dynamic script or mod libraries |
| **Template Method** | `Entity::serializeEntity`/`deserializeEntity` → `serializeLocalAtributes`/`deserializeLocalAtributes`; `Component::saveComponent`/`loadComponent` → `serializeComponent`/`deserializeComponent` | Uniform binary format delegating only each subclass's specific payload |
