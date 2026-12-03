# Klassendiagramm - FunshiEngineOpenGL

[Español](DiagramaClases.md) · [English](DiagramaClases.en.md) · [Português](DiagramaClases.pt.md) · [Русский](DiagramaClases.ru.md) · **Deutsch** · [日本語](DiagramaClases.ja.md)

UML-Klassendiagramm der 3D-Grafik-Engine FunshiEngineGL. Erzeugt aus dem Quellcode in `FunshiEngineGL/src/`.

> **Wichtiger Hinweis zur Mermaid-Syntax**: Klassennamen mit Sonderzeichen (`::`, `~`, `<`, `>`, `*`) müssen vereinfacht werden oder den Alias `as "name"` verwenden, damit GitHub/GitLab sie korrekt darstellen. Hier werden vereinfachte Namen verwendet.

Konventionen:
- **Typen**: PascalCase (`GameObject`, `RenderCommand`)
- **Methoden**: camelCase (`iniciarMotor`, `procesarComandos`)
- **Sprache**: Die Bezeichner sind die des Codes, auf Spanisch
- **Beziehungen**: `..|>` Vererbung / Implementierung, `--` Assoziation, `*` Komposition, `o--` Aggregation

## 1. Ausnahmehierarchie

```mermaid
classDiagram
    class StdException {
        <<standard>>
        +what()
    }
    class StdRuntimeError {
        <<standard>>
    }
    class Throwable {
        <<abstract>>
        -message: string
        -stackTrace: string
        +what(): const char* override
        +getStackTrace(): const char*
        +~Throwable()
    }
    class RuntimeException {
        -stackTrace: vector<string>
        -tipoExcepcion: string
        +getStackTrace(): string
        +getTipoExcepcion(): const string&
        +~RuntimeException()
    }
    class NullPointerException {
    }
    class ClassCastException {
    }
    class InvalidOperationException {
    }
    class BoundaryViolationException {
    }

    StdException <|-- StdRuntimeError
    StdRuntimeError <|-- Throwable
    Throwable <|-- RuntimeException
    RuntimeException <|-- NullPointerException
    RuntimeException <|-- ClassCastException
    RuntimeException <|-- InvalidOperationException
    RuntimeException <|-- BoundaryViolationException
```

Ort: `src/ExcepcionesCPP/`

## 2. Entitäten, Komponenten und Szenenobjekte

```mermaid
classDiagram
    class Comparable {
        <<template, abstract>>
        +compareTo(p1): int
    }
    class Entity {
        <<abstract>>
        -components: ListaDE<Component*>*
        -myBinario: Binario
        -parentEntity: Entity*
        -childEntities: vector<Entity*>
        -transformOrigin: Transform
        +Entity()
        +~Entity()
        +getComponents(): ListaDE<Component*>*
        +addComponent(component: Component*)
        +deleteComponent(component: Component*)
        +getComponentByName(typeName: string): Component*
    }
    class GameObject {
        -id: int
        -tag_: string
        -dirty_: bool
        +GameObject()
        +~GameObject()
        +setId(id: int)
        +setTag(tag: string)
        +getTag(): const string&
        +isDirty(): bool
        +setDirty(sucio: bool)
    }
    class Component {
        <<abstract>>
        -name: string
        +~Component()
        +onUpdate(owner: GameObject&, deltaTime: float)
    }
    class Transform {
        -objectTranslatef: float[3]
        -objectScalef: float[3]
        -objectRotatef: float[4]
        +Transform()
        +setTranslatef(x, y, z)
        +setRotatef(angle, x, y, z)
        +setScalef(x, y, z)
        +getTranslatef(): float*
        +getScalef(): float*
    }
    class CameraComponent {
        -owner: GameObject*
        -m_pos: float[3]
        -m_dir: float[3]
        -m_fov: float
        -nearPlane: float
        -farPlane: float
        +CameraComponent()
        +onLoaded(owner: GameObject&) override
        +sincronizarConTransform()
    }
    class MeshRenderer {
        +MeshRenderer()
        +~MeshRenderer()
    }
    class Light {
        +Light()
    }
    class Skybox {
        +Skybox()
    }
    class RigidBody {
        +RigidBody()
    }
    class Collider {
        +Collider()
    }

    Comparable <|-- GameObject
    Entity <|-- GameObject
    Component <|-- Transform
    Component <|-- CameraComponent
    Component <|-- MeshRenderer
    Component <|-- Light
    Component <|-- Skybox
    Component <|-- RigidBody
    Component <|-- Collider
    GameObject o-- Transform : besitzt Transform
    GameObject "*"-- "*" Component : besitzt Komponenten
```

