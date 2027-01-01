# Klassendiagramm — FunshiEngineOpenGL

[Español](DiagramaClases.md) · [English](DiagramaClases.en.md) · [Português](DiagramaClases.pt.md) · [Русский](DiagramaClases.ru.md) · **Deutsch** · [日本語](DiagramaClases.ja.md)

UML-Klassendiagramme von `FunshiEngineGL/src/`, nach Subsystem gruppiert.

Beziehungskonventionen: `<|--` Vererbung, `<|..` Schnittstellenimplementierung, `*--` Komposition (Eigentümerschaft), `o--` Aggregation, `-->` Assoziation/Nutzung, `..>` Abhängigkeit (Nutzung ohne Eigentümerschaft).

---

## 1. Anwendung, Fenster, Zeit und Zustände

Speicherort: `src/`, `src/States/`, `src/Runtime/`.

```mermaid
classDiagram
    class Ventana {
        -window: GLFWwindow*
        -width: int
        -height: int
        -pantallaCompleta_: bool
        -vsync_: bool
        +getInstance() Ventana&
        +getInstanceOrNull() Ventana*
        +initVentana(titulo, cargarIconoEditor) int
        +redimension(w, h)
        +setResolucion(w, h) bool
        +setPantallaCompleta(activa) bool
        +setVsync(activo) bool
        +capturarEstado() EstadoVentana
        +restaurarEstado(estado)
    }
    class EstadoVentana {
        <<struct>>
        +ancho: int
        +alto: int
        +posX: int
        +posY: int
        +pantallaCompleta: bool
        +maximizada: bool
        +vsync: bool
        +valido: bool
    }
    class Time {
        <<static>>
        +start()
        +update()
        +getDeltaTime() float
        +getFPS() float
        +limitFPS(targetFPS)
    }
    class ApplicationState {
        <<enumeration>>
        MainMenu
        Editing
        Debugging
        Playing
        Exiting
    }
    class ApplicationStateMachine {
        -state: ApplicationState
        +getState() ApplicationState
        +is(value) bool
        +transitionTo(value)
    }
    class OrquestadorEstadoGUI {
        -maquina: ApplicationStateMachine*
        -simulacionPausada_: bool
        -solicitudReset_: bool
        -solicitudOcultarEditor_: bool
        -solicitudMostrarEditor_: bool
        +iniciarEstudio() bool
        +manejarTeclaEscape()
        +manejarTeclaSimulacion(tecla)
        +enSimulacion() bool
        +enModoJuego() bool
        +menuDebeEstarVisible() bool
        +escenaDebeCorrer() bool
    }
    class NucleoRuntimeJuego {
        +iniciar(directorioDatos) bool
        +pasoFrame(dt, ancho, alto)
        +pausar()
        +reanudar()
        +inyectarTecla(key, action)
        +inyectarToque(id, accion, x, y)
        +apagar()
    }

    Ventana --> EstadoVentana
    ApplicationStateMachine --> ApplicationState
    OrquestadorEstadoGUI --> ApplicationStateMachine
    NucleoRuntimeJuego --> GameScene
```

---

## 2. Entitäten, Objekte, Prefabs und Komponentenkatalog

Speicherort: `src/Entity/`, `src/Objetos/`, `src/Objetos/Componentes/`.

```mermaid
classDiagram
    class Comparable~E~ {
        <<interface>>
        +compareTo(p1) int
    }
    class Entity {
        <<abstract>>
        #components: ListaDE~Component~
        #componentOwners: vector~Component~
        #myBinario: Binario
        #parentEntity: Entity*
        #childEntities: vector~Entity~
        #globalTransformCache: Transform
        #contadorCambiosComponentes_: uint64_t*
        +addComponent(component) bool
        +deleteComponent(component)
        +extractComponent(component) unique_ptr~Component~
        +getComponentByName(typeName) Component*
        +getGlobalTransform() Transform*
        +actualizarGlobalEnPasada(pasada)
        +serializeEntity()
        +deserializeEntity()
    }
    class ObjetoHandle {
        <<struct>>
        +valor: uint64_t
        +valido() bool
    }
    class GameObject {
        -state: bool
        -id: int
        -tag_: string
        -dirty_: bool
        -handleRuntime_: ObjetoHandle
        -inputName: char[256]
        +update(deltaTime)
        +estaActivoEnJerarquia() bool
        +getHandle() ObjetoHandle
        +saveEntity(filename) bool
        +loadEntity(filename) bool
    }
    class SimpleObject
    class ObjetoEscena
    class Component {
        <<abstract>>
        +saveComponent(stream: ostream*)
        +loadComponent(stream: istream*)
        +onLoaded(owner)
        +onUpdate(owner, dt)
        #serializeComponent(stream: ostream*)*
        #deserializeComponent(stream: istream*)*
    }
    class CatalogoComponentes {
        <<singleton>>
        +instancia() CatalogoComponentes&
        +descriptores() vector~DescriptorComponente~
        +buscar(nombre) const DescriptorComponente*
        +puedeAgregar(obj, desc) bool
    }
    class ComponentFactory {
        <<static>>
        +create(typeName, owner) unique_ptr~Component~
    }
    class Prefab {
        +guardarDesdeObjeto(raiz, editor) bool
        +deserializarNodos(padre, assets) vector
        +instanciar(editor, padre) GameObject*
        +validarArchivo(ruta) bool
    }
    class PrefabLibrary {
        -cache_: unordered_map~string, Prefab~
        -cachePorRuta_: unordered_map~string, Prefab~
        +crearPrefab(nombre, raiz, editor) bool
        +obtener(nombre) const Prefab*
        +obtenerPorRuta(ruta) const Prefab*
    }
    class ClonadorObjetos {
        <<static>>
        +clonar(original, padre, tomados)
        +clonarComponente(origen, destino) bool
    }

    Comparable <|-- GameObject
    Entity <|-- GameObject
    GameObject <|-- SimpleObject
    SimpleObject <|-- ObjetoEscena
    GameObject *-- ObjetoHandle
    Entity *-- Component : besitzt
    ComponentFactory ..> CatalogoComponentes : fragt ab
    PrefabLibrary *-- Prefab
```

