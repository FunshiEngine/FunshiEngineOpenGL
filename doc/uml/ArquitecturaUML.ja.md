# アーキテクチャ UML - FunshiEngineOpenGL

[Español](ArquitecturaUML.md) · [English](ArquitecturaUML.en.md) · [Português](ArquitecturaUML.pt.md) · [Русский](ArquitecturaUML.ru.md) · [Deutsch](ArquitecturaUML.de.md) · **日本語**

3D グラフィックエンジン FunshiEngineGL のアーキテクチャを UML 形式でまとめた文書です。

規則：
- **言語**：図ではコードの識別子をそのまま使います（リポジトリの主な言語はスペイン語です）
- **形式**：Mermaid（Markdown に直接書く図）
- **関係**：`..|>` 実装、`--` 関連、`*` コンポジション、`-->` 依存

> 注：特殊文字（`::`、`~`、`<`、`>`、`*`）を含む名前は、Mermaid のために引用符で囲みます。

## 1. レイヤー図と全体アーキテクチャ

```mermaid
graph TD
    subgraph KX_API [公開 C API - KX_API]
        direction TB
        kx_init[kx_init]
        kx_shutdown[kx_shutdown]
        kx_render_frame[kx_render_frame]
        kx_process_events[kx_process_events]
    end

    subgraph ESTADOS [GUI 状態オーケストレーター]
        direction TB
        OSM[ApplicationStateMachine]
        OEG[OrquestadorEstadoGUI]
    end

    subgraph FACHADAS [C++ サブシステムのファサード]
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

    subgraph DRIVERS [ドライバー / バックエンド - Strategy パターン]
        direction TB
        OGL3[OpenGL3Backend]
        MAB[MiniAudioBackend]
        NAB[NullAudioBackend]
        BP[BulletPhysicsAdapter]
        BC[BackendCpp]
        BJ[BackendJava]
    end

    subgraph NUCLEO [コア：構造、エンティティ、例外]
        direction TB
        GO[GameObject]
        CP[Component]
        TR[Transform]
        CC[CameraComponent]
        EN[Entity]
        TH[Throwable]
        RE[RuntimeException]
    end

    KX_API -->|ディスパッチ| ESTADOS
    ESTADOS -->|制御| FACHADAS
    FACHADAS -->|使用| DRIVERS
    FACHADAS -->|使用| NUCLEO
```

## 2. コンポーネントと依存関係の図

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

    GameScene *-- PhysicsEngine : 所有
    GameScene *-- AssetManager : 所有
    GameScene *-- SceneRenderer : 所有
    GameScene --> IRenderBackend : バックエンドを注入
    PhysicsEngine *-- IPhysicsBackend : 所有
    AudioEngine *-- IAudioBackend : 所有
    AssetManager --> IMeshLoader : 注入（Strategy）
    GestorComandos *-- IComando : コマンドを所有
    ScriptRuntime ..> BackendScript : ディスパッチ
    GUIManager --> EditorEventBus : イベントバスを所有
    GUIManager --> MenuGUI : メニューを所有
```

## 3. シーケンス図

### 3.1 フレームごとの描画シーケンス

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

    alt メニューが開いている
        main->>GM: メニューを描画
    else エディター / ゲーム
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

### 3.2 Undo/Redo コマンドのシーケンス

```mermaid
sequenceDiagram
    participant UI as GUI / Input
    participant GC as GestorComandos
    participant C as IComando (concreto)
    participant GS as GameScene / SceneRegistry

    UI->>GC: ejecutarComando(comando)
    GC->>C: ejecutar()
    C->>GS: シーンを変更
    GC->>GC: push(comando)

    Note over UI,GC: 元に戻す
    UI->>GC: deshacer()
    GC->>C: deshacer()
    C->>GS: 変更を元に戻す

    Note over UI,GC: やり直し
    UI->>GC: rehacer()
    GC->>C: ejecutar()
    C->>GS: 変更を再適用
```

### 3.3 スクリプトの読み込みと実行のシーケンス

```mermaid
sequenceDiagram
    participant SR as ScriptRuntime
    participant BC as BackendCpp / BackendJava
    participant GS as GameScene
    participant GO as GameObject
    participant SB as IScriptBehaviour

    GS->>SR: compilarYCargar(fuente, clase, salida, error)
    SR->>BC: compilarYCargar(fuente, clase, salida, error)
    BC->>BC: .cpp/.java を .so/.class にコンパイル
    BC->>BC: dlopen / JVM を読み込む
    BC-->>SR: ComportamientoCargado
    SR-->>GS: ComportamientoCargado

    GS->>GO: addComponent(Script)
    GO->>SB: onStart(owner)
    GS->>SR: llamarActualizar(comportamiento, owner, dt)
    SR->>SB: onUpdate(owner, deltaTime)
    SB-->>SR: void
    SR-->>GS: void