Ort: `src/Objetos/`, `src/Objetos/Componentes/`

## 3. Rendering (Backend und Pipeline)

```mermaid
classDiagram
    class IRenderBackend {
        <<interface>>
        +init(): bool
        +available(): bool
        +createMesh(data: MeshData): Handle
        +destroyMesh(mesh: Handle)
        +drawMesh(mesh: Handle, firstIndex: uint, indexCount: uint)
        +createLineBatch(vertices: float*, count: size_t): Handle
        +destroyLineBatch(batch: Handle)
        +updateLineBatch(batch: Handle, vertices: float*, count: size_t)
        +drawLineBatch(batch: Handle, count: uint)
        +createTexture2D(image: Image2D): Handle
        +destroyTexture2D(texture: Handle)
        +bindTexture2D(texture: Handle, unit: int)
        +createTextureCube(image: ImageCube): Handle
        +destroyTextureCube(texture: Handle)
        +bindTextureCube(texture: Handle, unit: int)
        +createProgram(vertexSource: const char*, fragmentSource: const char*): Handle
        +destroyProgram(program: Handle)
        +useProgram(program: Handle)
        +uniformLocation(program: Handle, name: const char*): int
        +setUniformMat4(location: int, value: mat4)
        +setUniformMat3(location: int, value: mat3)
        +setUniformVec3(location: int, value: vec3)
        +setUniformFloat(location: int, value: float)
        +setUniformInt(location: int, value: int)
        +setViewport(x, y, width, height)
        +clearScreen(color: float[3])
        +applyBaseState()
        +setClearColor(color: float[3])
        +diagnosticoGPU(): const char*
        +setBlendEnabled(enabled: bool)
        +setBlendMode(mode: BlendMode)
        +setDepthTestEnabled(enabled: bool)
        +setDepthMask(enabled: bool)
        +setDepthFunc(func: DepthFunc)
        +drawFullscreenTriangle()
        +bindDepthTarget(target: Handle)
        +depthTargetTexture(target: Handle): Handle
    }
    class OpenGL3Backend {
        -meshes: unordered_map<Handle, GpuMesh>
        -lineBatches: unordered_map<Handle, GpuLineBatch>
        -targets: unordered_map<Handle, GpuTarget>
        -depthTargets: unordered_map<Handle, GpuDepthTarget>
        -fboCargadas_: bool
        -modoBlend_: BlendMode
        +OpenGL3Backend()
        +~OpenGL3Backend()
        +init(): bool override
        +available(): bool override
    }

    IRenderBackend <|.. OpenGL3Backend
```

Ort: `src/Rendering/`

## 4. Physik und Audio