### Hierarchie der konkreten Komponenten (`Objetos/Componentes/`)

```mermaid
classDiagram
    class Component {
        <<abstract>>
    }
    class IMaterial {
        <<interface>>
        +esDobleCara() bool
        +modoTransparencia() ModoTransparencia
        +umbralRecorteAlfa() float
        +getShaderFragmentPath() string
        +getShaderVertexPath() string
        +hasCustomShader() bool
    }
    class IResolutorMateriales {
        <<interface>>
        +materialDeRegion(objeto, nombreRegion) const IMaterial*
    }
    class ResolvedorMateriales
    class Transform {
        -revision_: uint64_t
        +setTranslatef(x, y, z)
        +setRotatef(angulo, x, y, z)
        +setScalef(x, y, z)
        +getTranslatef() const float*
        +getRotatef() const float*
        +getScalef() const float*
        +getRevision() uint64_t
    }
    class Color
    class CameraComponent
    class Light
    class Grid
    class PropiedadesEscena
    class Model
    class Material
    class Materiales
    class Skybox
    class SpriteRenderer
    class Animador2D
    class Tilemap
    class Terreno
    class Sombras
    class EmisorParticulas
    class EfectoPantalla
    class AnimadorTransform
    class AnimadorEsqueletico
    class SocketHueso
    class AudioSource
    class Musica
    class Script
    class RigidBody
    class Collider {
        <<abstract>>
        #myTransform: unique_ptr~Transform~
        #collisionShape: unique_ptr~btCollisionShape~
        +soloEstatico() bool
        +getGlobalTransform() Transform
    }
    class EsfereCollider
    class CubeCollider
    class CapsuleCollider
    class MallaCollider
    class TilemapCollider
    class TerrenoCollider
    class InterfaceComponent
    class InterfazGrafica
    class ComponenteUI~Datos~
    class Canvas
    class RectTransformUI
    class ImagenUI
    class PanelUI
    class TextoUI
    class BotonUI
    class GrupoUI
    class DeslizadorUI
    class CasillaUI
    class DesplegableUI
    class DatosGrupoUI {
        <<struct>>
    }
    class DatosDeslizadorUI {
        <<struct>>
    }
    class DatosCasillaUI {
        <<struct>>
    }
    class DatosDesplegableUI {
        <<struct>>
    }

    Component <|-- Transform
    Component <|-- Color
    Component <|-- CameraComponent
    Component <|-- Light
    Component <|-- Grid
    Component <|-- PropiedadesEscena
    Component <|-- Model
    Component <|-- Material
    IMaterial <|.. Material
    Component <|-- Materiales
    IResolutorMateriales <|.. ResolvedorMateriales
    Component <|-- Skybox
    Component <|-- SpriteRenderer
    Component <|-- Animador2D
    Component <|-- Tilemap
    Component <|-- Terreno
    Component <|-- Sombras
    Component <|-- EmisorParticulas
    Component <|-- EfectoPantalla
    Component <|-- AnimadorTransform
    Component <|-- AnimadorEsqueletico
    Component <|-- SocketHueso
    Component <|-- AudioSource
    Component <|-- Musica
    Component <|-- Script
    Component <|-- RigidBody
    Component <|-- Collider
    Collider <|-- EsfereCollider
    Collider <|-- CubeCollider
    Collider <|-- CapsuleCollider
    Collider <|-- MallaCollider
    Collider <|-- TilemapCollider
    Collider <|-- TerrenoCollider
    Component <|-- InterfaceComponent
    Component <|-- InterfazGrafica
    Component <|-- ComponenteUI
    ComponenteUI <|-- Canvas
    ComponenteUI <|-- RectTransformUI
    ComponenteUI <|-- ImagenUI
    ComponenteUI <|-- PanelUI
    ComponenteUI <|-- TextoUI
    ComponenteUI <|-- BotonUI
    Component <|-- GrupoUI
    Component <|-- DeslizadorUI
    Component <|-- CasillaUI
    Component <|-- DesplegableUI
    GrupoUI *-- DatosGrupoUI
    DeslizadorUI *-- DatosDeslizadorUI
    CasillaUI *-- DatosCasillaUI
    DesplegableUI *-- DatosDesplegableUI
```

`Canvas`, `RectTransformUI`, `ImagenUI`, `PanelUI`, `TextoUI` und `BotonUI` leiten sich von der Vorlage `ComponenteUI<Datos>` (`Objetos/Componentes/Interfaz/CanvasUI.h`) ab, instanziiert mit dem gleichnamigen Typ aus `funshi::escena` (`External/FunshiEngineSceneSerialization`), den sie als `datos_` speichert. `GrupoUI`, `DeslizadorUI`, `CasillaUI` und `DesplegableUI` leiten sich direkt von `Component` ab und speichern ihr eigenes `Datos*UI` (`DatosGrupoUI`, `DatosDeslizadorUI`, `DatosCasillaUI`, `DatosDesplegableUI`), das in derselben Datei deklariert ist.

---

## 3. Szene, Registrierung, Bearbeitung und Serialisierung

Speicherort: `src/Scenes/`, `src/Events/`.

