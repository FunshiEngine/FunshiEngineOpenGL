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
#ifndef CAPA_INTERFAZ_JUEGO_H
#define CAPA_INTERFAZ_JUEGO_H

#include <memory>
#include <vector>

#include "../../Estructuras/ListasEnlazadas/ListasDoblementeEnlazada/ListaDE.h"
#include "../../UI/EntradaUI.h"
#include "../../WebUI/EstadoInterfaces.h"
#include "OverlayInterfaces.h"

class CameraComponent;
class GameObject;
class InputScripts;
class InterfazGrafica;
class SceneRegistry;
class SimuladorTelefonoGUI;
class TextureManager;
class UIRenderer;

namespace Rendering {
namespace Backend {
class IRenderBackend;
} // namespace Backend
} // namespace Rendering

// Gestiona las capas de HUD del juego compartidas entre editor (en Play) y
// runtime exportado: interfaces web (CEF), HUD nativo (Canvas + InterfazGrafica)
// y Canvas 3D proyectados desde la camara activa.
class CapaInterfazJuego {
public:
    struct MargenesSeguros {
        float izquierda = 0.0f;
        float derecha = 0.0f;
        float arriba = 0.0f;
        float abajo = 0.0f;
    };

private:
    OverlayInterfaces overlayInterfaces_;
    EstadoInterfaces estadoInterfaces_;
    std::unique_ptr<UIRenderer> uiRenderer_;
    std::vector<GameObject*> canvasesJuego_;
    std::vector<GameObject*> canvases3DJuego_;
    std::vector<InterfazGrafica*> interfacesGraficas_;
    MargenesSeguros margenesSeguros_;
    bool esperarLiberacionPuntero_ = false;

public:
    CapaInterfazJuego(Rendering::Backend::IRenderBackend& backend,
                      TextureManager* textureManager);
    ~CapaInterfazJuego();

    void actualizarNativa(ListaDE<GameObject*>* objetos, bool habilitada,
                          bool esEditor,
                          const SimuladorTelefonoGUI* simuladorTelefono,
                          CameraComponent* camaraActiva,
                          GameObject* objetoCamaraActiva,
                          const InputScripts* inputScripts = nullptr,
                          SceneRegistry* registro = nullptr);
    void actualizarCanvas3D(ListaDE<GameObject*>* objetos,
                            const EntradaUI& entrada, Vec2UI raton,
                            float anchoVista, float altoVista, bool capturado,
                            CameraComponent* camaraActiva,
                            GameObject* objetoCamaraActiva);
    // `registro`: el dueno de `objetos`; con el, los canvas salen de su
    // vista de Canvas.
    void pintarNativa(ListaDE<GameObject*>* objetos, bool habilitada,
                      bool esEditor,
                      const SimuladorTelefonoGUI* simuladorTelefono,
                      SceneRegistry* registro = nullptr);
    void pintarWebHud(ListaDE<GameObject*>* objetos, float deltaTime,
                      bool recibeInput);
    void pintarVistaPreviaEditor(GameObject* seleccionado, bool modoJuego,
                                 float deltaTime, const char* nombreVentana);

    bool ratonSobreInterfazNativa() const noexcept;
    void tecla(int key, int action);
    void descargarHud();
    void limpiarEstadoSimulacion();
    void vaciar();
    void filtrarEntradaTrasCambioEscena(EntradaUI& entrada) noexcept;
    bool esperandoLiberacionPuntero() const noexcept {
        return esperarLiberacionPuntero_;
    }

    UIRenderer* uiRenderer() noexcept { return uiRenderer_.get(); }
    EstadoInterfaces& estadoInterfaces() noexcept { return estadoInterfaces_; }
    const EstadoInterfaces& estadoInterfaces() const noexcept {
        return estadoInterfaces_;
    }
    const std::vector<GameObject*>& canvases3D() const noexcept {
        return canvases3DJuego_;
    }

    void setMargenesSeguros(float izquierda, float derecha, float arriba,
                            float abajo) noexcept {
        margenesSeguros_.izquierda = izquierda > 0.0f ? izquierda : 0.0f;
        margenesSeguros_.derecha = derecha > 0.0f ? derecha : 0.0f;
        margenesSeguros_.arriba = arriba > 0.0f ? arriba : 0.0f;
        margenesSeguros_.abajo = abajo > 0.0f ? abajo : 0.0f;
    }
};

#endif // CAPA_INTERFAZ_JUEGO_H