```mermaid
classDiagram
    class IPhysicsBackend {
        <<interface>>
        +stepSimulation(deltaTime: float)
        +addRigidBody(body: RigidBody*)
        +removeRigidBody(body: RigidBody*)
        +tomarEventosContacto(): vector<EventoContacto>
        +fijarGravedad(x: float, y: float, z: float)
        +gravedad(x: float&, y: float&, z: float)
        +raycast(ox, oy, oz, dx, dy, dz, alcance: float): ResultadoRaycast
    }
    class PhysicsEngine {
        -backend_: IPhysicsBackend
        +PhysicsEngine(backend: IPhysicsBackend)
        +~PhysicsEngine()
        +stepSimulation(deltaTime: float)
        +addRigidBody(body: RigidBody*)
        +removeRigidBody(body: RigidBody*)
        +tomarEventosContacto(): vector<EventoContacto>
        +fijarGravedad(x: float, y: float, z: float)
        +gravedad(x: float&, y: float&, z: float)
        +raycast(ox, oy, oz, dx, dy, dz, alcance: float): ResultadoRaycast
    }
    class RigidBody {
        +RigidBody()
    }
    class Collider {
        +Collider()
    }
    class ContactEvent {
        <<struct>>
        -impacto: bool
        -distancia: float
        -puntoX: float
        -puntoY: float
        -puntoZ: float
        -normalX: float
        -normalY: float
        -normalZ: float
        -collider: Collider*
    }
    class ResultadoRaycast {
        <<struct>>
        -impacto: bool
        -distancia: float
        -puntoX: float
        -puntoY: float
        -puntoZ: float
        -normalX: float
        -normalY: float
        -normalZ: float
        -collider: Collider*
    }

    IPhysicsBackend <|.. PhysicsEngine : verwendet
    PhysicsEngine *-- IPhysicsBackend : besitzt

    class IAudioBackend {
        <<interface>>
        +iniciar(): bool
        +cerrar()
        +reproducirArchivo(ruta: string, volumen: float, bucle: bool, posicion: float*): int
        +detener(id: int)
        +detenerTodo()
        +setVolumenMaestro(volumen: float)
        +setPosicionSonido(id: int, x: float, y: float, z: float)
        +despachar(deltaTime: float)
    }
    class MiniAudioBackend {
        +MiniAudioBackend()
        +~MiniAudioBackend()
        +iniciar(): bool override
        +cerrar() override
    }
    class NullAudioBackend {
        +NullAudioBackend()
        +~NullAudioBackend()
        +iniciar(): bool override
        +cerrar() override
    }
    class AudioEngine {
        -impl_: IAudioBackend
        +AudioEngine(impl: IAudioBackend)
        +~AudioEngine()
        +reproducir(ruta: string, volumen: float, bucle: bool, posicion: float*): int
        +detener(handle: int)
        +detenerTodo()
        +setVolumenMaestro(volumen: float)
        +setPosicionSonido(handle: int, x: float, y: float, z: float)
        +despachar(deltaTime: float)
    }

    IAudioBackend <|.. MiniAudioBackend
    IAudioBackend <|.. NullAudioBackend
    AudioEngine *-- IAudioBackend : besitzt
```

Ort: `src/Fisicas/`, `src/Audio/`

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

## 6. Scripting und Verhalten

```mermaid
classDiagram
    class IScriptBehaviour {
        <<interface>>
        -api: const ApiScriptGameObject*
        -servicios: const ScriptServices*
        +~IScriptBehaviour()
        +onStart(owner: GameObject*)
        +onUpdate(owner: GameObject*, deltaTime: float)
        +onCollisionEnter(owner: GameObject*, propio: Collider*, otro: Collider*)
        +onCollisionStay(owner: GameObject*, propio: Collider*, otro: Collider*)
        +onCollisionExit(owner: GameObject*, propio: Collider*, otro: Collider*)
        +conectarApi(tabla: const ApiScriptGameObject*)
        +onStop(owner: GameObject*)
        +camposReflejados(): vector<DefCampo>
    }
    class BackendScript {
        <<abstract>>
        +~BackendScript()
        +lenguaje(): const char*
        +compilarYCargar(fuente: string, nombreClase: string, salida: ComportamientoCargado&, error: string&): bool
        +descargar(comportamiento: ComportamientoCargado&)
        +descargar(comportamiento: ComportamientoCargado&, owner: GameObject*)
        +llamarInicio(comportamiento: ComportamientoCargado&, owner: GameObject*)
        +llamarActualizar(comportamiento: ComportamientoCargado&, owner: GameObject*, deltaTime: float)
        +llamarDetener(comportamiento: ComportamientoCargado&, owner: GameObject*)
        +llamarContacto(comportamiento: ComportamientoCargado&, owner: GameObject*, propio: Collider*, otro: Collider*, tipo: TipoContacto)
    }
    class BackendCpp {
        +BackendCpp()
        +~BackendCpp()
        +lenguaje(): const char* override
    }
    class BackendJava {
        +BackendJava()
        +~BackendJava()
        +lenguaje(): const char* override
        +inyectar(comportamiento: ComportamientoCargado&, valores: vector<ValorCampo>): void override
        +extraer(comportamiento: ComportamientoCargado&): vector<ValorCampo> override
        +apagarJvm(): static
    }
    class ScriptRuntime {
        <<static>>
        +lenguajeDeFuente(fuente: string): static const char*
        +backendPara(lenguaje: string): static BackendScript*
        +compilarYCargar(fuente: string, nombreClase: string, salida: ComportamientoCargado&, error: string&): static bool
        +descargar(c: ComportamientoCargado&): static void
        +llamarInicio(c: ComportamientoCargado&, owner: GameObject*): static void
        +llamarActualizar(c: ComportamientoCargado&, owner: GameObject*, deltaTime: float): static void
        +llamarDetener(c: ComportamientoCargado&, owner: GameObject*): static void
        +llamarContacto(c: ComportamientoCargado&, owner: GameObject*, propio: Collider*, otro: Collider*, tipo: TipoContacto): static void
        +inyectar(c: ComportamientoCargado&, valores: vector<ValorCampo>): static void
        +extraer(c: ComportamientoCargado&): static vector<ValorCampo>
        +cambioElFuente(c: ComportamientoCargado&): static bool
        +apagarScripts(): static void
    }
    class ComportamientoCargado { }
    class ScriptGameObject { }
    class BehaviourReflection { }

    IScriptBehaviour <|.. BackendScript : verwendet
    BackendScript <|-- BackendCpp
    BackendScript <|-- BackendJava
    ScriptRuntime ..> BackendScript : verteilt
    ScriptRuntime --> ComportamientoCargado : verwaltet
```