```mermaid
classDiagram
    class GameScene {
        -backend_: IRenderBackend&
        -managerGUI: GUIManager*
        -sceneRegistry: unique_ptr~SceneRegistry~
        -phisics: unique_ptr~PhysicsEngine~
        -detectorColisionesSinCuerpo_: unique_ptr~DetectorColisionesSinCuerpo~
        -assetManager: unique_ptr~AssetManager~
        -textureManager: unique_ptr~TextureManager~
        -gestorShaders: unique_ptr~GestorShaders~
        -sceneRenderer: unique_ptr~SceneRenderer~
        -editorController: unique_ptr~EditorController~
        -sceneSerializer: unique_ptr~SceneSerializer~
        -audioEngine: unique_ptr~AudioEngine~
        -inputScripts: InputScripts
        -sistemaParticulas: SistemaParticulas
        -propiedades_: AplicadorPropiedadesEscena
        -herramientaCanvas_: HerramientaCanvas
        -herramientaCanvas3D_: HerramientaCanvas3D
        +update(dt)
        +gameScene()
        +GUI()
        +saveScene(filename)
        +loadScene(pathTxt, semiPath)
    }
    class SceneRegistry {
        -ownedGameObjects: vector~GameObject~
        -entitys: ArbolEnlazado~GameObject~
        -gameObjects: ListaDE~GameObject~
        -idsLibres_: set~int~
        -slots_: vector~SlotObjeto~
        -vistasComponentes_: VistasComponentes
        -revisionComponentes_: uint64_t
        +createObject(obj, parent) GameObject*
        +deleteObject(obj) bool
        +reparent(obj, parent, preservarPose) bool
        +takeSubtree(obj) vector~GameObject~
        +restoreSubtree(objs, parent) GameObject*
        +resolver(handle) GameObject*
        +contiene(handle) bool
        +slotDe(obj) uint32_t
        +vistaComponentes() vector~ParComponente~
        +actualizarTransformsGlobales()
        +getObjectByID(id) GameObject*
        +cambiarId(obj, id) bool
    }
    class VistasComponentes {
        -vistas_: vector~Vista~
        -tipos_: vector~TipoConcreto~
        +obtener(tipo, filtro, objetos, revision) vector~ParComponente~
        +reconstrucciones() uint64_t
    }
    class EditorController {
        -scene: SceneRegistry*
        -physics: PhysicsEngine*
        -events: EventBus*
        -gestorComandos: GestorComandos
        -prefabLibrary: unique_ptr~PrefabLibrary~
        -herramientaTilemap: HerramientaTilemap
        -herramientaTerreno: HerramientaTerreno
        +createGameObject(obj, parent) GameObject*
        +deleteGameObject(obj) bool
        +reparentGameObject(obj, parent) bool
        +registerSceneRigidBodies()
        +deshacer() string
        +rehacer() string
    }
    class SceneSerializer {
        +save(prefix) bool
        +load(pathTxt, semiPath) bool
        +save(destino: SnapshotEscena)
        +load(origen: SnapshotEscena) bool
    }
    class ManifiestoAssets {
        <<static>>
        +guardar(ruta, objetos) bool
        +cargar(ruta, objetos) bool
    }
    class EventBus {
        +subscribe(cb) size_t
        +unsubscribe(token)
        +publish(event)
    }
    class GizmoController {
        +procesarSeleccion(...)
        +dibujarYRastrear(...)
    }
    class RastreadorCambiosEscena {
        -vigilante_: VigilanteEscenaExterna
        +actualizarFrame(dt) bool
    }
    class AplicadorPropiedadesEscena {
        +propiedades(registry) PropiedadesEscena*
        +colorFondo(registry, dimension, apariencia, out)
        +aplicar(registry, lightSystem, physics)
        +reiniciarCache()
    }
    class HerramientaCanvas
    class HerramientaCanvas3D
    class HerramientaTerreno
    class HerramientaTilemap

    GameScene *-- SceneRegistry
    GameScene *-- EditorController
    GameScene *-- SceneSerializer
    GameScene *-- EventBus
    GameScene *-- GizmoController
    GameScene *-- RastreadorCambiosEscena
    GameScene *-- AplicadorPropiedadesEscena
    GameScene *-- HerramientaCanvas
    GameScene *-- HerramientaCanvas3D
    EditorController *-- HerramientaTilemap
    EditorController *-- HerramientaTerreno
    SceneRegistry *-- GameObject
    SceneRegistry *-- VistasComponentes
    EditorController *-- GestorComandos
    EditorController *-- PrefabLibrary
    EditorController --> SceneRegistry
    EditorController --> EventBus
    SceneSerializer --> SceneRegistry
    SceneSerializer ..> ManifiestoAssets
```

- **Bearbeitungswerkzeuge in der Szenenansicht (`Scenes/Editor/`)**: `HerramientaCanvas` bearbeitet ein `Canvas` im Bildschirmmodus (Auswahl, Verschieben, Größengriffe, Pivot und Anker); `HerramientaCanvas3D` wählt Elemente der `Canvas` im Kamera- und Weltmodus aus und verschiebt sie; `HerramientaTerreno` wendet die Pinsel von `Terreno` an und `HerramientaTilemap` malt Tiles, solange das entsprechende Panel des Inspektors aufgeklappt ist; diese beiden überführen den Mausstrahl in den lokalen Raum des Objekts. Alle vier zeichnen jeden Strich oder jedes Ziehen als rückgängig machbaren Befehl auf (`AjustarRectUIComando` in den beiden Canvas-Werkzeugen, `PincelTerrenoComando` und `PintarTilesComando`).
- **`AplicadorPropiedadesEscena` (`Scenes/Juego/`)**: Löst die `PropiedadesEscena` der Wurzel auf und wendet 2D-Hintergrundfarbe, Umgebungslicht und Schwerkraft an; die Schwerkraft der `PhysicsEngine` wird nur neu geschrieben, wenn sich die der Szene ändert (`gravedadAplicada_`).

---

## 4. Rendering, Shader, Schatten, Terrain und Statistiken

Speicherort: `src/Rendering/`, `src/Iluminacion/`.

