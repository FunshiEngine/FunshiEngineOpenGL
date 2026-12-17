/*
    FunshiEngineGL - Motor de juegos 3D con OpenGL e ImGui
    Copyright 2026 Gianfranco Ivan Enrique

    Licensed under the Apache License, Version 2.0 (the "License");
    you may not use this file except in compliance with the License.
    You may obtain a copy of the License at

        http://www.apache.org/licenses/LICENSE-2.0

    Unless required by applicable law or agreed to in writing, software
    distributed under the License is distributed on an "AS IS" BASIS,
    WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
    See the License for the specific language governing permissions and
    limitations under the License.

    SPDX-License-Identifier: Apache-2.0
*/
#ifndef GAMESCENE_H
#define GAMESCENE_H

#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "../Events/EventBus.h"
#include "../Estructuras/ListasEnlazadas/ListasDoblementeEnlazada/ListaDE.h"
#include "../Iluminacion/LightSystem.h"
#include "../Behaviour/ScriptRuntime.h"
#include "../Behaviour/ScriptGameObject.h"
#include "../Input/InputScripts.h"
#include "../Configuracion/Apariencia.h"
#include "../Configuracion/CamaraEdicion.h"
#include "../Configuracion/DimensionProyecto.h"
#include "../Objetos/Componentes/Render/ResolvedorMateriales.h"
#include "../Particulas/SistemaParticulas.h"
#include "Editor/HerramientaCanvas.h"
#include "Editor/HerramientaCanvas3D.h"
#include "Editor/OperacionGizmo.h"
#include "Editor/OpcionesVistaEscena.h"
#include "Editor/ModoViewport.h"
#include "../WebUI/EstadoInterfaces.h"
#include "../UI/EntradaUI.h"
#include "../GUI/SimuladorMovil/SimuladorTelefonoGUI.h"
#include "Juego/OverlayInterfaces.h"
#include "Indice/CambioEscenaJuego.h"
#include "Indice/CatalogoEscenasJuego.h"
class CameraComponent;
class EditorController;
class Transform;
class GUIManager;
class GameObject;
class PhysicsEngine;
class DetectorColisionesSinCuerpo;
class PropiedadesEscena;
class SceneMenuBarInterface;
class SceneRegistry;
class SceneSelectedInterface;
class SceneSerializer;
class AssimpMeshLoader;
class AssetManager;
class TextureManager;
class Script;
class SceneRenderer;
class AudioEngine;
class MiniAudioBackend;
class GizmoController;
class RenderTarget;
class VigilanteEscenaExterna;
struct ImDrawList;
class PreviewMaterial;
class UIRenderer;
class InterfazGrafica;

namespace Rendering {
class GestorShaders;
}  // namespace Rendering

// El backend de render se inyecta en la escena: lo usan el renderer y el
// gestor de shaders.
namespace Rendering {
namespace Backend {
class IRenderBackend;
} // namespace Backend
} // namespace Rendering

