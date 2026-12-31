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
#include "CapaInterfazJuego.h"

#include "../../Input/InputScripts.h"

#include <algorithm>
#include <string>

#include <glm/gtc/type_ptr.hpp>

#include "../../GUI/SimuladorMovil/SimuladorTelefonoGUI.h"
#include <imgui.h>
#include "../Editor/RayoPantalla.h"
#include "../../Objetos/Componentes/Escena/CameraComponent.h"
#include "../../Objetos/Componentes/Interfaz/CanvasUI.h"
#include "../../Objetos/Componentes/Interfaz/InterfazGrafica.h"
#include "../../Objetos/GameObject.h"
#include "../../Rendering/Render2D/UIRenderer.h"
#include "Canvas3D.h"
#include "InterfacesJuego.h"
#include "RecolectorCanvas.h"

CapaInterfazJuego::CapaInterfazJuego(Rendering::Backend::IRenderBackend& backend,
                                     TextureManager* textureManager)
    : uiRenderer_(std::make_unique<UIRenderer>(backend)) {
    uiRenderer_->setTextureManager(textureManager);
}

CapaInterfazJuego::~CapaInterfazJuego() { overlayInterfaces_.vaciar(); }

void CapaInterfazJuego::vaciar() {
    overlayInterfaces_.vaciar();
    canvasesJuego_.clear();
    canvases3DJuego_.clear();
    interfacesGraficas_.clear();
    if (uiRenderer_) uiRenderer_->limpiarTexturas();
    esperarLiberacionPuntero_ = false;
}

void CapaInterfazJuego::descargarHud() { overlayInterfaces_.descargarHud(); }

void CapaInterfazJuego::limpiarEstadoSimulacion() {
    estadoInterfaces_.vaciar();
    overlayInterfaces_.vaciar();
    canvasesJuego_.clear();
    canvases3DJuego_.clear();
    interfacesGraficas_.clear();
    if (uiRenderer_) uiRenderer_->limpiarTexturas();
    esperarLiberacionPuntero_ = true;
}

void CapaInterfazJuego::filtrarEntradaTrasCambioEscena(
    EntradaUI& entrada) noexcept {
    if (!esperarLiberacionPuntero_) return;
    bool hayPulsado = entrada.botonIzquierdo || entrada.clicIzquierdo;
    for (const PunteroUI& p : entrada.punteros) {
        if (p.pulsado || p.clic) {
            hayPulsado = true;
            break;
        }
    }
    if (!hayPulsado) {
        esperarLiberacionPuntero_ = false;
        return;
    }
    entrada.botonIzquierdo = false;
    entrada.clicIzquierdo = false;
    for (PunteroUI& p : entrada.punteros) {
        p.pulsado = false;
        p.clic = false;
    }
}

void CapaInterfazJuego::tecla(int key, int action) {
    overlayInterfaces_.tecla(key, action);
}

void CapaInterfazJuego::pintarWebHud(ListaDE<GameObject*>* objetos,
                                     float deltaTime, bool recibeInput) {
    overlayInterfaces_.pintarHud(objetos, &estadoInterfaces_, deltaTime,
                                 recibeInput);
}

void CapaInterfazJuego::pintarVistaPreviaEditor(GameObject* seleccionado,
                                                bool modoJuego, float deltaTime,
                                                const char* nombreVentana) {
    overlayInterfaces_.pintarVistaPrevia(
        seleccionado, modoJuego ? nullptr : &estadoInterfaces_, deltaTime,
        nombreVentana);
}