```

## 4. 外部ライブラリーの依存関係図

```mermaid
graph TD
    subgraph Motor [FunshiEngineGL]
        direction TB
        API[公開 C API]
        Core[内部の C++ レイヤー]
    end

    subgraph Gráficos [グラフィックとウィンドウ]
        direction TB
        GL[OpenGL 3.3 core]
        GLFW[GLFW - ウィンドウ/入力]
        ImGui[Dear ImGui - GUI]
        ImGuizmo[ImGuizmo - ギズモ]
        GLM[GLM - 数学]
        stb[stb_image - 画像の読み込み]
        miniz[miniz - ZIP 圧縮]
    end

    subgraph Física [物理]
        Bullet[Bullet Physics]
    end

    subgraph Audio [Audio]
        miniaudio[miniaudio]
    end

    subgraph Modelos [モデルの読み込み]
        Assimp[Assimp - 3D インポート]
    end

    subgraph JSON [シリアライズ]
        nlohmann[nlohmann/json]
    end

    subgraph Web [Web UI - 任意]
        CEF[Chromium Embedded Framework]
    end

    subgraph Scripting [Scripting]
        JVM[JVM / libjvm - 任意 FUNSHI_JAVA]
    end

    Motor -->|使用| Gráficos
    Motor -->|使用| Física
    Motor -->|使用| Audio
    Motor -->|使用| Modelos
    Motor -->|使用| JSON
    Motor -.->|任意| Web
    Motor -.->|任意| Scripting

    API -->|上に| Core
    Core -->|driver| GL
    Core -->|ウィンドウ| GLFW
    Core -->|GUI| ImGui
    Core -->|gizmo| ImGuizmo
    Core -->|数学| GLM
    Core -->|画像| stb
    Core -->|ZIP| miniz
    Core -->|物理| Bullet
    Core -->|audio| miniaudio
    Core -->|モデル| Assimp
    Core -->|config JSON| nlohmann
```

## 5. 見つかったデザインパターン

| パターン | 関係するクラス | ファイル |
|--------|---------------------|---------|
| **Strategy** | `IRenderBackend` → `OpenGL3Backend`, `IAudioBackend` → `MiniAudioBackend`/`NullAudioBackend`, `IPhysicsBackend` → `BulletPhysicsAdapter`, `IMeshLoader` → `AssimpMeshLoader` | `src/Rendering/Backend/`, `src/Audio/`, `src/Fisicas/`, `src/Assets/` |
| **Facade** | `PhysicsEngine`, `AudioEngine`, `GameScene`, `GUIManager` | `src/Fisicas/`, `src/Audio/`, `src/Scenes/`, `src/GUIManager/` |
| **Command** | `IComando` → 10 個の具体的なコマンド, `GestorComandos` | `src/Comandos/` |
| **Observer / EventBus** | `EventBus`, `EditorEventBus`, `SceneEvent` | `src/Events/` |
| **State** | `ApplicationStateMachine`, `OrquestadorEstadoGUI` | `src/States/` |
| **Flyweight** | `AssetManager` (共有メッシュのキャッシュ) | `src/Assets/` |
| **Factory** | `GameObjectFactory`, `ComponentFactory`, `CatalogoComponentes` | `src/Objetos/` |
| **Singleton / グローバルアクセス** | `activeBackend()` (IRenderBackend) | `src/Rendering/Backend/IRenderBackend.h` |
| **Pimpl** | `AudioEngine::Impl`, `OpenGL3Backend` (非公開の GPU 構造体) | `src/Audio/AudioEngine.h`, `src/Rendering/Backend/OpenGL3Backend.h` |
| **Template Method** | `Component::serializeComponent/deserializeComponent` | `src/Objetos/Componentes/Component.h` |
| **Iterator** | `ListaDE<T>`, `Position<T>`, `ArbolEnlazado<T>` | `src/Estructuras/` |

## 6. エディターの初期化の流れ

```mermaid
graph TD
    A[main.cpp] --> B["Ventana::crear()"]
    B --> C["EngineTime::actualizar()"]
    C --> D["EditorConfig::cargar()"]
    D --> E["GUIManager::crear()"]
    E --> F["GameScene::crear(backend)"]
    F --> G["SceneRegistry::createDefaultRoot()"]
    G --> H[OrquestadorEstadoGUI]
    H --> I["メインループ：更新 + 描画"]
    I --> J{状態？}
    J -->|MainMenu| K[MenuGUI を描画]
    J -->|Editing/Debugging/Playing| L[DockSpaceGUI + パネルを描画]
    L --> M["GameScene::actualizar(deltaTime)"]
    M --> N["GameScene::renderizar()"]
    N --> O["Ventana::intercambiarBuffers()"]
    O --> I
```

---

生成されたファイル：`doc/uml/ArquitecturaUML.ja.md`（日本語）