class GameScene {
private:
    GUIManager* managerGUI;
    // Backend de render de la escena: se inyecta al construirla.
    Rendering::Backend::IRenderBackend& backend_;
    SceneSelectedInterface* selecteableGUI = nullptr;
    SceneMenuBarInterface* menuBarGUI = nullptr;
    CameraComponent* activeCamera = nullptr;
    GameObject* activeCameraObject = nullptr;
    // Camara libre del viewport del editor: propiedad privada de GameScene,
    // nunca registrada en SceneRegistry ni serializada en Scene.db.
    std::unique_ptr<GameObject> camaraEdicionObjeto_;
    void asegurarCamaraEdicion();
    // Camara elegida con "Usar" en la ventana Camaras. Con nullptr la activa
    // es la primera camara de la escena (o la que se siembra al inicio).
    GameObject* requestedActiveCamera = nullptr;
    int contadorCamaras = 0;
    bool ventanaCamarasAbierta = false;
    bool ventanaAccionesAbierta_ = false;
    // Menu contextual del viewport (clic derecho sin arrastre): se pide desde
    // EditorInput al soltar el boton y se dibuja dentro de GameScene::GUI().
    bool menuViewportPendiente_ = false;
    float menuViewportX_ = 0.0f;
    float menuViewportY_ = 0.0f;
    std::unique_ptr<SceneRegistry> sceneRegistry;
    std::unique_ptr<PhysicsEngine> phisics;
    std::unique_ptr<DetectorColisionesSinCuerpo> detectorColisionesSinCuerpo_;
    // Ultima gravedad de la escena empujada al motor de fisica.
    const PhysicsEngine* fisicaSincronizada_ = nullptr;
    const PropiedadesEscena* propiedadesSincronizadas_ = nullptr;
    float gravedadAplicada_[3] = {0.0f, 0.0f, 0.0f};
    // Registro central de assets (meshes CPU compartidos). Se inyecta a
    // EditorController y SceneSerializer para que cada Modelos3D pida su
    // geometria al cache (Flyweight) en lugar de parsear Assimp por objeto.
    std::unique_ptr<AssetManager> assetManager;
    // Gestor de shaders del motor (dueno de los programas). Se declara antes
    // que el SceneRenderer porque C++ destruye los miembros en orden inverso
    // al de declaracion: el gestor tiene que vivir mas que los renderers que
    // le piden los programas.
    std::unique_ptr<Rendering::GestorShaders> gestorShaders;
    // Pasada de render de la escena (Fase 3): el SceneRenderer es dueno del
    // MeshRenderer (VBO/VAO + shader), la grilla y las vistas previas; GameScene
    // solo le pasa el FrameContext por frame (objetos, luces CPU, apariencia).
    // Si el pipeline moderno no esta disponible, cada objeto degrada al modo
    // inmediato (fallback preservado).
    std::unique_ptr<SceneRenderer> sceneRenderer;
    // Registro central de imagenes CPU compartidas (flyweight). Igual que el
    // AssetManager de meshes, se inyecta a quien resuelve recursos: aqui lo
    // usa el MeshRenderer para convertir el path de textura de cada Material
    // en una imagen subida una sola vez a GPU.
    std::unique_ptr<TextureManager> textureManager;
    // Resolvedor de materiales: decide que material se dibuja en cada region
    // de la malla (los materiales por parte) y cual es el material unico del
    // objeto. Se inyecta al renderer de la escena.
    std::unique_ptr<ResolvedorMateriales> resolvedorMateriales_;
    // Vista previa de material (la esfera de muestra del panel del material).
    // Solo tiene uso en el editor: el juego exportado no tiene paneles que la
    // pinten.
    std::unique_ptr<PreviewMaterial> previewMaterial_;
    EventBus events;
    // Los constructores de EditorController y SceneSerializer reciben
    // pointers a los miembros anteriores (assetManager/events): deben estar
    // declarados ANTES de ellos, porque C++ inicializa los miembros en orden
    // de declaracion (no de la lista de iniciadores).
    std::unique_ptr<EditorController> editorController;
    std::unique_ptr<SceneSerializer> sceneSerializer;
    LightSystem lightSystem;
    // Motor de audio (facade, hilo de trabajo propio). Siempre existe aunque
    // el backend de miniaudio no pueda iniciar (falla silenciosa -> mudo).
    std::unique_ptr<AudioEngine> audioEngine;
    // Consulta de teclado para scripts (GLFW key names). EditorInput vive en
    // main.cpp para la camara; este es un canal independiente de solo lectura
    // que se alimenta de los mismos callbacks.
    InputScripts inputScripts;
    float deltaTime = 0.0f;
    // Sistema de particulas de la escena: lo avanzan los emisores y lo dibuja
    // el renderer. Vive en la escena (no es un singleton) para que cada
    // escena tenga el suyo.
    SistemaParticulas sistemaParticulas;
    bool start = false;
    // version anterior de start: detecta la transicion false->true para
    // sincronizar los cuerpos a la pose VISUAL del editor ANTES de que el
    // primer stepSimulation los dispare desde la pose vieja.
    bool previousStart = false;
    // Pausa de la simulacion (F6) dentro del play: congela fisica y scripts
    // sin salir de Playing ni tocar `start` (asi no dispara la limpieza de la
    // transicion play->editor). La gobierna main desde el orquestador de
    // estados (funcion de marco de F5/F6/F7).
    bool simulacionPausada = false;
    bool modoJuego = false;
    bool simulacionEraModoJuego_ = false;
    bool resetSimulacionPendiente = false;
    int camaraActivaAlIniciar = -1;
    std::string directorioEscena_;
    std::string rutaEscenaTxt_;
    std::string directorioMemoryProyecto_;
    std::unique_ptr<VigilanteEscenaExterna> vigilanteEscena_;
    size_t tokenEventosDirty_ = 0;
    bool cargandoEscena_ = false;
    bool recargaExternaPendiente_ = false;
    bool cambiosAntesDeSimulacion_ = false;
    bool edicionEnDepuracion_ = false;
    std::size_t ultimoTamUndo_ = 0;
    void recargarEscenaDesdeDisco();
    std::string directorioSnapshot_;
    std::string indiceSnapshot_;
    bool menuActivo = false;
    // Sensibilidad global del mouse look, sincronizada desde MenuGUI (vista
    // Opciones). La aplica main al offset del raton antes de updateYaw().
    float sensibilidadCamara = 0.15f;
    // Sensibilidad de MOVIMIENTO (WASD) del editor: multiplica la velocidad
    // base (speed) de la camara activa. Se configura SOLO en la vista Opciones
    // del menu (configuracion general); es INDEPENDIENTE del mouse look. La
    // aplica main a DeltaTime antes de trasladar.
    float sensibilidadMovimientoCamara = 1.0f;
    // Perfil de apariencia sincronizado desde MenuGUI. La escena solo usa el
    // fondo del viewport y el color de la grilla (modo B/N); el estilo ImGui
    // lo aplica main con TemaEditor.
    Apariencia apariencia;
    // Gizmo de manipulacion de transforms (ImGuizmo): seleccion por clic
    // (picking) y manipulación del transform del objetivo, extraido de
    // gameScene() a su propio modulo. Se construye en el cuerpo del ctor (la
    // seleccion la inyecta GUIManager en el cuerpo) y vive toda la escena.
    std::unique_ptr<GizmoController> gizmoController_;
    // Interfaces web: HUD del juego y vista previa del editor, cada uno con su
    // propio conjunto de vistas. El backend nulo no produce textura, asi que
    // sin backend real (CEF) no se dibuja imagen.
    OverlayInterfaces overlayInterfaces_;
    // Estado JSON de cada interfaz viva (lo que el motor entrega a la interfaz y
    // lo que esta devuelve). Los scripts lo manipulan via la tabla de servicios;
    // pintarInterfacesJuego() lo sincroniza con las vistas.
    EstadoInterfaces estadoInterfaces_;
    // Renderer de la interfaz de juego NATIVA (HUD que dibuja el motor, sin
    // navegador web). Traduce los widgets de cada Canvas a primitivas de
    // ImGui y cachea las texturas del proyecto que usa.
    std::unique_ptr<UIRenderer> uiRenderer_;
    // Objetos con Canvas de la escena, recolectados en el frame en su orden
    // de dibujo (el ultimo queda encima).
    std::vector<GameObject*> canvasesJuego_;
    // Canvas en modo Camara y Mundo: se dibujan en la escena y reciben el
    // raton por un rayo desde la camara del juego.
    std::vector<GameObject*> canvases3DJuego_;
    std::vector<InterfazGrafica*> interfacesGraficas_;
    // Dimension del proyecto (2D plano / 3D con profundidad). La fija main y el
    // gestor de proyectos antes de cargar la escena; gobierna la siembra de la
    // grilla, la posicion de la camara inicial y (fase de render) el modo 2D.
    DimensionProyecto dimensionProyecto = DimensionProyecto::TresD;