Ort: `src/Behaviour/`

## 7. Commands (Undo/Redo)

```mermaid
classDiagram
    class IComando {
        <<interface>>
        +~IComando()
        +ejecutar()
        +deshacer()
        +descripcion(): string
    }
    class GestorComandos {
        -comandos: vector<unique_ptr<IComando>>
        -indiceActual: int
        +GestorComandos()
        +~GestorComandos()
        +ejecutarComando(comando: unique_ptr<IComando>)
        +deshacer()
        +rehacer()
        +puedeDeshacer(): bool
        +puedeRehacer(): bool
    }
    class AgregarComponenteComando {
        +ejecutar() override
        +deshacer() override
        +descripcion(): string override
    }
    class QuitarComponenteComando {
        +ejecutar() override
        +deshacer() override
        +descripcion(): string override
    }
    class CrearObjetoComando {
        +ejecutar() override
        +deshacer() override
        +descripcion(): string override
    }
    class BorrarObjetoComando {
        +ejecutar() override
        +deshacer() override
        +descripcion(): string override
    }
    class ReparentarComando {
        +ejecutar() override
        +deshacer() override
        +descripcion(): string override
    }
    class TransformComando {
        +ejecutar() override
        +deshacer() override
        +descripcion(): string override
    }
    class EstablecerTagComando {
        +ejecutar() override
        +deshacer() override
        +descripcion(): string override
    }
    class DuplicarObjetoComando {
        +ejecutar() override
        +deshacer() override
        +descripcion(): string override
    }
    class LimpiarEscenaComando {
        +ejecutar() override
        +deshacer() override
        +descripcion(): string override
    }
    class AjustarVariableComando {
        +ejecutar() override
        +deshacer() override
        +descripcion(): string override
    }

    IComando <|.. GestorComandos : verwendet
    IComando <|-- AgregarComponenteComando
    IComando <|-- QuitarComponenteComando
    IComando <|-- CrearObjetoComando
    IComando <|-- BorrarObjetoComando
    IComando <|-- ReparentarComando
    IComando <|-- TransformComando
    IComando <|-- EstablecerTagComando
    IComando <|-- DuplicarObjetoComando
    IComando <|-- LimpiarEscenaComando
    IComando <|-- AjustarVariableComando
```

Ort: `src/Comandos/`

## 8. Szene, Serialisierung und Registry

