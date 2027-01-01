/*
    FunshiEngineGL - Motor de juegos 3D con OpenGL e ImGui
    Copyright 2026 Gianfranco Ivan Enrique
    SPDX-License-Identifier: Apache-2.0
*/
#ifndef GUI_ESPACIOS_TRABAJO_EDITOR_ANIMACIONES_H
#define GUI_ESPACIOS_TRABAJO_EDITOR_ANIMACIONES_H

#include <filesystem>
#include <string>
#include <vector>

#include "ExploradorSprites.h"
#include "../../Animacion/GrafoAnimacion.h"
#include "../../Configuracion/DimensionProyecto.h"
#include "../../Rendering/Backend/IRenderBackend.h"
#include "../RutasAbiertas.h"

class GameObject;
class SceneRegistry;

// Espacio de trabajo a pantalla completa para crear y editar diagramas de
// estados de animacion (.animgraph.json), probar transiciones en vivo y
// asignarlos a Animador2D, AnimadorTransform o AnimadorEsqueletico.
class EditorAnimaciones {
public:
    EditorAnimaciones();
    ~EditorAnimaciones();

    EditorAnimaciones(const EditorAnimaciones&) = delete;
    EditorAnimaciones& operator=(const EditorAnimaciones&) = delete;

    void setSceneRegistry(SceneRegistry* scene) noexcept { scene_ = scene; }

    // Reinicia el espacio de animaciones al cambiar de proyecto para aislar
    // archivos, diagramas, texturas de preview y tipo por defecto (2D vs 3D).
    void configurarProyecto(const std::string& raizAssets,
                            DimensionProyecto dimension);
    void setDimensionProyecto(DimensionProyecto dimension);
    DimensionProyecto dimensionProyecto() const noexcept {
        return dimensionProyecto_;
    }
    const std::vector<std::string>& archivosGrafoProyecto() const noexcept {
        return archivosGrafo_;
    }
    const GrafoAnimacion& grafoActual() const noexcept { return grafo_; }

    // Abre el editor enfocado en un objeto de la escena: si ya tiene un
    // .animgraph.json lo carga; si no, prepara un grafo base compatible.
    void abrirParaObjeto(GameObject* objeto);

    // Abre un archivo .animgraph.json desde disco.
    bool abrirArchivo(const std::string& rutaAbsoluta);

    enum class AccionPendienteGrafo {
        Ninguna,
        NuevoGrafo,
        AbrirArchivo,
        AbrirObjeto
    };

    enum class ModoConfirmacionGrafo {
        EjecutarDirecto,
        ConfirmarNuevo,
        GuardarODescartar
    };

    static ModoConfirmacionGrafo evaluarConfirmacion(
        bool sucio, bool vacioPorDefecto,
        AccionPendienteGrafo accion) noexcept;

    // Solicitudes protegidas: muestran modal de confirmacion si hay cambios sin
    // guardar o si "Nuevo" reemplazaria un diagrama existente.
    void solicitarNuevoGrafo();
    void solicitarAbrirArchivo(const std::string& rutaAbsoluta);
    void solicitarAbrirParaObjeto(GameObject* objeto);

    AccionPendienteGrafo accionPendiente() const noexcept {
        return accionPendiente_;
    }
    bool modalConfirmacionPendiente() const noexcept {
        return abrirModalConfirmar_;
    }

    // Dibuja el espacio de trabajo ocupando el rectangulo indicado (debajo de
    // la barra superior del editor).
    void renderizarPantallaCompleta(float x, float y, float ancho, float alto);

    bool tieneCambiosSinGuardar() const noexcept { return sucio_; }
    const std::string& rutaAbierta() const noexcept { return rutaAbierta_; }

private:
    TipoEstadoAnimacion tipoPorDefectoProyecto() const noexcept;
    void nuevoGrafo();
    void nuevoGrafo(TipoEstadoAnimacion tipoInicial);
    bool guardarActual();
    bool guardarComo(const std::string& nombreBase);
    void asignarAObjetoVinculado();
    GameObject* resolverObjetoVinculado() const;
    void refrescarArchivosProyecto();