    void asegurarGrilla();
    void configurarResolverObjetosScripts();
    void configurarResolverObjetosEditor(); // Resolver para modo editor (serializacion, drag&drop)
    // Reproduce/detiene los AudioSource de la escena en las transiciones de
    // modo play (entrar = autoplay de los marcados; salir = detener todo).
    // conservarMusica: al salir deja sonar la musica; al entrar, la que ya
    // suena sigue si la escena no trae musica propia o trae la misma lista.
    void sincronizarAudioPlay(bool entrarEnPlay, bool conservarMusica = false);
    bool guardarSnapshotSimulacion();
    bool snapshotSimulacionDisponible() const;
    bool restaurarSnapshotSimulacion();
    void eliminarSnapshotSimulacion() noexcept;
    // finPartida: ademas de detener scripts y audio, cierra la sesion de red.
    // Un cambio de escena pasa false para que la partida en red siga.
    void limpiarRuntimeSimulacion(bool finPartida = true);
    // Varias escenas en un juego en marcha. La fuente da las escenas del
    // proyecto y la abierta; se lee al entrar en Play. La escena con la que se
    // dio Play vive en el snapshot: volver a ella la restaura de ahi, asi no
    // se pierden ediciones sin guardar.
    std::function<CatalogoEscenasJuego::Catalogo()> fuenteEscenas_;
    CambioEscenaJuego escenasJuego_;
    bool cambiandoEscena_ = false;
    // Aviso CargarEscena para cuando todos los scripts de la escena abierta
    // pasaron por onStart (escenaAnterior: la que se dejo, "" al entrar).
    bool avisoCargaPendiente_ = false;
    std::string escenaAnteriorAviso_;
    void conectarEscenasScript();
    void aplicarCambioEscenaPendiente();
    void avisarEscenaCargadaSiCorresponde();
    bool cargarEscenaJuego(const CatalogoEscenasJuego::Escena& escena);
    // Deja la escena cargada lista para jugar (cuerpos, seleccion, camara).
    void prepararEscenaCargadaJuego(int camaraActivaId, bool preservarEstado = false);
    // Transferencia puntual y persistencia de instancias vivas entre escenas.
    std::vector<GameObject*> objetosALlevarEscena_;
    std::vector<GameObject*> objetosPersistentesEscena_;
    bool llevarObjetoAEscena(GameObject* objeto);
    bool mantenerObjetoEntreEscenas(GameObject* objeto, bool mantener);
    bool esObjetoPersistente(const GameObject* objeto) const;
    // Viewport principal embebido en el panel dockable "Scene view".
    std::unique_ptr<RenderTarget> sceneViewTarget_;
    float sceneViewX_ = 0.0f;
    float sceneViewY_ = 0.0f;
    float sceneViewW_ = 0.0f;
    float sceneViewH_ = 0.0f;
    bool sceneViewActivo_ = false;
    bool sceneViewHovered_ = false;
    ImDrawList* sceneViewDrawList_ = nullptr;
    // Transicion suave panel SceneView (0) <-> pantalla completa (1).
    float transicionViewport_ = 0.0f;
    bool transicionViewportInicializada_ = false;
    SimuladorTelefonoGUI simuladorTelefono_;
    // Edicion del Canvas seleccionado sobre la vista de la escena.
    HerramientaCanvas herramientaCanvas_;
    HerramientaCanvas3D herramientaCanvas3D_;
    bool canvasUsaRatonUltimoFrame_ = false;
    bool seleccionClicPendiente_ = false;
    float seleccionClicX_ = 0.0f;
    float seleccionClicY_ = 0.0f;
    bool seleccionClicShift_ = false;
    int ultimoFbH_ = 720;
    // Sombreado|Malla y Grilla|Gizmos de la barra de la vista de escena.
    OpcionesVistaEscena opcionesVistaEscena_;
    struct MargenesSegurosUI {
        float izquierda = 0.0f;
        float derecha = 0.0f;
        float arriba = 0.0f;
        float abajo = 0.0f;
    };
    MargenesSegurosUI margenesSegurosUI_;
    void pintarPanelSceneView();
    // Muestra las vistas previas del SceneRenderer (textura FBO por camara con
    // "Vista previa" activo) como ventanas ImGui.
    void pintarViewportsGUI();

