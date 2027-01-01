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
#ifndef SCENEMENUBARINTERFACE_H
#define SCENEMENUBARINTERFACE_H
#include <iostream>
#include <functional>
#include <map>
#include <string>
#include <memory>
#include <utility>
#include <vector>
#include "../ObjetosGUI/SettingsObjectInterface.h"
#include "../EspaciosTrabajo/EspacioTrabajo.h"
#include "../../Events/EditorEventBus.h"
#include "../Export/ExportDialog.h"
#include "../../Scenes/Editor/OperacionGizmo.h"
#include "../../Scenes/Editor/ModoViewport.h"
#include "../../Configuracion/AtajosTecladoEditor.h"
#include <imgui.h>

using namespace std;

class IconosGUI;

class PanelEscenas;

class SceneMenuBarInterface : public GeneralUserInterface {
public:
    enum class AccionSimulacion {
        IniciarDepuracion,
        IniciarJuego,
        Pausa,
        Reset,
        Terminar
    };

    // Lo que hacen los menus Editar y Objeto. Las acciones viven en el input
    // y en la escena (las mismas que los atajos y el menu del viewport); la
    // barra solo las llama.
    struct AccionesEditor {
        std::function<void()> deshacer;
        std::function<void()> rehacer;
        std::function<void()> seleccionarTodo;
        std::function<void()> eliminarSeleccion;
        std::function<void()> nuevoObjeto;
        std::function<void()> nuevaCamara;
        std::function<bool()> puedeDeshacer;
        std::function<bool()> puedeRehacer;
        std::function<bool()> haySeleccion;
        // Mapa de atajos vigente, para mostrar la tecla al lado de cada accion.
        std::function<const MapaAtajosEditor*()> atajos;
    };

protected:
    bool* toggleBool = nullptr;
    bool* pausada_ = nullptr;
    bool* modoJuego_ = nullptr;
    bool* gizmoGlobal = nullptr;
    std::function<void(AccionSimulacion)> accionSimulacion_;
    IconosGUI* iconosGUI_ = nullptr;
    EditorEventBus* busEditor = nullptr;
    PanelEscenas* panelEscenas_ = nullptr;
    std::map<std::string, bool> ventanas_;
    // Paneles que aportan los mods cargados: clave de la ventana y etiqueta
    // visible en el menu. La lista cambia con los mods que se cargan; el
    // gestor la compara cada frame y la reemplaza solo cuando cambio.
    std::vector<std::pair<std::string, std::string>> panelesMods_;
    std::unique_ptr<ExportDialog> exportDialog_;
    bool mostrarExportDialog_ = false;
    std::string proyectoActual_;
    std::function<OperacionGizmo()> leerOperacion_;
    std::function<void(OperacionGizmo)> fijarOperacion_;
    std::function<ModoViewport()> leerModoViewport_;
    std::function<void(ModoViewport)> fijarModoViewport_;
    std::function<void()> mostrarRegistro_;
    AccionesEditor acciones_;
    bool abrirAtajos_ = false;
    bool abrirAcercaDe_ = false;
    bool dosD_ = false;
    EspacioTrabajoEditor espacioActivo_ = EspacioTrabajoEditor::Escena;
    std::function<void(EspacioTrabajoEditor)> onCambiarEspacio_;