```mermaid
classDiagram
    class IRenderBackend {
        <<interface>>
        +init() bool
        +available() bool
        +createMesh(data) Handle
        +drawMesh(mesh, first, count)
        +drawMeshRangos(mesh, inicios, cantidades, rangos)
        +drawMeshInstanced(mesh, modelos, cantidad, first, count)
        +createRenderTarget(w, h) Handle
        +createDepthTarget(res) Handle
        +createDepthTargetCubo(res) Handle
        +clearScreenRgba(color)
        +copyDepthTarget(origen, destino, cara) bool
        +iniciarLecturaColor(target, w, h)
        +tomarLecturaColor(out, w, h) bool
        +drawFullscreenTriangle()
    }
    class OpenGL3Backend {
        -meshes_: unordered_map
        -targets_: unordered_map
        -depthTargets_: unordered_map
        -lecturas_: LecturaColor[3]
        -vaoPantallaCompleta_: GLuint
        +capacidades() CapacidadesGrafico
    }
    class GestorShaders {
        +registrarFragmento(nombre, codigo)
        +registrarShader(nombre, vert, frag)
        +obtener(nombre) shared_ptr~ShaderProgram~
    }
    class ShaderProgram {
        +fromSource(backend, vert, frag) unique_ptr~ShaderProgram~
        +use()
        +setMat4(name, value)
    }
    class SceneRenderer {
        -backend_: IRenderBackend&
        -meshRenderer_: unique_ptr~MeshRenderer~
        -lotesPorVista_: CacheLotesPorVista
        -impostorRenderer_: ImpostorRenderer
        -grillaRenderer_: GrillaRenderer
        -pasadaSombras_: PasadaSombras
        -terrenoRenderer_: TerrenoRenderer
        -spriteRenderer_: SpriteRenderer
        -tilemapRenderer_: TilemapRenderer
        -particulasRenderer_: ParticulasRenderer
        -canvasRenderer3D_: CanvasRenderer3D
        -oclusion_: unique_ptr~OclusionHiZ~
        -pasadaEfectos_: unique_ptr~PasadaEfectos~
        +render(ctx, activeCameraObject, camara)
        +limpiarCachesEscena()
    }
    class MeshRenderer {
        -gpu_: unordered_map~uint64_t, MeshGPU~
        -revisionesGpu_: unordered_map~uint64_t, uint64_t~
        -shadersMaterial_: CacheShadersMaterial
        -nivelesGpu_: unordered_map
        -clusteresGpu_: unordered_map
        -texturasPorMaterial_: unordered_map
        +resolverMateriales(contexto, mesh, salida)
        +intentarRenderMesh(...) bool
        +renderMeshInstanciada(...) bool
        +intentarRenderSombra(...) bool
        +intentarRenderHornearImpostor(...) bool
        +descartarMallaGpu(idInstancia)
    }
    class CacheShadersMaterial {
        -entradas_: unordered_map~string, Entrada~
        +obtener(rutaVertex, rutaFragment) shared_ptr~ShaderProgram~
        +ultimoError(rutaVertex, rutaFragment) string
        +limpiar()
    }
    class ImpostorRenderer {
        -cache_: unordered_map~ClaveImpostor, EntradaCache~
        +dibujarLote(instancias, ctx, meshRenderer, fallidos) ResultadoDibujo
        +limpiarEscena()
        +destruir()
    }
    class CacheLotesEstaticos {
        -entradas_: unordered_map~ClaveLoteEstatico, Entrada~
        +construir(piezas, alDescartarMalla) Resultado
        +limpiar(alDescartarMalla)
    }
    class CacheLotesPorVista {
        -principal_: CacheLotesEstaticos
        -previas_: unordered_map~IdVista, CacheLotesEstaticos~
        +vista(id) CacheLotesEstaticos
        +conservarVistas(vivas, alDescartarMalla)
        +limpiar(alDescartarMalla)
    }
    class OclusionHiZ {
        -piramide_: PiramideProfundidad
        +empezarPasada(vista, proyeccion)
        +capturar(shaders, destino, w, h)
        +tapada(min, max) bool
    }
    class PasadaSombras {
        -mapas_: MapaSombras
        -cache_: CacheSombras
        -mapasEstaticos_: MapaSombras
        -cacheEstaticas_: CacheSombras
        +ejecutar(...)
    }
    class TerrenoRenderer {
        +dibujar(...)
        +dibujarProfundidad(...)
        +subirRegion(...)
    }
    class PasadaEfectos {
        -escena_: RenderTarget
        -intermedia_: RenderTarget[2]
        +revisarArchivos()
        +aplicar(...)
    }
    class LightSystem {
        +collectLights(objects, luces, duenos)
    }
    class Estadisticas {
        <<singleton>>
        +global() Estadisticas&
        +registrarDibujo(llamadas, tris)
        +registrarLoteEstatico(objetos)
        +registrarImpostores(dib, horn)
        +registrarMapaSombraEstaticoReutilizado(n)
        +registrarClusteres(dib, desc)
        +cerrarCuadro(ms)
    }

    IRenderBackend <|.. OpenGL3Backend
    GestorShaders o-- ShaderProgram : shared_ptr
    SceneRenderer --> IRenderBackend
    SceneRenderer *-- MeshRenderer
    SceneRenderer *-- CacheLotesPorVista
    CacheLotesPorVista *-- CacheLotesEstaticos
    SceneRenderer *-- ImpostorRenderer
    SceneRenderer *-- PasadaSombras
    SceneRenderer *-- OclusionHiZ
    SceneRenderer *-- TerrenoRenderer
    SceneRenderer *-- PasadaEfectos
    MeshRenderer *-- CacheShadersMaterial
    MeshRenderer --> GestorShaders
    SceneRenderer ..> LightSystem
    SceneRenderer ..> Estadisticas
```

---

## 5. Assets und Partikel

Speicherort: `src/Assets/`, `src/Particulas/`.

