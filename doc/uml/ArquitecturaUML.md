# Arquitectura UML — FunshiEngineOpenGL

**Español** · [English](ArquitecturaUML.en.md) · [Português](ArquitecturaUML.pt.md) · [Русский](ArquitecturaUML.ru.md) · [Deutsch](ArquitecturaUML.de.md) · [日本語](ArquitecturaUML.ja.md)

Arquitectura de `FunshiEngineGL/src/` en diagramas Mermaid.

---

## Índice de Documentación UML

| Documento | Cobertura técnica paso a paso |
|---|---|
| [ArquitecturaUML.md](ArquitecturaUML.md) | Capas globales, puntos de entrada, compilación, mapa de los 41 módulos de primer nivel (incluido `ImGui/`, código de terceros), contratos Strategy, dependencias y patrones de diseño |
| [DiagramaClases.md](DiagramaClases.md) | Diagramas de clases UML completos por subsistema (interfaces, herencia, composición, propiedad) |
| [FlujoArranqueYBucle.md](FlujoArranqueYBucle.md) | Secuencia de arranque/cierre (Editor, Runtime Desktop y Android), bucle por cuadro, FSM de estados, entrada, GUI/MVP, `EditorEventBus`, localización y `Comandos` |
| [PipelineRenderizado.md](PipelineRenderizado.md) | Backend OpenGL 3.3/4.3/GLES3, shaders (21 programas y 3 fragmentos), orden exacto por cuadro, sombras, culling/LOD/clústeres/instanciado/`LoteEstatico`/Hi-Z, terreno CDLOD, 2D, partículas, Canvas 3D SDF y post-procesado |
| [EscenaFisicaAudioAnimacion.md](EscenaFisicaAudioAnimacion.md) | `Entity`/`GameObject`/`SceneRegistry`, catálogo de 42 componentes, serialización binaria v2 (`FOB2`), `SceneAssets.json`, `Prefab` v3, `GameScene::update`, Bullet + sensores + capas, animación 2D/Transform/esquelética, `NavGrid2D`, partículas, audio/música y UI nativa/3D/Kotlin |
| [ScriptingEventosYExtension.md](ScriptingEventosYExtension.md) | `ScriptRuntime`, ABI v0.0.45 (`ApiScriptGameObject` v19 y `ScriptServices` v32), reflexión, backends C++/Java/Kotlin/Rust, caché transitiva de `#include`, `EventosScript`, `DatosPartida`, `Hilos`/`TareasScript`, mods `.fmod`, red UDP (`Red`) y `WebUI` (CEF/Android) |
| [PersistenciaHerramientasYExportacion.md](PersistenciaHerramientasYExportacion.md) | `AssetManager`/`TextureManager`, `FileManager`/`Proceso`/watchers, `EditorConfig`/`ConfigPersistence`/`ConfigRendimiento`/`ProjectPaths`, `GestorDeProyectos`, `ControlVersiones` (Git), canal UDP `Control`, `Inspeccion` (`IApiEscena`), `Terminal` PTY, `Exportador` Desktop/Android, `Toolchains` y `Diagnosticos` |

Referencia de API (cada clase, struct, enum y función de `FunshiEngineGL/src/`, por módulo): [doc/api/README.md](../api/README.md).

---

## 1. Arquitectura en Capas y Puntos de Entrada

El motor compila en una librería central (`funshi_engine`) consumida por tres puntos de entrada distintos según el destino de compilación:

- **Editor de escritorio**: `src/main.cpp` (`MainArranque.cpp`, `MainGUI.cpp`, `MainBucle.cpp`).
- **Juego exportado de escritorio**: `src/Runtime/main_juego.cpp` (`BUILD_RUNTIME=ON`, sin `GUIManager` ni paneles de edición).
- **Juego exportado Android**: `src/Runtime/Android/MainAndroid.cpp` (`FUNSHI_GLES3=ON`, sobre `GameActivity`, EGL y `NucleoRuntimeJuego`).