void CapaInterfazJuego::actualizarNativa(
    ListaDE<GameObject*>* objetos, bool habilitada, bool esEditor,
    const SimuladorTelefonoGUI* simuladorTelefono,
    CameraComponent* camaraActiva, GameObject* objetoCamaraActiva,
    const InputScripts* inputScripts, SceneRegistry* registro) {
    canvasesJuego_.clear();
    canvases3DJuego_.clear();
    interfacesGraficas_.clear();
    if (!habilitada) return;

    Canvas3D::recolectarPorModo(objetos, canvasesJuego_, canvases3DJuego_, registro);
    interfacesGraficas_ = InterfacesJuego::recolectarInterfacesGraficas(objetos);
    if (canvasesJuego_.empty() && canvases3DJuego_.empty() &&
        interfacesGraficas_.empty())
        return;

    if (ImGui::GetCurrentContext() == nullptr) return;

    const ImGuiIO& io = ImGui::GetIO();
    EntradaUI entrada;
    Vec2UI raton3D{io.MousePos.x, io.MousePos.y};
    float ancho3D = io.DisplaySize.x;
    float alto3D = io.DisplaySize.y;
    float ancho = io.DisplaySize.x;
    float alto = io.DisplaySize.y;
    float mIzq = 0.0f;
    float mArr = 0.0f;
    const bool usaSimulador = esEditor && simuladorTelefono &&
                              simuladorTelefono->activo() &&
                              simuladorTelefono->rectPantalla().valida();

    if (usaSimulador) {
        const ResolucionMovil res = simuladorTelefono->resolucionActual();
        ancho = static_cast<float>(res.ancho);
        alto = static_cast<float>(res.alto);
        float lx = -1e6f;
        float ly = -1e6f;
        const bool dentro = SimuladorMovilUtil::mapearPuntoPantalla(
            io.MousePos.x, io.MousePos.y, simuladorTelefono->rectPantalla(),
            res.ancho, res.alto, lx, ly);
        entrada.posicion.x = lx;
        entrada.posicion.y = ly;
        entrada.botonIzquierdo = dentro && io.MouseDown[0];
        entrada.clicIzquierdo = dentro && io.MouseClicked[0];
        raton3D = entrada.posicion;
        ancho3D = ancho;
        alto3D = alto;
    } else {
        mIzq = !esEditor ? margenesSeguros_.izquierda : 0.0f;
        const float mDer = !esEditor ? margenesSeguros_.derecha : 0.0f;
        mArr = !esEditor ? margenesSeguros_.arriba : 0.0f;
        const float mAba = !esEditor ? margenesSeguros_.abajo : 0.0f;
        ancho = (std::max)(1.0f, io.DisplaySize.x - mIzq - mDer);
        alto = (std::max)(1.0f, io.DisplaySize.y - mArr - mAba);
        entrada.posicion.x = io.MousePos.x - mIzq;
        entrada.posicion.y = io.MousePos.y - mArr;
        entrada.botonIzquierdo = io.MouseDown[0];
        entrada.clicIzquierdo = io.MouseClicked[0];
    }

    if (inputScripts && !inputScripts->toquesActivos().empty()) {
        const auto& toques = inputScripts->toquesActivos();
        entrada.punteros.reserve(toques.size());
        for (const InputScripts::ToqueUI& t : toques) {
            PunteroUI p;
            p.id = t.id;
            if (usaSimulador) {
                const ResolucionMovil res = simuladorTelefono->resolucionActual();
                float lx = -1e6f;
                float ly = -1e6f;
                const bool dentro = SimuladorMovilUtil::mapearPuntoPantalla(
                    t.x, t.y, simuladorTelefono->rectPantalla(), res.ancho,
                    res.alto, lx, ly);
                p.posicion = Vec2UI{lx, ly};
                p.pulsado = dentro && t.mantenido;
                p.clic = dentro && t.presionadoEsteFrame;
            } else {
                p.posicion = Vec2UI{t.x - mIzq, t.y - mArr};
                p.pulsado = t.mantenido;
                p.clic = t.presionadoEsteFrame;
            }
            entrada.punteros.push_back(p);
        }
    }

    filtrarEntradaTrasCambioEscena(entrada);

    bool capturado = false;
    EntradaUI entradaRestante = entrada;

    for (auto it = interfacesGraficas_.rbegin();
         it != interfacesGraficas_.rend(); ++it) {
        InterfazGrafica* ig = *it;
        if (!ig) continue;
        bool capturoCapa = false;
        entradaRestante = ig->actualizarInteraccionFiltrando(
            entradaRestante, ancho, alto, &capturoCapa);
        if (capturoCapa) capturado = true;
        const std::string estadoJson = ig->estado().serializarJson();
        for (CapaInterfaz& capa : ig->capas()) {
            if (capa.tipo == TipoCapaInterfaz::Web && capa.activa &&
                !capa.web.rutaHtml.empty()) {
                if (InterfaceComponent* adapt =
                        capa.sincronizarAdaptadorWeb(true, ig->getZ())) {
                    estadoInterfaces_.establecerEstado(adapt, estadoJson);
                }
            }
        }
    }

    for (GameObject* objeto : canvasesJuego_) {
        if (Canvas* canvas = objeto ? objeto->getComponent<Canvas>() : nullptr) {
            RecolectorCanvas::construir(*objeto, ancho, alto, canvas->lienzo());
            canvas->lienzo().layout(ancho, alto);
        }
    }
    for (auto it = canvasesJuego_.rbegin(); it != canvasesJuego_.rend(); ++it) {
        Canvas* canvas = *it ? (*it)->getComponent<Canvas>() : nullptr;
        if (!canvas) continue;
        canvas->sistema().actualizar(canvas->lienzo(), entradaRestante);
        RecolectorCanvas::sincronizarDesdeSistema(**it, canvas->sistema());
        if (canvas->sistema().ratonTapado()) capturado = true;
        entradaRestante = canvas->sistema().filtrarNoTapados(entradaRestante);
    }

    actualizarCanvas3D(objetos, entrada, raton3D, ancho3D, alto3D, capturado,
                       camaraActiva, objetoCamaraActiva);
}