```mermaid
classDiagram
    class IMeshLoader {
        <<interface>>
        +load(path) shared_ptr~Mesh~
    }
    class AssimpMeshLoader {
        +load(path) shared_ptr~Mesh~
        +puedeLeerFormato(path) bool
    }
    class AssetManager {
        -meshes_: unordered_map~string, Mesh~
        -fallos_: unordered_map~string, string~
        -loader_: unique_ptr~IMeshLoader~
        +getMesh(path) shared_ptr~const Mesh~
        +reloadMesh(path)
        +clearUnusedMeshes()
    }
    class Mesh {
        <<struct>>
        +idInstancia: uint64_t
        +revisionGeometria: uint64_t
        +vertices: vector~vec3~
        +normals: vector~vec3~
        +uvs: vector~vec2~
        +uvs2: vector~vec2~
        +indices: vector~unsigned int~
        +subMallas: vector~SubMalla~
        +esqueleto: shared_ptr~DatosEsqueleto~
    }
    class ITextureLoader {
        <<interface>>
        +load(path) shared_ptr~Image~
    }
    class StbImageLoader {
        +load(path) shared_ptr~Image~
        +dimensiones(path, w, h) bool
    }
    class TextureManager {
        -textures_: unordered_map~string, Image~
        -version_: uint64_t
        +getTexture(path) shared_ptr~const Image~
        +clearUnusedTextures()
    }
    class Image {
        <<struct>>
        +idInstancia: uint64_t
        +width: int
        +height: int
        +pixels: vector~uint8_t~
    }
    class SistemaParticulas {
        -particulas_: deque~Particula~
        -generador_: mt19937
        -presupuesto_: size_t
        -perfiles_: vector~EntradaPerfil~
        -rutas_: vector~EntradaRuta~
        +emitir(params, origen, perfil, tex)
        +actualizar(dt)
        +perfil(indice) PerfilParticula
        +texturaOverride(id) string
    }
    class PerfilParticula {
        <<struct>>
        +textura: string
        +tamanos: vector~float~
        +colores: vector~ColorRGBA~
        +aditiva: bool
        +modoAtlas: ModoAtlas
        +cuadroEn(fraccion, edad, inicial) int
    }

    IMeshLoader <|.. AssimpMeshLoader
    AssetManager *-- IMeshLoader
    AssetManager o-- Mesh
    ITextureLoader <|.. StbImageLoader
    TextureManager *-- ITextureLoader
    TextureManager o-- Image
    SistemaParticulas o-- PerfilParticula
```

---

## 6. Physik, Animation, Navigation, Audio und UI

Speicherort: `src/Fisicas/`, `src/Animacion/`, `src/Navegacion/`, `src/Audio/`, `src/UI/`, `src/WebUI/`.

```mermaid
classDiagram
    class IPhysicsBackend {
        <<interface>>
        +stepSimulation(dt)
        +addRigidBody(body)
        +removeRigidBody(body)
        +tomarEventosContacto() vector~EventoContacto~
        +tomarEventosContacto(salida)
        +raycast(...) ResultadoRaycast
        +fijarAvisoPasoFijo(cb)
    }
    class BulletPhysicsAdapter {
        -dynamicsWorld: unique_ptr~btDiscreteDynamicsWorld~
        -filtroCapas_: unique_ptr~FiltroCapasFisica~
    }
    class PhysicsEngine {
        -backend_: unique_ptr~IPhysicsBackend~
        +stepSimulation(dt)
        +raycast(...) ResultadoRaycast
    }
    class DetectorColisionesSinCuerpo {
        +detectar(objetos) vector~EventoContacto~
    }
    class EvaluadorEsqueleto {
        <<static>>
        +evaluarPose(...)
        +evaluarPoseConBlend(...)
    }
    class MaquinaEstadosAnimacion {
        -estadoActualId_: int
        +setBool(nombre, val)
        +setFloat(nombre, val)
        +dispararTrigger(nombre)
        +evaluarTransiciones(clipFinalizado, blendOut) bool
    }
    class NavGrid2D {
        +hornear(physics, minX, minZ, maxX, maxZ, ...) bool
        +buscarCamino(ax, ay, az, bx, by, bz, out, max) bool
    }
    class IAudioBackend {
        <<interface>>
        +iniciar() bool
        +reproducirArchivo(ruta, vol, bucle, pos) int
        +setListenerPosition(x, y, z)
        +setListenerOrientacion(fx, fy, fz, ux, uy, uz)
        +backendMusica() IMusicaBackend*
    }
    class IMusicaBackend {
        <<interface>>
        +abrirPista(ruta) int
        +reproducirPista(id, vol, bucle)
        +volumenPista(id, vol)
        +estadoPista(id) EstadoPista
    }
    class MiniAudioBackend
    class NullAudioBackend
    class AudioEngine {
        -impl_: unique_ptr~Impl~
        +reproducir(ruta, vol, bucle, pos) int
        +reproducirMusica(ruta, vol, fundido, bucle)
        +actualizarMusica(dt)
    }
    class GestorMusica {
        +establecerPistas(rutas)
        +establecerRepetirLista(repetir)
        +reproducir(ruta, vol, fundido, bucle) bool
        +actualizar(dt)
    }
    class LienzoUI {
        +agregar(widget)
        +layout(w, h)
    }
    class SistemaUI {
        +actualizar(lienzo, entrada)
        +filtrarNoTapados(entrada) EntradaUI
    }
    class IWebUIBackend {
        <<interface>>
        +ejecutarSubproceso(argc, argv) int
        +inicializar(argc, argv) bool
        +bombear()
        +cargar(vista, ruta, w, h) bool
        +render(vista) Handle
    }
    class WebUIRuntime {
        <<singleton>>
        +ejecutarSubproceso(argc, argv) int
        +inicializar(argc, argv) bool
        +bombear()
        +apagar()
    }
    class BackendCefWebUI
    class BackendAndroidWebView
    class BackendNullWebUI

    IPhysicsBackend <|.. BulletPhysicsAdapter
    PhysicsEngine *-- IPhysicsBackend
    IAudioBackend <|.. MiniAudioBackend
    IAudioBackend <|.. NullAudioBackend
    IMusicaBackend <|.. MiniAudioBackend
    IMusicaBackend <|.. NullAudioBackend
    AudioEngine *-- IAudioBackend
    AudioEngine *-- GestorMusica
    GestorMusica --> IMusicaBackend
    IWebUIBackend <|.. BackendCefWebUI
    IWebUIBackend <|.. BackendAndroidWebView
    IWebUIBackend <|.. BackendNullWebUI
    WebUIRuntime o-- IWebUIBackend
```

