# Arquitetura UML — FunshiEngineOpenGL

[Español](ArquitecturaUML.md) · [English](ArquitecturaUML.en.md) · **Português** · [Русский](ArquitecturaUML.ru.md) · [Deutsch](ArquitecturaUML.de.md) · [日本語](ArquitecturaUML.ja.md)

Arquitetura de `FunshiEngineGL/src/` em diagramas Mermaid.

---

## Índice de Documentação UML

| Documento | Cobertura técnica passo a passo |
|---|---|
| [ArquitecturaUML.pt.md](ArquitecturaUML.pt.md) | Camadas globais, pontos de entrada, compilação, mapa dos 41 módulos de primeiro nível (incluindo `ImGui/`, código de terceiros), contratos Strategy, dependências e padrões de projeto |
| [DiagramaClases.pt.md](DiagramaClases.pt.md) | Diagramas de classes UML completos por subsistema (interfaces, herança, composição, propriedade) |
| [FlujoArranqueYBucle.pt.md](FlujoArranqueYBucle.pt.md) | Sequência de inicialização/encerramento (Editor, Runtime Desktop e Android), loop por quadro, FSM de estados, entrada, GUI/MVP, `EditorEventBus`, localização e `Comandos` |
| [PipelineRenderizado.pt.md](PipelineRenderizado.pt.md) | Backend OpenGL 3.3/4.3/GLES3, shaders (21 programas e 3 fragmentos), ordem exata por quadro, sombras, culling/LOD/clusters/instanciação/`LoteEstatico`/Hi-Z, terreno CDLOD, 2D, partículas, Canvas 3D SDF e pós-processamento |
| [EscenaFisicaAudioAnimacion.pt.md](EscenaFisicaAudioAnimacion.pt.md) | `Entity`/`GameObject`/`SceneRegistry`, catálogo de 42 componentes, serialização binária v2 (`FOB2`), `SceneAssets.json`, `Prefab` v3, `GameScene::update`, Bullet + sensores + camadas, animação 2D/Transform/esquelética, `NavGrid2D`, partículas, áudio/música e UI nativa/3D/Kotlin |
| [ScriptingEventosYExtension.pt.md](ScriptingEventosYExtension.pt.md) | `ScriptRuntime`, ABI v0.0.45 (`ApiScriptGameObject` v19 e `ScriptServices` v32), reflexão, backends C++/Java/Kotlin/Rust, cache transitivo de `#include`, `EventosScript`, `DatosPartida`, `Hilos`/`TareasScript`, mods `.fmod`, rede UDP (`Red`) e `WebUI` (CEF/Android) |
| [PersistenciaHerramientasYExportacion.pt.md](PersistenciaHerramientasYExportacion.pt.md) | `AssetManager`/`TextureManager`, `FileManager`/`Proceso`/watchers, `EditorConfig`/`ConfigPersistence`/`ConfigRendimiento`/`ProjectPaths`, `GestorDeProyectos`, `ControlVersiones` (Git), canal UDP `Control`, `Inspeccion` (`IApiEscena`), `Terminal` PTY, `Exportador` Desktop/Android, `Toolchains` e `Diagnosticos` |

Referência de API (cada classe, struct, enum e função de `FunshiEngineGL/src/`, por módulo): [doc/api/README.pt.md](../api/README.pt.md).

---

## 1. Arquitetura em Camadas e Pontos de Entrada

A engine compila em uma biblioteca central (`funshi_engine`) consumida por três pontos de entrada distintos conforme o alvo de compilação:

- **Editor desktop**: `src/main.cpp` (`MainArranque.cpp`, `MainGUI.cpp`, `MainBucle.cpp`).
- **Jogo exportado desktop**: `src/Runtime/main_juego.cpp` (`BUILD_RUNTIME=ON`, sem `GUIManager` nem painéis de edição).
- **Jogo exportado Android**: `src/Runtime/Android/MainAndroid.cpp` (`FUNSHI_GLES3=ON`, sobre `GameActivity`, EGL e `NucleoRuntimeJuego`).