```mermaid
classDiagram
    class SceneRegistry {
        -ownedGameObjects: vector<unique_ptr<GameObject>>
        -entitys: ArbolEnlazado<GameObject*>
        -gameObjects: ListaDE<GameObject*>
        -viewDirty: bool
        +SceneRegistry()
        +~SceneRegistry()
        +getEntitysTree(): ArbolEnlazado<GameObject*>*
        +getGameObjects(): ListaDE<GameObject*>*
        +refreshGameObjectView()
        +getRoot(): GameObject*
        +contains(object: GameObject*): bool
        +createObject(object: unique_ptr<GameObject>, parent: GameObject*): GameObject*
        +siguienteIdDisponible(): int
        +replaceRoot(root: unique_ptr<GameObject>): bool
        +deleteObject(object: GameObject*): bool
        +deleteObjectByID(id: int): bool
        +reparent(object: GameObject*, parent: GameObject*): bool
        +clear()
        +getObjectByID(id: int): GameObject*
        +takeObject(object: GameObject*): unique_ptr<GameObject>
        +takeSubtree(object: GameObject*): vector<unique_ptr<GameObject>>
        +takeAllNonRoot(): vector<unique_ptr<GameObject>>
        +restoreSubtree(objects: vector<unique_ptr<GameObject>>, parent: GameObject*): GameObject*
    }
    class GameScene {
        -managerGUI: GUIManager*
        -backend_: IRenderBackend&
        -sceneRegistry: unique_ptr<SceneRegistry>
        -phisics: unique_ptr<PhysicsEngine>
        -assetManager: unique_ptr<AssetManager>
        -gestorShaders: unique_ptr<GestorShaders>
        -sceneRenderer: unique_ptr<SceneRenderer>
        -sceneSerializer: unique_ptr<SceneSerializer>
        -audioEngine: unique_ptr<AudioEngine>
        -sistemaParticulas: SistemaParticulas
        -editorController: unique_ptr<EditorController>
        +GameScene(managerGUI: GUIManager*, backend: IRenderBackend&)
        +~GameScene()
        +GUI()
        +update(deltaTime: float)
        +gameScene()
        +setActiveCamera(object: GameObject*)
        +getSistemaParticulas(): SistemaParticulas&
        +getEditorController(): EditorController*
        +getApariencia(): const Apariencia&
    }

    SceneRegistry *-- GameObject : besitzt
    GameScene *-- SceneRegistry : besitzt
    GameScene *-- PhysicsEngine : besitzt
    GameScene *-- AssetManager : besitzt
    GameScene *-- SceneRenderer : besitzt
    GameScene *-- SceneSerializer : besitzt

    class SceneSerializer {
        -scene: SceneRegistry*
        -editor: EditorController*
        -assets: AssetManager*
        -diagnosticos: RegistroDiagnosticos*
        +SceneSerializer(value, controller, assetsManager, registro)
        +save(filename: string)
        +load(pathTxt: string, semiPath: string): bool
    }
    class AssetManager {
        -meshes_: unordered_map<string, shared_ptr<Mesh>>
        -fallos_: unordered_map<string, string>
        -loader_: unique_ptr<IMeshLoader>
        +AssetManager(loader: unique_ptr<IMeshLoader>)
        +getMesh(path: string): shared_ptr<const Mesh>
        +putMesh(path: string, mesh: shared_ptr<Mesh>)
        +containsMesh(path: string): bool
        +meshCount(): size_t
        +removeMesh(path: string)
        +clearUnusedMeshes()
        +clearFailedMeshes()
        +hasFailedMesh(path: string): bool
        +failedMeshCount(): size_t
        +reloadMesh(path: string)
        +setLoader(loader: unique_ptr<IMeshLoader>)
    }
    class IMeshLoader {
        <<interface>>
        +~IMeshLoader()
        +load(path: string): shared_ptr<Mesh>
    }
    class AssimpMeshLoader {
        +load(path: string): shared_ptr<Mesh> override
        +puedeLeerFormato(path: string): bool$
    }
    class SistemaParticulas {
        +emitir(parametros: ParametrosEmisor, origen: float[3])
        +actualizar(deltaTime: float)
        +limpiar()
        +fijarPresupuesto(nuevo: size_t)
    }

    SceneSerializer --> SceneRegistry : verwendet
    SceneSerializer --> EditorController : verwendet
    SceneSerializer --> AssetManager : verwendet
    SceneSerializer --> RegistroDiagnosticos : verwendet
    AssetManager --> IMeshLoader : injiziert (Strategy)
    AssimpMeshLoader ..|> IMeshLoader : implementiert
```

Ort: `src/Scenes/`, `src/Assets/Mallas/`, `src/Particulas/`

## 9. GUI und Anwendungszustände