### Datenmodell des Animationsgraphen und des Skeletts (`Animacion/`)

`GrafoAnimacion`, seine Datentypen und `MaquinaEstadosAnimacion` sind in `Animacion/GrafoAnimacion.h` deklariert; das Skelett und seine Clips in `Animacion/Esqueleto.h`. `Animador2D`, `AnimadorTransform` und `AnimadorEsqueletico` besitzen jeweils eine `MaquinaEstadosAnimacion` (`maquina_`), die den geladenen `GrafoAnimacion` referenziert; `Mesh::esqueleto` teilt sich die importierten `DatosEsqueleto`.

```mermaid
classDiagram
    class GrafoAnimacion {
        <<struct>>
        +nombre: string
        +parametros: vector~ParametroAnimacion~
        +estados: vector~EstadoAnimacion~
        +transiciones: vector~TransicionAnimacion~
        +estadoInicial() const EstadoAnimacion*
        +buscarParametro(nombre) ParametroAnimacion*
        +crearPorDefecto(nombre) GrafoAnimacion
    }
    class ParametroAnimacion {
        <<struct>>
        +nombre: string
        +tipo: TipoParametroAnimacion
        +valorBool: bool
        +valorInt: int
        +valorFloat: float
    }
    class EstadoAnimacion {
        <<struct>>
        +id: int
        +nombre: string
        +esInicial: bool
        +tipo: TipoEstadoAnimacion
        +primerFrame: int
        +ultimoFrame: int
        +fps: float
        +rutaClip: string
        +velocidad: float
        +duracionBlend: float
        +bucle: bool
    }
    class TransicionAnimacion {
        <<struct>>
        +desdeId: int
        +haciaId: int
        +esperarFinClip: bool
        +duracionBlend: float
        +condiciones: vector~CondicionTransicionAnim~
    }
    class CondicionTransicionAnim {
        <<struct>>
        +parametro: string
        +operador: OperadorCondicionAnim
        +umbralFloat: float
        +umbralInt: int
    }
    class MaquinaEstadosAnimacion {
        -grafo_: const GrafoAnimacion*
        -estadoActualId_: int
        -valores_: vector~ValoresParametro~
        -condiciones_: vector~CondicionResuelta~
        +reiniciarConGrafo(grafo)
        +evaluarTransiciones(clipFinalizado, blendOut) bool
        +invalidarIndices()
    }
    class DatosEsqueleto {
        <<struct>>
        +inversaRaizGlobal: mat4
        +huesos: vector~Hueso~
        +mapaHuesos: unordered_map~string, int~
        +nodos: vector~NodoEsqueleto~
        +clips: vector~ClipEsqueletico~
        +buscarClip(nombre) int
    }
    class Hueso {
        <<struct>>
        +nombre: string
        +offsetMatrix: mat4
    }
    class NodoEsqueleto {
        <<struct>>
        +nombre: string
        +transformLocal: mat4
        +indiceHueso: int
        +indicePadre: int
    }
    class ClipEsqueletico {
        <<struct>>
        +nombre: string
        +duracionTicks: float
        +ticksPorSegundo: float
        +canales: vector~CanalHueso~
        +duracionSegundos() float
    }
    class CanalHueso {
        <<struct>>
        +nombreNodo: string
        +posiciones: vector~ClaveVec3~
        +rotaciones: vector~ClaveQuat~
        +escalas: vector~ClaveVec3~
    }
    class EvaluadorEsqueleto {
        <<static>>
        +evaluarPose(..., memoria, cache)
        +evaluarPoseConBlend(..., memoria, cache)
    }

    GrafoAnimacion *-- ParametroAnimacion
    GrafoAnimacion *-- EstadoAnimacion
    GrafoAnimacion *-- TransicionAnimacion
    TransicionAnimacion *-- CondicionTransicionAnim
    MaquinaEstadosAnimacion --> GrafoAnimacion
    DatosEsqueleto *-- Hueso
    DatosEsqueleto *-- NodoEsqueleto
    DatosEsqueleto *-- ClipEsqueletico
    ClipEsqueletico *-- CanalHueso
    EvaluadorEsqueleto ..> DatosEsqueleto
```

---

## 7. Scripting, Ereignisse, Threads und Mods

Speicherort: `src/Behaviour/`, `src/Hilos/`, `src/Mods/`.

