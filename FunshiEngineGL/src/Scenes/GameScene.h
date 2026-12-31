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

#include <cstddef>
#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "../Behaviour/ScriptGameObject.h"
#include "../Behaviour/ScriptRuntime.h"
#include "../Configuracion/Apariencia.h"
#include "../Configuracion/CamaraEdicion.h"
#include "../Configuracion/DimensionProyecto.h"
#include "../Estructuras/ListasEnlazadas/ListasDoblementeEnlazada/ListaDE.h"
#include "../Events/EventBus.h"
#include "../Fisicas/ContactoFisico.h"
#include "../GUI/SimuladorMovil/SimuladorTelefonoGUI.h"
#include "../Iluminacion/LightSystem.h"
#include "../Input/InputScripts.h"
#include "../Objetos/Componentes/Render/ResolvedorMateriales.h"
#include "../Particulas/SistemaParticulas.h"
#include "../UI/EntradaUI.h"
#include "Editor/HerramientaCanvas.h"
#include "Editor/HerramientaCanvas3D.h"
#include "Editor/ModoViewport.h"
#include "Editor/OpcionesVistaEscena.h"
#include "Editor/OperacionGizmo.h"
#include "Indice/CambioEscenaJuego.h"
#include "Indice/CatalogoEscenasJuego.h"
#include "Juego/AplicadorPropiedadesEscena.h"
#include "Juego/CompiladorScriptsEscena.h"
#include "Serializacion/SceneSerializer.h"

class AssetManager;
class AudioEngine;
class CameraComponent;
class CapaInterfazJuego;
class DetectorColisionesSinCuerpo;
class EditorController;
class GameObject;
class GestorCamarasEscena;
class GizmoController;
class GUIManager;
class MapaAtajosEditor;
class PhysicsEngine;
class PreviewMaterial;
class PropiedadesEscena;
class RastreadorCambiosEscena;
class RenderTarget;
class SceneMenuBarInterface;
class SceneRegistry;
class Script;
class SceneRenderer;
class SceneSelectedInterface;
class SceneSerializer;
class TextureManager;
struct ImDrawList;

namespace Rendering {
class GestorShaders;
namespace Backend {
class IRenderBackend;
} // namespace Backend
} // namespace Rendering

class GameScene {
private:
    GUIManager* managerGUI;
    Rendering::Backend::IRenderBackend& backend_;
    SceneSelectedInterface* selecteableGUI = nullptr;
    SceneMenuBarInterface* menuBarGUI = nullptr;

    // Estado de paneles auxiliares del editor.
    bool ventanaCamarasAbierta = false;
    bool ventanaAccionesAbierta_ = false;
    bool ventanaRendimientoAbierta_ = false;
    bool ventanaGitAbierta_ = false;
    std::unique_ptr<class VentanaGit> ventanaGit_;
    // Memory/Rendimiento.json del proyecto abierto (vacia en el juego exportado).
    std::string rutaRendimiento_;
    bool menuViewportPendiente_ = false;
    float menuViewportX_ = 0.0f;
    float menuViewportY_ = 0.0f;

    // Nucleo de datos y recursos compartidos (declarados antes de los renderers
    // y controladores para garantizar orden inverso seguro de destruccion).
    std::unique_ptr<SceneRegistry> sceneRegistry;
    std::unique_ptr<PhysicsEngine> phisics;
    std::unique_ptr<DetectorColisionesSinCuerpo> detectorColisionesSinCuerpo_;
    std::unique_ptr<AssetManager> assetManager;
    std::unique_ptr<TextureManager> textureManager;
    std::unique_ptr<ResolvedorMateriales> resolvedorMateriales_;
    std::unique_ptr<Rendering::GestorShaders> gestorShaders;
    std::unique_ptr<SceneRenderer> sceneRenderer;
    std::unique_ptr<PreviewMaterial> previewMaterial_;
    EventBus events;
    std::unique_ptr<EditorController> editorController;
    std::unique_ptr<SceneSerializer> sceneSerializer;
    LightSystem lightSystem;
    std::unique_ptr<AudioEngine> audioEngine;
    InputScripts inputScripts;
    SistemaParticulas sistemaParticulas;
    // Posicion de la camara con la que se dibujo el ultimo cuadro: la usan
    // los emisores para emitir menos de lejos (particulasPorDistancia).
    bool hayOjoUltimoCuadro_ = false;
    float ojoUltimoCuadro_[3] = {0.0f, 0.0f, 0.0f};