    // Dibuja el overlay de las interfaces de juego (HUD) de la escena. Se llama
    // desde gameScene() para que exista tambien en el juego exportado, donde no
    // hay GUI del editor.
    void pintarInterfacesJuego();

    // Interfaz de juego NATIVA (HUD del motor). Recolecta las interfaces
    // activas y actualiza su estado de interaccion con el raton del frame.
    void actualizarInterfazNativa();
    // Dibuja el overlay de las interfaces nativas.
    void pintarInterfazNativa();
    // Zona donde se ve la escena en el editor (el panel Scene view o la
    // ventana entera) y la pantalla del Canvas en ella.
    VistaEscena vistaEscenaEditor(bool usarPanelSceneView) const;
    PantallaCanvasEditor pantallaCanvasEditor() const;
    // Si la interfaz nativa se dibuja en este momento: en el juego exportado
    // siempre; en el editor, solo en modo juego.
    bool interfazNativaHabilitada() const noexcept;

    // Ventana dockable con la vista web de la interfaz del objeto seleccionado
    // (preview del editor). Solo corre con GUI del editor; en el juego
    // exportado no hay seleccion ni ventana.
    void pintarVistaInterfaz();
    void pintarMenuContextualViewport();

    // Cola de compilacion de scripts (play mode). Cada script se agenda y se
    // procesa en DOS fases para que la barra de estado muestre "Compilando X
    // (i de n)..." un frame antes de bloquear el hilo con g++/javac.
    struct CargaPendiente {
        Script* script = nullptr;
        GameObject* owner = nullptr;
    };
    std::vector<CargaPendiente> colaCompilacion_;
    enum class FaseCarga { Mostrar, Compilar };
    FaseCarga faseCarga_ = FaseCarga::Mostrar;
    std::size_t indiceCarga_ = 0;
    std::string cargaActual_;
    std::size_t cargaTotal_ = 0;
    std::size_t cargaHecha_ = 0;
    std::vector<ScriptRuntime::ResultadoCarga> resultadosCarga_;
    bool compilacionEnCurso_ = false;
    // Overlay de carga (se dispara al pulsar "Activar"): progreso con un
    // minimo visible aunque la compilacion venga de cache, y un aviso breve
    // del resultado al terminar (asi no se depende de la consola).
    float overlayProgresoTimer_ = 0.0f;
    float overlayResultadoTimer_ = 0.0f;
    bool overlayProgresoVisible_ = false;
    bool overlayResultadoVisible_ = false;
    bool overlayResultadoPendiente_ = false;
    bool overlayEnCursoPrev_ = false;
    void encolarScriptsIniciales();
    void procesarColaCompilacion();
    void limpiarColaCompilacion();

public:
    // El backend de render se inyecta: lo usan el renderer de la escena y el
    // gestor de shaders (que crea los programas).
    GameScene(GUIManager* managerGUI, Rendering::Backend::IRenderBackend& backend);
    ~GameScene();