```mermaid
flowchart TD
    subgraph ENTRADA ["Puntos de Entrada"]
        E_ED["Editor Desktop: main.cpp + MainArranque / MainGUI / MainBucle"]
        E_RT["Runtime Desktop: Runtime/main_juego.cpp"]
        E_AN["Runtime Android: Runtime/Android/MainAndroid.cpp + NucleoRuntimeJuego"]
    end

    subgraph ORQ ["Orquestación de Aplicación y Estado"]
        ASM["States: ApplicationStateMachine + OrquestadorEstadoGUI"]
        GP["Proyectos: GestorDeProyectos + LayoutInterfazProyecto"]
        EC["Configuracion: EditorConfig + ConfigPersistence + ConfigRendimiento + ProjectPaths"]
        INP["Input: EditorInput + InputScripts + MapaAccionesJuego"]
        CTL["Control: PuenteControlEditor + AccionesControlEditor"]
        INS["Inspeccion: InspeccionEscena (IApiEscena)"]
    end

    subgraph INTERFAZ ["Capa de Presentación del Editor"]
        GM["GUIManager + EditorEventBus"]
        MENU["GUI/MenusGUI (MVP): MenuGUI + StartMenuPresenter + MenuModel + MenuView"]
        PAN["GUI/*: DockSpaceInterface, SceneSelectedInterface, SettingsObjectInterface, ContentFolderInterface, TerminalInterface, Workspaces"]
        LOC["Localizacion: Textos.inc + Localizacion"]
    end

    subgraph DOMINIO ["Dominio de Escena y Simulación"]
        GS["Scenes: GameScene + SceneRegistry + EditorController + SceneSerializer + EventBus"]
        ENT["Entity + Objetos: Entity, GameObject, CatalogoComponentes (42), Prefab"]
        CMD["Comandos: GestorComandos + 16 IComando concretos"]
        ANI["Animacion: MaquinaEstadosAnimacion, EvaluadorEsqueleto, ClipAnimacion"]
        NAV["Navegacion: NavGrid2D"]
        PAR["Particulas: SistemaParticulas + PerfilParticula"]
        UI["UI: LienzoUI + SistemaUI + LayoutCanvas + MotorInterfazKotlin"]
    end

    subgraph SUBSISTEMAS ["Subsistemas Técnicos y Fachadas"]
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

    subgraph DRIVERS ["Backends Concretos (Strategy) y Base"]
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

### Compilación (`FunshiEngineGL/CMakeLists.txt`)

- **Class-key consistente**: cuando el compilador lo admite, se añade `-Werror=mismatched-tags` (GCC/Clang) o `/we4099` (MSVC); una declaración adelantada con un class-key (`class`/`struct`) distinto del de la definición es un error de compilación.
- **`runtime-compile-check`**: biblioteca `OBJECT` con `src/Runtime/main_juego.cpp` enlazada a `funshi_engine` y `glfw` (solo con `NOT BUILD_RUNTIME AND NOT ANDROID`); compila sin enlazar el punto de entrada del juego exportado en cada build del editor.
- **Cabeceras generadas por configuración**: `file(GENERATE)` escribe `generated/$<CONFIG>/RutasPluginsMods.h` con las rutas `$<TARGET_FILE:...>` de los plugins `mods-test-plugin-*`, una vez por configuración del generador, y `mods-tests` añade a sus rutas de inclusión la carpeta de su configuración.

---

## 2. Mapa Completo de Módulos (`FunshiEngineGL/src/`)

El árbol de fuentes se organiza en 41 directorios funcionales más las unidades raíz de aplicación:

| Módulo | Ruta en `FunshiEngineGL/src/` | Responsabilidad principal |
|---|---|---|
| Raíz de aplicación | `main.cpp`, `MainArranque.cpp`, `MainGUI.cpp`, `MainBucle.cpp`, `MainDetalle.h`, `Ventana.*`, `EngineTime.*` | Composition root del editor, contexto GLFW/OpenGL 4.3→3.3 Core, reloj `Time`, ciclo de vida y cierre ordenado |
| `Animacion` | `Animacion/` | Esqueleto (`DatosEsqueleto` con `Hueso`, `NodoEsqueleto`, `ClipEsqueletico` y `CanalHueso`), `EvaluadorEsqueleto`, `ClipAnimacion`, `GrafoAnimacion` (`ParametroAnimacion`, `EstadoAnimacion`, `TransicionAnimacion`, `CondicionTransicionAnim`) y `MaquinaEstadosAnimacion` (CPU puro) |
| `Assets` | `Assets/{Imagenes,Mallas,Tiles,Tipos}` | Cachés Flyweight (`AssetManager`, `TextureManager`), `Mesh`, `Image`, `AssimpMeshLoader`, `StbImageLoader`, `LienzoSprite`, `Tileset`, `TiposArchivo` |
| `Audio` | `Audio/` | Fachada concurrente `AudioEngine` con cola de comandos, `MiniAudioBackend` (SFX decodificados + 3D + streaming), `NullAudioBackend`, `GestorMusica` |
| `Behaviour` | `Behaviour/{Backends,Reflection}` | `ScriptRuntime`, `IScriptBehaviour`, ABI `ApiScriptGameObject` v19 / `ScriptServices` v32 (`v0.0.45`), reflexión, `EventosScript`, `DatosPartida`, `ManifiestoScriptsPrecompilados` y 4 backends (C++/Java/Kotlin/Rust) |
| `Comandos` | `Comandos/{Componentes,Objetos,Terreno,Tilemap,Transform}` | Patrón Command (`IComando`, `GestorComandos`, `ComandoAgrupado`) y 16 comandos concretos deshacibles |
| `Configuracion` | `Configuracion/{Proyecto}` | `EditorConfig`, `ConfigPersistence` (escritura atómica + fusión 3-vías), `ConfigRendimiento`, `ProjectPaths`, `ProjectManager`, `ArchivoProyecto` (`.fnep`), `RegistroProyectos`, `ImportarProyecto`, `Apariencia`, `AtajosTecladoEditor` |
| `Control` | `Control/` | Canal UDP local (`127.0.0.1`) de automatización (`PuenteControlEditor`, `ProtocoloControl` v1, `AccionesControlEditor`, `EstadisticasControl`) |
| `ControlVersiones` | `ControlVersiones/` | Integración Git/GitHub sin shell (`GitProyecto`, `ServicioGit` asíncrono) |
| `Diagnosticos` | `Diagnosticos/` | `RegistroDiagnosticos` (buffer circular de 2000 eventos, persistencia JSONL por proyecto/global, deduplicación por clave) |
| `Entity` | `Entity/` | Clase base `Entity` (propiedad de componentes, jerarquía, caché de `Transform` global, `SocketHueso`, serialización v2 `FOB2`) |
| `Estructuras` | `Estructuras/{ListasEnlazadas,MetodosDeOrdenamiento,Nodos,Position,Trees}` | Contenedores genéricos header-only (`ListaDE`, `PriorityListaDE`, `ListMergeSort`, `ArbolEnlazado`, `ArbolBinarioEnlazado`, `MinHeap`, `MaxHeap`) |
| `Events` | `Events/` | Buses pub/sub con tokens y protección de reentrancia (`EventBus` de escena con `ObjetoHandle` y `EditorEventBus` de GUI con 15 eventos) |
| `ExcepcionesCPP` | `ExcepcionesCPP/{ExcepcionesEstructuras}` | `Throwable`, `RuntimeException` (con backtrace nativo), `InvalidOperationException`, `InvalidPositionException`, `EmptyTreeException`, `EmptyListException` |
| `Exportador` | `Exportador/` | Exportación standalone Linux/Windows (`GameExporter`, `ImportacionesPE`, `DescubrimientoScripts`, `ExportarEscenas`, `IconoYFirmaExportacion`, `EstadoExportacion`) y Android (`ExportadorAndroid`) |
| `FileManager` | `FileManager/{Drop,Portapapeles,Procesos}` | Fachada `FileManager`, `FileSelection`, `FileSystemWatcher` (`inotify`/polling), `ReceptorDropGlfw`, `PortapapelesSistema`, `Proceso` (sin shell) |
| `Fisicas` | `Fisicas/` | `PhysicsEngine` (Facade), `IPhysicsBackend`, `BulletPhysicsAdapter`, `FiltroCapasFisica`, `DetectorColisionesSinCuerpo`, `CascoConvexo`, `FormaFisicaTerreno` |
| `GestorDeArchivos` | `GestorDeArchivos/` | Modelo de árbol de archivos (`File`, `Carpeta`, `GestorDeArchivos`) y flujos binarios (`Binario`) |
| `GUI` | `GUI/*` (18 subcarpetas más `GeneralUserInterface.{h,cpp}` y `WindowNames.{h,cpp}`) | Clase base `GeneralUserInterface`, títulos `WindowNames` y subcarpetas `DockSpaceGUI` (`DockSpaceInterface`), `MenusGUI` (MVP), `ObjetosGUI` (42 paneles `Settings*`), `SceneGUI`, `FileManagerGUI`, `EditorTexto`, `Terminal`, `ModsGUI`, `EfectosGUI`, `Escenas`, `EspaciosTrabajo` (4 espacios), `Estadisticas`, `Estado`, `Export`, `Navegacion`, `SimuladorMovil`, `Tema`, `Widgets` |
| `GUIManager` | `GUIManager/` | Fábrica y registro central de ventanas del editor, propietario de `EditorEventBus`, `FileManager` y servicios de drop/portapapeles |
| `Herramientas` | `Herramientas/{IconosGUI,TreeGUI}` | `LimitesSerializacion`, `MaterialPresets`, `PathUtils`, `TypeUtils` (`nombreSimpleTipo`), `TreeIG`, `IconosGUI`, `CatalogoIconos` |
| `Hilos` | `Hilos/` | Afinidad de hilo principal (`HiloActual`), pool de trabajadores (`MotorHilos`) y tareas por dueño de script (`TareasScript`) |
| `Iluminacion` | `Iluminacion/` | Recolección de luces (`LightSystem`), selección por influencia (`SeleccionLuces`, hasta 16 luces por dibujo, `LightSystem::kMaxLights`) y matrices de sombra (`MatrizLuz`) |
| `ImGui` | `ImGui/` | Dear ImGui integrado con backends `imgui_impl_glfw` e `imgui_impl_opengl3` |
| `Input` | `Input/{Acciones}` | `EditorInput`, `IEstadoInterfaz`, `EstadoOrbita`, `AtajosEditor`, `InputScripts`, `MapaAccionesJuego` (`InputActions.json`) |
| `Inspeccion` | `Inspeccion/` | API headless de inspección y mutación deshacible (`IApiEscena` v1, `InspeccionEscena`, `CatalogoPropiedades` de 31 componentes, `TextoValor`) |
| `Localizacion` | `Localizacion/` | Tabla posicional `Textos.inc` (6 idiomas × `Localizacion::kCantidadTextos` entradas; con 968 entradas por idioma, 5808 textos) con búsqueda O(1) y `static_assert` en compilación |
| `Matematicas` | `Matematicas/` | `StructVec3.h` (`vec3` y `vec2` header-only compatibles con scripts C++) |
| `Mods` | `Mods/{Api,Carga,Formato}` | Sistema de mods nativos `.fmod` (`ApiMod` v2, `ManifiestoMod`, `LectorZip` anti-zip-slip, `GestorMods` orden topológico de Kahn, `CargadorMods`, `RegistroPanelesMods`) |
| `Navegacion` | `Navegacion/` | `NavGrid2D` (horneado 2.5D por raycasts, costes de borde, A* en 8 direcciones, suavizado string-pulling) |
| `Objetos` | `Objetos/{Componentes/*}` | `GameObject`, `ObjetoHandle`, `SimpleObject`, `ObjetoEscena`, `GameObjectFactory`, `ClonadorObjetos`, `PortapapelesComponente`, `Prefab`, `PrefabLibrary`, `TagRegistry`, `CatalogoComponentes` (42 descriptores) y componentes en 12 categorías |
| `Particulas` | `Particulas/{Perfil}` | `SistemaParticulas` determinista (CPU puro), `Particula`, `ParametrosEmisor`, `ParticulasBuilder`, `PerfilParticula`, `LectorPerfil`, `EscritorPerfil` |
| `Proyectos` | `Proyectos/` | `GestorDeProyectos` (ciclo de vida del proyecto activo y multi-escena), `LayoutInterfazProyecto` (`imgui.ini`), `VigilanteArchivosMemory` |
| `Red` | `Red/` | `SocketUdp` no bloqueante, `ProtocoloRed` v3 (`"FNSH"`, SipHash-2-4), `SesionRed` (handshake 2 pasos + confiables + RTT/pérdida), `RedScripts` (fragmentación, DNS asíncrono, sincronización de escena) |
| `Rendering` | `Rendering/*` (15 subcarpetas) | `Backend`, `Cielo`, `Efectos`, `Escena` (`SceneRenderer`, `LoteEstatico`, `OclusionHiZ`, `DescarteObjetos`, `OrdenDibujo`, `RenderTarget`), `Estadisticas`, `Lineas`, `LuzHorneada` (`xatlas`), `Mallas` (`MeshRenderer`, `Clusteres`, `NivelesDetalle`), `Preview`, `Render2D`, `Shaders`, `Sombras`, `Terreno` (CDLOD), `Texturas`, `UI` (`AtlasFuente`, `CanvasRenderer3D`) |
| `Runtime` | `Runtime/{Android}` | `NucleoRuntimeJuego`, punto de entrada standalone escritorio (`main_juego.cpp`) y Android (`MainAndroid.cpp`, `GestorAssetsAndroid`) |
| `Scenes` | `Scenes/{Editor,Indice,Juego,Registro,Serializacion}` | `GameScene`, `SceneRegistry`, `VistasComponentes`, `EditorController`, `GizmoController`, herramientas de edición en la vista (`HerramientaCanvas`, `HerramientaCanvas3D`, `HerramientaTerreno`, `HerramientaTilemap`), `AplicadorPropiedadesEscena`, `RastreadorCambiosEscena`, `VigilanteEscenaExterna`, `SceneSerializer`, `ManifiestoAssets`, `RutasReescritura`, `CatalogoEscenasJuego`, `CambioEscenaJuego`, `CompiladorScriptsEscena`, `GestorCamarasEscena`, `CapaInterfazJuego`, `Canvas3D`, `RecolectorCanvas` |
| `States` | `States/` | `ApplicationStateMachine` (`MainMenu`, `Editing`, `Debugging`, `Playing`, `Exiting`) y `OrquestadorEstadoGUI` |
| `Terminal` | `Terminal/` | `TerminalSession` (ConPTY en Windows / `openpty`+`fork` en POSIX) y `TerminalEmulator` (emulador VT/ANSI/256/RGB/DEC-2026) |
| `Toolchains` | `Toolchains/` | `CatalogoToolchains`, `GestorToolchains` (detección, instalación concurrente, ADB, emulador, scrcpy) |
| `UI` | `UI/{KotlinUI}` | Motor de UI nativa CPU puro (`LienzoUI`, `SistemaUI`, `LayoutCanvas`, `EdicionRectUI`) y enlace JVM `MotorInterfazKotlin` |
| `WebUI` | `WebUI/` | `WebUIRuntime`, `IWebUIBackend`, `BackendCefWebUI` (C++20 pimpl + OSR), `BackendAndroidWebView`, `BackendNullWebUI`, `VistasWebUI`, `EstadoInterfaces` |

---

## 3. Contratos Strategy: interfaces y realizaciones

Convenciones de relaciones: `<|--` herencia, `<|..` implementación de interfaz, `*--` composición (propiedad), `o--` agregación, `-->` asociación/uso, `..>` dependencia (uso sin propiedad).

Los miembros de `IRenderBackend`, `IPhysicsBackend`, `IAudioBackend`, `IMusicaBackend`, `BackendScript`, `IWebUIBackend`, `IMeshLoader`, `ITextureLoader`, `IEstadoInterfaz`, `IResolutorMateriales`, `IComando` e `IApiEscena` figuran en [DiagramaClases.md](DiagramaClases.md); este diagrama muestra los miembros de las interfaces que solo aparecen aquí.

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

## 4. Dependencias Externas y Bibliotecas Integradas

```mermaid
flowchart LR
    MOTOR["libfunshi_engine (C++17)"]

    subgraph INTERNAS ["Bibliotecas Internas del Proyecto"]
        DIAG["funshi_diagnostics_core"]
        PROJ["funshi_project_core"]
        LOC["funshi_localizacion"]
        FASS["External/FunshiEngineAssets"]
        FESC["External/FunshiEngineSceneSerialization"]
    end

    subgraph GRAFICOS ["Gráficos, Ventana y Geometría"]
        GL["OpenGL 3.3 / 4.3 Core (Desktop) · OpenGL ES 3.0 (Android)"]
        GLFW["GLFW 3 (Desktop) / GameActivity + EGL (Android)"]
        IMGUI["Dear ImGui + ImGuizmo + ImGuiColorTextEdit"]
        GLM["GLM"]
        ASSIMP["Assimp (USE_ASSIMP)"]
        MESHOPT["meshoptimizer (LOD + Clústeres)"]
        XATLAS["xatlas (UvLightmap UV2)"]
        STB["stb_image + stb_truetype"]
    end

    subgraph SIM ["Simulación, Audio y Utilidades"]
        BULLET["Bullet Physics (Dynamics, Collision, LinearMath)"]
        MINIAUDIO["miniaudio (SFX + Streaming + 3D + AAudio)"]
        JSON["nlohmann/json"]
        MINIZ["miniz (External/miniz: ZIP .fmod + codificador PNG)"]
    end

    subgraph OPC ["Opciones de Compilación"]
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

## 5. Catálogo de Patrones de Diseño y Contratos Técnicos

| Patrón | Clases e interfaces en el código | Propósito técnico |
|---|---|---|
| **Strategy** | `IRenderBackend`, `IPhysicsBackend`, `IAudioBackend`, `IMusicaBackend`, `BackendScript`, `IWebUIBackend`, `IMeshLoader`, `ITextureLoader`, `IEstadoInterfaz`, `IServicioDrop`, `IServicioPortapapeles`, `IResolutorMateriales`, `IPreviewMaterial`, `IApiEscena`, `IResolutorIconos`, `IReglaIcono` | Intercambio de implementaciones reales por dobles headless en pruebas y aislamiento de APIs de plataforma |
| **Facade** | `GameScene`, `PhysicsEngine`, `AudioEngine`, `GUIManager`, `MenuGUI`, `FileManager`, `EditorConfig`, `GestorDeProyectos`, `WebUIRuntime`, `ScriptRuntime` | Punto de entrada estable que oculta composición interna, hilos y dependencias de terceros |
| **Command** | `IComando`, `GestorComandos` (tope 50), `ComandoAgrupado`, 16 comandos concretos en `Comandos/`, `CambioPanel::ComandoFuncion` y `ComandoReplica` (`Scenes/Editor/EdicionMultiple.cpp`) | Deshacer/rehacer transversal, resolución segura por ID de objeto y paridad GUI ↔ `IApiEscena` |
| **Observer / Pub-Sub** | `EventBus` (escena, `ObjetoHandle`), `EditorEventBus` (GUI, 15 tipos), `EventosScript` (scripts), `AvisosEscenaScript`, `DatosPartida::suscribirCambio` | Comunicación desacoplada con copias instantáneas y límite de recursión (`16`) |
| **State** | `ApplicationStateMachine` + `OrquestadorEstadoGUI`, `EstadoExportacion`, `MaquinaEstadosAnimacion`, `TerminalEmulator::Estado` | Transiciones explícitas libres de GUI y verificables en pruebas unitarias |
| **MVP** | `GUI/MenusGUI/`: `MenuModel` (puro) ← `StartMenuPresenter` / `MenuView` ← `MenuGUI` | Lógica del menú de inicio desacoplada de ImGui/GLFW |
| **Flyweight / Cache** | `AssetManager`, `TextureManager`, `GestorShaders`, `PrefabLibrary`, `CacheLotesEstaticos`, `CacheSombras`, `CacheArtefactosCpp` | Reutilización de recursos pesados en CPU/GPU/disco con invalidación por firma o `revision` |
| **Factory + Registry** | `CatalogoComponentes` (42 descriptores), `ComponentFactory`, `GameObjectFactory`, `CatalogoPropiedades` (31 componentes) | Creación, validación de prerrequisitos, iconos y paneles guiados por tabla única |
| **Pimpl** | `AudioEngine::Impl`, `MiniAudioBackend::Impl`, `TerminalSession::Impl`, `EstadoInterfaces::Impl`, `BackendCefImpl` | Aislamiento de cabeceras pesadas o C++20 (`miniaudio`, `CEF`, `Win32`/`ConPTY`) |
| **RAII** | `MeshGPU`, `TextureGL`, `LineBatch`, `RenderTarget`, `ShaderProgram`, `LectorZip`, `GuardCargaLote`, `TareasScript::DuenoEnCurso`, `CronometroEstadisticas` | Liberación determinista de recursos GPU, descriptores y estados temporales |
| **POD C-ABI Append-Only** | `MotorScript::ApiScriptGameObject` (v19), `MotorScript::ScriptServices` (v32), `FunshiMods::ApiModServicios` (v2, `version` en offset 0) | Frontera binaria estable entre el motor y bibliotecas dinámicas de scripts o mods |
| **Template Method** | `Entity::serializeEntity`/`deserializeEntity` → `serializeLocalAtributes`/`deserializeLocalAtributes`; `Component::saveComponent`/`loadComponent` → `serializeComponent`/`deserializeComponent` | Formato binario uniforme delegando únicamente el payload específico de cada subclase |