    void dibujarBarraSuperior();
    void dibujarPanelIzquierdo(float ancho);
    void dibujarCanvasCentral();
    void dibujarInspectorDerecho(float ancho);
    void dibujarVistaPrevia(float ancho);

    void actualizarPreview(float dt);
    void asegurarTexturaPreview(const std::string& rutaTextura);
    void liberarTexturaPreview();
    void sincronizarPreviewMaquina(bool reiniciar = false);
    void marcarSucio();
    bool grafoEsVacioPorDefecto() const noexcept;
    void limpiarEstadoInteraccion() noexcept;
    void ejecutarAccionPendiente();
    void dibujarModales();

    SceneRegistry* scene_ = nullptr;
    DimensionProyecto dimensionProyecto_ = DimensionProyecto::TresD;
    std::string raizProyectoEscaneada_;
    int objetoVinculadoId_ = -1;

    GrafoAnimacion grafo_;
    MaquinaEstadosAnimacion previewMaquina_;
    std::string rutaAbierta_;
    char nombreArchivo_[128] = "controlador";
    bool sucio_ = false;
    std::string mensajeEstado_;
    bool mensajeEsError_ = false;

    // Estado del lienzo de nodos
    float panX_ = 80.0f;
    float panY_ = 60.0f;
    float zoom_ = 1.0f;
    int estadoSeleccionadoId_ = 0;
    int transicionSeleccionadaId_ = 0;
    bool arrastrandoNodo_ = false;
    int nodoArrastradoId_ = 0;  // kIdCualquierEstado o id de estado
    bool creandoTransicion_ = false;
    bool creandoTransicionPorClick_ = false;
    int transicionDesdeId_ = 0;
    bool arrastrandoControlTransicion_ = false;
    int transicionControlArrastradaId_ = 0;
    float menuContextoPosX_ = 120.0f;
    float menuContextoPosY_ = 120.0f;
    int menuContextoNodoId_ = 0;
    int menuContextoTransicionId_ = 0;

    // Proteccion contra perdida de cambios y confirmacion de "Nuevo"
    AccionPendienteGrafo accionPendiente_ = AccionPendienteGrafo::Ninguna;
    std::string rutaPendiente_;
    int objetoPendienteId_ = -1;
    bool abrirModalConfirmar_ = false;
    bool modalSoloConfirmarNuevo_ = false;

    // Nuevo parametro
    char nuevoParamNombre_[64] = "corriendo";
    int nuevoParamTipo_ = 0;

    // Preview en vivo
    bool previewReproduciendo_ = true;
    int previewFrame_ = 0;
    float previewAcumulador_ = 0.0f;
    bool previewClipFin_ = false;
    int previewUltimoEstadoId_ = 0;
    std::string previewTexturaRuta_;
    Rendering::Backend::Handle previewTexHandle_ =
        Rendering::Backend::kInvalidHandle;
    int previewTexW_ = 0;
    int previewTexH_ = 0;

    // Listado cacheado de assets del proyecto
    std::vector<std::string> archivosGrafo_;
    // Forma canonica de cada archivo de archivosGrafo_ (mismo orden),
    // calculada al escanear, y la de la ruta abierta, calculada al cambiar de
    // archivo: la lista compara contra la ruta abierta sin resolver rutas por
    // fila.
    std::vector<std::filesystem::path> formasGrafo_;
    RutasAbiertas::FormaCacheada formaAbierta_;
    std::vector<std::string> archivosTextura_;
    std::vector<std::string> archivosClip_;
    bool archivosEscaneados_ = false;
    char filtroGrafos_[64] = "";
    ExploradorSprites exploradorSprites_;
};

#endif  // GUI_ESPACIOS_TRABAJO_EDITOR_ANIMACIONES_H
