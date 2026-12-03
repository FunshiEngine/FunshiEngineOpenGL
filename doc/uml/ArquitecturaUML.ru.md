# UML архитектуры - FunshiEngineOpenGL

[Español](ArquitecturaUML.md) · [English](ArquitecturaUML.en.md) · [Português](ArquitecturaUML.pt.md) · **Русский** · [Deutsch](ArquitecturaUML.de.md) · [日本語](ArquitecturaUML.ja.md)

Документация архитектуры 3D-движка FunshiEngineGL в формате UML.

Соглашения:
- **Язык**: в диаграммах сохранены идентификаторы из кода (основной язык репозитория — испанский)
- **Формат**: Mermaid (диаграммы прямо в Markdown)
- **Связи**: `..|>` реализация, `--` ассоциация, `*` композиция, `-->` зависимость

> Примечание: имена со специальными символами (`::`, `~`, `<`, `>`, `*`) берутся в кавычки для Mermaid.

## 1. Диаграмма слоёв и общей архитектуры

```mermaid
graph TD
    subgraph KX_API [Публичный C API - KX_API]
        direction TB
        kx_init[kx_init]
        kx_shutdown[kx_shutdown]
        kx_render_frame[kx_render_frame]
        kx_process_events[kx_process_events]
    end

    subgraph ESTADOS [Оркестратор состояний GUI]
        direction TB
        OSM[ApplicationStateMachine]
        OEG[OrquestadorEstadoGUI]
    end

    subgraph FACHADAS [Фасады подсистем C++]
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

    subgraph DRIVERS [Драйверы / бэкенды - шаблон Strategy]
        direction TB
        OGL3[OpenGL3Backend]
        MAB[MiniAudioBackend]
        NAB[NullAudioBackend]
        BP[BulletPhysicsAdapter]
        BC[BackendCpp]
        BJ[BackendJava]
    end

    subgraph NUCLEO [Ядро: структуры, сущности, исключения]
        direction TB
        GO[GameObject]
        CP[Component]
        TR[Transform]
        CC[CameraComponent]
        EN[Entity]
        TH[Throwable]
        RE[RuntimeException]
    end

    KX_API -->|диспетчеризация| ESTADOS
    ESTADOS -->|управляет| FACHADAS
    FACHADAS -->|использует| DRIVERS
    FACHADAS -->|использует| NUCLEO
```

## 2. Диаграмма компонентов и зависимостей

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

    GameScene *-- PhysicsEngine : владеет
    GameScene *-- AssetManager : владеет
    GameScene *-- SceneRenderer : владеет
    GameScene --> IRenderBackend : внедряет бэкенд
    PhysicsEngine *-- IPhysicsBackend : владеет
    AudioEngine *-- IAudioBackend : владеет
    AssetManager --> IMeshLoader : внедряет (Strategy)
    GestorComandos *-- IComando : владеет командами
    ScriptRuntime ..> BackendScript : диспетчеризует
    GUIManager --> EditorEventBus : владеет шиной событий
    GUIManager --> MenuGUI : владеет меню
```

## 3. Диаграммы последовательностей

### 3.1 Последовательность отрисовки кадра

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

    alt Меню открыто
        main->>GM: рисовать меню
    else Редактор / Игра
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

### 3.2 Последовательность команды Undo/Redo

```mermaid
sequenceDiagram
    participant UI as GUI / Input
    participant GC as GestorComandos
    participant C as IComando (concreto)
    participant GS as GameScene / SceneRegistry

    UI->>GC: ejecutarComando(comando)
    GC->>C: ejecutar()
    C->>GS: изменить сцену
    GC->>GC: push(comando)

    Note over UI,GC: Отмена
    UI->>GC: deshacer()
    GC->>C: deshacer()
    C->>GS: откатить изменение

    Note over UI,GC: Повтор
    UI->>GC: rehacer()
    GC->>C: ejecutar()
    C->>GS: повторно применить изменение
```

### 3.3 Последовательность загрузки и выполнения скрипта

```mermaid
sequenceDiagram
    participant SR as ScriptRuntime
    participant BC as BackendCpp / BackendJava
    participant GS as GameScene
    participant GO as GameObject
    participant SB as IScriptBehaviour

    GS->>SR: compilarYCargar(fuente, clase, salida, error)
    SR->>BC: compilarYCargar(fuente, clase, salida, error)
    BC->>BC: компиляция .cpp/.java в .so/.class
    BC->>BC: dlopen / загрузка JVM
    BC-->>SR: ComportamientoCargado
    SR-->>GS: ComportamientoCargado

    GS->>GO: addComponent(Script)
    GO->>SB: onStart(owner)
    GS->>SR: llamarActualizar(comportamiento, owner, dt)
    SR->>SB: onUpdate(owner, deltaTime)
    SB-->>SR: void
    SR-->>GS: void