```mermaid
classDiagram
    class IScriptBehaviour {
        <<interface>>
        +api: const ApiScriptGameObject*
        +servicios: const ScriptServices*
        +onStart(owner)*
        +onUpdate(owner, dt)*
        +onEnable(owner)
        +onDisable(owner)
        +onStop(owner)
        +onCollisionEnter(owner, propio, otro)
        +camposReflejados() vector~DefCampo~
    }
    class BackendScript {
        <<abstract>>
        +lenguaje() const char*
        +compilarYCargar(fuente, clase, salida, error, opc) bool
        +descargar(c, owner)
        +llamarInicio(c, owner)
        +llamarActualizar(c, owner, dt)
        +llamarContacto(c, owner, propio, otro, tipo)
    }
    class BackendCpp
    class BackendJava {
        +apagarJvm()
        +adoptarJvmExterna(vm)
    }
    class BackendKotlin {
        -java_: BackendJava
    }
    class BackendRust
    class ScriptRuntime {
        <<static>>
        +lenguajeDeFuente(fuente) const char*
        +compilarYCargar(...) bool
        +tareas() TareasScript&
        +alSoltarScript(hook)
        +apagarScripts()
    }
    class EventosScript {
        <<singleton>>
        +suscribir(filtro, cb) int64_t
        +emitirColision(...)
        +emitirPasoFijo(seg)
        +publicarPersonalizado(nombre, datos, emisor) bool
    }
    class DatosPartida {
        <<singleton>>
        +guardar(ruta) bool
        +cargar(ruta, mezclar) bool
        +suscribirCambio(prefijo, cb) int64_t
    }
    class MotorHilos {
        +compartido() MotorHilos&
        +encolar(tarea)
        +esperar()
        +cerrar()
    }
    class TareasScript {
        -pool_: unique_ptr~MotorHilos~
        +enSegundoPlano(dueno, trabajo, alTerminar, liberar) uint64_t
        +enHiloPrincipal(dueno, fn, liberar) uint64_t
        +despues(dueno, seg, fn, liberar) uint64_t
        +procesar(dt)
        +detenerDe(dueno)
    }
    class IMod {
        <<struct>>
        +init: fn
        +update: fn
        +dibujar: fn
        +shutdown: fn
    }
    class GestorMods {
        <<static>>
        +descubrir(carpetas) Resultado
    }
    class CargadorMods {
        <<static>>
        +cargar(paquetes, base) vector~ModCargado~
        +actualizar(mods, dt)
        +descargar(mods)
    }
    class RegistroPanelesMods {
        <<singleton>>
        +global() RegistroPanelesMods&
        +registrar(modId, id, titulo, cb, datos) bool
        +quitarMod(modId)
    }

    BackendScript <|-- BackendCpp
    BackendScript <|-- BackendJava
    BackendScript <|-- BackendKotlin
    BackendScript <|-- BackendRust
    BackendKotlin *-- BackendJava
    ScriptRuntime ..> BackendScript
    ScriptRuntime *-- TareasScript
    TareasScript *-- MotorHilos
    BackendCpp ..> IScriptBehaviour
    CargadorMods ..> IMod
    CargadorMods ..> RegistroPanelesMods
    CargadorMods ..> GestorMods
```

---

## 8. GUI, MVP-Menü, Eingabe und Befehle

Speicherort: `src/GUIManager/`, `src/GUI/`, `src/Input/`, `src/Comandos/`.

```mermaid
classDiagram
    class GeneralUserInterface {
        <<abstract>>
        #nameGUI: string
        #stateGUI: bool
        +initGUI()
        +contentGUI()*
        +printGUI()*
        +endGUI()
    }
    class GUIManager {
        -eventosEditor: EditorEventBus
        -fileManager: unique_ptr~FileManager~
        -menuGUI: unique_ptr~MenuGUI~
        -dockSpaceGUI: unique_ptr~DockSpaceInterface~
        -settingGUI: unique_ptr~SettingsObjectInterface~
        -selecteableGUI: unique_ptr~SceneSelectedInterface~
        -menuBarGUI: unique_ptr~SceneMenuBarInterface~
        -treeFilesGUI: unique_ptr~TreeFilesInterface~
        -contentOfThisFolder: unique_ptr~ContentFolderInterface~
        -terminalGUI: unique_ptr~TerminalInterface~
        -editorTextoGUI: unique_ptr~EditorTextoInterface~
        -ventanas_: vector~GeneralUserInterface~
        +bindScene(...)
        +setEspacioActivo(espacio)
    }
    class MenuGUI {
        -model: MenuModel
        -presenter: StartMenuPresenter
        -view: MenuView
        +ConsultarMenu() bool
        +ConsultarCierre() bool
        +Renderizar()
    }
    class StartMenuPresenter
    class MenuModel
    class MenuView
    class SettingsObjectInterface {
        -listaDESettingsComponent: ListaDE~SettingsComponent~
        +setTargetObject(obj)
    }
    class SettingsComponent {
        <<abstract>>
        +showDataComponent()*
        +getComponent() Component*
    }
    class EditorEventBus {
        +subscribe(cb) size_t
        +publish(event)
    }
    class IEstadoInterfaz {
        <<interface>>
        +capturaTeclado() bool
        +capturaMouse() bool
    }
    class EstadoInterfazImGui
    class EditorInput {
        +registrarCallbacks(window)
        +aplicarMovimiento(dt)
        +aplicarModoCursor(window)
    }
    class InputScripts {
        -mapaAcciones_: MapaAccionesJuego
        +onKey(key, action)
        +avanzarFrame()
        +accionActiva(nombre) bool
    }
    class IComando {
        <<interface>>
        +ejecutar()*
        +deshacer()*
        +descripcion() string
    }
    class GestorComandos {
        -historialDeshacer: vector~IComando~
        -historialRehacer: vector~IComando~
        -maxHistorial: size_t
        +ejecutar(cmd)
        +deshacer() string
        +rehacer() string
    }
    class ComandoAgrupado

    GUIManager *-- EditorEventBus
    GUIManager *-- MenuGUI
    GUIManager o-- GeneralUserInterface
    MenuGUI *-- MenuModel
    MenuGUI *-- StartMenuPresenter
    MenuGUI *-- MenuView
    GeneralUserInterface <|-- MenuView
    GeneralUserInterface <|-- SettingsObjectInterface
    SettingsObjectInterface *-- SettingsComponent
    IEstadoInterfaz <|.. EstadoInterfazImGui
    EditorInput --> IEstadoInterfaz
    EditorInput --> InputScripts
    IComando <|.. ComandoAgrupado
    GestorComandos *-- IComando
```

---

## 9. Konfiguration, Projekte, Dateien, Netzwerk, Steuerung, Inspektion, Terminal, Export und Diagnose

Speicherort: `src/Configuracion/`, `src/Proyectos/`, `src/FileManager/`, `src/ControlVersiones/`, `src/Red/`, `src/Control/`, `src/Inspeccion/`, `src/Terminal/`, `src/Exportador/`, `src/Toolchains/`, `src/Diagnosticos/`.