    ListaDE<GameObject*>* getGameObjectsScene();
    void saveScene(const std::string& filename);
    bool isStart();
    // Reflejo del estado del orquestador; la escena solo ejecuta los ciclos
    // de simulacion y limpieza asociados a sus transiciones.
    void setStart(bool activo) noexcept;
    void setModoJuego(bool juego) noexcept;
    void solicitarResetSimulacion() noexcept;
    void cerrarSimulacionAntesDeGuardar();
    // Pausa (F6): congela la simulacion sin salir de play.
    bool isSimulacionPausada() const noexcept;
    void setSimulacionPausada(bool pausada) noexcept;
    void loadScene(const std::string& pathTxt, const std::string& semiPath);
    // Cambios de edicion que todavia no se guardaron (lo pregunta el cambio de
    // escena antes de abrir otra).
    bool tieneCambiosSinGuardar() const noexcept;
    // Vacia deshacer/rehacer: los comandos guardan ids de la escena abierta y
    // no valen para otra.
    void limpiarDeshacer();
    // Escenas que puede abrir el juego en marcha (scripts: cargarEscena).
    void fijarFuenteEscenas(std::function<CatalogoEscenasJuego::Catalogo()> fuente);
    // Pide pasar a otra escena (por nombre o id) al terminar el frame. Solo
    // durante Play; false si no existe.
    bool solicitarCambioEscena(const std::string& nombreOId);
    // Id de la escena que se esta jugando ("" fuera de Play).
    const std::string& escenaJuegoActual() const noexcept { return escenasJuego_.actualId(); }
    // Asegura la estructura de carpetas del proyecto (Memory/ y src<nombre>/).
    // La llama main al arrancar y al cambiar de proyecto.
    void configurarProyecto(const std::string& nombreProyecto);
    AudioEngine* getAudioEngine() const noexcept;
    void GUI();
    void pintarVentanaCamaras();
    void pintarVentanaAccionesJuego();
    void solicitarMenuContextualViewport(float x, float y) noexcept;
    void update(float deltaTime);