```mermaid
flowchart TD
    subgraph ENTRADA ["Pontos de Entrada"]
        E_ED["Editor Desktop: main.cpp + MainArranque / MainGUI / MainBucle"]
        E_RT["Runtime Desktop: Runtime/main_juego.cpp"]
        E_AN["Runtime Android: Runtime/Android/MainAndroid.cpp + NucleoRuntimeJuego"]
    end

    subgraph ORQ ["Orquestração de Aplicação e Estado"]
        ASM["States: ApplicationStateMachine + OrquestadorEstadoGUI"]
        GP["Proyectos: GestorDeProyectos + LayoutInterfazProyecto"]
        EC["Configuracion: EditorConfig + ConfigPersistence + ConfigRendimiento + ProjectPaths"]
        INP["Input: EditorInput + InputScripts + MapaAccionesJuego"]
        CTL["Control: PuenteControlEditor + AccionesControlEditor"]
        INS["Inspeccion: InspeccionEscena (IApiEscena)"]
    end

    subgraph INTERFAZ ["Camada de Apresentação do Editor"]
        GM["GUIManager + EditorEventBus"]
        MENU["GUI/MenusGUI (MVP): MenuGUI + StartMenuPresenter + MenuModel + MenuView"]
        PAN["GUI/*: DockSpaceInterface, SceneSelectedInterface, SettingsObjectInterface, ContentFolderInterface, TerminalInterface, Workspaces"]
        LOC["Localizacion: Textos.inc + Localizacion"]
    end

    subgraph DOMINIO ["Domínio de Cena e Simulação"]
        GS["Scenes: GameScene + SceneRegistry + EditorController + SceneSerializer + EventBus"]
        ENT["Entity + Objetos: Entity, GameObject, CatalogoComponentes (42), Prefab"]
        CMD["Comandos: GestorComandos + 16 IComando concretos"]
        ANI["Animacion: MaquinaEstadosAnimacion, EvaluadorEsqueleto, ClipAnimacion"]
        NAV["Navegacion: NavGrid2D"]
        PAR["Particulas: SistemaParticulas + PerfilParticula"]
        UI["UI: LienzoUI + SistemaUI + LayoutCanvas + MotorInterfazKotlin"]
    end

    subgraph SUBSISTEMAS ["Subsistemas Técnicos e Fachadas"]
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

    subgraph DRIVERS ["Backends Concretos (Strategy) e Base"]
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

### Compilação (`FunshiEngineGL/CMakeLists.txt`)

- **Class-key consistente**: quando o compilador suporta, é adicionado `-Werror=mismatched-tags` (GCC/Clang) ou `/we4099` (MSVC); uma declaração antecipada com um class-key (`class`/`struct`) diferente do da definição é um erro de compilação.
- **`runtime-compile-check`**: biblioteca `OBJECT` com `src/Runtime/main_juego.cpp` ligada a `funshi_engine` e `glfw` (apenas com `NOT BUILD_RUNTIME AND NOT ANDROID`); compila sem ligar o ponto de entrada do jogo exportado em cada build do editor.
- **Cabeçalhos gerados por configuração**: `file(GENERATE)` escreve `generated/$<CONFIG>/RutasPluginsMods.h` com os caminhos `$<TARGET_FILE:...>` dos plugins `mods-test-plugin-*`, uma vez por configuração do gerador, e `mods-tests` adiciona aos seus caminhos de inclusão a pasta da sua configuração.

---

## 2. Mapa Completo de Módulos (`FunshiEngineGL/src/`)

A árvore de código-fonte é organizada em 41 diretórios funcionais além das unidades raiz da aplicação:

| Módulo | Caminho em `FunshiEngineGL/src/` | Responsabilidade principal |
|---|---|---|
| Raiz da aplicação | `main.cpp`, `MainArranque.cpp`, `MainGUI.cpp`, `MainBucle.cpp`, `MainDetalle.h`, `Ventana.*`, `EngineTime.*` | Composition root do editor, contexto GLFW/OpenGL 4.3→3.3 Core, relógio `Time`, ciclo de vida e encerramento ordenado |
| `Animacion` | `Animacion/` | Esqueleto (`DatosEsqueleto` com `Hueso`, `NodoEsqueleto`, `ClipEsqueletico` e `CanalHueso`), `EvaluadorEsqueleto`, `ClipAnimacion`, `GrafoAnimacion` (`ParametroAnimacion`, `EstadoAnimacion`, `TransicionAnimacion`, `CondicionTransicionAnim`) e `MaquinaEstadosAnimacion` (CPU puro) |
| `Assets` | `Assets/{Imagenes,Mallas,Tiles,Tipos}` | Caches Flyweight (`AssetManager`, `TextureManager`), `Mesh`, `Image`, `AssimpMeshLoader`, `StbImageLoader`, `LienzoSprite`, `Tileset`, `TiposArchivo` |
| `Audio` | `Audio/` | Fachada concorrente `AudioEngine` com fila de comandos, `MiniAudioBackend` (SFX decodificados + 3D + streaming), `NullAudioBackend`, `GestorMusica` |
| `Behaviour` | `Behaviour/{Backends,Reflection}` | `ScriptRuntime`, `IScriptBehaviour`, ABI `ApiScriptGameObject` v19 / `ScriptServices` v32 (`v0.0.45`), reflexão, `EventosScript`, `DatosPartida`, `ManifiestoScriptsPrecompilados` e 4 backends (C++/Java/Kotlin/Rust) |
| `Comandos` | `Comandos/{Componentes,Objetos,Terreno,Tilemap,Transform}` | Padrão Command (`IComando`, `GestorComandos`, `ComandoAgrupado`) e 16 comandos concretos desfazíveis |
| `Configuracion` | `Configuracion/{Proyecto}` | `EditorConfig`, `ConfigPersistence` (escrita atômica + mesclagem 3-vias), `ConfigRendimiento`, `ProjectPaths`, `ProjectManager`, `ArchivoProyecto` (`.fnep`), `RegistroProyectos`, `ImportarProyecto`, `Apariencia`, `AtajosTecladoEditor` |
| `Control` | `Control/` | Canal UDP local (`127.0.0.1`) de automação (`PuenteControlEditor`, `ProtocoloControl` v1, `AccionesControlEditor`, `EstadisticasControl`) |
| `ControlVersiones` | `ControlVersiones/` | Integração Git/GitHub sem shell (`GitProyecto`, `ServicioGit` assíncrono) |
| `Diagnosticos` | `Diagnosticos/` | `RegistroDiagnosticos` (buffer circular de 2000 eventos, persistência JSONL por projeto/global, deduplicação por chave) |
| `Entity` | `Entity/` | Classe base `Entity` (propriedade de componentes, hierarquia, cache de `Transform` global, `SocketHueso`, serialização v2 `FOB2`) |
| `Estructuras` | `Estructuras/{ListasEnlazadas,MetodosDeOrdenamiento,Nodos,Position,Trees}` | Contêineres genéricos header-only (`ListaDE`, `PriorityListaDE`, `ListMergeSort`, `ArbolEnlazado`, `ArbolBinarioEnlazado`, `MinHeap`, `MaxHeap`) |
| `Events` | `Events/` | Barramentos pub/sub com tokens e proteção contra reentrância (`EventBus` de cena com `ObjetoHandle` e `EditorEventBus` de GUI com 15 eventos) |
| `ExcepcionesCPP` | `ExcepcionesCPP/{ExcepcionesEstructuras}` | `Throwable`, `RuntimeException` (com backtrace nativo), `InvalidOperationException`, `InvalidPositionException`, `EmptyTreeException`, `EmptyListException` |
| `Exportador` | `Exportador/` | Exportação standalone Linux/Windows (`GameExporter`, `ImportacionesPE`, `DescubrimientoScripts`, `ExportarEscenas`, `IconoYFirmaExportacion`, `EstadoExportacion`) e Android (`ExportadorAndroid`) |
| `FileManager` | `FileManager/{Drop,Portapapeles,Procesos}` | Fachada `FileManager`, `FileSelection`, `FileSystemWatcher` (`inotify`/polling), `ReceptorDropGlfw`, `PortapapelesSistema`, `Proceso` (sem shell) |
| `Fisicas` | `Fisicas/` | `PhysicsEngine` (Facade), `IPhysicsBackend`, `BulletPhysicsAdapter`, `FiltroCapasFisica`, `DetectorColisionesSinCuerpo`, `CascoConvexo`, `FormaFisicaTerreno` |
| `GestorDeArchivos` | `GestorDeArchivos/` | Modelo de árvore de arquivos (`File`, `Carpeta`, `GestorDeArchivos`) e fluxos binários (`Binario`) |
| `GUI` | `GUI/*` (18 subpastas mais `GeneralUserInterface.{h,cpp}` e `WindowNames.{h,cpp}`) | Classe base `GeneralUserInterface`, títulos `WindowNames` e subpastas `DockSpaceGUI` (`DockSpaceInterface`), `MenusGUI` (MVP), `ObjetosGUI` (42 painéis `Settings*`), `SceneGUI`, `FileManagerGUI`, `EditorTexto`, `Terminal`, `ModsGUI`, `EfectosGUI`, `Escenas`, `EspaciosTrabajo` (4 espaços), `Estadisticas`, `Estado`, `Export`, `Navegacion`, `SimuladorMovil`, `Tema`, `Widgets` |
| `GUIManager` | `GUIManager/` | Fábrica e registro central de janelas do editor, proprietário de `EditorEventBus`, `FileManager` e serviços de drop/área de transferência |
| `Herramientas` | `Herramientas/{IconosGUI,TreeGUI}` | `LimitesSerializacion`, `MaterialPresets`, `PathUtils`, `TypeUtils` (`nombreSimpleTipo`), `TreeIG`, `IconosGUI`, `CatalogoIconos` |
| `Hilos` | `Hilos/` | Afinidade da thread principal (`HiloActual`), pool de workers (`MotorHilos`) e tarefas por dono de script (`TareasScript`) |
| `Iluminacion` | `Iluminacion/` | Coleta de luzes (`LightSystem`), seleção por influência (`SeleccionLuces`, até 16 luzes por desenho, `LightSystem::kMaxLights`) e matrizes de sombra (`MatrizLuz`) |
| `ImGui` | `ImGui/` | Dear ImGui integrado com backends `imgui_impl_glfw` e `imgui_impl_opengl3` |
| `Input` | `Input/{Acciones}` | `EditorInput`, `IEstadoInterfaz`, `EstadoOrbita`, `AtajosEditor`, `InputScripts`, `MapaAccionesJuego` (`InputActions.json`) |
| `Inspeccion` | `Inspeccion/` | API headless de inspeção e mutação desfazível (`IApiEscena` v1, `InspeccionEscena`, `CatalogoPropiedades` de 31 componentes, `TextoValor`) |
| `Localizacion` | `Localizacion/` | Tabela posicional `Textos.inc` (6 idiomas × `Localizacion::kCantidadTextos` entradas; com 968 entradas por idioma, 5808 textos) com busca O(1) e `static_assert` em compilação |
| `Matematicas` | `Matematicas/` | `StructVec3.h` (`vec3` e `vec2` header-only compatíveis com scripts C++) |
| `Mods` | `Mods/{Api,Carga,Formato}` | Sistema de mods nativos `.fmod` (`ApiMod` v2, `ManifiestoMod`, `LectorZip` anti-zip-slip, `GestorMods` ordenação topológica de Kahn, `CargadorMods`, `RegistroPanelesMods`) |
| `Navegacion` | `Navegacion/` | `NavGrid2D` (baking 2.5D por raycasts, custos de borda, A* em 8 direções, suavização string-pulling) |
| `Objetos` | `Objetos/{Componentes/*}` | `GameObject`, `ObjetoHandle`, `SimpleObject`, `ObjetoEscena`, `GameObjectFactory`, `ClonadorObjetos`, `PortapapelesComponente`, `Prefab`, `PrefabLibrary`, `TagRegistry`, `CatalogoComponentes` (42 descritores) e componentes em 12 categorias |
| `Particulas` | `Particulas/{Perfil}` | `SistemaParticulas` determinístico (CPU puro), `Particula`, `ParametrosEmisor`, `ParticulasBuilder`, `PerfilParticula`, `LectorPerfil`, `EscritorPerfil` |
| `Proyectos` | `Proyectos/` | `GestorDeProyectos` (ciclo de vida do projeto ativo e multicena), `LayoutInterfazProyecto` (`imgui.ini`), `VigilanteArchivosMemory` |
| `Red` | `Red/` | `SocketUdp` não bloqueante, `ProtocoloRed` v3 (`"FNSH"`, SipHash-2-4), `SesionRed` (handshake em 2 etapas + confiáveis + RTT/perda), `RedScripts` (fragmentação, DNS assíncrono, sincronização de cena) |
| `Rendering` | `Rendering/*` (15 subpastas) | `Backend`, `Cielo`, `Efectos`, `Escena` (`SceneRenderer`, `LoteEstatico`, `OclusionHiZ`, `DescarteObjetos`, `OrdenDibujo`, `RenderTarget`), `Estadisticas`, `Lineas`, `LuzHorneada` (`xatlas`), `Mallas` (`MeshRenderer`, `Clusteres`, `NivelesDetalle`), `Preview`, `Render2D`, `Shaders`, `Sombras`, `Terreno` (CDLOD), `Texturas`, `UI` (`AtlasFuente`, `CanvasRenderer3D`) |
| `Runtime` | `Runtime/{Android}` | `NucleoRuntimeJuego`, ponto de entrada standalone desktop (`main_juego.cpp`) e Android (`MainAndroid.cpp`, `GestorAssetsAndroid`) |
| `Scenes` | `Scenes/{Editor,Indice,Juego,Registro,Serializacion}` | `GameScene`, `SceneRegistry`, `VistasComponentes`, `EditorController`, `GizmoController`, ferramentas de edição na vista (`HerramientaCanvas`, `HerramientaCanvas3D`, `HerramientaTerreno`, `HerramientaTilemap`), `AplicadorPropiedadesEscena`, `RastreadorCambiosEscena`, `VigilanteEscenaExterna`, `SceneSerializer`, `ManifiestoAssets`, `RutasReescritura`, `CatalogoEscenasJuego`, `CambioEscenaJuego`, `CompiladorScriptsEscena`, `GestorCamarasEscena`, `CapaInterfazJuego`, `Canvas3D`, `RecolectorCanvas` |
| `States` | `States/` | `ApplicationStateMachine` (`MainMenu`, `Editing`, `Debugging`, `Playing`, `Exiting`) e `OrquestadorEstadoGUI` |
| `Terminal` | `Terminal/` | `TerminalSession` (ConPTY no Windows / `openpty`+`fork` no POSIX) e `TerminalEmulator` (emulador VT/ANSI/256/RGB/DEC-2026) |
| `Toolchains` | `Toolchains/` | `CatalogoToolchains`, `GestorToolchains` (detecção, instalação concorrente, ADB, emulador, scrcpy) |
| `UI` | `UI/{KotlinUI}` | Motor de UI nativa CPU puro (`LienzoUI`, `SistemaUI`, `LayoutCanvas`, `EdicionRectUI`) e ligação JVM `MotorInterfazKotlin` |
| `WebUI` | `WebUI/` | `WebUIRuntime`, `IWebUIBackend`, `BackendCefWebUI` (C++20 pimpl + OSR), `BackendAndroidWebView`, `BackendNullWebUI`, `VistasWebUI`, `EstadoInterfaces` |

---

## 3. Contratos Strategy: interfaces e realizações

Convenções de relações: `<|--` herança, `<|..` implementação de interface, `*--` composição (propriedade), `o--` agregação, `-->` associação/uso, `..>` dependência (uso sem propriedade).

Os membros de `IRenderBackend`, `IPhysicsBackend`, `IAudioBackend`, `IMusicaBackend`, `BackendScript`, `IWebUIBackend`, `IMeshLoader`, `ITextureLoader`, `IEstadoInterfaz`, `IResolutorMateriales`, `IComando` e `IApiEscena` constam em [DiagramaClases.pt.md](DiagramaClases.pt.md); este diagrama mostra os membros das interfaces que aparecem apenas aqui.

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

## 4. Dependências Externas e Bibliotecas Integradas

```mermaid
flowchart LR
    MOTOR["libfunshi_engine (C++17)"]

    subgraph INTERNAS ["Bibliotecas Internas do Projeto"]
        DIAG["funshi_diagnostics_core"]
        PROJ["funshi_project_core"]
        LOC["funshi_localizacion"]
        FASS["External/FunshiEngineAssets"]
        FESC["External/FunshiEngineSceneSerialization"]
    end

    subgraph GRAFICOS ["Gráficos, Janela e Geometria"]
        GL["OpenGL 3.3 / 4.3 Core (Desktop) · OpenGL ES 3.0 (Android)"]
        GLFW["GLFW 3 (Desktop) / GameActivity + EGL (Android)"]
        IMGUI["Dear ImGui + ImGuizmo + ImGuiColorTextEdit"]
        GLM["GLM"]
        ASSIMP["Assimp (USE_ASSIMP)"]
        MESHOPT["meshoptimizer (LOD + Clusters)"]
        XATLAS["xatlas (UvLightmap UV2)"]
        STB["stb_image + stb_truetype"]
    end

    subgraph SIM ["Simulação, Áudio e Utilitários"]
        BULLET["Bullet Physics (Dynamics, Collision, LinearMath)"]
        MINIAUDIO["miniaudio (SFX + Streaming + 3D + AAudio)"]
        JSON["nlohmann/json"]
        MINIZ["miniz (External/miniz: ZIP .fmod + codificador PNG)"]
    end

    subgraph OPC ["Opções de Compilação"]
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

## 5. Catálogo de Padrões de Projeto e Contratos Técnicos

| Padrão | Classes e interfaces no código | Propósito técnico |
|---|---|---|
| **Strategy** | `IRenderBackend`, `IPhysicsBackend`, `IAudioBackend`, `IMusicaBackend`, `BackendScript`, `IWebUIBackend`, `IMeshLoader`, `ITextureLoader`, `IEstadoInterfaz`, `IServicioDrop`, `IServicioPortapapeles`, `IResolutorMateriales`, `IPreviewMaterial`, `IApiEscena`, `IResolutorIconos`, `IReglaIcono` | Troca de implementações reais por dublês headless em testes e isolamento de APIs de plataforma |
| **Facade** | `GameScene`, `PhysicsEngine`, `AudioEngine`, `GUIManager`, `MenuGUI`, `FileManager`, `EditorConfig`, `GestorDeProyectos`, `WebUIRuntime`, `ScriptRuntime` | Ponto de entrada estável que oculta composição interna, threads e dependências de terceiros |
| **Command** | `IComando`, `GestorComandos` (limite 50), `ComandoAgrupado`, 16 comandos concretos em `Comandos/`, `CambioPanel::ComandoFuncion` e `ComandoReplica` (`Scenes/Editor/EdicionMultiple.cpp`) | Desfazer/refazer transversal, resolução segura por ID de objeto e paridade GUI ↔ `IApiEscena` |
| **Observer / Pub-Sub** | `EventBus` (cena, `ObjetoHandle`), `EditorEventBus` (GUI, 15 tipos), `EventosScript` (scripts), `AvisosEscenaScript`, `DatosPartida::suscribirCambio` | Comunicação desacoplada com snapshots instantâneos e limite de recursão (`16`) |
| **State** | `ApplicationStateMachine` + `OrquestadorEstadoGUI`, `EstadoExportacion`, `MaquinaEstadosAnimacion`, `TerminalEmulator::Estado` | Transições explícitas livres de GUI e verificáveis em testes unitários |
| **MVP** | `GUI/MenusGUI/`: `MenuModel` (puro) ← `StartMenuPresenter` / `MenuView` ← `MenuGUI` | Lógica do menu inicial desacoplada de ImGui/GLFW |
| **Flyweight / Cache** | `AssetManager`, `TextureManager`, `GestorShaders`, `PrefabLibrary`, `CacheLotesEstaticos`, `CacheSombras`, `CacheArtefactosCpp` | Reutilização de recursos pesados em CPU/GPU/disco com invalidação por assinatura ou `revision` |
| **Factory + Registry** | `CatalogoComponentes` (42 descritores), `ComponentFactory`, `GameObjectFactory`, `CatalogoPropiedades` (31 componentes) | Criação, validação de pré-requisitos, ícones e painéis guiados por tabela única |
| **Pimpl** | `AudioEngine::Impl`, `MiniAudioBackend::Impl`, `TerminalSession::Impl`, `EstadoInterfaces::Impl`, `BackendCefImpl` | Isolamento de cabeçalhos pesados ou C++20 (`miniaudio`, `CEF`, `Win32`/`ConPTY`) |
| **RAII** | `MeshGPU`, `TextureGL`, `LineBatch`, `RenderTarget`, `ShaderProgram`, `LectorZip`, `GuardCargaLote`, `TareasScript::DuenoEnCurso`, `CronometroEstadisticas` | Liberação determinística de recursos GPU, descritores e estados temporários |
| **POD C-ABI Append-Only** | `MotorScript::ApiScriptGameObject` (v19), `MotorScript::ScriptServices` (v32), `FunshiMods::ApiModServicios` (v2, `version` no offset 0) | Fronteira binária estável entre a engine e bibliotecas dinâmicas de scripts ou mods |
| **Template Method** | `Entity::serializeEntity`/`deserializeEntity` → `serializeLocalAtributes`/`deserializeLocalAtributes`; `Component::saveComponent`/`loadComponent` → `serializeComponent`/`deserializeComponent` | Formato binário uniforme delegando apenas o payload específico de cada subclasse |