```mermaid
classDiagram
    class EditorConfig {
        -datos_: Datos
        +cargarGeneral(ruta) bool
        +guardarGeneral(ruta) bool
        +solicitarGuardadoGeneral(ruta)
        +volcarGuardadoGeneral()
        +cargarProyecto(nombre, ruta) bool
        +guardarProyecto(nombre, ruta) bool
    }
    class GestorDeProyectos {
        -layout_: LayoutInterfazProyecto
        -vigilanteMemory_: VigilanteArchivosMemory
        +entrar(nombre)
        +guardarProyectoCompleto(forzar)
        +revisarArchivosExternosProyecto(dt)
    }
    class FileManager {
        -gestor: unique_ptr~GestorDeArchivos~
        -vigilante: unique_ptr~FileSystemWatcher~
        +refrescar()
        +mover(origen, destino) bool
    }
    class SocketUdp {
        +abrirServidor(puerto, ipRed) bool
        +abrirCliente() bool
        +enviar(dest, data, len) bool
        +recibir(origen, buf, cap) int
    }
    class SesionRed {
        -socket_: SocketUdp
        +iniciarHost(puerto, maxClientes, ipEscucha) bool
        +conectarCliente(ip, puerto) bool
        +fijarIdJuego(id)
        +actualizar(dt)
    }
    class RedScripts {
        <<singleton>>
        +global() RedScripts&
        +iniciarServidor(puerto, maxJugadores, opciones) bool
        +conectar(direccion, puerto, opciones) bool
        +cambiarEscenaParaTodos(nombre) bool
    }
    class PuenteControlEditor {
        -socket_: SocketUdp
        -acciones_: AccionesControlEditor
        +abrir(version) bool
        +alComenzarCuadro()
        +alTerminarCuadro(lector)
    }
    class IApiEscena {
        <<interface>>
        +listarObjetos(filtro) vector~VistaObjeto~
        +asignarVariable(id, comp, var, val, err) bool
    }
    class InspeccionEscena
    class TerminalSession {
        -impl_: unique_ptr~Impl~
        +iniciar(shell, dir, cols, filas, err) bool
        +escribir(texto) bool
        +leerSalida() string
    }
    class TerminalEmulator {
        +procesar(bytes)
        +redimensionar(cols, filas)
        +celdasVisibles() vector~Celda~
    }
    class GameExporter {
        +iniciar()
        +haTerminado() bool
    }
    class ExportadorAndroid {
        <<static>>
        +detectarEntorno() EntornoAndroid
        +exportar(config, log, prog) bool
    }
    class GestorToolchains {
        <<singleton>>
        +escanearTodo()
        +iniciarInstalacion(id, actualizar) bool
        +desplegarApkEnDispositivo(...) bool
    }
    class RegistroDiagnosticos {
        <<singleton>>
        +registrar(evento)
        +registrarUnaVez(evento, clave, intervalo)
        +usarProyecto(nombre)
        +revision() uint64_t
    }

    GestorDeProyectos --> EditorConfig
    SesionRed *-- SocketUdp
    RedScripts --> SesionRed
    PuenteControlEditor *-- SocketUdp
    IApiEscena <|.. InspeccionEscena
    GameExporter ..> ExportadorAndroid
    ExportadorAndroid ..> GestorToolchains
```

---

## 10. Datenstrukturen und Ausnahmen

Speicherort: `src/Estructuras/`, `src/ExcepcionesCPP/`, `src/Assets/`, `src/Rendering/Shaders/`.

```mermaid
classDiagram
    class Position~E~ {
        <<interface>>
        +getElement() E
    }
    class PositionList~E~ {
        <<interface>>
        +isEmpty() bool
        +tam() int
        +first() Position~E~*
        +last() Position~E~*
    }
    class Tree~E~ {
        <<interface>>
        +rootOfTree() Position~E~*
        +isEmpty() bool
    }
    class Heap~E~ {
        <<interface>>
        +push(e)
        +top() E
        +pop() E
    }
    class DNodo~E~
    class TNodo~E~
    class BNodo~E~
    class ListaDE~E~
    class PriorityListaDE~E~
    class ArbolEnlazado~E~
    class ArbolBinarioEnlazado~E~
    class MinHeap~E~
    class MaxHeap~E~
    class ListMergeSort~E~

    Position <|.. DNodo
    Position <|.. TNodo
    Position <|.. BNodo
    PositionList <|.. ListaDE
    ListaDE <|-- PriorityListaDE
    Tree <|.. ArbolEnlazado
    Tree <|.. ArbolBinarioEnlazado
    Heap <|.. MinHeap
    Heap <|.. MaxHeap
    ListaDE *-- DNodo
    ArbolEnlazado *-- TNodo
    ArbolBinarioEnlazado *-- BNodo
    ListMergeSort ..> ListaDE

    class std_runtime_error["std::runtime_error"] {
        <<standard>>
    }
    class Throwable {
        +what() const char*
        +getStackTrace() const char*
    }
    class RuntimeException {
        -stackTrace: vector~string~
        -tipoExcepcion: string
        +getStackTrace() string
        +getTipoExcepcion() string
    }
    class InvalidOperationException
    class InvalidPositionException
    class EmptyTreeException
    class EmptyListException
    class AssetNotFoundException
    class AssetLoadException
    class TextureNotFoundException
    class TextureLoadException
    class ShaderUnavailableException
    class ShaderCompileException
    class ShaderLinkException
    class ShaderIncludeException

    std_runtime_error <|-- Throwable
    std_runtime_error <|-- RuntimeException
    RuntimeException <|-- InvalidOperationException
    RuntimeException <|-- InvalidPositionException
    RuntimeException <|-- EmptyTreeException
    RuntimeException <|-- EmptyListException
    RuntimeException <|-- AssetNotFoundException
    RuntimeException <|-- AssetLoadException
    RuntimeException <|-- TextureNotFoundException
    RuntimeException <|-- TextureLoadException
    RuntimeException <|-- ShaderUnavailableException
    RuntimeException <|-- ShaderCompileException
    RuntimeException <|-- ShaderLinkException
    RuntimeException <|-- ShaderIncludeException
```

`ExcepcionesCPP/BoundaryViolationException.h`, `ExcepcionesCPP/ClassCastException.h` und `ExcepcionesCPP/NullPointerException.h` enthalten nur ihren Include-Guard und deklarieren keine Klasse.