    // Recorre la escena y pide a cada emisor de particulas que suelte las
    // suyas. Las particulas nacen en la posicion global del objeto dueno.
    void emitirParticulas(float deltaTime);
    void registrarTeclaScript(int key, int action);
    void registrarMouseScript(double x, double y);
    void registrarBotonMouseScript(int button, int action);
    void registrarGamepadScript(const unsigned char* botones, int numBotones,
                                const float* ejes, int numEjes);
    void descartarDeltaMouseScript();
    InputScripts& getInputScripts() noexcept { return inputScripts; }
    const InputScripts& getInputScripts() const noexcept { return inputScripts; }
    bool cargarAccionesJuego(const std::string& rutaArchivo, bool esBase = true);
    bool guardarAccionesJuego() const;
    bool cursorBloqueadoPorScripts() const noexcept {
        return inputScripts.cursorBloqueado();
    }
    // Si el puntero esta encima de un boton del HUD nativo: el juego no debe
    // seguir girando la camara con el raton mientras el boton lo tiene.
    bool ratonSobreInterfazNativa() const noexcept;
    // Raton de los Canvas en modo Camara y Mundo (despues de los de Pantalla:
    // si ya lo tomo uno de ellos, estos lo reciben bloqueado).
    void actualizarCanvas3D(const EntradaUI& entrada, Vec2UI raton,
                            float anchoVista, float altoVista, bool capturado);
    void gameScene();
    void setGizmoOperation(OperacionGizmo operation);
    OperacionGizmo getGizmoOperation() const;
    // Sistema de coordenadas del gizmo (LOCAL con rotacion de los ejes del
    // objeto, o GLOBAL con los ejes del mundo fijos). Se persiste por proyecto.
    bool isGizmoGlobal() const noexcept;
    void setGizmoGlobal(bool global) noexcept;
    bool isGizmoCapturingInput() const;
    bool gizmoInUse() const;

    // Guia de eje (X/Y/Z): la recta que marca sobre que eje se mueve el objeto
    // seleccionado. "eje" es 0 = X, 1 = Y, 2 = Z. Es un interruptor (pulsar dos
    // veces la misma tecla la apaga) y se apaga sola al deseleccionar. Con la
    // guia activa el gizmo se oculta. El estado vive en EditorController; esto
    // es la puerta que usa el input.
    void alternarGuiaEje(int eje);
    int getGuiaEje() const noexcept;
    bool hayGuiaEje() const noexcept;
    void clearGuiaEje();