```mermaid
classDiagram
    class ApplicationStateMachine {
        -state: ApplicationState
        +getState(): ApplicationState
        +is(value: ApplicationState): bool
        +transitionTo(value: ApplicationState)
    }
    class ApplicationState {
        <<enumeration>>
        MainMenu
        Editing
        Debugging
        Playing
        Exiting
    }
    class OrquestadorEstadoGUI {
        -maquina: ApplicationStateMachine*
        -solicitudCierrePendiente: bool
        -simulacionPausada_: bool
        -solicitudReset_: bool
        +OrquestadorEstadoGUI(maquina: ApplicationStateMachine*)
        +manejarTeclaEscape()
        +iniciarEstudio(): bool
        +manejarTeclaSimulacion(tecla: TeclaSimulacion)
        +alternarSimulacion()
        +iniciarJuego()
        +solicitarReset()
        +consumirSolicitudReset(): bool
        +menuDebeEstarVisible(): bool
        +escenaDebeCorrer(): bool
        +cerrarMenuPendiente(): bool
        +enSimulacion(): bool
        +enDepuracion(): bool
        +enModoJuego(): bool
        +simulacionPausada(): bool
        +dentroDelEditor(): bool
        +getEstado(): ApplicationState
    }
    class GUIManager {
        -fileManager: unique_ptr<FileManager>
        -menuGUI: unique_ptr<MenuGUI>
        -settingGUI: unique_ptr<SettingsObjectInterface>
        -selecteableGUI: unique_ptr<SceneSelectedInterface>
        -menuBarGUI: unique_ptr<SceneMenuBarInterface>
        -treeFilesGUI: unique_ptr<TreeFilesInterface>
        -dockSpaceGUI: unique_ptr<DockSpaceInterface>
        -statusBarGUI: unique_ptr<StatusBarInterface>
        -terminalGUI: unique_ptr<TerminalInterface>
        -editorTextoGUI: unique_ptr<EditorTextoInterface>
        -panelesModsGUI: unique_ptr<PanelesModsInterface>
        -animacionesParticulasGUI: unique_ptr<AnimacionesParticulasInterface>
        -editor: EditorController*
        -eventosEditor: EditorEventBus
        -ventanas_: vector<GeneralUserInterface*>
        +GUIManager(window: GLFWwindow*)
        +~GUIManager()
        +bindScene(scene, editor, ...)
        +getEditorEventBus(): EditorEventBus*
        +getMenuGUI(): MenuGUI*
        +getSettingGUI(gameObject: GameObject*): SettingsObjectInterface*
        +getMenuBarGUI(): SceneMenuBarInterface*
        +getSelecteableGUI(): SceneSelectedInterface*
        +getDockSpaceGUI(): DockSpaceInterface*
        +registrarVentana(ventana: GeneralUserInterface*)
        +restaurarEstadosVentanas(estados: map<string, bool>)
        +obtenerEstadosVentanas(): map<string, bool>
        +setEstadoVentana(nombre: string, abierta: bool)
    }
    class MenuGUI {
        +ConsultarMenu(): bool
        +SetMenuActivo(abierto: bool)
        +Renderizar()
        +ConsultarCierre(): bool
        +PedirCierre()
    }

    OrquestadorEstadoGUI --> ApplicationStateMachine : verwendet
    GUIManager *-- MenuGUI : besitzt
    GUIManager *-- DockSpaceInterface : besitzt
    GUIManager *-- SceneSelectedInterface : besitzt
    GUIManager *-- SceneMenuBarInterface : besitzt
    GUIManager --> GeneralUserInterface : registriert Fenster

    class EditorEventBus {
        -listeners: unordered_map<size_t, Callback>
        -nextToken: size_t
        +subscribe(callback: Callback): size_t
        +unsubscribe(token: size_t)
        +publish(event: EditorEvent)
    }
    class EditorEventType {
        <<enumeration>>
        VentanaEstadoCambio
        AparienciaCambio
        CamaraActivaCambio
        IdiomaCambio
        SensibilidadCambio
        SensibilidadMovimientoCambio
        VolumenCambio
        ReiniciarConfiguracion
        VentanaActivaCambio
        ArchivosReubicados
        AbrirEnEditorTexto
        EscalaInterfazCambio
    }
    class EditorEvent {
        <<struct>>
        -type: EditorEventType
        -nombreVentana: const char*
        -abierta: bool
        -idioma: string
        -escala: float
        -ruta: string
    }
    class EditorConfig {
        -datos_: Datos
        +cargar(ruta: string)
        +guardar(ruta: string)
        +guardarGeneral(ruta: string)
        +cargarGeneral(ruta: string)
        +guardarProyecto(nombreProyecto: string, ruta: string)
        +cargarProyecto(nombreProyecto: string, ruta: string)
        +solicitarGuardadoGeneral(ruta: string)
        +volcarGuardadoGeneral()
        +restablecer()
        +datos(): Datos&
    }
    class Datos {
        <<struct>>
        -version: int
        -nombreProyecto: string
        -idioma: string
        -sensibilidadCamara: float
        -sensibilidadMovimientoCamara: float
        -volumenMaestro: float
        -escalaInterfaz: float
        -ventanaCamarasAbierta: bool
        -gizmoOperacion: int
        -gizmoGlobal: bool
        -camaraActivaId: int
        -dimension: DimensionProyecto
        -estadoVentanas: map<string, bool>
        -modsMotor: map<string, bool>
        -modsProyecto: map<string, bool>
        -apariencia: Apariencia
    }

    GUIManager *-- EditorEventBus : besitzt
    EditorEventBus --> EditorEvent : veröffentlicht
    EditorEvent --> EditorEventType
    EditorConfig *-- Datos
```

