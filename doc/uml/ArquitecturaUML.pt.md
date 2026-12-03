# UML de arquitetura - FunshiEngineOpenGL

[Español](ArquitecturaUML.md) · [English](ArquitecturaUML.en.md) · **Português** · [Русский](ArquitecturaUML.ru.md) · [Deutsch](ArquitecturaUML.de.md) · [日本語](ArquitecturaUML.ja.md)

Documentação de arquitetura em formato UML do motor gráfico 3D FunshiEngineGL.

Convenções:
- **Idioma**: os diagramas mantêm os identificadores do código (o idioma principal do repositório é o espanhol)
- **Formato**: Mermaid (diagramas diretamente em Markdown)
- **Relações**: `..|>` implementação, `--` associação, `*` composição, `-->` dependência

> Nota: nomes com caracteres especiais (`::`, `~`, `<`, `>`, `*`) vão entre aspas para o Mermaid.

## 1. Diagrama de camadas e arquitetura geral

```mermaid
graph TD
    subgraph KX_API [API pública C - KX_API]
        direction TB
        kx_init[kx_init]
        kx_shutdown[kx_shutdown]
        kx_render_frame[kx_render_frame]
        kx_process_events[kx_process_events]
    end

    subgraph ESTADOS [Orquestrador de estados da GUI]
        direction TB
        OSM[ApplicationStateMachine]
        OEG[OrquestadorEstadoGUI]
    end

    subgraph FACHADAS [Fachadas de subsistemas C++]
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

    subgraph DRIVERS [Drivers / Backends - padrão Strategy]
        direction TB
        OGL3[OpenGL3Backend]
        MAB[MiniAudioBackend]
        NAB[NullAudioBackend]
        BP[BulletPhysicsAdapter]
        BC[BackendCpp]
        BJ[BackendJava]
    end

    subgraph NUCLEO [Núcleo: estruturas, entidades, exceções]
        direction TB
        GO[GameObject]
        CP[Component]
        TR[Transform]
        CC[CameraComponent]
        EN[Entity]
        TH[Throwable]
        RE[RuntimeException]
    end

    KX_API -->|despacho| ESTADOS
    ESTADOS -->|controla| FACHADAS
    FACHADAS -->|usa| DRIVERS
    FACHADAS -->|usa| NUCLEO
```

## 2. Diagrama de componentes e dependências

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

    GameScene *-- PhysicsEngine : possui
    GameScene *-- AssetManager : possui
    GameScene *-- SceneRenderer : possui
    GameScene --> IRenderBackend : injeta backend
    PhysicsEngine *-- IPhysicsBackend : possui
    AudioEngine *-- IAudioBackend : possui
    AssetManager --> IMeshLoader : injeta (Strategy)
    GestorComandos *-- IComando : possui comandos
    ScriptRuntime ..> BackendScript : despacha
    GUIManager --> EditorEventBus : possui o bus de eventos
    GUIManager --> MenuGUI : possui o menu
```

## 3. Diagramas de sequência

### 3.1 Sequência de renderização por frame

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

    alt Menu aberto
        main->>GM: desenhar menu
    else Editor / Jogo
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

### 3.2 Sequência de comando Undo/Redo

```mermaid
sequenceDiagram
    participant UI as GUI / Input
    participant GC as GestorComandos
    participant C as IComando (concreto)
    participant GS as GameScene / SceneRegistry

    UI->>GC: ejecutarComando(comando)
    GC->>C: ejecutar()
    C->>GS: modificar a cena
    GC->>GC: push(comando)

    Note over UI,GC: Desfazer
    UI->>GC: deshacer()
    GC->>C: deshacer()
    C->>GS: reverter a modificação

    Note over UI,GC: Refazer
    UI->>GC: rehacer()
    GC->>C: ejecutar()
    C->>GS: reaplicar a modificação
```

### 3.3 Sequência de carga e execução de script

```mermaid
sequenceDiagram
    participant SR as ScriptRuntime
    participant BC as BackendCpp / BackendJava
    participant GS as GameScene
    participant GO as GameObject
    participant SB as IScriptBehaviour

    GS->>SR: compilarYCargar(fuente, clase, salida, error)
    SR->>BC: compilarYCargar(fuente, clase, salida, error)
    BC->>BC: compilar .cpp/.java para .so/.class
    BC->>BC: dlopen / carregar JVM
    BC-->>SR: ComportamientoCargado
    SR-->>GS: ComportamientoCargado

    GS->>GO: addComponent(Script)
    GO->>SB: onStart(owner)
    GS->>SR: llamarActualizar(comportamiento, owner, dt)
    SR->>SB: onUpdate(owner, deltaTime)
    SB-->>SR: void
    SR-->>GS: void