    // Aviso momentaneo en la barra de estado del editor (mismo mecanismo que el
    // "Proyecto guardado" de Ctrl+S). Lo usa el atajo de undo/redo para dejar
    // claro que cambio tomo el estado.
    void mostrarMensaje(const std::string& mensaje);
    GameObject* pickObject(float mouseX, float mouseY);

    // Camara de la escena como Component: devuelve el primer objeto que tenga
    // una CameraComponent (crea "CamaraPrincipal" si la escena no tiene).
    // Representa la camara del JUEGO (usada en Play y en juegos exportados).
    CameraComponent* getActiveCamera();

    // Camara libre del viewport del editor (independiente de la escena).
    // Nunca vive en SceneRegistry ni marca la escena como sucia al moverse.
    CameraComponent* getEditorCamera();
    GameObject* getEditorCameraObject();

    // Camara efectiva del viewport actual: en editor devuelve la camara de
    // edicion; en modo juego o runtime exportado devuelve la camara del juego.
    CameraComponent* getViewportCamera();
    GameObject* getViewportCameraObject();

    // Persistencia de la camara de edicion en ConfiguracionProyecto.json.
    CamaraEdicion obtenerEstadoCamaraEdicion() const;
    void aplicarEstadoCamaraEdicion(const CamaraEdicion& estado);

    // Dimension del proyecto (2D plano / 3D con profundidad). Se fija ANTES de
    // cargar la escena: la siembra (grilla y camara inicial) depende de ella.
    void setDimension(DimensionProyecto dimension) noexcept;
    DimensionProyecto getDimensionProyecto() const noexcept;

    // Cambia la camara activa (por la que se navega y se ve la escena).
    void setActiveCamera(GameObject* object);

    // Persistencia de la camara activa (EditorConfig): id del GameObject
    // elegido con "Usar" (-1 = automatica) y restauracion tolerante por id
    // (si el objeto ya no existe o perdio su camara, se vuelve a automatica).
    int getActiveCameraId() const noexcept;
    void setActiveCameraById(int id);

    // Crea un GameObject vacio con camara en la posicion/orientacion de la
    // camara activa, activa su vista previa y la deja seleccionada para
    // ubicarla con el gizmo. Ventana "Camaras" -> "Agregar camara".
    GameObject* agregarCamaraEnVistaActiva();
    // Crea un objeto simple en la raiz (deshacible) y lo selecciona.
    GameObject* crearObjetoSimple();

    // Visibilidad de los paneles del editor; E solo cambia esta bandera y no
    // altera la seleccion ni los overlays de Depuracion.
    void toggleEditorInterfaces();
    // Activa o desactiva el modo editor sin alternar (main la enciende al
    // entrar al editor desde el menu para que los paneles sean visibles de una;
    // E la alterna durante la sesion).
    void setMenuActivo(bool activo) noexcept;
    bool isEditorActivo() const;
    bool isEditorGUIVisible() const noexcept;
    // Factor de opacidad [0,1] de los paneles del editor durante la transicion.
    float alphaEditorGUI() const noexcept;
    bool isModoJuego() const noexcept;
    bool ratonSobreSceneView() const noexcept { return sceneViewActivo_ && sceneViewHovered_; }
    ModoViewport getModoViewport() const noexcept;
    void setModoViewport(ModoViewport modo) noexcept;
    bool viewportPanBloqueado() const noexcept;
    float altoViewportActivo() const noexcept {
        return (sceneViewActivo_ && sceneViewH_ > 1.0f)
                   ? sceneViewH_
                   : static_cast<float>(ultimoFbH_ > 1 ? ultimoFbH_ : 720);
    }
    void solicitarSeleccionClic(float x, float y, bool conShift) noexcept {
        seleccionClicPendiente_ = true;
        seleccionClicX_ = x;
        seleccionClicY_ = y;
        seleccionClicShift_ = conShift;
    }
    void clearSelection();
    // Lista ordenada de objetos visibles en la jerarquia (sin raiz); si el
    // arbol aun no se dibujo, cae a los objetos vivos del registro.
    std::vector<GameObject*> objetosVisiblesArbol() const;

