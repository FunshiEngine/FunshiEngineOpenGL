# UML-Architektur — FunshiEngineOpenGL

[Español](ArquitecturaUML.md) · [English](ArquitecturaUML.en.md) · [Português](ArquitecturaUML.pt.md) · [Русский](ArquitecturaUML.ru.md) · **Deutsch** · [日本語](ArquitecturaUML.ja.md)

Architektur von `FunshiEngineGL/src/` in Mermaid-Diagrammen.

---

## Inhaltsverzeichnis der UML-Dokumentation

| Dokument | Technische Schritt-für-Schritt-Abdeckung |
|---|---|
 [ArquitecturaUML.de.md](ArquitecturaUML.de.md) | Globale Schichten, Einstiegspunkte, Kompilierung, Übersicht der 41 Module der obersten Ebene (einschließlich `ImGui/`, Drittanbietercode), Strategy-Verträge, Abhängigkeiten und Entwurfsmuster |
| [DiagramaClases.de.md](DiagramaClases.de.md) | Vollständige UML-Klassendiagramme pro Subsystem (Schnittstellen, Vererbung, Komposition, Eigentümerschaft) |
| [FlujoArranqueYBucle.de.md](FlujoArranqueYBucle.de.md) | Start-/Beendigungssequenz (Editor, Desktop-Runtime und Android), Schleife pro Frame, Zustandsautomat (FSM), Eingabe, GUI/MVP, `EditorEventBus`, Lokalisierung und `Comandos` |
 [PipelineRenderizado.de.md](PipelineRenderizado.de.md) | OpenGL-3.3/4.3/GLES3-Backend, Shader (21 Programme und 3 Fragmente), genaue Reihenfolge pro Frame, Schatten, Culling/LOD/Cluster/Instancing/`LoteEstatico`/Hi-Z, CDLOD-Terrain, 2D, Partikel, 3D-SDF-Canvas und Post-Processing |
 [EscenaFisicaAudioAnimacion.de.md](EscenaFisicaAudioAnimacion.de.md) | `Entity`/`GameObject`/`SceneRegistry`, Katalog der 42 Komponenten, binäre Serialisierung v2 (`FOB2`), `SceneAssets.json`, `Prefab` v3, `GameScene::update`, Bullet + Sensoren + Ebenen, 2D-/Transform-/Skelettanimation, `NavGrid2D`, Partikel, Audio/Musik und native/3D-/Kotlin-UI |
 [ScriptingEventosYExtension.de.md](ScriptingEventosYExtension.de.md) | `ScriptRuntime`, ABI v0.0.45 (`ApiScriptGameObject` v19 und `ScriptServices` v32), Reflexion, C++/Java/Kotlin/Rust-Backends, transitiver `#include`-Cache, `EventosScript`, `DatosPartida`, `Hilos`/`TareasScript`, `.fmod`-Mods, UDP-Netzwerk (`Red`) und `WebUI` (CEF/Android) |
| [PersistenciaHerramientasYExportacion.de.md](PersistenciaHerramientasYExportacion.de.md) | `AssetManager`/`TextureManager`, `FileManager`/`Proceso`/Watcher, `EditorConfig`/`ConfigPersistence`/`ConfigRendimiento`/`ProjectPaths`, `GestorDeProyectos`, `ControlVersiones` (Git), UDP-Kanal `Control`, `Inspeccion` (`IApiEscena`), PTY-`Terminal`, Desktop-/Android-`Exportador`, `Toolchains` und `Diagnosticos` |

API-Referenz (jede Klasse, jedes Struct, jedes Enum und jede Funktion aus `FunshiEngineGL/src/`, nach Modul): [doc/api/README.de.md](../api/README.de.md).

---

## 1. Schichtenarchitektur und Einstiegspunkte

Die Engine wird zu einer zentralen Bibliothek (`funshi_engine`) kompiliert, die je nach Kompilierungsziel von drei verschiedenen Einstiegspunkten verwendet wird:

- **Desktop-Editor**: `src/main.cpp` (`MainArranque.cpp`, `MainGUI.cpp`, `MainBucle.cpp`).
- **Exportiertes Desktop-Spiel**: `src/Runtime/main_juego.cpp` (`BUILD_RUNTIME=ON`, ohne `GUIManager` und ohne Editor-Panels).
- **Exportiertes Android-Spiel**: `src/Runtime/Android/MainAndroid.cpp` (`FUNSHI_GLES3=ON`, basierend auf `GameActivity`, EGL und `NucleoRuntimeJuego`).

```mermaid
flowchart TD
    subgraph ENTRADA ["Einstiegspunkte"]
        E_ED["Desktop-Editor: main.cpp + MainArranque / MainGUI / MainBucle"]
        E_RT["Desktop-Runtime: Runtime/main_juego.cpp"]
        E_AN["Android-Runtime: Runtime/Android/MainAndroid.cpp + NucleoRuntimeJuego"]
    end

    subgraph ORQ ["Anwendungsorchestrierung und Zustand"]
        ASM["States: ApplicationStateMachine + OrquestadorEstadoGUI"]
        GP["Proyectos: GestorDeProyectos + LayoutInterfazProyecto"]
        EC["Configuracion: EditorConfig + ConfigPersistence + ConfigRendimiento + ProjectPaths"]
        INP["Input: EditorInput + InputScripts + MapaAccionesJuego"]
        CTL["Control: PuenteControlEditor + AccionesControlEditor"]
        INS["Inspeccion: InspeccionEscena (IApiEscena)"]
    end

    subgraph INTERFAZ ["Präsentationsschicht des Editors"]
        GM["GUIManager + EditorEventBus"]
        MENU["GUI/MenusGUI (MVP): MenuGUI + StartMenuPresenter + MenuModel + MenuView"]
        PAN["GUI/*: DockSpaceInterface, SceneSelectedInterface, SettingsObjectInterface, ContentFolderInterface, TerminalInterface, Workspaces"]
        LOC["Localizacion: Textos.inc + Localizacion"]
    end

    subgraph DOMINIO ["Szenen- und Simulationsdomäne"]
        GS["Scenes: GameScene + SceneRegistry + EditorController + SceneSerializer + EventBus"]
        ENT["Entity + Objetos: Entity, GameObject, CatalogoComponentes (42), Prefab"]
        CMD["Comandos: GestorComandos + 16 konkrete IComando"]
        ANI["Animacion: MaquinaEstadosAnimacion, EvaluadorEsqueleto, ClipAnimacion"]
        NAV["Navegacion: NavGrid2D"]
        PAR["Particulas: SistemaParticulas + PerfilParticula"]
        UI["UI: LienzoUI + SistemaUI + LayoutCanvas + MotorInterfazKotlin"]
    end

    subgraph SUBSISTEMAS ["Technische Subsysteme und Fassaden"]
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

    subgraph DRIVERS ["Konkrete Backends (Strategy) und Basis"]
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

### Kompilierung (`FunshiEngineGL/CMakeLists.txt`)

- **Konsistenter Class-Key**: Sofern der Compiler es unterstützt, wird `-Werror=mismatched-tags` (GCC/Clang) bzw. `/we4099` (MSVC) hinzugefügt; eine Vorwärtsdeklaration mit einem anderen Class-Key (`class`/`struct`) als in der Definition ist ein Kompilierfehler.
- **`runtime-compile-check`**: `OBJECT`-Bibliothek mit `src/Runtime/main_juego.cpp`, gelinkt gegen `funshi_engine` und `glfw` (nur bei `NOT BUILD_RUNTIME AND NOT ANDROID`); kompiliert den Einstiegspunkt des exportierten Spiels bei jedem Editor-Build, ohne ihn zu linken.
- **Pro Konfiguration generierte Header**: `file(GENERATE)` schreibt `generated/$<CONFIG>/RutasPluginsMods.h` mit den `$<TARGET_FILE:...>`-Pfaden der Plugins `mods-test-plugin-*`, einmal pro Generator-Konfiguration, und `mods-tests` fügt seinen Include-Pfaden den Ordner seiner Konfiguration hinzu.

---

## 2. Vollständige Modulübersicht (`FunshiEngineGL/src/`)

Der Quellbaum ist in 41 funktionale Verzeichnisse sowie die Wurzel-Anwendungseinheiten gegliedert:

| Modul | Pfad in `FunshiEngineGL/src/` | Hauptverantwortung |
|---|---|---|
| Anwendungswurzel | `main.cpp`, `MainArranque.cpp`, `MainGUI.cpp`, `MainBucle.cpp`, `MainDetalle.h`, `Ventana.*`, `EngineTime.*` | Composition Root des Editors, GLFW/OpenGL-4.3→3.3-Core-Kontext, `Time`-Uhr, Lebenszyklus und geordnetes Herunterfahren |
 `Animacion` | `Animacion/` | Skelett (`DatosEsqueleto` mit `Hueso`, `NodoEsqueleto`, `ClipEsqueletico` und `CanalHueso`), `EvaluadorEsqueleto`, `ClipAnimacion`, `GrafoAnimacion` (`ParametroAnimacion`, `EstadoAnimacion`, `TransicionAnimacion`, `CondicionTransicionAnim`) und `MaquinaEstadosAnimacion` (reine CPU) |
| `Assets` | `Assets/{Imagenes,Mallas,Tiles,Tipos}` | Flyweight-Caches (`AssetManager`, `TextureManager`), `Mesh`, `Image`, `AssimpMeshLoader`, `StbImageLoader`, `LienzoSprite`, `Tileset`, `TiposArchivo` |
| `Audio` | `Audio/` | Nebenläufige Fassade `AudioEngine` mit Befehlswarteschlange, `MiniAudioBackend` (dekodierte SFX + 3D + Streaming), `NullAudioBackend`, `GestorMusica` |
 `Behaviour` | `Behaviour/{Backends,Reflection}` | `ScriptRuntime`, `IScriptBehaviour`, ABI `ApiScriptGameObject` v19 / `ScriptServices` v32 (`v0.0.45`), Reflexion, `EventosScript`, `DatosPartida`, `ManifiestoScriptsPrecompilados` und 4 Backends (C++/Java/Kotlin/Rust) |
| `Comandos` | `Comandos/{Componentes,Objetos,Terreno,Tilemap,Transform}` | Command-Muster (`IComando`, `GestorComandos`, `ComandoAgrupado`) und 16 konkrete rückgängig machbare Befehle |
| `Configuracion` | `Configuracion/{Proyecto}` | `EditorConfig`, `ConfigPersistence` (atomares Schreiben + 3-Wege-Merge), `ConfigRendimiento`, `ProjectPaths`, `ProjectManager`, `ArchivoProyecto` (`.fnep`), `RegistroProyectos`, `ImportarProyecto`, `Apariencia`, `AtajosTecladoEditor` |
| `Control` | `Control/` | Lokaler UDP-Automatisierungskanal (`127.0.0.1`) (`PuenteControlEditor`, `ProtocoloControl` v1, `AccionesControlEditor`, `EstadisticasControl`) |
| `ControlVersiones` | `ControlVersiones/` | Shell-freie Git/GitHub-Integration (`GitProyecto`, asynchroner `ServicioGit`) |
| `Diagnosticos` | `Diagnosticos/` | `RegistroDiagnosticos` (Ringpuffer mit 2000 Ereignissen, JSONL-Persistenz pro Projekt/global, Deduplizierung per Schlüssel) |
| `Entity` | `Entity/` | Basisklasse `Entity` (Komponenten-Eigentümerschaft, Hierarchie, globaler `Transform`-Cache, `SocketHueso`, Serialisierung v2 `FOB2`) |
| `Estructuras` | `Estructuras/{ListasEnlazadas,MetodosDeOrdenamiento,Nodos,Position,Trees}` | Generische Header-only-Container (`ListaDE`, `PriorityListaDE`, `ListMergeSort`, `ArbolEnlazado`, `ArbolBinarioEnlazado`, `MinHeap`, `MaxHeap`) |
| `Events` | `Events/` | Pub/Sub-Busse mit Tokens und Reentrancy-Schutz (Szenen-`EventBus` mit `ObjetoHandle` und GUI-`EditorEventBus` mit 15 Ereignissen) |
| `ExcepcionesCPP` | `ExcepcionesCPP/{ExcepcionesEstructuras}` | `Throwable`, `RuntimeException` (mit nativem Backtrace), `InvalidOperationException`, `InvalidPositionException`, `EmptyTreeException`, `EmptyListException` |
| `Exportador` | `Exportador/` | Standalone-Export für Linux/Windows (`GameExporter`, `ImportacionesPE`, `DescubrimientoScripts`, `ExportarEscenas`, `IconoYFirmaExportacion`, `EstadoExportacion`) und Android (`ExportadorAndroid`) |
| `FileManager` | `FileManager/{Drop,Portapapeles,Procesos}` | Fassade `FileManager`, `FileSelection`, `FileSystemWatcher` (`inotify`/Polling), `ReceptorDropGlfw`, `PortapapelesSistema`, `Proceso` (ohne Shell) |
| `Fisicas` | `Fisicas/` | `PhysicsEngine` (Fassade), `IPhysicsBackend`, `BulletPhysicsAdapter`, `FiltroCapasFisica`, `DetectorColisionesSinCuerpo`, `CascoConvexo`, `FormaFisicaTerreno` |
| `GestorDeArchivos` | `GestorDeArchivos/` | Dateibaummodell (`File`, `Carpeta`, `GestorDeArchivos`) und binäre Datenströme (`Binario`) |
 `GUI` | `GUI/*` (18 Unterordner plus `GeneralUserInterface.{h,cpp}` und `WindowNames.{h,cpp}`) | Basisklasse `GeneralUserInterface`, Titel `WindowNames` und Unterordner `DockSpaceGUI` (`DockSpaceInterface`), `MenusGUI` (MVP), `ObjetosGUI` (42 `Settings*`-Panels), `SceneGUI`, `FileManagerGUI`, `EditorTexto`, `Terminal`, `ModsGUI`, `EfectosGUI`, `Escenas`, `EspaciosTrabajo` (4 Arbeitsbereiche), `Estadisticas`, `Estado`, `Export`, `Navegacion`, `SimuladorMovil`, `Tema`, `Widgets` |
| `GUIManager` | `GUIManager/` | Zentrale Fabrik und Registrierung der Editor-Fenster, Eigentümer von `EditorEventBus`, `FileManager` sowie Drop-/Zwischenablage-Diensten |
| `Herramientas` | `Herramientas/{IconosGUI,TreeGUI}` | `LimitesSerializacion`, `MaterialPresets`, `PathUtils`, `TypeUtils` (`nombreSimpleTipo`), `TreeIG`, `IconosGUI`, `CatalogoIconos` |
| `Hilos` | `Hilos/` | Hauptthread-Affinität (`HiloActual`), Worker-Pool (`MotorHilos`) und Aufgaben pro Skript-Eigentümer (`TareasScript`) |
 `Iluminacion` | `Iluminacion/` | Lichtsammlung (`LightSystem`), Auswahl nach Einfluss (`SeleccionLuces`, bis zu 16 Lichter pro Draw-Call, `LightSystem::kMaxLights`) und Schattenmatrizen (`MatrizLuz`) |
| `ImGui` | `ImGui/` | Integriertes Dear ImGui mit den Backends `imgui_impl_glfw` und `imgui_impl_opengl3` |
| `Input` | `Input/{Acciones}` | `EditorInput`, `IEstadoInterfaz`, `EstadoOrbita`, `AtajosEditor`, `InputScripts`, `MapaAccionesJuego` (`InputActions.json`) |
 `Inspeccion` | `Inspeccion/` | Headless-API zur Inspektion und rückgängig machbaren Mutation (`IApiEscena` v1, `InspeccionEscena`, `CatalogoPropiedades` für 31 Komponenten, `TextoValor`) |
 `Localizacion` | `Localizacion/` | Positionstabelle `Textos.inc` (6 Sprachen × `Localizacion::kCantidadTextos` Einträge; bei 968 Einträgen pro Sprache 5808 Texte) mit O(1)-Zugriff und `static_assert` zur Kompilierungszeit |
| `Matematicas` | `Matematicas/` | `StructVec3.h` (Header-only `vec3` und `vec2`, kompatibel mit C++-Skripten) |
| `Mods` | `Mods/{Api,Carga,Formato}` | System für native `.fmod`-Mods (`ApiMod` v2, `ManifiestoMod`, `LectorZip` mit Anti-Zip-Slip, `GestorMods` mit topologischer Sortierung nach Kahn, `CargadorMods`, `RegistroPanelesMods`) |
| `Navegacion` | `Navegacion/` | `NavGrid2D` (2.5D-Baking per Raycasts, Randkosten, A* in 8 Richtungen, String-Pulling-Glättung) |
 `Objetos` | `Objetos/{Componentes/*}` | `GameObject`, `ObjetoHandle`, `SimpleObject`, `ObjetoEscena`, `GameObjectFactory`, `ClonadorObjetos`, `PortapapelesComponente`, `Prefab`, `PrefabLibrary`, `TagRegistry`, `CatalogoComponentes` (42 Deskriptoren) und Komponenten in 12 Kategorien |
| `Particulas` | `Particulas/{Perfil}` | Deterministisches `SistemaParticulas` (reine CPU), `Particula`, `ParametrosEmisor`, `ParticulasBuilder`, `PerfilParticula`, `LectorPerfil`, `EscritorPerfil` |
| `Proyectos` | `Proyectos/` | `GestorDeProyectos` (Lebenszyklus des aktiven Projekts und Multi-Szene), `LayoutInterfazProyecto` (`imgui.ini`), `VigilanteArchivosMemory` |
| `Red` | `Red/` | Nicht-blockierender `SocketUdp`, `ProtocoloRed` v3 (`"FNSH"`, SipHash-2-4), `SesionRed` (2-stufiger Handshake + zuverlässige Pakete + RTT/Paketverlust), `RedScripts` (Fragmentierung, asynchrones DNS, Szenensynchronisation) |
| `Rendering` | `Rendering/*` (15 Unterordner) | `Backend`, `Cielo`, `Efectos`, `Escena` (`SceneRenderer`, `LoteEstatico`, `OclusionHiZ`, `DescarteObjetos`, `OrdenDibujo`, `RenderTarget`), `Estadisticas`, `Lineas`, `LuzHorneada` (`xatlas`), `Mallas` (`MeshRenderer`, `Clusteres`, `NivelesDetalle`), `Preview`, `Render2D`, `Shaders`, `Sombras`, `Terreno` (CDLOD), `Texturas`, `UI` (`AtlasFuente`, `CanvasRenderer3D`) |
| `Runtime` | `Runtime/{Android}` | `NucleoRuntimeJuego`, Desktop-Standalone-Einstiegspunkt (`main_juego.cpp`) und Android (`MainAndroid.cpp`, `GestorAssetsAndroid`) |
 `Scenes` | `Scenes/{Editor,Indice,Juego,Registro,Serializacion}` | `GameScene`, `SceneRegistry`, `VistasComponentes`, `EditorController`, `GizmoController`, Bearbeitungswerkzeuge in der Ansicht (`HerramientaCanvas`, `HerramientaCanvas3D`, `HerramientaTerreno`, `HerramientaTilemap`), `AplicadorPropiedadesEscena`, `RastreadorCambiosEscena`, `VigilanteEscenaExterna`, `SceneSerializer`, `ManifiestoAssets`, `RutasReescritura`, `CatalogoEscenasJuego`, `CambioEscenaJuego`, `CompiladorScriptsEscena`, `GestorCamarasEscena`, `CapaInterfazJuego`, `Canvas3D`, `RecolectorCanvas` |
| `States` | `States/` | `ApplicationStateMachine` (`MainMenu`, `Editing`, `Debugging`, `Playing`, `Exiting`) und `OrquestadorEstadoGUI` |
| `Terminal` | `Terminal/` | `TerminalSession` (ConPTY unter Windows / `openpty`+`fork` unter POSIX) und `TerminalEmulator` (VT/ANSI/256/RGB/DEC-2026-Emulator) |
| `Toolchains` | `Toolchains/` | `CatalogoToolchains`, `GestorToolchains` (Erkennung, nebenläufige Installation, ADB, Emulator, scrcpy) |
| `UI` | `UI/{KotlinUI}` | Reine CPU-basierte native UI-Engine (`LienzoUI`, `SistemaUI`, `LayoutCanvas`, `EdicionRectUI`) und JVM-Brücke `MotorInterfazKotlin` |
| `WebUI` | `WebUI/` | `WebUIRuntime`, `IWebUIBackend`, `BackendCefWebUI` (C++20 Pimpl + OSR), `BackendAndroidWebView`, `BackendNullWebUI`, `VistasWebUI`, `EstadoInterfaces` |

---

## 3. Strategy-Verträge: Schnittstellen und Realisierungen

Beziehungskonventionen: `<|--` Vererbung, `<|..` Schnittstellenimplementierung, `*--` Komposition (Besitz), `o--` Aggregation, `-->` Assoziation/Verwendung, `..>` Abhängigkeit (Verwendung ohne Besitz).

Die Member von `IRenderBackend`, `IPhysicsBackend`, `IAudioBackend`, `IMusicaBackend`, `BackendScript`, `IWebUIBackend`, `IMeshLoader`, `ITextureLoader`, `IEstadoInterfaz`, `IResolutorMateriales`, `IComando` und `IApiEscena` stehen in [DiagramaClases.de.md](DiagramaClases.de.md); dieses Diagramm zeigt die Member der Schnittstellen, die nur hier vorkommen.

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

## 4. Externe Abhängigkeiten und integrierte Bibliotheken

```mermaid
flowchart LR
    MOTOR["libfunshi_engine (C++17)"]

    subgraph INTERNAS ["Interne Projektbibliotheken"]
        DIAG["funshi_diagnostics_core"]
        PROJ["funshi_project_core"]
        LOC["funshi_localizacion"]
        FASS["External/FunshiEngineAssets"]
        FESC["External/FunshiEngineSceneSerialization"]
    end

    subgraph GRAFICOS ["Grafik, Fenster und Geometrie"]
        GL["OpenGL 3.3 / 4.3 Core (Desktop) · OpenGL ES 3.0 (Android)"]
        GLFW["GLFW 3 (Desktop) / GameActivity + EGL (Android)"]
        IMGUI["Dear ImGui + ImGuizmo + ImGuiColorTextEdit"]
        GLM["GLM"]
        ASSIMP["Assimp (USE_ASSIMP)"]
        MESHOPT["meshoptimizer (LOD + Cluster)"]
        XATLAS["xatlas (UvLightmap UV2)"]
        STB["stb_image + stb_truetype"]
    end

    subgraph SIM ["Simulation, Audio und Werkzeuge"]
        BULLET["Bullet Physics (Dynamics, Collision, LinearMath)"]
        MINIAUDIO["miniaudio (SFX + Streaming + 3D + AAudio)"]
        JSON["nlohmann/json"]
        MINIZ["miniz (External/miniz: ZIP .fmod + PNG-Encoder)"]
    end

    subgraph OPC ["Kompilierungsoptionen"]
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

## 5. Katalog der Entwurfsmuster und technischen Verträge

| Muster | Klassen und Schnittstellen im Code | Technischer Zweck |
|---|---|---|
 **Strategy** | `IRenderBackend`, `IPhysicsBackend`, `IAudioBackend`, `IMusicaBackend`, `BackendScript`, `IWebUIBackend`, `IMeshLoader`, `ITextureLoader`, `IEstadoInterfaz`, `IServicioDrop`, `IServicioPortapapeles`, `IResolutorMateriales`, `IPreviewMaterial`, `IApiEscena`, `IResolutorIconos`, `IReglaIcono` | Austausch realer Implementierungen durch Headless-Doubles in Tests sowie Isolation von Plattform-APIs |
| **Facade** | `GameScene`, `PhysicsEngine`, `AudioEngine`, `GUIManager`, `MenuGUI`, `FileManager`, `EditorConfig`, `GestorDeProyectos`, `WebUIRuntime`, `ScriptRuntime` | Stabiler Einstiegspunkt, der interne Komposition, Threads und Drittanbieter-Abhängigkeiten kapselt |
 **Command** | `IComando`, `GestorComandos` (Limit 50), `ComandoAgrupado`, 16 konkrete Befehle in `Comandos/`, `CambioPanel::ComandoFuncion` und `ComandoReplica` (`Scenes/Editor/EdicionMultiple.cpp`) | Durchgängiges Rückgängigmachen/Wiederherstellen, sichere Auflösung per Objekt-ID und Parität GUI ↔ `IApiEscena` |
| **Observer / Pub-Sub** | `EventBus` (Szene, `ObjetoHandle`), `EditorEventBus` (GUI, 15 Typen), `EventosScript` (Skripte), `AvisosEscenaScript`, `DatosPartida::suscribirCambio` | Entkoppelte Kommunikation mit Momentaufnahmen und Rekursionslimit (`16`) |
| **State** | `ApplicationStateMachine` + `OrquestadorEstadoGUI`, `EstadoExportacion`, `MaquinaEstadosAnimacion`, `TerminalEmulator::Estado` | Explizite Zustandsübergänge ohne GUI-Abhängigkeit, in Unit-Tests verifizierbar |
| **MVP** | `GUI/MenusGUI/`: `MenuModel` (rein) ← `StartMenuPresenter` / `MenuView` ← `MenuGUI` | Logik des Startmenüs entkoppelt von ImGui/GLFW |
| **Flyweight / Cache** | `AssetManager`, `TextureManager`, `GestorShaders`, `PrefabLibrary`, `CacheLotesEstaticos`, `CacheSombras`, `CacheArtefactosCpp` | Wiederverwendung schwerer CPU-/GPU-/Datenträger-Ressourcen mit Invalidierung über Signatur oder `revision` |
 **Factory + Registry** | `CatalogoComponentes` (42 Deskriptoren), `ComponentFactory`, `GameObjectFactory`, `CatalogoPropiedades` (31 Komponenten) | Erstellung, Voraussetzungsprüfung, Symbole und Panels gesteuert durch eine zentrale Tabelle |
| **Pimpl** | `AudioEngine::Impl`, `MiniAudioBackend::Impl`, `TerminalSession::Impl`, `EstadoInterfaces::Impl`, `BackendCefImpl` | Isolation schwerer oder C++20-Header (`miniaudio`, `CEF`, `Win32`/`ConPTY`) |
| **RAII** | `MeshGPU`, `TextureGL`, `LineBatch`, `RenderTarget`, `ShaderProgram`, `LectorZip`, `GuardCargaLote`, `TareasScript::DuenoEnCurso`, `CronometroEstadisticas` | Deterministische Freigabe von GPU-Ressourcen, Deskriptoren und temporären Zuständen |
 **POD C-ABI Append-Only** | `MotorScript::ApiScriptGameObject` (v19), `MotorScript::ScriptServices` (v32), `FunshiMods::ApiModServicios` (v2, `version` bei Offset 0) | Stabile Binärgrenze zwischen der Engine und dynamischen Skript- oder Mod-Bibliotheken |
| **Template Method** | `Entity::serializeEntity`/`deserializeEntity` → `serializeLocalAtributes`/`deserializeLocalAtributes`; `Component::saveComponent`/`loadComponent` → `serializeComponent`/`deserializeComponent` | Einheitliches Binärformat, das ausschließlich die typspezifische Nutzlast an jede Unterklasse delegiert |