void CapaInterfazJuego::actualizarCanvas3D(
    ListaDE<GameObject*>* objetos, const EntradaUI& entrada, Vec2UI raton,
    float anchoVista, float altoVista, bool capturado,
    CameraComponent* camaraActiva, GameObject* objetoCamaraActiva) {
    if (canvases3DJuego_.empty()) return;
    const EntradaUI entradaBloqueada{Vec2UI{-1e6f, -1e6f}, false, false};

    for (GameObject* objeto : canvases3DJuego_) {
        Canvas* canvas = objeto ? objeto->getComponent<Canvas>() : nullptr;
        if (!canvas) continue;
        float ancho = 0.0f;
        float alto = 0.0f;
        Canvas3D::tamano(*objeto, anchoVista, altoVista, ancho, alto);
        RecolectorCanvas::construir(*objeto, ancho, alto, canvas->lienzo());
        canvas->lienzo().layout(ancho, alto);
    }

    std::vector<Canvas3D::Impacto> impactos;
    if (!capturado && camaraActiva && anchoVista > 0.0f && altoVista > 0.0f) {
        float vista[16], proyeccion[16];
        camaraActiva->getViewMatrix(vista);
        camaraActiva->getProjectionMatrix(proyeccion, anchoVista / altoVista);
        Rayo rayo;
        if (RayoPantalla::desdePixel(raton.x, raton.y, anchoVista, altoVista,
                                     glm::make_mat4(vista),
                                     glm::make_mat4(proyeccion), rayo)) {
            impactos = Canvas3D::impactos(
                canvases3DJuego_, objetos, objetoCamaraActiva,
                objetoCamaraActiva, rayo.origen, rayo.direccion, anchoVista,
                altoVista);
        }
    }

    std::vector<GameObject*> atendidos;
    for (const Canvas3D::Impacto& impacto : impactos) {
        Canvas* canvas = impacto.canvas->getComponent<Canvas>();
        if (!canvas) continue;
        EntradaUI local = capturado ? entradaBloqueada : entrada;
        local.punteros.clear();
        if (!capturado) local.posicion = Vec2UI{impacto.x, impacto.y};
        canvas->sistema().actualizar(canvas->lienzo(), local);
        if (canvas->sistema().ratonTapado()) capturado = true;
        atendidos.push_back(impacto.canvas);
    }
    for (GameObject* objeto : canvases3DJuego_) {
        if (std::find(atendidos.begin(), atendidos.end(), objeto) !=
            atendidos.end())
            continue;
        if (Canvas* canvas = objeto ? objeto->getComponent<Canvas>() : nullptr) {
            canvas->sistema().actualizar(canvas->lienzo(), entradaBloqueada);
        }
    }
}