    // Acceso al controlador del editor para comandos (undo/redo)
    // Sistema de particulas de la escena.
    SistemaParticulas& getSistemaParticulas() noexcept {
        return sistemaParticulas;
    }
    const SistemaParticulas& getSistemaParticulas() const noexcept {
        return sistemaParticulas;
    }

    EditorController* getEditorController() noexcept { return editorController.get(); }
    const EditorController* getEditorController() const noexcept { return editorController.get(); }

    // Sensibilidad del mouse look (la setea main desde MenuGUI/Opciones).
    float getSensibilidadCamara() const noexcept;
    void setSensibilidadCamara(float sensibilidad) noexcept;

    // Sensibilidad de movimiento (WASD) del editor, configurable en la vista
    // Opciones del menu. Multiplica la velocidad base de la camara activa (main
    // lo aplica a DeltaTime en el callback de teclado).
    float getSensibilidadMovimientoCamara() const noexcept;
    void setSensibilidadMovimientoCamara(float sensibilidad) noexcept;

    // Perfil de apariencia (lo setea main desde MenuGUI/Opciones). Afecta el
    // fondo de la vista 3D y el color de la grilla.
    const Apariencia& getApariencia() const noexcept;
    void setApariencia(const Apariencia& valor) noexcept;

    // Propiedades de la escena cargada (las de su raiz), o nullptr.
    PropiedadesEscena* propiedadesEscena() const;
    // Color con el que se limpia el fondo: el propio de la escena en 2D si lo
    // tiene, si no el del perfil de apariencia.
    void colorFondo(float out[3]) const;
    // Aplica la luz ambiente y la gravedad de la escena. La gravedad solo se
    // empuja al motor de fisica cuando cambia, asi un script que la ajusta
    // directo en el motor no queda pisado en el frame siguiente.
    void aplicarPropiedadesEscena();

    // Estado de la ventana "Camaras" (persistido por EditorConfig).
    bool getVentanaCamarasAbierta() const noexcept;
    void setVentanaCamarasAbierta(bool abierta) noexcept;
    bool getVentanaAccionesAbierta() const noexcept { return ventanaAccionesAbierta_; }
    void setVentanaAccionesAbierta(bool abierta) noexcept { ventanaAccionesAbierta_ = abierta; }
    void setMargenesSegurosUI(float izquierda, float derecha,
                              float arriba, float abajo) noexcept {
        margenesSegurosUI_.izquierda = izquierda > 0.0f ? izquierda : 0.0f;
        margenesSegurosUI_.derecha = derecha > 0.0f ? derecha : 0.0f;
        margenesSegurosUI_.arriba = arriba > 0.0f ? arriba : 0.0f;
        margenesSegurosUI_.abajo = abajo > 0.0f ? abajo : 0.0f;
    }

    // Estado de la compilacion de scripts para la barra "Estado".
    bool compilacionEnCurso() const noexcept { return compilacionEnCurso_; }
    const std::string& cargaActual() const noexcept { return cargaActual_; }
    std::size_t cargaHecha() const noexcept { return cargaHecha_; }
    std::size_t cargaTotal() const noexcept { return cargaTotal_; }
    const std::vector<ScriptRuntime::ResultadoCarga>& resultadosCarga() const noexcept {
        return resultadosCarga_;
    }

    // Apagado de la aplicacion: descarga el comportamiento de todos los
    // scripts de la escena (libera referencias globales JNI / handles) sin
    // disparar onStop. main() la llama antes de apagar la JVM.
    void descargarScripts();
};

#endif
