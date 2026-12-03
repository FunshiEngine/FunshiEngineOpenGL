# Architecture UML - FunshiEngineOpenGL

[Español](ArquitecturaUML.md) · **English** · [Português](ArquitecturaUML.pt.md) · [Русский](ArquitecturaUML.ru.md) · [Deutsch](ArquitecturaUML.de.md) · [日本語](ArquitecturaUML.ja.md)

Architecture documentation of the FunshiEngineGL 3D graphics engine in UML format.

Conventions:
- **Language**: the diagrams keep the identifiers of the code (the repository's main language is Spanish)
- **Format**: Mermaid (diagrams directly in Markdown)
- **Relationships**: `..|>` implementation, `--` association, `*` composition, `-->` dependency

> Note: names with special characters (`::`, `~`, `<`, `>`, `*`) are quoted for Mermaid.

## 1. Layer and General Architecture Diagram

```mermaid
graph TD
    subgraph KX_API [Public C API - KX_API]
        direction TB
        kx_init[kx_init]
        kx_shutdown[kx_shutdown]
        kx_render_frame[kx_render_frame]
        kx_process_events[kx_process_events]
    end

    subgraph ESTADOS [GUI state orchestrator]
        direction TB
        OSM[ApplicationStateMachine]
        OEG[OrquestadorEstadoGUI]
    end

    subgraph FACHADAS [C++ subsystem facades]
        direction TB
        GE[GameScene]
        GS[SceneRegistry]
        SS[SceneSerializer]
        AE[AudioEngine]
        PE[PhysicsEngine]
        AM[AssetManager]
        SR[SceneRenderer]
        GM[GUIManager]
        EC[EditorConfig]
        GC[GestorComandos]
    end

    subgraph DRIVERS [Drivers / Backends - Strategy pattern]
        direction TB
        OGL3[OpenGL3Backend]
        MAB[MiniAudioBackend]
        NAB[NullAudioBackend]
        BP[BulletPhysicsAdapter]
        BC[BackendCpp]
        BJ[BackendJava]
    end

    subgraph NUCLEO [Core: structures, entities, exceptions]
        direction TB
        GO[GameObject]
        CP[Component]
        TR[Transform]
        CC[CameraComponent]
        EN[Entity]
        TH[Throwable]
        RE[RuntimeException]
    end

    KX_API -->|dispatch| ESTADOS
    ESTADOS -->|controls| FACHADAS
    FACHADAS -->|uses| DRIVERS
    FACHADAS -->|uses| NUCLEO
```

## 2. Component and Dependency Diagram

```mermaid
classDiagram
    class IRenderBackend {
        <<interface>>
        +~IRenderBackend()
        +init(): bool
        +createMesh(data: MeshData): Handle
        +drawMesh(mesh: Handle, firstIndex: uint, indexCount: uint)
        +createTexture2D(image: Image2D): Handle
        +useProgram(program: Handle)
        +setUniformMat4(location: int, value: mat4)
        +setViewport(x, y, width, height)
        +clearScreen(color: float[3])
    }
    class IAudioBackend {
        <<interface>>
        +iniciar(): bool
        +reproducirArchivo(ruta: string, volumen: float, bucle: bool, posicion: float*): int
        +detener(id: int)
        +setVolumenMaestro(volumen: float)
        +despachar(deltaTime: float)
    }
    class IPhysicsBackend {
        <<interface>>
        +stepSimulation(deltaTime: float)
        +addRigidBody(body: RigidBody*)
        +removeRigidBody(body: RigidBody*)
        +tomarEventosContacto(): vector<EventoContacto>
        +raycast(ox, oy, oz, dx, dy, dz, alcance: float): ResultadoRaycast
    }
    class IComando {
        <<interface>>
        +ejecutar()
        +deshacer()
        +descripcion(): string
    }
    class IScriptBehaviour {
        <<interface>>
        +onStart(owner: GameObject*)
        +onUpdate(owner: GameObject*, deltaTime: float)
        +onCollisionEnter(owner: GameObject*, propio: Collider*, otro: Collider*)
    }
    class BackendScript {
        <<abstract>>
        +lenguaje(): const char*
        +compilarYCargar(fuente: string, nombreClase: string, salida: ComportamientoCargado&, error: string&): bool
    }
    class IMeshLoader {
        <<interface>>
        +load(path: string): shared_ptr<Mesh>
    }

    class OpenGL3Backend {
        +init(): bool override
        +createMesh(data: MeshData): Handle override
        +drawMesh(mesh: Handle, firstIndex: uint, indexCount: uint) override
    }
    class MiniAudioBackend {
        +iniciar(): bool override
        +reproducirArchivo(ruta: string, volumen: float, bucle: bool, posicion: float*): int override
    }
    class NullAudioBackend {
        +iniciar(): bool override
        +reproducirArchivo(ruta: string, volumen: float, bucle: bool, posicion: float*): int override
    }
    class BackendCpp {
        +lenguaje(): const char* override
        +compilarYCargar(...): bool override
    }
    class BackendJava {
        +lenguaje(): const char* override
        +compilarYCargar(...): bool override
        +apagarJvm(): static
    }
    class AssimpMeshLoader {
        +load(path: string): shared_ptr<Mesh> override
    }

    class GameScene {
        -backend_: IRenderBackend
        -sceneRegistry: unique_ptr<SceneRegistry>
        -phisics: unique_ptr<PhysicsEngine>
        -assetManager: unique_ptr<AssetManager>
        -sceneRenderer: unique_ptr<SceneRenderer>
    }
    class PhysicsEngine {
        -backend_: unique_ptr<IPhysicsBackend>
    }
    class AudioEngine {
        -impl_: unique_ptr<Impl>
    }
    class SceneRenderer {
        -backend: IRenderBackend
        -meshRenderer: unique_ptr<MeshRenderer>
    }
    class AssetManager {
        -loader_: unique_ptr<IMeshLoader>
    }
    class GestorComandos {
        -comandos: vector<unique_ptr<IComando>>
    }
    class ScriptRuntime {
        <<static>>
        +compilarYCargar(fuente: string, nombreClase: string, salida: ComportamientoCargado&, error: string&): static bool
    }
    class GUIManager {
        -menuGUI: unique_ptr<MenuGUI>
        -eventosEditor: EditorEventBus
    }
    class EditorConfig {
        -datos_: Datos
    }
    class EventBus {
        +subscribe(callback: Callback): size_t
        +publish(event: SceneEvent)
    }
    class EditorEventBus {
        +subscribe(callback: Callback): size_t
        +publish(event: SceneEvent)
    }

    IRenderBackend <|.. OpenGL3Backend
    IAudioBackend <|.. MiniAudioBackend
    IAudioBackend <|.. NullAudioBackend
    IPhysicsBackend <|.. BulletPhysicsAdapter
    BackendScript <|-- BackendCpp
    BackendScript <|-- BackendJava
    IMeshLoader <|.. AssimpMeshLoader

    GameScene *-- PhysicsEngine : owns
    GameScene *-- AssetManager : owns
    GameScene *-- SceneRenderer : owns
    GameScene --> IRenderBackend : injects backend
    PhysicsEngine *-- IPhysicsBackend : owns
    AudioEngine *-- IAudioBackend : owns
    AssetManager --> IMeshLoader : injects (Strategy)
    GestorComandos *-- IComando : owns commands
    ScriptRuntime ..> BackendScript : dispatches
    GUIManager --> EditorEventBus : owns event bus
    GUIManager --> MenuGUI : owns menu
```

## 3. Sequence Diagrams

### 3.1 Per-Frame Rendering Sequence

```mermaid
sequenceDiagram
    participant main as main.cpp
    participant OSM as ApplicationStateMachine
    participant OEG as OrquestadorEstadoGUI
    participant GS as GameScene
    participant SR as SceneRenderer
    participant BE as "IRenderBackend" (OpenGL3Backend)
    participant GE as GestorShaders
    participant AM as AssetManager

    main->>OEG: menuDebeEstarVisible()
    OEG->>OSM: getState()
    OSM-->>OEG: ApplicationState
    OEG-->>main: bool

    alt Menu open
        main->>GM: draw menu
    else Editor / Game
        main->>GS: actualizar(deltaTime)
        GS->>PE: stepSimulation(deltaTime)
        GS->>SR: renderizar(frameContext)
        SR->>BE: setViewport(x, y, w, h)
        SR->>BE: clearScreen(color)
        SR->>BE: setDepthFunc(Less)
        SR->>GE: obtener("malla")
        GE-->>SR: ShaderProgram
        SR->>BE: useProgram(program)
        SR->>AM: getMesh(path)
        AM-->>SR: Mesh
        SR->>BE: createMesh(data)
        SR->>BE: drawMesh(mesh, 0, count)
        SR->>BE: drawFullscreenTriangle()
    end
```

### 3.2 Undo/Redo Command Sequence

```mermaid
sequenceDiagram
    participant UI as GUI / Input
    participant GC as GestorComandos
    participant C as IComando (concreto)
    participant GS as GameScene / SceneRegistry

    UI->>GC: ejecutarComando(comando)
    GC->>C: ejecutar()
    C->>GS: modify scene
    GC->>GC: push(comando)

    Note over UI,GC: Undo
    UI->>GC: deshacer()
    GC->>C: deshacer()
    C->>GS: revert change

    Note over UI,GC: Redo
    UI->>GC: rehacer()
    GC->>C: ejecutar()
    C->>GS: reapply change
```

### 3.3 Script Load and Execution Sequence

```mermaid
sequenceDiagram
    participant SR as ScriptRuntime
    participant BC as BackendCpp / BackendJava
    participant GS as GameScene
    participant GO as GameObject
    participant SB as IScriptBehaviour

    GS->>SR: compilarYCargar(fuente, clase, salida, error)
    SR->>BC: compilarYCargar(fuente, clase, salida, error)
    BC->>BC: compile .cpp/.java to .so/.class
    BC->>BC: dlopen / load JVM
    BC-->>SR: ComportamientoCargado
    SR-->>GS: ComportamientoCargado

    GS->>GO: addComponent(Script)
    GO->>SB: onStart(owner)
    GS->>SR: llamarActualizar(comportamiento, owner, dt)
    SR->>SB: onUpdate(owner, deltaTime)
    SB-->>SR: void
    SR-->>GS: void
```

## 4. External Library Dependency Diagram

```mermaid
graph TD
    subgraph Motor [FunshiEngineGL]
        direction TB
        API[Public C API]
        Core[Internal C++ layers]
    end

    subgraph Gráficos [Graphics and window]
        direction TB
        GL[OpenGL 3.3 core]
        GLFW[GLFW - window/input]
        ImGui[Dear ImGui - GUI]
        ImGuizmo[ImGuizmo - gizmos]
        GLM[GLM - math]
        stb[stb_image - image loading]
        miniz[miniz - ZIP compression]
    end

    subgraph Física [Physics]
        Bullet[Bullet Physics]
    end

    subgraph Audio [Audio]
        miniaudio[miniaudio]
    end

    subgraph Modelos [Model loading]
        Assimp[Assimp - 3D import]
    end

    subgraph JSON [Serialization]
        nlohmann[nlohmann/json]
    end

    subgraph Web [Web UI - optional]
        CEF[Chromium Embedded Framework]
    end

    subgraph Scripting [Scripting]
        JVM[JVM / libjvm - optional FUNSHI_JAVA]
    end

    Motor -->|uses| Gráficos
    Motor -->|uses| Física
    Motor -->|uses| Audio
    Motor -->|uses| Modelos
    Motor -->|uses| JSON
    Motor -.->|optional| Web
    Motor -.->|optional| Scripting

    API -->|on top of| Core
    Core -->|driver| GL
    Core -->|window| GLFW
    Core -->|GUI| ImGui
    Core -->|gizmo| ImGuizmo
    Core -->|math| GLM
    Core -->|images| stb
    Core -->|ZIP| miniz
    Core -->|physics| Bullet
    Core -->|audio| miniaudio
    Core -->|models| Assimp
    Core -->|config JSON| nlohmann
```

## 5. Design Patterns Identified

| Pattern | Classes involved | File |
|--------|---------------------|---------|
| **Strategy** | `IRenderBackend` → `OpenGL3Backend`, `IAudioBackend` → `MiniAudioBackend`/`NullAudioBackend`, `IPhysicsBackend` → `BulletPhysicsAdapter`, `IMeshLoader` → `AssimpMeshLoader` | `src/Rendering/Backend/`, `src/Audio/`, `src/Fisicas/`, `src/Assets/` |
| **Facade** | `PhysicsEngine`, `AudioEngine`, `GameScene`, `GUIManager` | `src/Fisicas/`, `src/Audio/`, `src/Scenes/`, `src/GUIManager/` |
| **Command** | `IComando` → 10 concrete commands, `GestorComandos` | `src/Comandos/` |
| **Observer / EventBus** | `EventBus`, `EditorEventBus`, `SceneEvent` | `src/Events/` |
| **State** | `ApplicationStateMachine`, `OrquestadorEstadoGUI` | `src/States/` |
| **Flyweight** | `AssetManager` (cache of shared meshes) | `src/Assets/` |
| **Factory** | `GameObjectFactory`, `ComponentFactory`, `CatalogoComponentes` | `src/Objetos/` |
| **Singleton / Global access** | `activeBackend()` (IRenderBackend) | `src/Rendering/Backend/IRenderBackend.h` |
| **Pimpl** | `AudioEngine::Impl`, `OpenGL3Backend` (private GPU structures) | `src/Audio/AudioEngine.h`, `src/Rendering/Backend/OpenGL3Backend.h` |
| **Template Method** | `Component::serializeComponent/deserializeComponent` | `src/Objetos/Componentes/Component.h` |
| **Iterator** | `ListaDE<T>`, `Position<T>`, `ArbolEnlazado<T>` | `src/Estructuras/` |

## 6. Editor Initialization Flow

```mermaid
graph TD
    A[main.cpp] --> B["Ventana::crear()"]
    B --> C["EngineTime::actualizar()"]
    C --> D["EditorConfig::cargar()"]
    D --> E["GUIManager::crear()"]
    E --> F["GameScene::crear(backend)"]
    F --> G["SceneRegistry::createDefaultRoot()"]
    G --> H[OrquestadorEstadoGUI]
    H --> I["main loop: update + render"]
    I --> J{state?}
    J -->|MainMenu| K[draw MenuGUI]
    J -->|Editing/Debugging/Playing| L[draw DockSpaceGUI + panels]
    L --> M["GameScene::actualizar(deltaTime)"]
    M --> N["GameScene::renderizar()"]
    N --> O["Ventana::intercambiarBuffers()"]
    O --> I
```

---

Generated file: `doc/uml/ArquitecturaUML.en.md` (English)