    // Colaboradores cohesivos de dominio (runtime y editor-only).
    AplicadorPropiedadesEscena propiedades_;
    CompiladorScriptsEscena compiladorScripts_;
    std::unique_ptr<GestorCamarasEscena> camaras_;
    std::unique_ptr<CapaInterfazJuego> interfazJuego_;
    std::unique_ptr<RastreadorCambiosEscena> rastreadorCambios_;

    // Estado de simulacion, rutas y snapshots.
    float deltaTime = 0.0f;
    bool start = false;
    bool previousStart = false;
    bool simulacionPausada = false;
    bool modoJuego = false;
    bool simulacionEraModoJuego_ = false;
    bool resetSimulacionPendiente = false;
    size_t tamUndoAntesDeSimulacion_ = 0;
    const void* ultimoUndoAntesDeSimulacion_ = nullptr;
    bool marcaUndoSimulacionValida_ = false;
    int camaraActivaAlIniciar = -1;
    std::string directorioEscena_;
    std::string rutaEscenaTxt_;
    std::string directorioMemoryProyecto_;
    // Escena al entrar en Play (indice y binarios FOB2 en memoria): la
    // restauran Stop, Reset y la vuelta a la escena de inicio.
    SnapshotEscena snapshotSimulacion_;
    bool haySnapshotSimulacion_ = false;
    bool menuActivo = false;
    Apariencia apariencia;
    DimensionProyecto dimensionProyecto = DimensionProyecto::TresD;

    // Cambio de escenas y persistencia de instancias durante Play.
    std::function<CatalogoEscenasJuego::Catalogo()> fuenteEscenas_;
    CambioEscenaJuego escenasJuego_;
    bool cambiandoEscena_ = false;
    bool avisoCargaPendiente_ = false;
    std::string escenaAnteriorAviso_;
    // Instancias marcadas entre cuadros: se guardan con su handle y siguen
    // vigentes solo mientras el registro resuelve ese handle a la misma
    // direccion (un objeto borrado deja de contar aunque otro ocupe su
    // direccion).
    struct ObjetoRetenido {
        GameObject* objeto = nullptr;
        ObjetoHandle handle{};
    };
    std::vector<ObjetoRetenido> objetosALlevarEscena_;
    std::vector<ObjetoRetenido> objetosPersistentesEscena_;
    struct PersistenteUnico {
        std::string clave;
        GameObject* objeto = nullptr;
        ObjetoHandle handle{};
        std::string escenaOrigenId;
        int idOriginal = -1;
        std::string nombreOriginal;
        bool reemplazarCopiasPorNombre = false;
    };
    std::vector<PersistenteUnico> persistentesUnicosEscena_;

    // Buffers por cuadro reutilizados (conservan su capacidad entre cuadros).
    std::vector<ObjetoHandle> handlesScriptsActivos_;
    std::vector<Script*> scriptsActivosObjeto_;
    std::vector<EventoContacto> eventosContactoCuadro_;
    std::vector<LightData> lucesCuadro_;
    std::vector<GameObject*> duenosLucesCuadro_;

    // Herramientas y estado del viewport del editor.
    std::unique_ptr<GizmoController> gizmoController_;
    std::unique_ptr<RenderTarget> sceneViewTarget_;
    float sceneViewX_ = 0.0f;
    float sceneViewY_ = 0.0f;
    float sceneViewW_ = 0.0f;
    float sceneViewH_ = 0.0f;
    bool sceneViewActivo_ = false;
    bool sceneViewHovered_ = false;
    ImDrawList* sceneViewDrawList_ = nullptr;
    float transicionViewport_ = 0.0f;
    bool transicionViewportInicializada_ = false;
    SimuladorTelefonoGUI simuladorTelefono_;
    HerramientaCanvas herramientaCanvas_;
    HerramientaCanvas3D herramientaCanvas3D_;
    bool canvasUsaRatonUltimoFrame_ = false;
    bool seleccionClicPendiente_ = false;
    float seleccionClicX_ = 0.0f;
    float seleccionClicY_ = 0.0f;
    bool seleccionClicShift_ = false;
    int ultimoFbH_ = 720;
    OpcionesVistaEscena opcionesVistaEscena_;

