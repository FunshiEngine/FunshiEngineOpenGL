# Architektur-UML - FunshiEngineOpenGL

[Español](ArquitecturaUML.md) · [English](ArquitecturaUML.en.md) · [Português](ArquitecturaUML.pt.md) · [Русский](ArquitecturaUML.ru.md) · **Deutsch** · [日本語](ArquitecturaUML.ja.md)

Architekturdokumentation der 3D-Grafik-Engine FunshiEngineGL im UML-Format.

Konventionen:
- **Sprache**: Die Diagramme behalten die Bezeichner des Codes bei (Hauptsprache des Repositorys ist Spanisch)
- **Format**: Mermaid (Diagramme direkt in Markdown)
- **Beziehungen**: `..|>` Implementierung, `--` Assoziation, `*` Komposition, `-->` Abhängigkeit

> Hinweis: Namen mit Sonderzeichen (`::`, `~`, `<`, `>`, `*`) stehen für Mermaid in Anführungszeichen.

## 1. Schichtendiagramm und allgemeine Architektur

```mermaid
graph TD
    subgraph KX_API [Öffentliche C-API - KX_API]
        direction TB
        kx_init[kx_init]
        kx_shutdown[kx_shutdown]
        kx_render_frame[kx_render_frame]
        kx_process_events[kx_process_events]
    end

    subgraph ESTADOS [GUI-Zustandsorchestrator]
        direction TB
        OSM[ApplicationStateMachine]
        OEG[OrquestadorEstadoGUI]
    end

    subgraph FACHADAS [Fassaden der C++-Subsysteme]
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

    subgraph DRIVERS [Treiber / Backends - Strategy-Muster]
        direction TB
        OGL3[OpenGL3Backend]
        MAB[MiniAudioBackend]
        NAB[NullAudioBackend]
        BP[BulletPhysicsAdapter]
        BC[BackendCpp]
        BJ[BackendJava]
    end

    subgraph NUCLEO [Kern: Strukturen, Entitäten, Ausnahmen]
        direction TB
        GO[GameObject]
        CP[Component]
        TR[Transform]
        CC[CameraComponent]
        EN[Entity]
        TH[Throwable]
        RE[RuntimeException]
    end

    KX_API -->|Verteilung| ESTADOS
    ESTADOS -->|steuert| FACHADAS
    FACHADAS -->|verwendet| DRIVERS
    FACHADAS -->|verwendet| NUCLEO
```

## 2. Komponenten- und Abhängigkeitsdiagramm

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

    GameScene *-- PhysicsEngine : besitzt
    GameScene *-- AssetManager : besitzt
    GameScene *-- SceneRenderer : besitzt
    GameScene --> IRenderBackend : injiziert Backend
    PhysicsEngine *-- IPhysicsBackend : besitzt
    AudioEngine *-- IAudioBackend : besitzt
    AssetManager --> IMeshLoader : injiziert (Strategy)
    GestorComandos *-- IComando : besitzt Befehle
    ScriptRuntime ..> BackendScript : verteilt
    GUIManager --> EditorEventBus : besitzt Ereignisbus
    GUIManager --> MenuGUI : besitzt Menü
```

## 3. Sequenzdiagramme

### 3.1 Rendersequenz pro Frame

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

    alt Menü offen
        main->>GM: Menü zeichnen
    else Editor / Spiel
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

### 3.2 Sequenz eines Undo/Redo-Befehls

```mermaid
sequenceDiagram
    participant UI as GUI / Input
    participant GC as GestorComandos
    participant C as IComando (concreto)
    participant GS as GameScene / SceneRegistry

    UI->>GC: ejecutarComando(comando)
    GC->>C: ejecutar()
    C->>GS: Szene ändern
    GC->>GC: push(comando)

    Note over UI,GC: Rückgängig
    UI->>GC: deshacer()
    GC->>C: deshacer()
    C->>GS: Änderung zurücknehmen

    Note over UI,GC: Wiederherstellen
    UI->>GC: rehacer()
    GC->>C: ejecutar()
    C->>GS: Änderung erneut anwenden
```

### 3.3 Sequenz zum Laden und Ausführen eines Skripts

```mermaid
sequenceDiagram
    participant SR as ScriptRuntime
    participant BC as BackendCpp / BackendJava
    participant GS as GameScene
    participant GO as GameObject
    participant SB as IScriptBehaviour

    GS->>SR: compilarYCargar(fuente, clase, salida, error)
    SR->>BC: compilarYCargar(fuente, clase, salida, error)
    BC->>BC: .cpp/.java zu .so/.class kompilieren
    BC->>BC: dlopen / JVM laden
    BC-->>SR: ComportamientoCargado
    SR-->>GS: ComportamientoCargado

    GS->>GO: addComponent(Script)
    GO->>SB: onStart(owner)
    GS->>SR: llamarActualizar(comportamiento, owner, dt)
    SR->>SB: onUpdate(owner, deltaTime)
    SB-->>SR: void
    SR-->>GS: void