```

## 4. Диаграмма зависимостей от внешних библиотек

```mermaid
graph TD
    subgraph Motor [FunshiEngineGL]
        direction TB
        API[Публичный C API]
        Core[Внутренние слои C++]
    end

    subgraph Gráficos [Графика и окно]
        direction TB
        GL[OpenGL 3.3 core]
        GLFW[GLFW - окно/ввод]
        ImGui[Dear ImGui - GUI]
        ImGuizmo[ImGuizmo - гизмо]
        GLM[GLM - математика]
        stb[stb_image - загрузка изображений]
        miniz[miniz - сжатие ZIP]
    end

    subgraph Física [Физика]
        Bullet[Bullet Physics]
    end

    subgraph Audio [Audio]
        miniaudio[miniaudio]
    end

    subgraph Modelos [Загрузка моделей]
        Assimp[Assimp - импорт 3D]
    end

    subgraph JSON [Сериализация]
        nlohmann[nlohmann/json]
    end

    subgraph Web [Web UI - необязательно]
        CEF[Chromium Embedded Framework]
    end

    subgraph Scripting [Scripting]
        JVM[JVM / libjvm - необязательно, FUNSHI_JAVA]
    end

    Motor -->|использует| Gráficos
    Motor -->|использует| Física
    Motor -->|использует| Audio
    Motor -->|использует| Modelos
    Motor -->|использует| JSON
    Motor -.->|необязательно| Web
    Motor -.->|необязательно| Scripting

    API -->|поверх| Core
    Core -->|driver| GL
    Core -->|окно| GLFW
    Core -->|GUI| ImGui
    Core -->|gizmo| ImGuizmo
    Core -->|математика| GLM
    Core -->|изображения| stb
    Core -->|ZIP| miniz
    Core -->|физика| Bullet
    Core -->|audio| miniaudio
    Core -->|модели| Assimp
    Core -->|config JSON| nlohmann
```

## 5. Выявленные шаблоны проектирования

| Шаблон | Задействованные классы | Файл |
|--------|---------------------|---------|
| **Strategy** | `IRenderBackend` → `OpenGL3Backend`, `IAudioBackend` → `MiniAudioBackend`/`NullAudioBackend`, `IPhysicsBackend` → `BulletPhysicsAdapter`, `IMeshLoader` → `AssimpMeshLoader` | `src/Rendering/Backend/`, `src/Audio/`, `src/Fisicas/`, `src/Assets/` |
| **Facade** | `PhysicsEngine`, `AudioEngine`, `GameScene`, `GUIManager` | `src/Fisicas/`, `src/Audio/`, `src/Scenes/`, `src/GUIManager/` |
| **Command** | `IComando` → 10 конкретных команд, `GestorComandos` | `src/Comandos/` |
| **Observer / EventBus** | `EventBus`, `EditorEventBus`, `SceneEvent` | `src/Events/` |
| **State** | `ApplicationStateMachine`, `OrquestadorEstadoGUI` | `src/States/` |
| **Flyweight** | `AssetManager` (кэш общих сеток) | `src/Assets/` |
| **Factory** | `GameObjectFactory`, `ComponentFactory`, `CatalogoComponentes` | `src/Objetos/` |
| **Singleton / Глобальный доступ** | `activeBackend()` (IRenderBackend) | `src/Rendering/Backend/IRenderBackend.h` |
| **Pimpl** | `AudioEngine::Impl`, `OpenGL3Backend` (закрытые структуры GPU) | `src/Audio/AudioEngine.h`, `src/Rendering/Backend/OpenGL3Backend.h` |
| **Template Method** | `Component::serializeComponent/deserializeComponent` | `src/Objetos/Componentes/Component.h` |
| **Iterator** | `ListaDE<T>`, `Position<T>`, `ArbolEnlazado<T>` | `src/Estructuras/` |

## 6. Порядок инициализации редактора

```mermaid
graph TD
    A[main.cpp] --> B["Ventana::crear()"]
    B --> C["EngineTime::actualizar()"]
    C --> D["EditorConfig::cargar()"]
    D --> E["GUIManager::crear()"]
    E --> F["GameScene::crear(backend)"]
    F --> G["SceneRegistry::createDefaultRoot()"]
    G --> H[OrquestadorEstadoGUI]
    H --> I["главный цикл: обновление + отрисовка"]
    I --> J{состояние?}
    J -->|MainMenu| K[рисовать MenuGUI]
    J -->|Editing/Debugging/Playing| L[рисовать DockSpaceGUI + панели]
    L --> M["GameScene::actualizar(deltaTime)"]
    M --> N["GameScene::renderizar()"]
    N --> O["Ventana::intercambiarBuffers()"]
    O --> I
```

---

Сгенерированный файл: `doc/uml/ArquitecturaUML.ru.md` (русский)