    // Helpers internos.
    void asegurarGrilla();
    void configurarResolverObjetosScripts();
    void configurarResolverObjetosEditor();
    void sincronizarAudioPlay(bool entrarEnPlay, bool conservarMusica = false);
    void recargarEscenaDesdeDisco();
    void limpiarDirtyEscena();
    bool guardarSnapshotSimulacion();
    bool snapshotSimulacionDisponible() const;
    bool restaurarSnapshotSimulacion();
    bool restaurarSnapshotSimulacionValidado();
    void eliminarSnapshotSimulacion() noexcept;
    void conectarEscenasScript();
    void inicializarSimulacionEscena(bool porCambioEscena);
    void ejecutarInicioScriptsEscena();
    void sincronizarScriptsActivosEscena();
    void aplicarCambioEscenaPendiente();
    void avisarEscenaCargadaSiCorresponde();
    bool cargarEscenaJuego(const CatalogoEscenasJuego::Escena& escena);
    void prepararEscenaCargadaJuego(int camaraActivaId, bool preservarEstado = false);
    bool llevarObjetoAEscena(GameObject* objeto);
    bool mantenerObjetoEntreEscenas(GameObject* objeto, bool mantener);
    bool mantenerObjetoUnicoEntreEscenas(GameObject* objeto,
                                         const std::string& clave,
                                         bool reemplazarCopiasPorNombre = false);
    bool esObjetoPersistente(const GameObject* objeto) const;
    void pintarPanelSceneView();
    void pintarViewportsGUI();
    void pintarInterfacesJuego();
    void actualizarInterfazNativa();
    void pintarInterfazNativa();
    VistaEscena vistaEscenaEditor(bool usarPanelSceneView) const;
    PantallaCanvasEditor pantallaCanvasEditor() const;
    bool interfazNativaHabilitada() const noexcept;
    void pintarVistaInterfaz();
    void pintarMenuContextualViewport();
    void encolarScriptsIniciales();
    void procesarColaCompilacion();
    void limpiarColaCompilacion();

public:
    GameScene(GUIManager* managerGUI, Rendering::Backend::IRenderBackend& backend);
    ~GameScene();

    ListaDE<GameObject*>* getGameObjectsScene();
    void saveScene(const std::string& filename);
    bool isStart();
    void setStart(bool activo) noexcept;
    void setModoJuego(bool juego) noexcept;
    void solicitarResetSimulacion() noexcept;
    void cerrarSimulacionAntesDeGuardar();
    void limpiarRuntimeSimulacion(bool finPartida = true);
    bool isSimulacionPausada() const noexcept;
    void setSimulacionPausada(bool pausada) noexcept;
    void loadScene(const std::string& pathTxt, const std::string& semiPath);
    bool tieneCambiosSinGuardar() const noexcept;
    void limpiarDeshacer();
    static bool validarIndiceSnapshot(const std::string& indicePath,
                                      const std::string& directorioScene);

    void fijarFuenteEscenas(std::function<CatalogoEscenasJuego::Catalogo()> fuente);
    bool solicitarCambioEscena(const std::string& nombreOId);
    const std::string& escenaJuegoActual() const noexcept {
        return escenasJuego_.actualId();
    }

    void configurarProyecto(const std::string& nombreProyecto);
    AudioEngine* getAudioEngine() const noexcept;
    void GUI();
    void pintarVentanaCamaras();
    void pintarVentanaAccionesJuego();
    void pintarVentanaRendimiento();
    void pintarVentanaGit();
    void solicitarMenuContextualViewport(float x, float y) noexcept;
    void update(float deltaTime);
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

    bool ratonSobreInterfazNativa() const noexcept;
    // Busca un widget visible por nombre en los Canvas activos de pantalla y
    // devuelve su centro en coordenadas de ventana (usado por editor.mouse).
    bool resolverCentroWidgetCanvas(const std::string& nombreWidget,
                                    float& outX, float& outY);
    void actualizarCanvas3D(const EntradaUI& entrada, Vec2UI raton,
                            float anchoVista, float altoVista, bool capturado);
    void gameScene();