```

## 4. Diagramm der Abhängigkeiten von externen Bibliotheken

```mermaid
graph TD
    subgraph Motor [FunshiEngineGL]
        direction TB
        API[Öffentliche C-API]
        Core[Interne C++-Schichten]
    end

    subgraph Gráficos [Grafik und Fenster]
        direction TB
        GL[OpenGL 3.3 core]
        GLFW[GLFW - Fenster/Eingabe]
        ImGui[Dear ImGui - GUI]
        ImGuizmo[ImGuizmo - Gizmos]
        GLM[GLM - Mathematik]
        stb[stb_image - Laden von Bildern]
        miniz[miniz - ZIP-Kompression]
    end

    subgraph Física [Physik]
        Bullet[Bullet Physics]
    end

    subgraph Audio [Audio]
        miniaudio[miniaudio]
    end

    subgraph Modelos [Laden von Modellen]
        Assimp[Assimp - 3D-Import]
    end

    subgraph JSON [Serialisierung]
        nlohmann[nlohmann/json]
    end

    subgraph Web [Web-UI - optional]
        CEF[Chromium Embedded Framework]
    end

    subgraph Scripting [Scripting]
        JVM[JVM / libjvm - optional FUNSHI_JAVA]
    end

    Motor -->|verwendet| Gráficos
    Motor -->|verwendet| Física
    Motor -->|verwendet| Audio
    Motor -->|verwendet| Modelos
    Motor -->|verwendet| JSON
    Motor -.->|optional| Web
    Motor -.->|optional| Scripting

    API -->|auf| Core
    Core -->|driver| GL
    Core -->|Fenster| GLFW
    Core -->|GUI| ImGui
    Core -->|gizmo| ImGuizmo
    Core -->|Mathematik| GLM
    Core -->|Bilder| stb
    Core -->|ZIP| miniz
    Core -->|Physik| Bullet
    Core -->|audio| miniaudio
    Core -->|Modelle| Assimp
    Core -->|config JSON| nlohmann
```

## 5. Erkannte Entwurfsmuster

| Muster | Beteiligte Klassen | Datei |
|--------|---------------------|---------|
| **Strategy** | `IRenderBackend` → `OpenGL3Backend`, `IAudioBackend` → `MiniAudioBackend`/`NullAudioBackend`, `IPhysicsBackend` → `BulletPhysicsAdapter`, `IMeshLoader` → `AssimpMeshLoader` | `src/Rendering/Backend/`, `src/Audio/`, `src/Fisicas/`, `src/Assets/` |
| **Facade** | `PhysicsEngine`, `AudioEngine`, `GameScene`, `GUIManager` | `src/Fisicas/`, `src/Audio/`, `src/Scenes/`, `src/GUIManager/` |
| **Command** | `IComando` → 10 konkrete Befehle, `GestorComandos` | `src/Comandos/` |
| **Observer / EventBus** | `EventBus`, `EditorEventBus`, `SceneEvent` | `src/Events/` |
| **State** | `ApplicationStateMachine`, `OrquestadorEstadoGUI` | `src/States/` |
| **Flyweight** | `AssetManager` (Cache gemeinsam genutzter Meshes) | `src/Assets/` |
| **Factory** | `GameObjectFactory`, `ComponentFactory`, `CatalogoComponentes` | `src/Objetos/` |
| **Singleton / Globaler Zugriff** | `activeBackend()` (IRenderBackend) | `src/Rendering/Backend/IRenderBackend.h` |
| **Pimpl** | `AudioEngine::Impl`, `OpenGL3Backend` (private GPU-Strukturen) | `src/Audio/AudioEngine.h`, `src/Rendering/Backend/OpenGL3Backend.h` |
| **Template Method** | `Component::serializeComponent/deserializeComponent` | `src/Objetos/Componentes/Component.h` |
| **Iterator** | `ListaDE<T>`, `Position<T>`, `ArbolEnlazado<T>` | `src/Estructuras/` |

## 6. Initialisierungsablauf des Editors

```mermaid
graph TD
    A[main.cpp] --> B["Ventana::crear()"]
    B --> C["EngineTime::actualizar()"]
    C --> D["EditorConfig::cargar()"]
    D --> E["GUIManager::crear()"]
    E --> F["GameScene::crear(backend)"]
    F --> G["SceneRegistry::createDefaultRoot()"]
    G --> H[OrquestadorEstadoGUI]
    H --> I["Hauptschleife: aktualisieren + rendern"]
    I --> J{Zustand?}
    J -->|MainMenu| K[MenuGUI zeichnen]
    J -->|Editing/Debugging/Playing| L[DockSpaceGUI + Panels zeichnen]
    L --> M["GameScene::actualizar(deltaTime)"]
    M --> N["GameScene::renderizar()"]
    N --> O["Ventana::intercambiarBuffers()"]
    O --> I
```

---

Erzeugte Datei: `doc/uml/ArquitecturaUML.de.md` (Deutsch)