void CapaInterfazJuego::pintarNativa(
    ListaDE<GameObject*>* objetos, bool habilitada, bool esEditor,
    const SimuladorTelefonoGUI* simuladorTelefono, SceneRegistry* registro) {
    if (!habilitada || !uiRenderer_) return;

    bool canvasesSinConstruir = false;
    if (canvasesJuego_.empty() && interfacesGraficas_.empty()) {
        canvasesJuego_ = Canvas3D::recolectarPantalla(objetos, registro);
        interfacesGraficas_ =
            InterfacesJuego::recolectarInterfacesGraficas(objetos);
        canvasesSinConstruir = true;
    }
    if (canvasesJuego_.empty() && interfacesGraficas_.empty()) return;

    const ImGuiIO& io = ImGui::GetIO();
    ImDrawList* dibujo = ImGui::GetForegroundDrawList();
    float anchoLayout = io.DisplaySize.x;
    float altoLayout = io.DisplaySize.y;
    float origenX = 0.0f;
    float origenY = 0.0f;
    float escalaUi = 1.0f;
    bool enTelefono = false;

    if (esEditor && simuladorTelefono && simuladorTelefono->activo() &&
        simuladorTelefono->rectPantalla().valida()) {
        const ResolucionMovil res = simuladorTelefono->resolucionActual();
        const RectPantallaSimulada& rp = simuladorTelefono->rectPantalla();
        anchoLayout = static_cast<float>(res.ancho);
        altoLayout = static_cast<float>(res.alto);
        origenX = rp.x;
        origenY = rp.y;
        escalaUi = rp.escala;
        enTelefono = true;
        dibujo->PushClipRect(ImVec2(rp.x, rp.y),
                             ImVec2(rp.x + rp.ancho, rp.y + rp.alto), true);
    } else if (!esEditor) {
        origenX = margenesSeguros_.izquierda;
        origenY = margenesSeguros_.arriba;
        anchoLayout = (std::max)(1.0f, io.DisplaySize.x - margenesSeguros_.izquierda -
                                           margenesSeguros_.derecha);
        altoLayout = (std::max)(1.0f, io.DisplaySize.y - margenesSeguros_.arriba -
                                          margenesSeguros_.abajo);
    }

    for (GameObject* objeto : canvasesJuego_) {
        Canvas* canvas = objeto ? objeto->getComponent<Canvas>() : nullptr;
        if (!canvas) continue;
        if (canvasesSinConstruir) {
            RecolectorCanvas::construir(*objeto, anchoLayout, altoLayout,
                                        canvas->lienzo());
        }
        canvas->lienzo().layout(anchoLayout, altoLayout);
        uiRenderer_->dibujar(canvas->lienzo(), canvas->sistema(), dibujo,
                             origenX, origenY, escalaUi);
    }
    for (InterfazGrafica* ig : interfacesGraficas_) {
        if (!ig || !ig->estaActiva()) continue;
        const bool hayEstado = !ig->estado().entradas().empty();
        for (CapaInterfaz* capa : ig->capasActivasOrdenadas()) {
            if (!capa) continue;
            if (capa->tipo != TipoCapaInterfaz::Nativa &&
                capa->tipo != TipoCapaInterfaz::Kotlin)
                continue;
            if (hayEstado) {
                LienzoUI copia = capa->lienzoNativo;
                for (WidgetUI& w : copia.widgets()) {
                    if (!w.texto.empty() &&
                        w.texto.find("{{") != std::string::npos) {
                        w.texto = ig->estado().resolverPlaceholders(w.texto);
                    }
                }
                copia.layout(anchoLayout, altoLayout);
                uiRenderer_->dibujar(copia, capa->sistemaNativo, dibujo,
                                     origenX, origenY, escalaUi);
            } else {
                capa->lienzoNativo.layout(anchoLayout, altoLayout);
                uiRenderer_->dibujar(capa->lienzoNativo, capa->sistemaNativo,
                                     dibujo, origenX, origenY, escalaUi);
            }
        }
    }

    if (enTelefono) {
        dibujo->PopClipRect();
        if (simuladorTelefono) simuladorTelefono->dibujarIndicadorTactil(dibujo);
    }
}

bool CapaInterfazJuego::ratonSobreInterfazNativa() const noexcept {
    for (GameObject* objeto : canvasesJuego_) {
        const Canvas* canvas = objeto ? objeto->getComponent<Canvas>() : nullptr;
        if (canvas && canvas->sistema().ratonTapado()) return true;
    }
    for (GameObject* objeto : canvases3DJuego_) {
        const Canvas* canvas = objeto ? objeto->getComponent<Canvas>() : nullptr;
        if (canvas && canvas->sistema().ratonTapado()) return true;
    }
    for (const InterfazGrafica* ig : interfacesGraficas_) {
        if (ig && ig->hayInteractivoSobre()) return true;
    }
    return false;
}