    void setGizmoOperation(OperacionGizmo operation);
    void setProveedorAtajos(std::function<const MapaAtajosEditor*()> proveedor);
    OperacionGizmo getGizmoOperation() const;
    bool isGizmoGlobal() const noexcept;
    void setGizmoGlobal(bool global) noexcept;
    bool isGizmoCapturingInput() const;
    bool gizmoInUse() const;
    void alternarGuiaEje(int eje);
    int getGuiaEje() const noexcept;
    bool hayGuiaEje() const noexcept;
    void clearGuiaEje();

    void mostrarMensaje(const std::string& mensaje);
    GameObject* pickObject(float mouseX, float mouseY);

    CameraComponent* getActiveCamera();
    CameraComponent* getEditorCamera();
    GameObject* getEditorCameraObject();
    CameraComponent* getViewportCamera();
    GameObject* getViewportCameraObject();
    CamaraEdicion obtenerEstadoCamaraEdicion() const;
    void aplicarEstadoCamaraEdicion(const CamaraEdicion& estado);
    void setDimension(DimensionProyecto dimension) noexcept;
    DimensionProyecto getDimensionProyecto() const noexcept;
    void setActiveCamera(GameObject* object);
    int getActiveCameraId() const noexcept;
    void setActiveCameraById(int id);
    GameObject* agregarCamaraEnVistaActiva();
    GameObject* crearObjetoSimple();

    void toggleEditorInterfaces();
    void setMenuActivo(bool activo) noexcept;
    void habilitarEditorInmediato() noexcept;
    bool isEditorActivo() const;
    bool isEditorGUIVisible() const noexcept;
    float alphaEditorGUI() const noexcept;
    bool isModoJuego() const noexcept;
    bool ratonSobreSceneView() const noexcept {
        return sceneViewActivo_ && sceneViewHovered_;
    }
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
    std::vector<GameObject*> objetosVisiblesArbol() const;

    SistemaParticulas& getSistemaParticulas() noexcept {
        return sistemaParticulas;
    }
    const SistemaParticulas& getSistemaParticulas() const noexcept {
        return sistemaParticulas;
    }
    EditorController* getEditorController() noexcept {
        return editorController.get();
    }
    const EditorController* getEditorController() const noexcept {
        return editorController.get();
    }

    float getSensibilidadCamara() const noexcept;
    void setSensibilidadCamara(float sensibilidad) noexcept;
    float getSensibilidadMovimientoCamara() const noexcept;
    void setSensibilidadMovimientoCamara(float sensibilidad) noexcept;
    const Apariencia& getApariencia() const noexcept;
    void setApariencia(const Apariencia& valor) noexcept;

    PropiedadesEscena* propiedadesEscena() const;
    void colorFondo(float out[3]) const;
    void aplicarPropiedadesEscena();

    bool getVentanaCamarasAbierta() const noexcept;
    void setVentanaCamarasAbierta(bool abierta) noexcept;
    bool getVentanaAccionesAbierta() const noexcept {
        return ventanaAccionesAbierta_;
    }
    void setVentanaAccionesAbierta(bool abierta) noexcept {
        ventanaAccionesAbierta_ = abierta;
    }
    void setVentanaRendimientoAbierta(bool abierta) noexcept {
        ventanaRendimientoAbierta_ = abierta;
    }
    void setVentanaGitAbierta(bool abierta) noexcept { ventanaGitAbierta_ = abierta; }
    // Lo que hace Ctrl+S (escena y proyecto): la ventana de git lo llama antes
    // de guardar una version.
    void fijarGuardarProyecto(std::function<void()> guardar);
    // Interruptores de rendimiento: carga el archivo en ConfigRendimiento::actual()
    // (sin archivo, los valores por defecto) y guarda en el del proyecto.
    bool cargarRendimiento(const std::string& rutaArchivo);
    bool guardarRendimiento() const;
    void setMargenesSegurosUI(float izquierda, float derecha,
                              float arriba, float abajo) noexcept;

    bool compilacionEnCurso() const noexcept {
        return compiladorScripts_.enCurso();
    }
    const std::string& cargaActual() const noexcept {
        return compiladorScripts_.cargaActual();
    }
    std::size_t cargaHecha() const noexcept {
        return compiladorScripts_.cargaHecha();
    }
    std::size_t cargaTotal() const noexcept {
        return compiladorScripts_.cargaTotal();
    }
    const std::vector<ScriptRuntime::ResultadoCarga>& resultadosCarga() const noexcept {
        return compiladorScripts_.resultados();
    }

    void descargarScripts();
};

#endif