```

## 4. Diagrama de dependências de bibliotecas externas

```mermaid
graph TD
    subgraph Motor [FunshiEngineGL]
        direction TB
        API[API pública C]
        Core[Camadas C++ internas]
    end

    subgraph Gráficos [Gráficos e janela]
        direction TB
        GL[OpenGL 3.3 core]
        GLFW[GLFW - janela/entrada]
        ImGui[Dear ImGui - GUI]
        ImGuizmo[ImGuizmo - gizmos]
        GLM[GLM - matemática]
        stb[stb_image - carregamento de imagens]
        miniz[miniz - compressão ZIP]
    end

    subgraph Física [Física]
        Bullet[Bullet Physics]
    end

    subgraph Audio [Audio]
        miniaudio[miniaudio]
    end

    subgraph Modelos [Carregamento de modelos]
        Assimp[Assimp - importação 3D]
    end

    subgraph JSON [Serialização]
        nlohmann[nlohmann/json]
    end

    subgraph Web [Web UI - opcional]
        CEF[Chromium Embedded Framework]
    end

    subgraph Scripting [Scripting]
        JVM[JVM / libjvm - opcional FUNSHI_JAVA]
    end

    Motor -->|usa| Gráficos
    Motor -->|usa| Física
    Motor -->|usa| Audio
    Motor -->|usa| Modelos
    Motor -->|usa| JSON
    Motor -.->|opcional| Web
    Motor -.->|opcional| Scripting

    API -->|sobre| Core
    Core -->|driver| GL
    Core -->|janela| GLFW
    Core -->|GUI| ImGui
    Core -->|gizmo| ImGuizmo
    Core -->|matemática| GLM
    Core -->|imagens| stb
    Core -->|ZIP| miniz
    Core -->|física| Bullet
    Core -->|audio| miniaudio
    Core -->|modelos| Assimp
    Core -->|config JSON| nlohmann
```

## 5. Padrões de design identificados

| Padrão | Classes envolvidas | Arquivo |
|--------|---------------------|---------|
| **Strategy** | `IRenderBackend` → `OpenGL3Backend`, `IAudioBackend` → `MiniAudioBackend`/`NullAudioBackend`, `IPhysicsBackend` → `BulletPhysicsAdapter`, `IMeshLoader` → `AssimpMeshLoader` | `src/Rendering/Backend/`, `src/Audio/`, `src/Fisicas/`, `src/Assets/` |
| **Facade** | `PhysicsEngine`, `AudioEngine`, `GameScene`, `GUIManager` | `src/Fisicas/`, `src/Audio/`, `src/Scenes/`, `src/GUIManager/` |
| **Command** | `IComando` → 10 comandos concretos, `GestorComandos` | `src/Comandos/` |
| **Observer / EventBus** | `EventBus`, `EditorEventBus`, `SceneEvent` | `src/Events/` |
| **State** | `ApplicationStateMachine`, `OrquestadorEstadoGUI` | `src/States/` |
| **Flyweight** | `AssetManager` (cache de meshes compartilhadas) | `src/Assets/` |
| **Factory** | `GameObjectFactory`, `ComponentFactory`, `CatalogoComponentes` | `src/Objetos/` |
| **Singleton / Acesso global** | `activeBackend()` (IRenderBackend) | `src/Rendering/Backend/IRenderBackend.h` |
| **Pimpl** | `AudioEngine::Impl`, `OpenGL3Backend` (estruturas de GPU privadas) | `src/Audio/AudioEngine.h`, `src/Rendering/Backend/OpenGL3Backend.h` |
| **Template Method** | `Component::serializeComponent/deserializeComponent` | `src/Objetos/Componentes/Component.h` |
| **Iterator** | `ListaDE<T>`, `Position<T>`, `ArbolEnlazado<T>` | `src/Estructuras/` |

## 6. Fluxo de inicialização do editor

```mermaid
graph TD
    A[main.cpp] --> B["Ventana::crear()"]
    B --> C["EngineTime::actualizar()"]
    C --> D["EditorConfig::cargar()"]
    D --> E["GUIManager::crear()"]
    E --> F["GameScene::crear(backend)"]
    F --> G["SceneRegistry::createDefaultRoot()"]
    G --> H[OrquestadorEstadoGUI]
    H --> I["laço principal: atualizar + renderizar"]
    I --> J{estado?}
    J -->|MainMenu| K[desenhar MenuGUI]
    J -->|Editing/Debugging/Playing| L[desenhar DockSpaceGUI + painéis]
    L --> M["GameScene::actualizar(deltaTime)"]
    M --> N["GameScene::renderizar()"]
    N --> O["Ventana::intercambiarBuffers()"]
    O --> I
```

---

Arquivo gerado: `doc/uml/ArquitecturaUML.pt.md` (português)