    // Las tres franjas fijas del editor: la barra de menu de la ventana, la
    // barra de herramientas debajo y la barra de estado abajo de todo.
    void dibujarMenus();
    void dibujarHerramientas();
    void dibujarBotonesSimulacion(float alto);
    void dibujarEspaciosTrabajo();
    void dibujarBarraEstado();
    void abrirRegistro();
    void dibujarMenuEditar();
    void dibujarMenuObjeto();
    void dibujarMenuAyuda();
    void dibujarVentanasAyuda();
    std::string textoAtajo(AccionEditor accion) const;
    // Icono de GUI-Image (ruta relativa a esa carpeta); invalido sin iconos.
    ImTextureID icono(const char* ruta) const;
    void publicarVentana(const char* nombre, bool abierta);

public:
    SceneMenuBarInterface(bool stateGUI);
    void setActivador(bool* targetBool);
    void setPausa(bool* pausada) noexcept;
    void setModoJuego(bool* modoJuego) noexcept;
    bool* getActivador();
    void setAccionSimulacion(
        std::function<void(AccionSimulacion)> accion);
    void setIconosGUI(IconosGUI* iconos) noexcept;
    void setGizmoGlobal(bool* target);
    // Herramienta del gizmo (mover, rotar, escalar) que muestra y cambia la
    // barra de herramientas; la escena es la duena del valor.
    void setOperacionGizmo(std::function<OperacionGizmo()> leer,
                           std::function<void(OperacionGizmo)> fijar);
    void setModoViewport(std::function<ModoViewport()> leer,
                         std::function<void(ModoViewport)> fijar) {
        leerModoViewport_ = std::move(leer);
        fijarModoViewport_ = std::move(fijar);
    }
    // Elige la pestana del registro en la Consola (clic en la barra de estado).
    void setMostrarRegistro(std::function<void()> mostrar) {
        mostrarRegistro_ = std::move(mostrar);
    }
    void setAccionesEditor(AccionesEditor acciones) {
        acciones_ = std::move(acciones);
    }
    void setEditorEventBus(EditorEventBus* bus);
    // Ventana Escenas: el menu Archivo la usa para abrir y crear escenas.
    void setPanelEscenas(PanelEscenas* panel) { panelEscenas_ = panel; }
    // Dimension del proyecto abierto, que la barra de menu muestra junto a su
    // nombre ("Demo · 3D").
    void setDimensionProyecto(bool dosD) noexcept;
    void setVentanas(const std::map<std::string, bool>& estados);
    // Cambia el estado de una ventana que el menu ya conoce, sin rearmar el
    // mapa. Devuelve false si la ventana no esta en el mapa.
    bool actualizarVentana(const std::string& nombre, bool abierta);
    void setPanelesMods(
        const std::vector<std::pair<std::string, std::string>>& paneles);
    const std::vector<std::pair<std::string, std::string>>& panelesMods() const noexcept {
        return panelesMods_;
    }
    void setProyectoActual(const std::string& proyecto);
    void setEspacioActivo(EspacioTrabajoEditor espacio) noexcept {
        espacioActivo_ = espacio;
    }
    void setOnCambiarEspacio(std::function<void(EspacioTrabajoEditor)> cb) {
        onCambiarEspacio_ = std::move(cb);
    }

    // Panel de simulacion: una franja angosta arriba del todo, solo con los
    // botones de simulacion (pausa, reset, terminar) y el estado. La dibuja
    // la escena mientras se simula con los paneles del editor ocultos, que es
    // cuando la barra de herramientas no se ve.
    void dibujarPanelSimulacion();

    // Proyecto activo que la barra refleja (lo usa el dialogo de exportacion
    // para saber que proyecto exportar).
    const std::string& proyectoActual() const noexcept {
        return proyectoActual_;
    }

    // Abre el dialogo de exportacion (lo crea si no existe). El dialogo
    // nace con el proyecto activo: sin el, la exportacion no se puede
    // lanzar.
    void abrirDialogoExportacion();
    void abrirDialogoExportacionAndroid(bool desplegarEnDispositivo);

    // Dialogo de exportacion abierto (nullptr si todavia no se abrio). Permite
    // consultar su estado (proyecto, fase) sin depender del ImGui.
    ExportDialog* dialogoExportacion() const noexcept {
        return exportDialog_.get();
    }

    virtual void initGUI() override;
    virtual void contentGUI() override;
    virtual void endGUI() override;
    virtual void printGUI() override;
};
#endif