Ort: `src/States/`, `src/GUIManager/`, `src/GUI/MenusGUI/`, `src/Events/`, `src/Configuracion/`

## 10. Fenster, Zeit und Eingabe

```mermaid
classDiagram
    class Ventana {
        +Ventana()
        +~Ventana()
        +crear(ancho: int, alto: int, titulo: string)
        +debeCerrarse(): bool
        +procesarEventos()
        +intercambiarBuffers()
        +obtenerContexto(): GLFWwindow*
    }
    class EngineTime {
        <<static>>
        +deltaTime(): float
        +tiempoTotal(): float
        +actualizar()
    }
    class EditorInput {
        +EditorInput()
        +~EditorInput()
        +procesarInput(window: GLFWwindow*)
        +descartarDeltaLook()
        +aplicarModoCursor(window: GLFWwindow*)
    }
    class TerminalEmulator {
        +TerminalEmulator()
        +~TerminalEmulator()
    }
    class TerminalSession {
        +TerminalSession()
        +~TerminalSession()
    }

    Ventana --> EngineTime : verwendet
    Ventana --> EditorInput : verwendet
```

## 11. Exporter und Projekte

```mermaid
classDiagram
    class GameExporter {
        +GameExporter()
        +~GameExporter()
        +exportarJuego(config: ConfigJuegoExportado)
    }
    class ConfigJuegoExportado {
        -nombreEjecutable: string
        -nombreProyectoExportado: string
        -plataformaObjetivo: string
    }
    class GestorDeProyectos {
        +GestorDeProyectos()
        +~GestorDeProyectos()
        +crearProyecto(nombre: string)
        +eliminarProyecto(nombre: string)
        +listarProyectos(): vector<string>
    }
    class EstadoExportacion {
        +EstadoExportacion()
        +~EstadoExportacion()
    }

    GameExporter --> ConfigJuegoExportado : verwendet
    GestorDeProyectos --> ConfigJuegoExportado : verwendet
```

## 12. Datenstrukturen

```mermaid
classDiagram
    class ListaDE~T~ {
        <<template>>
        -cabeza: DNodo*
        -cola: DNodo*
        -tamano: int
        +ListaDE()
        +~ListaDE()
        +isEmpty(): bool
        +first(): Position*
        +last(): Position*
        +next(pos: Position*): Position*
        +getElement(): T
    }
    class ArbolEnlazado~T~ {
        <<template>>
        +ArbolEnlazado()
        +~ArbolEnlazado()
    }
    class DNodo~T~ {
        <<template>>
        -elemento: T
        -anterior: DNodo*
        -siguiente: DNodo*
    }
    class PriorityListaDE~T~ {
        <<template>>
        +PriorityListaDE()
        +~PriorityListaDE()
    }
    class Heap~T~ {
        <<template>>
        +Heap()
        +~Heap()
    }
    class MaxHeap~T~ {
        <<template>>
        +MaxHeap()
        +~MaxHeap()
    }
    class MinHeap~T~ {
        <<template>>
        +MinHeap()
        +~MinHeap()
    }
    class ArbolBinarioEnlazado~T~ {
        <<template>>
        +ArbolBinarioEnlazado()
        +~ArbolBinarioEnlazado()
    }

    DNodo <|.. ListaDE : verwendet
    MaxHeap ..|> Heap
    MinHeap ..|> Heap
```

Ort: `src/Estructuras/`
